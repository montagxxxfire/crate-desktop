'use strict';
// Installs the Crate Bridge plugin that ships inside Crate.app (built in CI
// by scripts/build-bridge.sh) into the user's plug-in folders, where the page
// already looks for it (see vst3-dir.js, and Components). macOS only.
//
// On launch Crate offers to install it when it isn't there, and to update it
// when the copy there is one Crate installed earlier and the bundled one is
// newer. A Bridge the user built themselves (from Preferences in the page) is
// never replaced without the menu item.

const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');
const crypto = require('node:crypto');
const { execFile } = require('node:child_process');
const { app, dialog } = require('electron');
const { vst3Dir, explain } = require('./vst3-dir');

const NAMES = { vst3: 'Crate Bridge.vst3', au: 'Crate Bridge.component' };
const DEST = {
  get vst3() { return vst3Dir(); },
  au: path.join(os.homedir(), 'Library/Audio/Plug-Ins/Components')
};

function bundledDir() {
  return app.isPackaged
    ? path.join(process.resourcesPath, 'bridge')
    : path.join(__dirname, '..', '..', 'dist-bridge');
}
function stateFile() { return path.join(app.getPath('userData'), 'bridge-install.json'); }
function readState() { try { return JSON.parse(fs.readFileSync(stateFile(), 'utf8')); } catch { return {}; } }
function writeState(s) { fs.mkdirSync(path.dirname(stateFile()), { recursive: true }); fs.writeFileSync(stateFile(), JSON.stringify(s, null, 2)); }

/** sha256 of the plugin's main binary, so versions can be told apart. */
function binarySha(bundle) {
  try {
    const dir = path.join(bundle, 'Contents', 'MacOS');
    const f = fs.readdirSync(dir).find(n => !n.startsWith('.'));
    return crypto.createHash('sha256').update(fs.readFileSync(path.join(dir, f))).digest('hex');
  } catch { return null; }
}

function run(cmd, args) {
  return new Promise((resolve, reject) => execFile(cmd, args, (e, out, err) => e ? reject(new Error(err || e.message)) : resolve(out)));
}

function status() {
  const src = bundledDir();
  const out = { available: process.platform === 'darwin' && fs.existsSync(path.join(src, NAMES.vst3)), parts: {} };
  for (const k of Object.keys(NAMES)) {
    const installed = path.join(DEST[k], NAMES[k]);
    out.parts[k] = {
      bundledSha: binarySha(path.join(src, NAMES[k])),
      installedSha: fs.existsSync(installed) ? binarySha(installed) : null
    };
  }
  return out;
}

async function install() {
  const src = bundledDir();
  const shas = {};
  for (const k of Object.keys(NAMES)) {
    const from = path.join(src, NAMES[k]);
    const to = path.join(DEST[k], NAMES[k]);
    fs.mkdirSync(DEST[k], { recursive: true });
    fs.rmSync(to, { recursive: true, force: true });
    await run('/usr/bin/ditto', [from, to]);
    await run('/usr/bin/xattr', ['-dr', 'com.apple.quarantine', to]).catch(() => {});
    shas[k] = binarySha(to);
  }
  // Make Logic and Live see the new AU right away (bridge/build.sh does the same).
  await run('/usr/bin/killall', ['-9', 'AudioComponentRegistrar']).catch(() => {});
  writeState({ ...readState(), installed: shas, declined: null });
}

async function ask(win, { title, detail, ok }) {
  const r = await dialog.showMessageBox(win, {
    type: 'question', buttons: [ok, 'Not now'], defaultId: 0, cancelId: 1, message: title, detail
  });
  return r.response === 0;
}

async function installWithFeedback(win) {
  try {
    await install();
    await dialog.showMessageBox(win, {
      type: 'info', buttons: ['OK'], message: 'Crate Bridge is installed',
      detail: 'Restart Ableton Live (or rescan plug-ins in its preferences), then load “Crate Bridge” on a track and turn on Bridge in Crate.'
    });
  } catch (e) {
    dialog.showErrorBox('Couldn’t install Crate Bridge', explain(e));
  }
}

/** Called once the window has loaded. */
async function offerOnLaunch(win) {
  const st = status();
  if (!st.available) return;
  const s = readState();
  const missing = Object.values(st.parts).some(p => !p.installedSha);
  const ours = s.installed && Object.entries(st.parts).every(([k, p]) => p.installedSha && p.installedSha === s.installed[k]);
  const newer = ours && Object.values(st.parts).some(p => p.bundledSha !== p.installedSha);
  const bundleKey = st.parts.vst3.bundledSha;

  if (missing && s.declined !== bundleKey) {
    const yes = await ask(win, {
      title: 'Install the Crate Bridge plugin?',
      detail: 'Crate Bridge plays Crate’s sounds inside Ableton Live, in time with your session. This adds it (VST3 and AU) to your plug-in folders. You can do this later from the Crate menu.',
      ok: 'Install'
    });
    if (yes) await installWithFeedback(win); else writeState({ ...s, declined: bundleKey });
  } else if (newer && s.declined !== bundleKey) {
    const yes = await ask(win, {
      title: 'Update the Crate Bridge plugin?',
      detail: 'This version of Crate comes with a newer Crate Bridge. Close Ableton Live first if it’s open.',
      ok: 'Update'
    });
    if (yes) await installWithFeedback(win); else writeState({ ...s, declined: bundleKey });
  }
}

/** The Crate menu item: always (re)installs, after saying so. */
async function installFromMenu(win) {
  if (!status().available) {
    dialog.showErrorBox('Crate Bridge isn’t included', 'This copy of Crate was built without the Bridge plugin. Build it from Preferences → DAW & Ableton instead.');
    return;
  }
  const yes = await ask(win, {
    title: 'Install Crate Bridge?',
    detail: 'This replaces any Crate Bridge in your plug-in folders with the one that comes with this version of Crate. Close Ableton Live first if it’s open.',
    ok: 'Install'
  });
  if (yes) await installWithFeedback(win);
}

module.exports = { status, install, offerOnLaunch, installFromMenu, bundledDir };
