'use strict';
// IPC handlers behind the page's `desktop` API. Every handler answers
// {ok:true, v} or {ok:false, code, msg}; the preload turns failures back into
// Errors whose message starts with the errno-style code, as the Claude
// runtime does ("ENOENT: no such file ...").

const path = require('node:path');
const os = require('node:os');
const fsp = require('node:fs/promises');
const fs = require('node:fs');
const cp = require('node:child_process');
const {
  app, ipcMain, Menu, shell, nativeImage, Notification, globalShortcut, Tray, screen
} = require('electron');
const winopts = require('./window-options');

const READ_CAP = 1024 * 1024 * 1024; // 1 GiB
const MAX_SLOTS = 64;

// ---------- helpers ----------
function err(code, msg) { const e = new Error(msg); e.code = code; return e; }

function resolvePath(p) {
  if (typeof p !== 'string' || !p) throw err('EINVAL', 'path must be a non-empty string');
  if (p === '~') return os.homedir();
  if (p.startsWith('~/') || p.startsWith('~\\')) return path.join(os.homedir(), p.slice(2));
  return path.isAbsolute(p) ? p : path.join(os.homedir(), p);
}

function plainStats(s) {
  return {
    size: s.size, mode: s.mode, mtimeMs: s.mtimeMs, ctimeMs: s.ctimeMs, birthtimeMs: s.birthtimeMs,
    isFile: s.isFile(), isDirectory: s.isDirectory(), isSymbolicLink: s.isSymbolicLink()
  };
}

function handle(channel, fn) {
  ipcMain.handle(channel, async (event, ...args) => {
    try {
      return { ok: true, v: await fn(event, ...args) };
    } catch (e) {
      const code = e && e.code && /^E[A-Z]+$/.test(e.code) ? e.code : 'EINVAL';
      let msg = (e && e.message) || String(e);
      if (msg.startsWith(code + ':')) msg = msg.slice(code.length + 1).trim();
      return { ok: false, code, msg };
    }
  });
}

// ---------- per-window state ----------
const ctx = new Map(); // webContents.id -> state

function state(event) {
  const s = ctx.get(event.sender.id);
  if (!s) throw err('ENOTSUP', 'no window');
  return s;
}

function slotsUsed(s) {
  return s.procs.size + s.ptys.size + s.shortcuts.size + (s.appMenu ? 1 : 0) + (s.tray ? 1 : 0);
}
function takeSlot(s) { if (slotsUsed(s) >= MAX_SLOTS) throw err('EAGAIN', 'too many processes, shortcuts or menus'); }

function teardown(s) {
  for (const p of s.procs.values()) { try { killTree(p, 'SIGTERM'); } catch {} }
  s.procs.clear();
  for (const p of s.ptys.values()) { try { p.kill(); } catch {} }
  s.ptys.clear();
  for (const a of s.shortcuts) { try { globalShortcut.unregister(a); } catch {} }
  s.shortcuts.clear();
  if (s.tray) { s.tray.destroy(); s.tray = null; }
  s.menuClicks.clear();
}

function killTree(child, signal) {
  if (process.platform === 'win32') {
    cp.spawn('taskkill', ['/pid', String(child.pid), '/T', '/F']);
  } else {
    try { process.kill(-child.pid, signal); } catch { child.kill(signal); }
  }
}

let iconPath = null;
function savedIcon() {
  iconPath = path.join(app.getPath('userData'), 'icon.png');
  return fs.existsSync(iconPath) ? nativeImage.createFromPath(iconPath) : null;
}

function attach(win, { recreate }) {
  const wc = win.webContents;
  const s = {
    win, recreate, procs: new Map(), ptys: new Map(), shortcuts: new Set(),
    menuClicks: new Map(), appMenu: false, tray: null, dragHeight: 0
  };
  ctx.set(wc.id, s);
  wc.on('did-start-navigation', (_e, _url, isInPlace, isMainFrame) => { if (isMainFrame && !isInPlace) teardown(s); });
  wc.on('destroyed', () => { teardown(s); ctx.delete(wc.id); });
  const applied = win.__crateApplied || {};
  s.dragHeight = applied.dragHeight ?? (applied.titleBarStyle && applied.titleBarStyle !== 'default' ? 28 : 0);
}

