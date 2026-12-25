'use strict';
// Updates Crate from the GitHub Releases of the private crate-desktop repo.
//
// The repo is private, so Crate needs a read-only GitHub token (Contents:
// read on crate-desktop). The user pastes it once (Crate menu → GitHub
// Access Token…); it is encrypted with the system keychain (safeStorage) and
// kept in the user-data folder, never in the app.
//
// On macOS an update downloads the .dmg for this Mac's chip, checks it
// against the release's SHA256SUMS.txt, copies the new Crate.app out of it,
// and a small script swaps it in for this one once Crate quits, then opens
// it. Elsewhere Crate says an update exists and opens the release page.

const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');
const https = require('node:https');
const crypto = require('node:crypto');
const { execFile, spawn } = require('node:child_process');
const { app, dialog, safeStorage, shell, BrowserWindow, ipcMain } = require('electron');

const REPO = 'montagxxxfire/crate-desktop';
// CRATE_UPDATE_API lets the tests point an unpackaged Crate at a local stand-in for GitHub.
const API = (!app.isPackaged && process.env.CRATE_UPDATE_API) || `https://api.github.com/repos/${REPO}`;
const CHECK_EVERY_MS = 6 * 60 * 60 * 1000;
const UA = 'Crate-desktop-updater';

// ---------- settings and token ----------
const dataFile = (n) => path.join(app.getPath('userData'), n);
function settings() { try { return JSON.parse(fs.readFileSync(dataFile('updater.json'), 'utf8')); } catch { return {}; } }
function saveSettings(patch) {
  const s = { ...settings(), ...patch };
  fs.mkdirSync(app.getPath('userData'), { recursive: true });
  fs.writeFileSync(dataFile('updater.json'), JSON.stringify(s, null, 2));
  return s;
}
const autoCheck = () => settings().autoCheck !== false;

function getToken() {
  try {
    const buf = fs.readFileSync(dataFile('github-token.bin'));
    return safeStorage.isEncryptionAvailable() ? safeStorage.decryptString(buf) : null;
  } catch { return null; }
}
function setToken(token) {
  if (!safeStorage.isEncryptionAvailable()) throw new Error('The system keychain isn’t available, so the token can’t be stored safely.');
  fs.mkdirSync(app.getPath('userData'), { recursive: true });
  fs.writeFileSync(dataFile('github-token.bin'), safeStorage.encryptString(token), { mode: 0o600 });
}
function clearToken() { fs.rmSync(dataFile('github-token.bin'), { force: true }); }

// ---------- versions ----------
function parseVersion(v) {
  const m = String(v || '').replace(/^v/, '').match(/^(\d+)\.(\d+)\.(\d+)/);
  return m ? m.slice(1).map(Number) : null;
}
function isNewer(remote, local) {
  const a = parseVersion(remote), b = parseVersion(local);
  if (!a || !b) return false;
  for (let i = 0; i < 3; i++) if (a[i] !== b[i]) return a[i] > b[i];
  return false;
}

// ---------- GitHub API ----------
class HttpError extends Error { constructor(status, msg) { super(msg); this.status = status; } }

