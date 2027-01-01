'use strict';
// The plug-ins that ship inside Crate.app (built in CI), and installing them
// into the user's plug-in folders from Preferences → Plugins in the page
// (see src/preload/plugins-panel.js). macOS only: VST3 + AU.

const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');
const crypto = require('node:crypto');
const { execFile } = require('node:child_process');
const { vst3Dir, explain } = require('./vst3-dir');
const { app, dialog, ipcMain, shell, BrowserWindow } = require('electron');

const CATALOG = [
  {
    id: 'pocketkit', name: 'PocketKit', dir: 'pocketkit',
    files: { vst3: 'PocketKit.vst3', au: 'PocketKit.component' },
    about: 'Drum machine with a sound map and kick and snare designers. Works in any DAW, without Crate.',
    after: 'Rescan plug-ins in your DAW (or restart it), then load PocketKit as an instrument.'
  },
  {
    id: 'fx', name: 'Crate FX', dir: 'fx',
    files: { vst3: 'Crate FX.vst3', au: 'Crate FX.component' },
    was: { vst3: ['Crate Bass.vst3', 'Crate Dubplate.vst3'], au: ['Crate Bass.component', 'Crate Dubplate.component'] },   // its earlier names; same plug-in ID, so only one may be installed
    about: 'Every Crate effect in one plug-in: an XY pad with an effect in each corner, 32 effects with moving pictures and presets, 277 chains, eight macros, modulators you draw, and resampling. Works in any DAW, without Crate.',
    after: 'Rescan plug-ins in your DAW (or restart it), then put Crate FX on a track as an audio effect.'
  },
  {
    id: 'solstice', name: 'Solstice', dir: 'solstice',
    files: { vst3: 'Solstice.vst3', au: 'Solstice.component' },
    about: 'FM growl synth with a mouth, for talking dubstep basses. Play, Sound, Move and Matrix pages, 293 presets, eight macros, and your own saved sounds.',
    after: 'Rescan plug-ins in your DAW (or restart it), then load Solstice as an instrument and play low notes, C1 to G2.'
  },
  {
    id: 'gunfinger', name: 'Gunfinger', dir: 'gunfinger',
    files: { vst3: 'Gunfinger.vst3', au: 'Gunfinger.component' },
    about: 'Heavy, quick calls and responses for drum and bass and jump-up: tear-out guns, growls, foghorns and neuro stabs. 293 presets, each with eight macros. Works in any DAW, without Crate.',
    after: 'Rescan plug-ins in your DAW (or restart it), then load Gunfinger as an instrument and play low notes, C1 to G2.'
  },
  {
    id: 'bridge', name: 'Crate Bridge', dir: 'bridge',
    files: { vst3: 'Crate Bridge.vst3', au: 'Crate Bridge.component' },
    about: 'Plays Crate’s sounds inside Ableton Live, in time with your session.',
    after: 'Restart Ableton Live (or rescan plug-ins), load “Crate Bridge” on a track and turn on Bridge in Crate.'
  }
];

// VST3s go in the folder chosen in Preferences → My plug-ins (see vst3-dir.js).
// Audio Units can't: macOS only looks in Components.
const DEST = {
  get vst3() { return vst3Dir(); },
  au: path.join(os.homedir(), 'Library/Audio/Plug-Ins/Components')
};
// Tests on Linux use fake bundles; a packaged app only installs on the Mac.
const SUPPORTED = process.platform === 'darwin' || (!app.isPackaged && !!process.env.CRATE_TEST);

function bundledDir(p) {
  return app.isPackaged
    ? path.join(process.resourcesPath, p.dir)
    : path.join(__dirname, '..', '..', `dist-${p.dir}`);
}

function binarySha(bundle) {
  try {
    const dir = path.join(bundle, 'Contents', 'MacOS');
    const f = fs.readdirSync(dir).find(n => !n.startsWith('.'));
    return crypto.createHash('sha256').update(fs.readFileSync(path.join(dir, f))).digest('hex');
  } catch { return null; }
}

function run(cmd, args) {
  return new Promise((resolve, reject) => execFile(cmd, args, (e, out, err) => e ? reject(new Error((err || e.message).trim())) : resolve(out)));
}

function find(id) {
  const p = CATALOG.find(x => x.id === id);
  if (!p) throw new Error('Unknown plug-in');
  return p;
}