function hasTray() { for (const s of ctx.values()) if (s.tray) return true; return false; }

function applyDragStrip(win) {
  const s = ctx.get(win.webContents.id);
  if (!s || !s.dragHeight) return;
  win.webContents.insertCSS(
    `html::before{content:"";position:fixed;z-index:2147483647;top:0;left:0;right:0;height:${s.dragHeight}px;app-region:drag;-webkit-app-region:drag;pointer-events:none}`
  );
}

// ---------- menus ----------
function buildTemplate(s, tpl, sender) {
  if (!Array.isArray(tpl)) throw err('EINVAL', 'menu template must be an array');
  return tpl.map(item => {
    const out = {};
    for (const k of ['label', 'role', 'type', 'accelerator', 'checked', 'enabled', 'visible']) if (item[k] !== undefined) out[k] = item[k];
    if (out.accelerator && !/(Cmd|Command|Ctrl|Control|CmdOrCtrl|CommandOrControl)/i.test(out.accelerator)) {
      throw err('EINVAL', `accelerator ${out.accelerator} needs Command or Control`);
    }
    if (out.role && /^(appMenu|quit)$/.test(out.role)) return null;
    if (item.submenu) out.submenu = buildTemplate(s, item.submenu, sender);
    if (item.href && !/^https?:\/\//i.test(item.href)) throw err('EINVAL', 'href must be http(s)');
    if (item.clickId || item.href) {
      out.click = (mi) => {
        let opened = false;
        if (item.href) { shell.openExternal(item.href); opened = true; }
        if (item.clickId && !sender.isDestroyed()) {
          sender.send('desktop:menu-click', item.clickId, { label: mi.label, checked: mi.checked, role: mi.role, opened });
        }
      };
    }
    return out;
  }).filter(Boolean);
}

function appMenuTemplate(s, tpl, sender) {
  const first = { label: app.name, submenu: [
    { role: 'about' }, { type: 'separator' },
    { type: 'separator' },
    ...require('./updater').menuItems(),
    { type: 'separator' },
    ...require('./extras').menuItems(),
    { type: 'separator' },
    { label: 'Plug-ins (PocketKit, Crate FX, Solstice, Gunfinger, Crate Bridge)…', click: () => require('./plugins').showInPrefs(s.win) },
    { label: 'Install Crate Bridge Plugin…', click: () => require('./bridge-install').installFromMenu(s.win).catch(console.error) },
    { type: 'separator' }, { role: 'services' }, { type: 'separator' },
    { role: 'hide' }, { role: 'hideOthers' }, { role: 'unhide' }, { type: 'separator' }, { role: 'quit' }
  ] };
  return [first, ...buildTemplate(s, tpl, sender)];
}

// ---------- registration ----------
function init() {
  // permissions: the standalone app is the user's own program, so the
  // permissions Crate declares are simply granted.
  const ALL = ['notifications', 'shortcuts', 'overlay', 'menu-bar', 'full-access'];
  const granted = () => Object.fromEntries(ALL.map(n => [n, 'granted']));
  handle('permissions:state', (_e, name) => name ? 'granted' : granted());
  handle('permissions:request', () => granted());
  handle('permissions:manage', () => undefined);
  handle('install:state', () => 'installed');

  // fs
  handle('fs:readFile', async (_e, p, enc) => {
    const f = resolvePath(p);
    const st = await fsp.stat(f);
    if (st.isDirectory()) throw err('EISDIR', `illegal operation on a directory, read '${p}'`);
    if (st.size > READ_CAP) throw err('EFBIG', `file too large: ${p}`);
    const buf = await fsp.readFile(f);
    if (enc === 'utf8') return buf.toString('utf8');
    if (enc === 'base64') return buf.toString('base64');
    return new Uint8Array(buf.buffer, buf.byteOffset, buf.byteLength);
  });
  const toBuf = (data, enc) => typeof data === 'string' ? Buffer.from(data, enc === 'base64' ? 'base64' : 'utf8') : Buffer.from(data);
  // a file is written beside the old one and then takes its place, so being cut off half way never leaves half a file
  let wrote = 0;
  handle('fs:writeFile', async (_e, p, data, enc) => {
    const f = resolvePath(p), buf = toBuf(data, enc), old = await fsp.lstat(f).catch(() => null);
    if (old && !old.isFile()) return fsp.writeFile(f, buf);
    const part = path.join(path.dirname(f), `.crate-${process.pid}-${++wrote}.part`);
    try {
      await fsp.writeFile(part, buf, old ? { mode: old.mode & 0o777 } : {});
      await fsp.rename(part, f);
    } catch (e) {
      await fsp.unlink(part).catch(() => {});
      if (e.code === 'ENOENT' || e.code === 'ENOSPC') throw e;
      await fsp.writeFile(f, buf);       // a folder where new names aren't allowed
    }
  });
  handle('fs:appendFile', (_e, p, data, enc) => fsp.appendFile(resolvePath(p), toBuf(data, enc)));
  handle('fs:readdir', async (_e, p) => (await fsp.readdir(resolvePath(p), { withFileTypes: true })).map(d => ({
    name: d.name, isFile: d.isFile(), isDirectory: d.isDirectory(), isSymbolicLink: d.isSymbolicLink()
  })));
  handle('fs:stat', async (_e, p) => plainStats(await fsp.stat(resolvePath(p))));
  handle('fs:lstat', async (_e, p) => plainStats(await fsp.lstat(resolvePath(p))));
  handle('fs:exists', async (_e, p) => { try { await fsp.access(resolvePath(p)); return true; } catch { return false; } });
  handle('fs:mkdir', async (_e, p, o) => { await fsp.mkdir(resolvePath(p), { recursive: !!(o && o.recursive) }); });
  handle('fs:rm', (_e, p, o) => fsp.rm(resolvePath(p), { recursive: !!(o && o.recursive), force: !!(o && o.force) }));
  handle('fs:rmdir', (_e, p) => fsp.rmdir(resolvePath(p)));
  handle('fs:rename', (_e, a, b) => fsp.rename(resolvePath(a), resolvePath(b)));
  handle('fs:copyFile', (_e, a, b) => fsp.copyFile(resolvePath(a), resolvePath(b)));
  handle('fs:realpath', (_e, p) => fsp.realpath(resolvePath(p)));

  // child processes
  const shellFor = () => process.platform === 'win32' ? (process.env.ComSpec || 'cmd.exe') : (process.env.SHELL || '/bin/sh');
  handle('cp:exec', (e, command, o = {}) => new Promise((resolve) => {
    const s = state(e);
    const opts = {
      cwd: o.cwd ? resolvePath(o.cwd) : os.homedir(),
      env: { ...process.env, ...(o.env || {}) },
      timeout: o.timeout || 0,
      maxBuffer: 32 * 1024 * 1024,
      shell: process.platform === 'win32' ? true : shellFor(),
      windowsHide: true
    };
    const child = cp.exec(command, opts, (error, stdout, stderr) => {
      s.procs.delete('exec:' + child.pid);
      const truncated = !!(error && error.code === 'ERR_CHILD_PROCESS_STDIO_MAXBUFFER');
      resolve({
        stdout: String(stdout), stderr: String(stderr),
        code: error ? (typeof error.code === 'number' ? error.code : (error.signal ? null : 1)) : 0,
        signal: error ? (error.signal || null) : null,
        truncated
      });
    });
    s.procs.set('exec:' + child.pid, child);
    if (o.input !== undefined) child.stdin.end(String(o.input)); else child.stdin.end();
  }));

  handle('cp:spawn', (e, id, command, args = [], o = {}) => {
    const s = state(e);
    takeSlot(s);
    const send = (type, ...a) => { if (!e.sender.isDestroyed()) e.sender.send('desktop:cp-event', id, type, ...a); };
    let child;
    try {
      child = cp.spawn(command, args, {
        cwd: o.cwd ? resolvePath(o.cwd) : os.homedir(),
        env: { ...process.env, ...(o.env || {}) },
        shell: !!o.shell,
        detached: process.platform !== 'win32',
        windowsHide: true
      });
    } catch (ex) { send('error', ex.code || 'EINVAL', ex.message); return null; }
    s.procs.set(id, child);
    child.stdout.setEncoding('utf8');
    child.stderr.setEncoding('utf8');
    child.stdout.on('data', d => send('stdout', d));
    child.stderr.on('data', d => send('stderr', d));
    child.on('error', ex => send('error', ex.code || 'EINVAL', ex.message));
    child.on('exit', (code, sig) => send('exit', code, sig));
    child.on('close', (code, sig) => { s.procs.delete(id); send('close', code, sig); });
    return child.pid ?? null;
  });
  const proc = (e, id) => { const p = state(e).procs.get(id); if (!p) throw err('ESRCH', 'process has exited'); return p; };
  handle('cp:write', (e, id, data) => new Promise((res, rej) => proc(e, id).stdin.write(data, x => x ? rej(x) : res(true))));
  handle('cp:end', (e, id) => { proc(e, id).stdin.end(); return true; });
  handle('cp:kill', (e, id, sig = 'SIGTERM') => {
    if (!['SIGTERM', 'SIGKILL', 'SIGINT', 'SIGHUP'].includes(sig)) throw err('EINVAL', `bad signal ${sig}`);
    killTree(proc(e, id), sig); return true;
  });

  // pty (optional: needs node-pty, which is a native module)
  let nodePty = null;
  try { nodePty = require('node-pty'); } catch {}
  handle('pty:spawn', (e, id, file, args = [], o = {}) => {
    if (!nodePty) throw err('ENOSYS', 'terminal support is not built into this copy of Crate');
    const s = state(e);
    takeSlot(s);
    const send = (type, ...a) => { if (!e.sender.isDestroyed()) e.sender.send('desktop:pty-event', id, type, ...a); };
    const p = nodePty.spawn(file || (process.platform === 'win32' ? 'powershell.exe' : (process.env.SHELL || '/bin/bash')), args, {
      cols: o.cols || 80, rows: o.rows || 24, cwd: o.cwd ? resolvePath(o.cwd) : os.homedir(), env: { ...process.env, ...(o.env || {}) }
    });
    s.ptys.set(id, p);
    p.onData(d => send('data', d));
    p.onExit(x => { s.ptys.delete(id); send('exit', { exitCode: x.exitCode }); });
    return p.pid;
  });
  const pty = (e, id) => { const p = state(e).ptys.get(id); if (!p) throw err('ESRCH', 'terminal has exited'); return p; };
  handle('pty:write', (e, id, d) => { pty(e, id).write(d); return true; });
  handle('pty:resize', (e, id, c, r) => { pty(e, id).resize(c, r); return true; });
  handle('pty:kill', (e, id) => { pty(e, id).kill(); return true; });

  // os
  const info = () => ({
    platform: process.platform, arch: process.arch, release: os.release(), hostname: os.hostname(),
    homedir: os.homedir(), tmpdir: os.tmpdir(), username: os.userInfo().username, cpus: os.cpus().length,
    totalmem: os.totalmem(), uptime: os.uptime()
  });
  handle('os:call', (_e, name) => {
    if (name === 'info') return info();
    const i = info();
    if (!(name in i)) throw err('EINVAL', `unknown os call ${name}`);
    return i[name];
  });

  // shell
  let lastOpen = 0;
  handle('shell:openPath', async (_e, p) => {
    const now = Date.now();
    if (now - lastOpen < 1000) throw err('EBUSY', 'one openPath a second');
    lastOpen = now;
    const f = resolvePath(p);
    if (/\.(app|exe|bat|cmd|sh|command|com|msi)$/i.test(f)) throw err('EPERM', 'programs are run with childProcess');
    const r = await shell.openPath(f);
    if (r) throw err('ENOENT', r);
  });
  handle('shell:showItemInFolder', (_e, p) => shell.showItemInFolder(resolvePath(p)));
  handle('shell:trashItem', (_e, p) => shell.trashItem(resolvePath(p)));

  // window
  handle('window:setOptions', (e, o) => {
    const s = state(e);
    winopts.validate(o);
    const prev = s.win.__crateApplied || {};
    winopts.save(o);
    const reloading = winopts.structuralDiffers(prev, o);
    if (reloading) {
      setTimeout(() => s.recreate(), 50);
    } else {
      winopts.applyLive(s.win, o);
      s.win.__crateApplied = o;
      const dh = o.dragHeight ?? (o.titleBarStyle && o.titleBarStyle !== 'default' ? 28 : 0);
      if (dh !== s.dragHeight) { s.dragHeight = dh; applyDragStrip(s.win); }
    }
    return { applied: 'now', reloading, options: o };
  });
  handle('window:getOptions', (e) => {
    const s = state(e);
    return { options: winopts.load(), applied: s.win.__crateApplied || {} };
  });
  handle('window:place', (e, pl = {}) => {
    const { win } = state(e);
    if (!win.isVisible() || win.isMinimized()) throw err('ECANCELED', 'window is hidden');
    if (pl.anchor && pl.pin) throw err('EINVAL', 'anchor or pin, not both');
    const b = win.getBounds();
    const wa = screen.getDisplayMatching(b).workArea;
    const w = Math.min(pl.width || b.width, wa.width), h = Math.min(pl.height || b.height, wa.height);
    let x = b.x, y = b.y;
    if (pl.anchor) {
      const m = pl.margin || 0;
      x = pl.anchor.endsWith('left') ? wa.x + m : pl.anchor.endsWith('right') ? wa.x + wa.width - w - m : wa.x + (wa.width - w) / 2;
      y = pl.anchor.startsWith('top') ? wa.y + m : pl.anchor.startsWith('bottom') ? wa.y + wa.height - h - m : wa.y + (wa.height - h) / 2;
    } else {
      const pin = pl.pin || 'top_left';
      if (pin.endsWith('right')) x = b.x + b.width - w;
      if (pin.startsWith('bottom')) y = b.y + b.height - h;
    }
    win.setBounds({ x: Math.round(x), y: Math.round(y), width: w, height: h });
    const [W, H] = win.getSize();
    return { width: W, height: H };
  });
  handle('window:show', (e) => { const { win } = state(e); win.show(); win.focus(); });
  handle('window:hide', (e) => { const { win } = state(e); if (!win.isFullScreen()) win.hide(); });
  handle('window:getBounds', (e) => state(e).win.getBounds());
  handle('window:setBounds', (e, b) => state(e).win.setBounds(b));
  handle('window:print', (e) => new Promise((resolve, reject) => {
    const { win } = state(e);
    if (!win.isVisible()) return reject(err('ENOTSUP', 'window is hidden'));
    win.webContents.print({}, (ok, why) => (ok || why === 'cancelled') ? resolve(ok) : reject(err('EBUSY', why)));
  }));
  handle('window:setIgnoreMouseEvents', (e, ignore, o) => state(e).win.setIgnoreMouseEvents(!!ignore, o || {}));
  handle('window:setVisibleOnAllWorkspaces', (e, v, o) => state(e).win.setVisibleOnAllWorkspaces(!!v, o || {}));

  // menus
  handle('menu:setApplicationMenu', (e, tpl) => {
    const s = state(e);
    if (tpl === null) { Menu.setApplicationMenu(null); s.appMenu = false; return; }
    const t = process.platform === 'darwin' ? appMenuTemplate(s, tpl, e.sender) : [...buildTemplate(s, tpl, e.sender), { label: 'Desktop', submenu: require('./extras').menuItems() }];
    Menu.setApplicationMenu(Menu.buildFromTemplate(t));
    s.appMenu = true;
  });
  handle('menu:popup', (e, tpl) => new Promise((resolve) => {
    const s = state(e);
    for (const it of tpl.flat ? tpl : []) if (it.role === 'paste' || it.role === 'pasteAndMatchStyle') throw err('EINVAL', 'paste roles are not allowed in popups');
    Menu.buildFromTemplate(buildTemplate(s, tpl, e.sender)).popup({ window: s.win, callback: () => resolve() });
  }));

  // dock / icon
  handle('dock:setIcon', (e, dataUrl) => {
    if (typeof dataUrl !== 'string' || !dataUrl.startsWith('data:image/png')) throw err('EINVAL', 'icon must be a PNG data: URL');
    const img = nativeImage.createFromDataURL(dataUrl);
    if (img.isEmpty()) throw err('EINVAL', 'icon could not be read');
    // Installed builds carry a proper icon (build/icon.png); keep it.
    if (app.isPackaged) return { written: false };
    const { win } = state(e);
    if (process.platform === 'darwin' && app.dock) app.dock.setIcon(img); else win.setIcon(img);
    try { fs.mkdirSync(path.dirname(iconPath), { recursive: true }); fs.writeFileSync(iconPath, img.toPNG()); } catch {}
    return { written: true };
  });
  handle('dock:setBadge', (_e, text) => {
    if (process.platform === 'darwin' && app.dock) { app.dock.setBadge(String(text).slice(0, 24)); return true; }
    const n = parseInt(text, 10);
    return Number.isFinite(n) ? app.setBadgeCount(n) : false;
  });
  handle('dock:setProgress', (e, f) => { state(e).win.setProgressBar(f); return true; });
  handle('dock:setMenu', (e, tpl) => {
    if (process.platform !== 'darwin' || !app.dock) return false;
    app.dock.setMenu(Menu.buildFromTemplate(tpl ? buildTemplate(state(e), tpl, e.sender) : []));
    return true;
  });

  // global shortcuts
  handle('gs:register', (e, acc, id) => {
    const s = state(e);
    takeSlot(s);
    const ok = globalShortcut.register(acc, () => { if (!e.sender.isDestroyed()) e.sender.send('desktop:shortcut', id); });
    if (ok) s.shortcuts.add(acc);
    return ok;
  });
  handle('gs:unregister', (e, acc) => { globalShortcut.unregister(acc); state(e).shortcuts.delete(acc); });
  handle('gs:unregisterAll', (e) => { const s = state(e); for (const a of s.shortcuts) globalShortcut.unregister(a); s.shortcuts.clear(); });

  // notifications
  handle('notification:show', (_e, o) => {
    if (!Notification.isSupported()) throw err('ENOSYS', 'notifications are not supported here');
    new Notification({ title: app.name, body: String((o && o.body) || '').slice(0, 300) }).show();
  });

  // tray
  handle('tray:set', (e, o, clickId) => {
    const s = state(e);
    if (!o || (!o.icon && !o.title)) throw err('EINVAL', 'icon or title is required');
    let img = o.icon ? nativeImage.createFromDataURL(o.icon) : nativeImage.createEmpty();
    if (!img.isEmpty()) {
      img = img.resize({ height: 18 });
      if (o.iconIsTemplate !== false) img.setTemplateImage(true);
    }
    if (!s.tray) { takeSlot(s); s.tray = new Tray(img); } else s.tray.setImage(img);
    if (o.title !== undefined && process.platform === 'darwin') s.tray.setTitle(String(o.title).slice(0, 30));
    s.tray.setToolTip(`${app.name}${o.toolTip ? '\n' + String(o.toolTip).slice(0, 100) : ''}`);
    s.tray.removeAllListeners('click');
    if (o.menu) s.tray.setContextMenu(Menu.buildFromTemplate(buildTemplate(s, o.menu, e.sender)));
    else {
      s.tray.setContextMenu(null);
      if (clickId) s.tray.on('click', () => { if (!e.sender.isDestroyed()) e.sender.send('desktop:tray-click', clickId); });
    }
    return true;
  });
  handle('tray:remove', (e) => { const s = state(e); if (s.tray) { s.tray.destroy(); s.tray = null; } });

  // screen
  handle('screen:getCursorScreenPoint', () => screen.getCursorScreenPoint());
  handle('screen:getAllDisplays', () => screen.getAllDisplays().map(d => ({
    id: d.id, label: d.label, bounds: d.bounds, workArea: d.workArea, size: d.size, workAreaSize: d.workAreaSize,
    scaleFactor: d.scaleFactor, rotation: d.rotation, internal: d.internal
  })));

  // app info for the page (Crate-only extension, not part of the Claude API)
  handle('crate:info', () => ({ version: app.getVersion(), standalone: true, userData: app.getPath('userData') }));
}

module.exports = { init, attach, applyDragStrip, savedIcon, hasTray, resolvePath };