/** GET with the token; follows redirects, sending the token only to GitHub's API. */
function get(url, { token, accept = 'application/vnd.github+json', toFile, onProgress, redirects = 5 } = {}) {
  return new Promise((resolve, reject) => {
    const u = new URL(url);
    const lib = u.protocol === 'http:' && !app.isPackaged ? require('node:http') : https;
    const headers = { 'User-Agent': UA, Accept: accept, 'X-GitHub-Api-Version': '2022-11-28' };
    if (token && (u.hostname === 'api.github.com' || url.startsWith(API))) headers.Authorization = `Bearer ${token}`;
    const req = lib.get(u, { headers }, (res) => {
      if ([301, 302, 303, 307, 308].includes(res.statusCode) && res.headers.location && redirects > 0) {
        res.resume();
        resolve(get(new URL(res.headers.location, u).toString(), { token, accept, toFile, onProgress, redirects: redirects - 1 }));
        return;
      }
      if (res.statusCode !== 200) {
        let body = '';
        res.on('data', (c) => { body += c; });
        res.on('end', () => reject(new HttpError(res.statusCode, `GitHub answered ${res.statusCode}${body ? ': ' + body.slice(0, 200) : ''}`)));
        return;
      }
      if (toFile) {
        const total = Number(res.headers['content-length']) || 0;
        let got = 0;
        const out = fs.createWriteStream(toFile);
        res.on('data', (c) => { got += c.length; if (onProgress && total) onProgress(got / total); });
        res.pipe(out);
        out.on('finish', () => resolve(toFile));
        out.on('error', reject);
        res.on('error', reject);
      } else {
        let body = '';
        res.setEncoding('utf8');
        res.on('data', (c) => { body += c; });
        res.on('end', () => resolve(body));
      }
    });
    req.setTimeout(30000, () => req.destroy(new Error('GitHub took too long to answer')));
    req.on('error', reject);
  });
}

async function latestRelease(token) {
  return JSON.parse(await get(`${API}/releases/latest`, { token }));
}

/** Checks that a token can read the repo's releases; throws a friendly error. */
async function verifyToken(token) {
  try {
    await get(API, { token });
  } catch (e) {
    if (e.status === 401) throw new Error('GitHub didn’t accept that token. Check you copied all of it and that it hasn’t expired.');
    if (e.status === 403 || e.status === 404) throw new Error(`That token can’t see ${REPO}. Give it access to that repository, with Contents set to Read-only.`);
    throw e;
  }
}

// ---------- update flow ----------
let busy = false;
let tokenWin = null;
let timer = null;
// Crate may recreate its window (window.setOptions), so look it up each time.
function mainWin() { return BrowserWindow.getAllWindows().find(w => !w.isDestroyed() && w !== tokenWin && w.__crateApplied) || null; }

function macAssetName(version) {
  const arch = process.arch === 'arm64' ? 'arm64' : 'x64';
  return `Crate-${version}-mac-${arch}.dmg`;
}

function run(cmd, args) {
  return new Promise((resolve, reject) => execFile(cmd, args, (e, out, err) => e ? reject(new Error((err || e.message).trim())) : resolve(out)));
}

/** The .app bundle this copy of Crate runs from, or null when it can't be replaced in place. */
function appBundle() {
  if (process.platform !== 'darwin' || !app.isPackaged) return null;
  const bundle = path.resolve(process.execPath, '..', '..', '..');
  if (!bundle.endsWith('.app')) return null;
  if (bundle.includes('/AppTranslocation/') || bundle.startsWith('/Volumes/')) return null;
  try { fs.accessSync(path.dirname(bundle), fs.constants.W_OK); } catch { return null; }
  return bundle;
}

