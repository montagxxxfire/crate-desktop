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
