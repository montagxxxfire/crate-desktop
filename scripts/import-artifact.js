#!/usr/bin/env node
'use strict';
// Copies the Crate artifact's index.html into app/crate.html and reports which
// runtime APIs it uses, so gaps in the desktop host show up straight away.
const fs = require('node:fs');
const path = require('node:path');

const src = process.argv[2];
if (!src) { console.error('usage: npm run import -- path/to/index.html'); process.exit(1); }
let html = fs.readFileSync(src, 'utf8');
if (!/^\s*<!DOCTYPE html>/i.test(html)) { console.error(`${src} does not look like an HTML page`); process.exit(1); }

// Offline: swap Google Fonts for the copies bundled in app/fonts.
const before = html;
html = html
  .replace(/<link[^>]*rel="preconnect"[^>]*fonts\.(googleapis|gstatic)\.com[^>]*>\s*/g, '')
  .replace(/<link[^>]*href="https:\/\/fonts\.googleapis\.com\/[^"]*"[^>]*>/g, '<link href="fonts/fonts.css" rel="stylesheet">');
if (html !== before) console.log('Google Fonts → bundled app/fonts/fonts.css');
const remote = [...new Set([...html.matchAll(/<(?:link|script|img)[^>]+(?:href|src)="(https?:[^"]+)"/g)].map(m => m[1]))];
if (remote.length) console.log(`still loads from the internet:\n  ${remote.join('\n  ')}`);
const dest = path.join(__dirname, '..', 'app', 'crate.html');
fs.writeFileSync(dest, html);

const uses = new Set();
for (const m of html.matchAll(/claude\.use\(\s*["'`](\w+)["'`]\s*\)/g)) uses.add(m[1]);
const calls = new Map();
for (const m of html.matchAll(/\b(?:desktop|dk|D)\??\.(fs|childProcess|pty|os|shell|window|Menu|app|screen|globalShortcut|notification|tray|permissions|install)\??\.(\w+)/g)) {
  const k = `${m[1]}.${m[2]}`; calls.set(k, (calls.get(k) || 0) + 1);
}
const lines = html.split('\n').length;
console.log(`Imported ${lines} lines (${(html.length / 1024).toFixed(0)} KB) to app/crate.html`);
console.log(`claude.use(): ${[...uses].join(', ') || 'none'}`);
if (uses.size && [...uses].some(u => u !== 'desktop')) console.log('  note: only "desktop" is provided; other names resolve null');
console.log('desktop calls found:');
for (const [k, n] of [...calls].sort()) console.log(`  ${k}  ×${n}`);

// The page's Preferences → My plug-ins reads plugins/catalog.json beside it. Plug-ins that
// Crate.app builds and ships itself (src/main/plugins.js) are left out of the copied files and
// point at Preferences → Plugins, so an older build in the page can't replace a newer one.
const plugs = path.join(path.dirname(src), 'plugins');
if (fs.existsSync(path.join(plugs, 'catalog.json'))) {
  const OWN = { pocketkit: 'VST3 and Audio Unit', 'crate-fx': 'VST3 and Audio Unit effect, and runs inside Crate', solstice: 'VST3 and Audio Unit instrument, and runs inside Crate', gunfinger: 'VST3 and Audio Unit instrument, and runs inside Crate' };
  const to = path.join(__dirname, '..', 'app', 'plugins');
  const cat = JSON.parse(fs.readFileSync(path.join(plugs, 'catalog.json'), 'utf8'));
  fs.rmSync(to, { recursive: true, force: true });
  for (const it of cat.items) {
    if (OWN[it.id]) { it.kind = OWN[it.id]; it.prefs = 'plug'; delete it.vst3; delete it.build; delete it.version; delete it.note; }
    for (const f of [it.manual, it.vst3 && it.vst3.mac, it.vst3 && it.vst3.win, it.build && it.build.source].filter(Boolean)) {
      const from = path.resolve(plugs, f);
      if (!from.startsWith(path.resolve(plugs) + path.sep)) throw new Error(`${it.id}: ${f} is outside plugins/`);
      if (!fs.existsSync(from)) { console.log(`  MISSING: ${it.id} needs plugins/${f}`); continue; }
      fs.mkdirSync(path.dirname(path.join(to, f)), { recursive: true });
      fs.copyFileSync(from, path.join(to, f));
    }
  }
  fs.mkdirSync(to, { recursive: true });
  // Recorded instruments: the page plays them, and Crate Score and Crate Instrument are built with them.
  const packs = path.join(plugs, 'sounds');
  if (fs.existsSync(packs) && html.includes("'sounds/'")) { fs.cpSync(packs, path.join(to, 'sounds'), { recursive: true }); console.log(`recordings: ${fs.readdirSync(packs).length} files`); }
  for (const it of cat.items) {
    const s = it.build && it.build.source; if (!s) continue;
    for (const f of Object.values(JSON.parse(fs.readFileSync(path.join(to, s), 'utf8')).bins || {})) if (!fs.existsSync(path.join(to, f))) throw new Error(`${it.id} needs plugins/${f}`);
  }
  // Files the page itself loads from plugins/, such as the engine that plays Solstice inside Crate.
  for (const f of fs.readdirSync(plugs)) {
    if (f === 'catalog.json' || !fs.statSync(path.join(plugs, f)).isFile()) continue;
    if (html.includes(`'${f}'`) || f.endsWith('-credits.txt')) { fs.copyFileSync(path.join(plugs, f), path.join(to, f)); console.log(`page file: plugins/${f}`); }
    else console.log(`  NOT USED by the page, left out: plugins/${f}`);
  }
  fs.writeFileSync(path.join(to, 'catalog.json'), JSON.stringify(cat, null, 1) + '\n');
  console.log(`plug-in list: ${cat.items.map(i => i.id + (OWN[i.id] ? ' (Crate’s own build)' : '')).join(', ')}`);
}
