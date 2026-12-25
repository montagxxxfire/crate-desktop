'use strict';
// Gives the page `window.claude.use(name)`, matching the Claude artifact
// runtime (contract 0.2.x) closely enough that the Crate page runs unchanged.
// `use("desktop")` resolves the desktop API; every other name resolves null.

const { contextBridge, ipcRenderer } = require('electron');
require('./plugins-panel');

let seq = 0;
const nextId = (p) => `${p}${Date.now().toString(36)}${(++seq).toString(36)}`;

async function call(channel, ...args) {
  const r = await ipcRenderer.invoke(channel, ...args);
  if (r.ok) return r.v;
  throw new Error(`${r.code}: ${r.msg}`);
}

// ---------- menu click plumbing ----------
const menuClicks = new Map();
ipcRenderer.on('desktop:menu-click', (_e, id, item) => {
  const fn = menuClicks.get(id);
  if (fn) try { fn(item); } catch (e) { console.error(e); }
});
function prepMenu(tpl, scope) {
  if (tpl === null) return null;
  if (!Array.isArray(tpl)) return tpl;
  return tpl.map(it => {
    if (!it || typeof it !== 'object') return it;
    const out = {};
    for (const k of ['label', 'role', 'type', 'accelerator', 'checked', 'enabled', 'visible', 'href']) if (it[k] !== undefined) out[k] = it[k];
    if (it.submenu) out.submenu = prepMenu(it.submenu, scope);
    if (typeof it.click === 'function') {
      const id = nextId('m');
      menuClicks.set(id, it.click);
      scope.push(id);
      out.clickId = id;
    }
    return out;
  });
}
const menuScopes = { app: [], popup: [], dock: [], tray: [] };
function resetScope(name) { for (const id of menuScopes[name]) menuClicks.delete(id); menuScopes[name] = []; }

// ---------- child processes ----------
const procListeners = new Map();
ipcRenderer.on('desktop:cp-event', (_e, id, type, ...a) => {
  const l = procListeners.get(id);
  if (!l) return;
  if (type === 'error') { const err = new Error(`${a[0]}: ${a[1]}`); (l.error || []).forEach(f => f(err)); return; }
  (l[type] || []).forEach(f => { try { f(...a); } catch (e) { console.error(e); } });
  if (type === 'close') procListeners.delete(id);
});

function spawn(command, args, options) {
  const id = nextId('p');
  const l = { stdout: [], stderr: [], exit: [], close: [], error: [] };
  procListeners.set(id, l);
  const started = call('cp:spawn', id, command, args || [], options || {}).catch(err => {
    queueMicrotask(() => l.error.forEach(f => f(err)));
    return null;
  });
  const after = (fn) => started.then(fn);
  return {
    pid: started,
    stdout: { on: (ev, f) => { if (ev === 'data') l.stdout.push(f); } },
    stderr: { on: (ev, f) => { if (ev === 'data') l.stderr.push(f); } },
    stdin: {
      write: (d) => after(() => call('cp:write', id, String(d))),
      end: () => after(() => call('cp:end', id))
    },
    on: (ev, f) => { if (l[ev]) l[ev].push(f); },
    kill: (sig) => after(() => call('cp:kill', id, sig || 'SIGTERM'))
  };
}

// ---------- pty ----------
const ptyListeners = new Map();
ipcRenderer.on('desktop:pty-event', (_e, id, type, a) => {
  const l = ptyListeners.get(id);
  if (l) (l[type] || []).forEach(f => f(a));
});
function ptySpawn(file, args, options) {
  const id = nextId('t');
  const l = { data: [], exit: [], error: [] };
  ptyListeners.set(id, l);
  const started = call('pty:spawn', id, file || null, args || [], options || {}).catch(err => {
    queueMicrotask(() => l.error.forEach(f => f(err)));
    return null;
  });
  const after = (fn) => started.then(fn);
  return {
    pid: started,
    onData: f => l.data.push(f),
    onExit: f => l.exit.push(f),
    onError: f => l.error.push(f),
    write: d => after(() => call('pty:write', id, String(d))),
    resize: (c, r) => after(() => call('pty:resize', id, c, r)),
    kill: () => after(() => call('pty:kill', id))
  };
}

// ---------- shortcuts & tray ----------
const shortcutFns = new Map();
ipcRenderer.on('desktop:shortcut', (_e, id) => { const f = shortcutFns.get(id); if (f) f(); });
let trayClick = null;
ipcRenderer.on('desktop:tray-click', () => { if (trayClick) trayClick(); });

