'use strict';
// Desktop-only features around the page (its side is src/page/): sounds dragged into other
// apps as files, Quick Search over any app, recording the computer's sound, and opening
// audio files with Crate.
const path = require('node:path');
const fs = require('node:fs');
const { app, BrowserWindow, desktopCapturer, globalShortcut, ipcMain, nativeImage, screen, session, shell, systemPreferences } = require('electron');

const PAGE = path.join(__dirname, '..', 'page');
const ANCHOR = 'const H=window.claude&&window.claude.hot;';   // the page's last step before it starts
const AUDIO = /\.(wav|wave|aif|aiff|mp3|flac|ogg|m4a|mid|midi)$/i;
const KEYS = ['Control+Shift+Space', 'Alt+Shift+Space', 'CommandOrControl+Shift+K', 'F8'];

let main = () => null, quick = null, ready = false, armed = 0, waiting = [], keyOk = true;

// ---------- settings ----------
const file = () => path.join(app.getPath('userData'), 'desktop.json');
let set = null;
function settings() {
  if (!set) { set = { drag: true, key: KEYS[0] }; try { Object.assign(set, JSON.parse(fs.readFileSync(file(), 'utf8'))); } catch {} }
  return set;
}
function change(o) {
  Object.assign(settings(), o);
  try { fs.mkdirSync(path.dirname(file()), { recursive: true }); fs.writeFileSync(file(), JSON.stringify(set, null, 2)); } catch (e) { console.error(e); }
  const w = main(); if (w) w.webContents.send('x:settings', set);
}

// ---------- the page ----------
/** The page with the desktop features added; the file on disk is never changed. */
function page(html) {
  const at = html.lastIndexOf(ANCHOR), end = html.lastIndexOf('</body>');
  if (at < 0 || end < at) { console.error('extras: this page starts differently, so desktop features are off'); return html; }
  return html.slice(0, at) + fs.readFileSync(path.join(PAGE, 'hook.js'), 'utf8') + html.slice(at, end) + '<script src="/__desktop/extras.js"></script>' + html.slice(end);
}
const script = () => fs.readFileSync(path.join(PAGE, 'extras.js'));
/** Calls window.__crateX.<fn>(...) in the page. */
function ask(fn, ...args) {
  const w = main();
  if (!w || !ready) return Promise.reject(new Error('Crate is still starting'));
  return w.webContents.executeJavaScript(`__crateX.${fn}(${args.map(a => JSON.stringify(a)).join(',').replace(/\u2028|\u2029/g, '')})`, true);
}
const fromPage = e => { const w = main(); return !!w && e.sender === w.webContents && ((e.senderFrame && e.senderFrame.url) || '').startsWith('crate://app/'); };
const fromQuick = e => !!quick && e.sender === quick.webContents;

function drag(wc, p, icon) {
  if (typeof p !== 'string' || !path.isAbsolute(p) || !fs.existsSync(p)) throw new Error('the file isn’t there');
  let img = typeof icon === 'string' && icon.startsWith('data:image/png;') ? nativeImage.createFromDataURL(icon) : null;
  if (!img || img.isEmpty()) img = nativeImage.createFromPath(path.join(__dirname, 'ui', 'drag.png'));
  if (process.env.CRATE_TEST && !app.isPackaged) { global.crateDrags = (global.crateDrags || []).concat(p); if (process.env.CRATE_TEST === 'nodrag') return; }
  wc.startDrag({ file: path.normalize(p), icon: img });
}

