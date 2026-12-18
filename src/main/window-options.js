'use strict';
// window.setOptions() support. Mirrors the Claude runtime's rules: options
// are Electron BrowserWindow names plus `dragHeight`; changing a structural
// option (title bar, frame, transparency, vibrancy) rebuilds the window and
// reloads the page, everything else applies live.

const path = require('node:path');
const fs = require('node:fs');
const { app } = require('electron');

const STRUCTURAL = ['titleBarStyle', 'trafficLightPosition', 'frame', 'transparent', 'vibrancy', 'visualEffectState', 'roundedCorners', 'hasShadow'];
const LIVE = ['alwaysOnTop', 'movable', 'resizable', 'minimizable', 'maximizable', 'fullscreenable', 'backgroundColor', 'width', 'height', 'minWidth', 'minHeight', 'maxWidth', 'maxHeight'];
const KNOWN = new Set([...STRUCTURAL, ...LIVE, 'dragHeight']);
const BOOL = new Set(['frame', 'transparent', 'alwaysOnTop', 'movable', 'resizable', 'minimizable', 'maximizable', 'fullscreenable', 'hasShadow', 'roundedCorners']);
const NUM = new Set(['width', 'height', 'minWidth', 'minHeight', 'maxWidth', 'maxHeight', 'dragHeight']);

function file() { return path.join(app.getPath('userData'), 'window.json'); }

function load() {
  try { return JSON.parse(fs.readFileSync(file(), 'utf8')); } catch { return {}; }
}
function save(o) {
  fs.mkdirSync(path.dirname(file()), { recursive: true });
  fs.writeFileSync(file(), JSON.stringify(o, null, 2));
}

function einval(msg) { const e = new Error(msg); e.code = 'EINVAL'; return e; }

function validate(o) {
  if (!o || typeof o !== 'object' || Array.isArray(o)) throw einval('options must be an object');
  for (const [k, v] of Object.entries(o)) {
    if (!KNOWN.has(k)) throw einval(`unknown option ${k}`);
    if (BOOL.has(k) && typeof v !== 'boolean') throw einval(`${k} must be a boolean`);
    if (NUM.has(k) && !(typeof v === 'number' && v >= 0 && isFinite(v))) throw einval(`${k} must be a number`);
  }
  if (o.titleBarStyle && !['default', 'hidden', 'hiddenInset'].includes(o.titleBarStyle)) throw einval('bad titleBarStyle');
  if (o.backgroundColor !== undefined && !/^#[0-9a-f]{6}$/i.test(o.backgroundColor)) throw einval('backgroundColor must be #rrggbb');
  if (o.transparent && o.frame !== false) throw einval('transparent needs frame: false');
  if (o.alwaysOnTop && o.titleBarStyle && o.titleBarStyle !== 'default') throw einval('alwaysOnTop not with a hidden title bar');
  if (o.visualEffectState && !o.vibrancy) throw einval('visualEffectState needs vibrancy');
  if (o.trafficLightPosition && !(o.titleBarStyle === 'hidden' || o.titleBarStyle === 'hiddenInset')) throw einval('trafficLightPosition needs a hidden title bar');
  return o;
}

/** Options for the BrowserWindow constructor. */
function toBrowserWindow(o) {
  const out = {};
  for (const k of [...STRUCTURAL, ...LIVE]) if (o[k] !== undefined) out[k] = o[k];
  // On Linux/Windows a hidden title bar has no controls; keep the system frame
  // there unless the page explicitly asked for frame:false.
  if (process.platform !== 'darwin' && out.titleBarStyle && out.titleBarStyle !== 'default' && out.frame === undefined) {
    delete out.titleBarStyle;
    delete out.trafficLightPosition;
  }
  return out;
}

function structuralDiffers(a, b) {
  return STRUCTURAL.some(k => JSON.stringify(a[k]) !== JSON.stringify(b[k]));
}

function applyLive(win, o) {
  if (o.alwaysOnTop !== undefined) win.setAlwaysOnTop(o.alwaysOnTop);
  for (const k of ['movable', 'resizable', 'minimizable', 'maximizable', 'fullscreenable']) {
    if (o[k] !== undefined) win['set' + k[0].toUpperCase() + k.slice(1)](o[k]);
  }
  if (o.backgroundColor) win.setBackgroundColor(o.backgroundColor);
  if (o.minWidth || o.minHeight) win.setMinimumSize(o.minWidth || 0, o.minHeight || 0);
  if (o.maxWidth || o.maxHeight) win.setMaximumSize(o.maxWidth || 0, o.maxHeight || 0);
  if (o.width || o.height) {
    const [w, h] = win.getSize();
    win.setSize(o.width || w, o.height || h);
  }
}

module.exports = { load, save, validate, toBrowserWindow, structuralDiffers, applyLive };
