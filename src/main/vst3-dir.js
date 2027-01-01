'use strict';
// The folder Crate installs VST3s in. The page writes the choice made in
// Preferences → My plug-ins to ~/Music/Crate/vst3-folder.txt (empty: standard).
const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');

const standard = () => path.join(os.homedir(), 'Library/Audio/Plug-Ins/VST3');

function vst3Dir() {
  try {
    const d = fs.readFileSync(path.join(os.homedir(), 'Music/Crate/vst3-folder.txt'), 'utf8').trim();
    if (d && path.isAbsolute(d) && !/\.(vst3|component|app)\/?$/i.test(d)) return d;
  } catch { /* nothing chosen */ }
  return standard();
}

/** A reason a person can act on when the chosen folder can't be written to. */
function explain(err) {
  if (/EACCES|EPERM|permission denied|not permitted/i.test(String(err && (err.code || '')) + String(err && err.message)) && vst3Dir() !== standard())
    return `Crate isn’t allowed to write to ${vst3Dir()}. Choose another folder in Preferences → My plug-ins, or install it from there, which can ask for your password.`;
  return err.message;
}

module.exports = { vst3Dir, explain };