// ---------- Quick Search ----------
function makeQuick() {
  quick = new BrowserWindow({
    width: 620, height: 460, show: false, frame: false, resizable: false, minimizable: false, maximizable: false, fullscreenable: false,
    skipTaskbar: true, alwaysOnTop: true, title: 'Crate Quick Search', backgroundColor: '#13111c',
    ...(process.platform === 'darwin' ? { type: 'panel' } : {}),   // floats over a full-screen DAW without leaving it
    webPreferences: { preload: path.join(__dirname, '..', 'preload', 'quick-preload.js'), contextIsolation: true, nodeIntegration: false, sandbox: true, backgroundThrottling: false }
  });
  quick.setAlwaysOnTop(true, 'floating');
  if (process.platform === 'darwin') quick.setVisibleOnAllWorkspaces(true, { visibleOnFullScreen: true, skipTransformProcessType: true });
  quick.loadFile(path.join(__dirname, 'ui', 'quick.html'));
  quick.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
  quick.webContents.on('will-navigate', e => e.preventDefault());
  quick.on('closed', () => { quick = null; });
}
function toggleQuick() {
  if (!main()) return;
  if (quick && quick.isVisible() && quick.isFocused()) { hideQuick(); return; }
  if (!quick) makeQuick();
  const a = screen.getDisplayNearestPoint(screen.getCursorScreenPoint()).workArea, [w] = quick.getSize();
  quick.setPosition(Math.round(a.x + (a.width - w) / 2), Math.round(a.y + a.height * .16));
  const open = () => { if (!quick) return; quick.show(); quick.focus(); quick.webContents.send('quick:open'); };
  if (quick.webContents.isLoading()) quick.webContents.once('did-finish-load', open); else open();
}
function hideQuick() { if (quick) quick.hide(); }
function bindKey() {
  for (const k of KEYS) globalShortcut.unregister(k);
  const k = settings().key;
  keyOk = !k; if (k) try { keyOk = globalShortcut.register(k, toggleQuick); } catch { keyOk = false; }
  if (!keyOk) console.error(`extras: ${k} is taken by another app`);
}

// ---------- files opened with Crate ----------
function openPaths(list) {
  for (const p of list) { try { const st = fs.statSync(p); if (st.isDirectory() || AUDIO.test(p)) waiting.push({ path: process.platform === 'win32' ? p.replace(/\\/g, '/') : p, dir: st.isDirectory() }); } catch {} }
  flush();
}
function flush() {
  const w = main();
  if (!w || !ready || !waiting.length) return;
  const list = waiting; waiting = [];
  if (w.isMinimized()) w.restore(); w.show(); w.focus();
  ask('open', list).catch(console.error);
}
const fromArgs = argv => argv.filter(a => !a.startsWith('-') && AUDIO.test(a)).map(a => path.resolve(a));

/** Before the app is ready. False: another Crate is running and has been handed our files. */
function early({ smoke }) {
  const flags = ['MacLoopbackAudioForScreenShare', 'MacSckSystemAudioLoopbackOverride', 'PulseaudioLoopbackForScreenShare'], had = app.commandLine.getSwitchValue('enable-features');
  app.commandLine.appendSwitch('enable-features', [had, ...flags].filter(Boolean).join(','));
  app.on('open-file', (e, p) => { e.preventDefault(); openPaths([p]); });
  if (smoke) return true;
  if (!app.requestSingleInstanceLock()) return false;
  app.on('second-instance', (_e, argv, cwd) => {
    openPaths(argv.slice(1).filter(a => !a.startsWith('-') && AUDIO.test(a)).map(a => path.resolve(cwd, a)));
    const w = main(); if (w) { if (w.isMinimized()) w.restore(); w.show(); w.focus(); }
  });
  openPaths(fromArgs(process.argv.slice(1)));
  return true;
}

