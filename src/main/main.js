'use strict';
// Crate desktop: main process.
// Hosts the Crate page and serves it the same `claude.use("desktop")` API it
// had inside Claude's desktop runtime (see src/preload/preload.js and
// docs/ARCHITECTURE.md). The handlers that back that API live in ./host.

const path = require('node:path');
const fs = require('node:fs');
const { app, BrowserWindow, protocol, net } = require('electron');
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

function createWindow() {
  const saved = winopts.load();
  const bw = winopts.toBrowserWindow(saved);
  const win = new BrowserWindow({
    width: 1440,
    height: 900,
    minWidth: 720,
    minHeight: 480,
    backgroundColor: '#13111c',
    title: 'Crate',
    show: !SMOKE,
    ...bw,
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