async function check({ interactive = false } = {}) {
  if (busy) return;
  const token = getToken();
  if (!token) {
    if (interactive) {
      const r = await dialog.showMessageBox(mainWin(), {
        type: 'info', buttons: ['Add Token…', 'Cancel'], defaultId: 0, cancelId: 1,
        message: 'Crate needs a GitHub token to check for updates',
        detail: `Crate’s updates come from the private ${REPO} repository on GitHub, so Crate needs a read-only token for it. You only do this once.`
      });
      if (r.response === 0) openTokenWindow();
    }
    return;
  }
  busy = true;
  try {
    let rel;
    try {
      rel = await latestRelease(token);
    } catch (e) {
      if (e.status === 404) {
        if (interactive) await dialog.showMessageBox(mainWin(), { type: 'info', message: 'No releases yet', detail: 'GitHub has no Crate release to update to yet.' });
        return;
      }
      if (e.status === 401 || e.status === 403) {
        const r = await dialog.showMessageBox(mainWin(), {
          type: 'warning', buttons: ['Replace Token…', 'Later'], defaultId: 0, cancelId: 1,
          message: 'Crate’s GitHub token stopped working',
          detail: 'It may have expired or lost access to the repository. Add a new one to keep getting updates.'
        });
        if (r.response === 0) openTokenWindow();
        return;
      }
      throw e;
    }
    saveSettings({ lastCheck: Date.now() });
    const remote = String(rel.tag_name || '').replace(/^v/, '');
    if (!isNewer(remote, app.getVersion())) {
      if (interactive) await dialog.showMessageBox(mainWin(), { type: 'info', message: 'Crate is up to date', detail: `You have version ${app.getVersion()}, the newest.` });
      return;
    }
    if (!interactive && settings().skip === remote) return;

    const r = await dialog.showMessageBox(mainWin(), {
      type: 'info', buttons: ['Update Now', 'Later', 'Skip This Version'], defaultId: 0, cancelId: 1,
      message: `Crate ${remote} is available`,
      detail: `You have ${app.getVersion()}.` + (rel.body ? `\n\nWhat’s new: ${String(rel.body).split(/\r?\n\s*\r?\n/)[0].trim().slice(0, 300)}` : '') +
        (process.platform === 'darwin' ? '\n\nCrate will download it, quit, and open the new version.' : '')
    });
    if (r.response === 2) { saveSettings({ skip: remote }); return; }
    if (r.response !== 0) return;

    if (process.platform !== 'darwin') { shell.openExternal(rel.html_url); return; }
    await install(rel, remote, token);
  } catch (e) {
    if (interactive) dialog.showErrorBox('Couldn’t check for updates', e.message);
    else console.error('update check failed:', e.message);
  } finally {
    busy = false;
  }
}

async function install(rel, version, token) {
  const name = macAssetName(version);
  const asset = (rel.assets || []).find(a => a.name === name);
  const sums = (rel.assets || []).find(a => a.name === 'SHA256SUMS.txt');
  if (!asset) throw new Error(`The release has no ${name}.`);
  const target = appBundle();

  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'crate-update-'));
  const dmg = path.join(dir, name);
  const win = mainWin();
  try {
    await get(asset.url, { token, accept: 'application/octet-stream', toFile: dmg, onProgress: f => win && win.setProgressBar(f) });
  } finally {
    if (win) win.setProgressBar(-1);
  }

  if (sums) {
    const list = await get(sums.url, { token, accept: 'application/octet-stream' });
    const line = list.split('\n').find(l => l.trim().endsWith(name));
    const want = line && line.trim().split(/\s+/)[0];
    const have = crypto.createHash('sha256').update(fs.readFileSync(dmg)).digest('hex');
    if (!want || want.toLowerCase() !== have) throw new Error('The download didn’t match the release’s checksum, so Crate didn’t install it. Try again.');
  }

  if (!target) {
    // Running from the .dmg, a translocated copy or a folder Crate can't write: hand it over.
    await dialog.showMessageBox(win, {
      type: 'info', buttons: ['Open Installer'], message: `Crate ${version} is downloaded`,
      detail: 'Crate can’t replace itself where it is now running from. The installer will open: drag Crate to Applications, replacing the old one.'
    });
    await shell.openPath(dmg);
    return;
  }

  const mnt = path.join(dir, 'mnt');
  fs.mkdirSync(mnt);
  await run('/usr/bin/hdiutil', ['attach', '-nobrowse', '-readonly', '-noautoopen', '-mountpoint', mnt, dmg]);
  const staged = path.join(dir, 'Crate.app');
  try {
    await run('/usr/bin/ditto', [path.join(mnt, 'Crate.app'), staged]);
  } finally {
    await run('/usr/bin/hdiutil', ['detach', '-quiet', mnt]).catch(() => run('/usr/bin/hdiutil', ['detach', '-force', mnt]).catch(() => {}));
  }
  await run('/usr/bin/xattr', ['-cr', staged]).catch(() => {});
  await run('/usr/bin/codesign', ['--verify', '--deep', '--strict', staged]);

  // Swap the bundles once this process has exited, then open the new one.
  const script = path.join(dir, 'swap.sh');
  fs.writeFileSync(script, [
    '#!/bin/bash',
    'PID="$1"; NEW="$2"; APP="$3"; DIR="$4"',
    'for i in $(seq 1 300); do kill -0 "$PID" 2>/dev/null || break; sleep 0.2; done',
    'OLD="$APP.old-$$"',
    'if mv "$APP" "$OLD" && mv "$NEW" "$APP"; then rm -rf "$OLD"; else [ -d "$OLD" ] && [ ! -d "$APP" ] && mv "$OLD" "$APP"; fi',
    'open "$APP"',
    'rm -rf "$DIR"',
    ''
  ].join('\n'), { mode: 0o755 });
  const child = spawn('/bin/bash', [script, String(process.pid), staged, target, dir], { detached: true, stdio: 'ignore' });
  child.unref();
  app.quit();
}