function init({ window, smoke }) {
  main = () => { const w = window(); return w && !w.isDestroyed() ? w : null; };
  ipcMain.on('x:info', e => { e.returnValue = { settings: settings(), platform: process.platform }; });
  ipcMain.on('x:ready', e => { if (fromPage(e)) { ready = true; flush(); } });
  ipcMain.handle('x:drag', (e, p, icon) => { if (fromPage(e)) drag(e.sender, p, icon); });
  ipcMain.handle('x:privacy', e => { if (fromPage(e)) return shell.openExternal('x-apple.systempreferences:com.apple.preference.security?Privacy_ScreenCapture'); });
  ipcMain.handle('x:loopback', async e => {
    if (!fromPage(e)) return 'denied';
    if (process.platform === 'darwin' && systemPreferences.getMediaAccessStatus('screen') !== 'granted') {
      await desktopCapturer.getSources({ types: ['screen'], thumbnailSize: { width: 1, height: 1 } }).catch(() => {});   // makes macOS ask
      if (systemPreferences.getMediaAccessStatus('screen') !== 'granted') return 'denied';
    }
    armed = Date.now();
    return 'ok';
  });
  // Only the Record button gets through, and only for the computer's sound: the page drops the picture at once.
  session.defaultSession.setDisplayMediaRequestHandler(async (req, done) => {
    const w = main(), ok = armed && Date.now() - armed < 10000 && w && req.frame === w.webContents.mainFrame;
    armed = 0;
    try {
      const src = ok ? await desktopCapturer.getSources({ types: ['screen'], thumbnailSize: { width: 1, height: 1 } }) : [];
      if (src.length) done({ video: src[0], audio: 'loopback' }); else done({});
    } catch { try { done({}); } catch {} }
  });

  ipcMain.handle('quick:search', (e, q) => fromQuick(e) ? ask('quick', String(q).slice(0, 200)) : null);
  ipcMain.handle('quick:play', (e, id) => fromQuick(e) ? ask('play', String(id)) : null);
  ipcMain.handle('quick:stop', e => fromQuick(e) ? ask('stop') : null);
  ipcMain.handle('quick:file', (e, id) => fromQuick(e) ? ask('file', String(id)) : null);
  ipcMain.handle('quick:drag', (e, f) => { if (fromQuick(e) && f) drag(e.sender, f.path, f.icon); });
  ipcMain.handle('quick:record', e => fromQuick(e) ? ask('toggleRecord') : null);
  ipcMain.on('quick:hide', e => { if (fromQuick(e)) hideQuick(); });
  ipcMain.on('quick:show', (e, id) => { if (!fromQuick(e)) return; hideQuick(); const w = main(); if (w) { if (w.isMinimized()) w.restore(); w.show(); w.focus(); if (process.platform === 'darwin') app.focus({ steal: true }); } ask('show', String(id)).catch(() => {}); });
  if (!smoke) { bindKey(); app.on('will-quit', () => globalShortcut.unregisterAll()); }
}

/** For each main window: a reload starts over, and Quick Search never outlives it. */
function attach(win) {
  ready = false;
  win.webContents.on('did-start-navigation', (_e, _u, inPlace, isMain) => { if (isMain && !inPlace && main() === win) ready = false; });
  win.on('closed', () => { if (!main() || main() === win) { ready = false; if (quick) quick.destroy(); } });
}

function menuItems() {
  const s = settings(), nice = k => process.platform === 'darwin' ? k.replace('CommandOrControl', '⌘').replace('Control', '⌃').replace('Alt', '⌥').replace('Shift', '⇧').replace(/\+/g, ' ') : k.replace('CommandOrControl', 'Ctrl').replace('Control', 'Ctrl');
  return [
    { label: 'Quick Search', click: toggleQuick },
    { label: 'Quick Search Shortcut', submenu: [...KEYS.map(k => ({ label: nice(k), type: 'radio', checked: s.key === k, click: () => {
      change({ key: k }); bindKey();
      if (!keyOk) require('electron').dialog.showMessageBox({ type: 'info', message: 'Another app already uses that shortcut', detail: `Choose a different one in ${process.platform === 'darwin' ? 'Crate' : 'Desktop'} → Quick Search Shortcut.` });
    } })), { label: 'Off', type: 'radio', checked: !s.key, click: () => { change({ key: '' }); bindKey(); } }] },
    { label: 'Record or Stop Computer Sound', click: () => ask('toggleRecord').catch(() => {}) },
    { label: 'Drag Sounds into Other Apps', type: 'checkbox', checked: s.drag, click: mi => change({ drag: mi.checked }) }
  ];
}

module.exports = { early, init, attach, page, script, menuItems, toggleQuick };