/** 'missing' | 'installed' (same as bundled) | 'different' (another version is there). */
function status() {
  return {
    supported: SUPPORTED,
    plugins: CATALOG.map(p => {
      const src = bundledDir(p);
      const available = SUPPORTED && Object.values(p.files).every(f => fs.existsSync(path.join(src, f)));
      let state = 'missing';
      const formats = {};
      for (const [k, f] of Object.entries(p.files)) {
        const inst = path.join(DEST[k], f);
        const have = fs.existsSync(inst) ? binarySha(inst) : null;
        formats[k] = !!have;
        if (have && available && have !== binarySha(path.join(src, f))) state = 'different';
      }
      if (Object.entries(p.was || {}).some(([k, fs_]) => fs_.some(f => fs.existsSync(path.join(DEST[k], f))))) state = 'different';
      if (state !== 'different' && Object.values(formats).every(Boolean)) state = 'installed';
      return { id: p.id, name: p.name, about: p.about, available, state, formats, where: Object.keys(p.files).map(k => path.join(DEST[k], p.files[k])) };
    })
  };
}

async function copyBundle(from, to) {
  fs.rmSync(to, { recursive: true, force: true });
  if (process.platform === 'darwin') {
    await run('/usr/bin/ditto', [from, to]);
    await run('/usr/bin/xattr', ['-dr', 'com.apple.quarantine', to]).catch(() => {});
  } else {
    fs.cpSync(from, to, { recursive: true });
  }
}

async function install(id) {
  const p = find(id);
  if (p.id === 'bridge' && process.platform === 'darwin') return require('./bridge-install').install();
  const src = bundledDir(p);
  for (const [k, f] of Object.entries(p.files)) {
    fs.mkdirSync(DEST[k], { recursive: true });
    await copyBundle(path.join(src, f), path.join(DEST[k], f));
  }
  removeOldName(p);
  // Make Logic and Live see the new AU right away.
  if (process.platform === 'darwin') await run('/usr/bin/killall', ['-9', 'AudioComponentRegistrar']).catch(() => {});
}

function removeOldName(p) {
  for (const [k, old] of Object.entries(p.was || {})) for (const f of old) fs.rmSync(path.join(DEST[k], f), { recursive: true, force: true });
}

function remove(id) {
  const p = find(id);
  removeOldName(p);
  for (const [k, f] of Object.entries(p.files)) fs.rmSync(path.join(DEST[k], f), { recursive: true, force: true });
}

function fromPage(e) {
  const url = (e.senderFrame && e.senderFrame.url) || '';
  return url.startsWith('crate://app/');
}

function init() {
  ipcMain.handle('plugins:status', (e) => fromPage(e) ? status() : null);
  ipcMain.handle('plugins:install', async (e, id) => {
    if (!fromPage(e)) return { ok: false, error: 'Not allowed' };
    const p = find(id);
    if (!status().plugins.find(x => x.id === id).available) return { ok: false, error: `${p.name} isn’t included in this copy of Crate.` };
    try {
      await install(id);
      return { ok: true, after: p.after };
    } catch (err) { return { ok: false, error: explain(err) }; }
  });
  ipcMain.handle('plugins:remove', async (e, id) => {
    if (!fromPage(e)) return { ok: false, error: 'Not allowed' };
    const p = find(id);
    const win = BrowserWindow.fromWebContents(e.sender);
    const r = await dialog.showMessageBox(win, {
      type: 'warning', buttons: ['Remove', 'Cancel'], defaultId: 1, cancelId: 1,
      message: `Remove ${p.name}?`,
      detail: `This deletes ${p.name} (VST3 and AU) from your plug-in folders. Projects that use it will show it as missing. You can install it again here.`
    });
    if (r.response !== 0) return { ok: false, cancelled: true };
    try { remove(id); return { ok: true }; } catch (err) { return { ok: false, error: err.message }; }
  });
  ipcMain.handle('plugins:reveal', (e, id) => {
    if (!fromPage(e)) return;
    const s = status().plugins.find(x => x.id === id);
    const there = s && s.where.find(w => fs.existsSync(w));
    if (there) shell.showItemInFolder(there);
  });
}

/** Opens the page's Preferences on its Plugins section (Crate menu → Plug-ins…). */
function showInPrefs(win) {
  if (!win || win.isDestroyed()) return;
  win.show(); win.focus();
  win.webContents.executeJavaScript(`(() => {
    if (typeof openPrefs === 'function') return openPrefs('plug');
    document.getElementById('prefbtn')?.click();
    setTimeout(() => document.querySelector('#prefnav [data-ps="plug"]')?.click(), 50);
  })()`).catch(() => {});
}

module.exports = { init, status, install, remove, showInPrefs, CATALOG };