// ---------- token window ----------
function openTokenWindow() {
  if (tokenWin && !tokenWin.isDestroyed()) { tokenWin.focus(); return; }
  tokenWin = new BrowserWindow({
    width: 540, height: 520, resizable: false, minimizable: false, maximizable: false,
    title: 'GitHub Access Token', parent: mainWin() || undefined, modal: false, backgroundColor: '#13111c',
    webPreferences: { preload: path.join(__dirname, '..', 'preload', 'token-preload.js'), contextIsolation: true, nodeIntegration: false, sandbox: true }
  });
  tokenWin.setMenuBarVisibility(false);
  tokenWin.loadFile(path.join(__dirname, 'ui', 'token.html'), { query: { repo: REPO, has: getToken() ? '1' : '0' } });
  tokenWin.webContents.setWindowOpenHandler(({ url }) => { if (/^https:\/\/github\.com\//.test(url)) shell.openExternal(url); return { action: 'deny' }; });
  tokenWin.on('closed', () => { tokenWin = null; });
}

function initIpc() {
  ipcMain.handle('updater:save-token', async (e, token) => {
    if (!tokenWin || e.sender !== tokenWin.webContents) return { ok: false, error: 'Not allowed' };
    token = String(token || '').trim();
    if (!/^(github_pat_|ghp_)[A-Za-z0-9_]{20,}$/.test(token)) return { ok: false, error: 'That doesn’t look like a GitHub token. It starts with github_pat_ (or ghp_).' };
    try {
      await verifyToken(token);
      setToken(token);
      setTimeout(() => check({ interactive: true }), 300);
      return { ok: true };
    } catch (err) { return { ok: false, error: err.message }; }
  });
  ipcMain.handle('updater:remove-token', (e) => {
    if (!tokenWin || e.sender !== tokenWin.webContents) return { ok: false };
    clearToken();
    return { ok: true };
  });
  ipcMain.handle('updater:open-github', (e) => {
    if (!tokenWin || e.sender !== tokenWin.webContents) return;
    shell.openExternal('https://github.com/settings/personal-access-tokens/new');
  });
}

// ---------- wiring ----------
function menuItems() {
  return [
    { label: 'Check for Updates…', click: () => check({ interactive: true }) },
    { label: 'Check for Updates Automatically', type: 'checkbox', checked: autoCheck(), click: (mi) => { saveSettings({ autoCheck: mi.checked }); schedule(); } },
    { label: 'GitHub Access Token…', click: () => openTokenWindow() }
  ];
}

function schedule() {
  clearInterval(timer);
  timer = null;
  if (autoCheck()) timer = setInterval(() => check(), CHECK_EVERY_MS);
}

function start() {
  if (!app.isPackaged && process.env.CRATE_TEST) {
    global.crateUpdater = module.exports;
    // Test machines have no keychain; Linux-only switch, never in a packaged app.
    if (process.platform === 'linux' && safeStorage.setUsePlainTextEncryption) safeStorage.setUsePlainTextEncryption(true);
  }
  initIpc();
  if (!app.isPackaged) return;            // running from source: nothing to update
  schedule();
  if (autoCheck()) setTimeout(() => check(), 8000);
}

module.exports = { start, check, menuItems, openTokenWindow, isNewer, macAssetName };
