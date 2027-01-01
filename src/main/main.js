'use strict';
// Crate desktop: main process.
// Hosts the Crate page and serves it the same `claude.use("desktop")` API it
// had inside Claude's desktop runtime (see src/preload/preload.js and
// docs/ARCHITECTURE.md). The handlers that back that API live in ./host.

const path = require('node:path');
const fs = require('node:fs');
const { app, BrowserWindow, protocol, net, screen } = require('electron');
const { pathToFileURL } = require('node:url');
const host = require('./host');
const winopts = require('./window-options');
const extras = require('./extras');

const APP_DIR = path.join(__dirname, '..', '..', 'app');
const SMOKE = process.argv.includes('--smoke');

protocol.registerSchemesAsPrivileged([
  { scheme: 'crate', privileges: { standard: true, secure: true, supportFetchAPI: true, stream: true, corsEnabled: true } }
]);

function entryPage() {
  if (process.env.CRATE_PAGE) return process.env.CRATE_PAGE;
  return fs.existsSync(path.join(APP_DIR, 'crate.html')) ? 'crate.html' : 'placeholder.html';
}

let mainWindow = null;
const first = extras.early({ smoke: SMOKE });
if (!first) app.quit();

// Where the window was, how big, and whether it filled the screen, so Crate opens the way you left it
const placeFile = () => path.join(app.getPath('userData'), 'window-place.json');
function loadPlace() {
  try {
    const p = JSON.parse(fs.readFileSync(placeFile(), 'utf8')), b = p.bounds;
    if (![b.x, b.y, b.width, b.height].every(Number.isFinite)) return null;
    const a = screen.getDisplayMatching(b).workArea;       // a screen that has gone: use the nearest one left
    const width = Math.min(Math.max(380, b.width), a.width), height = Math.min(Math.max(480, b.height), a.height);
    return { full: !!p.full, max: !!p.max, area: a, bounds: { width, height, x: Math.min(Math.max(b.x, a.x), a.x + a.width - width), y: Math.min(Math.max(b.y, a.y), a.y + a.height - height) } };
  } catch { return null; }
}
function keepPlace(win) {
  let t = 0;
  const write = () => {
    clearTimeout(t); t = 0;
    if (win.isDestroyed() || win.isMinimized()) return;
    try { fs.writeFileSync(placeFile(), JSON.stringify({ full: win.isFullScreen(), max: win.isMaximized(), bounds: win.getNormalBounds() })); } catch { /* not worth stopping for */ }
  };
  const soon = () => { clearTimeout(t); t = setTimeout(write, 600); };
  for (const e of ['resize', 'move', 'maximize', 'unmaximize', 'enter-full-screen', 'leave-full-screen']) win.on(e, soon);
  win.on('close', write);
}

function createWindow() {
  const place = SMOKE ? null : loadPlace();
  const saved = winopts.load();
  const bw = winopts.toBrowserWindow(saved);
  const win = new BrowserWindow({
    width: 1440,
    height: 900,
    minWidth: 720,
    minHeight: 480,
    backgroundColor: '#13111c',
    title: 'Crate',
    show: false,
    ...bw,
    // going full screen from a window that is already screen-sized is a short step, not a long zoom
    ...(place ? (place.full ? place.area : place.bounds) : {}),
    webPreferences: {
      preload: path.join(__dirname, '..', 'preload', 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: false,
      autoplayPolicy: 'no-user-gesture-required',
      backgroundThrottling: false
    }
  });
  win.__crateApplied = saved;
  if (!SMOKE) {
    // shown once, drawn and at its final size
    let shown = false;
    const show = () => {
      if (shown || win.isDestroyed()) return;
      shown = true;
      if (place && place.max && !place.full) win.maximize();
      win.show();
      if (place && place.full) win.setFullScreen(true);
      setTimeout(() => { if (!win.isDestroyed()) keepPlace(win); }, 1500);
    };
    win.once('ready-to-show', show);
    setTimeout(show, 4000);
  }
  const icon = host.savedIcon();
  if (icon && !app.isPackaged && process.platform !== 'darwin') win.setIcon(icon);

  host.attach(win, { recreate: () => {
    const b = win.getBounds();
    const next = createWindow();
    next.setBounds(b);
    win.destroy();
  } });

  win.webContents.on('did-finish-load', () => host.applyDragStrip(win));
  win.webContents.setWindowOpenHandler(({ url }) => {
    if (/^https?:/i.test(url)) require('electron').shell.openExternal(url);
    return { action: 'deny' };
  });
  win.webContents.on('will-navigate', (e, url) => {
    if (!url.startsWith('crate://')) {
      e.preventDefault();
      if (/^https?:/i.test(url)) require('electron').shell.openExternal(url);
    }
  });

  extras.attach(win);
  win.loadURL(`crate://app/${entryPage()}`);
  mainWindow = win;
  win.on('closed', () => { if (mainWindow === win) mainWindow = null; });
  return win;
}

app.whenReady().then(() => {
  if (!first) return;
  protocol.handle('crate', (req) => {
    const u = new URL(req.url);
    const rel = decodeURIComponent(u.pathname).replace(/^\/+/, '');
    if (rel === '__desktop/extras.js') return new Response(extras.script(), { headers: { 'content-type': 'text/javascript; charset=utf-8' } });
    if (rel === 'crate.html') return new Response(extras.page(fs.readFileSync(path.join(APP_DIR, rel), 'utf8')), { headers: { 'content-type': 'text/html; charset=utf-8' } });
    const file = path.normalize(path.join(APP_DIR, rel));
    if (!file.startsWith(APP_DIR)) return new Response('Forbidden', { status: 403 });
    return net.fetch(pathToFileURL(file).toString());
  });
  host.init();
  require('./plugins').init();
  extras.init({ window: () => mainWindow, smoke: SMOKE });
  const win = createWindow();
  if (SMOKE) require('./smoke').run(win);
  else if (process.platform === 'darwin') {
    win.webContents.once('did-finish-load', () => {
      setTimeout(() => { if (!win.isDestroyed()) require('./bridge-install').offerOnLaunch(win).catch(console.error); }, 1500);
    });
  }
  if (!SMOKE) require('./updater').start();
  app.on('activate', () => { if (!mainWindow) createWindow(); });
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin' || !host.hasTray()) app.quit();
});