// ---------- the namespace ----------
const fsApi = {
  readFile: (p, enc) => call('fs:readFile', p, enc),
  writeFile: (p, d, enc) => call('fs:writeFile', p, d, enc),
  appendFile: (p, d, enc) => call('fs:appendFile', p, d, enc),
  readdir: p => call('fs:readdir', p),
  stat: p => call('fs:stat', p),
  lstat: p => call('fs:lstat', p),
  exists: p => call('fs:exists', p),
  mkdir: (p, o) => call('fs:mkdir', p, o),
  rm: (p, o) => call('fs:rm', p, o),
  rmdir: p => call('fs:rmdir', p),
  rename: (a, b) => call('fs:rename', a, b),
  copyFile: (a, b) => call('fs:copyFile', a, b),
  realpath: p => call('fs:realpath', p)
};

const osCall = n => () => call('os:call', n);

const desktop = {
  install: {
    state: () => call('install:state'),
    request: async () => 'installed',
    open: async () => 'opened'
  },
  permissions: {
    state: n => call('permissions:state', n),
    request: n => call('permissions:request', n),
    manage: () => call('permissions:manage')
  },
  window: {
    setOptions: o => call('window:setOptions', o),
    getOptions: () => call('window:getOptions'),
    place: p => call('window:place', p),
    show: () => call('window:show'),
    hide: () => call('window:hide'),
    getBounds: () => call('window:getBounds'),
    setBounds: b => call('window:setBounds', b),
    print: () => call('window:print'),
    setIgnoreMouseEvents: (i, o) => call('window:setIgnoreMouseEvents', i, o),
    setVisibleOnAllWorkspaces: (v, o) => call('window:setVisibleOnAllWorkspaces', v, o)
  },
  Menu: {
    setApplicationMenu: tpl => { resetScope('app'); return call('menu:setApplicationMenu', prepMenu(tpl, menuScopes.app)); },
    popup: tpl => { resetScope('popup'); return call('menu:popup', prepMenu(tpl, menuScopes.popup)); }
  },
  app: {
    dock: {
      setIcon: u => call('dock:setIcon', u),
      setBadge: t => call('dock:setBadge', t),
      setProgress: f => call('dock:setProgress', f),
      setMenu: tpl => { resetScope('dock'); return call('dock:setMenu', prepMenu(tpl, menuScopes.dock)); }
    }
  },
  fs: fsApi,
  childProcess: {
    exec: (c, o) => call('cp:exec', c, o || {}),
    spawn
  },
  pty: { spawn: ptySpawn },
  os: {
    platform: osCall('platform'), arch: osCall('arch'), info: osCall('info'), release: osCall('release'),
    hostname: osCall('hostname'), homedir: osCall('homedir'), tmpdir: osCall('tmpdir'), username: osCall('username'),
    cpus: osCall('cpus'), totalmem: osCall('totalmem'), uptime: osCall('uptime')
  },
  shell: {
    openPath: p => call('shell:openPath', p),
    showItemInFolder: p => call('shell:showItemInFolder', p),
    trashItem: p => call('shell:trashItem', p)
  },
  screen: {
    getCursorScreenPoint: () => call('screen:getCursorScreenPoint'),
    getAllDisplays: () => call('screen:getAllDisplays')
  },
  globalShortcut: {
    register: (acc, fn) => { const id = nextId('g'); shortcutFns.set(id, fn); return call('gs:register', acc, id); },
    unregister: acc => call('gs:unregister', acc),
    unregisterAll: () => { shortcutFns.clear(); return call('gs:unregisterAll'); }
  },
  notification: { show: o => call('notification:show', o) },
  tray: {
    set: o => {
      resetScope('tray');
      const { click, menu, ...rest } = o || {};
      trayClick = typeof click === 'function' ? click : null;
      const plain = { ...rest };
      if (menu) plain.menu = prepMenu(menu, menuScopes.tray);
      return call('tray:set', plain, trayClick ? 'tray' : null);
    },
    remove: () => call('tray:remove')
  }
};

// Crate-only: lets the page tell the standalone app from the Claude runtime.
const crate = { info: () => call('crate:info') };

contextBridge.exposeInMainWorld('claude', {
  use: (name) => new Promise(resolve => {
    // The runtime never resolves within the page's first script run.
    setTimeout(() => resolve(name === 'desktop' ? desktop : null), 0);
  })
});
contextBridge.exposeInMainWorld('crateHost', crate);

// Desktop-only features (src/page/extras.js, src/main/extras.js).
const xinfo = ipcRenderer.sendSync('x:info'), xset = xinfo.settings;
ipcRenderer.on('x:settings', (_e, o) => Object.assign(xset, o));
contextBridge.exposeInMainWorld('crateDesktop', {
  platform: xinfo.platform,
  dragOn: () => xset.drag !== false,
  startDrag: (file, icon) => ipcRenderer.invoke('x:drag', file, icon),
  loopback: () => ipcRenderer.invoke('x:loopback'),
  openPrivacy: () => ipcRenderer.invoke('x:privacy'),
  ready: () => ipcRenderer.send('x:ready')
});
