'use strict';
// Tests the desktop-only features in the real app on Linux, with a real mouse and a
// second app to drop into. Needs xdotool, openbox and pulseaudio; run it with:
//   xvfb-run -a -s "-screen 0 1700x1000x24" node test/desktop-features.js [screenshot-folder]
const { _electron } = require('playwright');
const fs = require('node:fs'), path = require('node:path'), os = require('node:os'), assert = require('node:assert');
const { execFileSync, spawn } = require('node:child_process');
const ROOT = path.join(__dirname, '..'), SHOTS = process.argv[2], home = fs.mkdtempSync(path.join(os.tmpdir(), 'crate-x-'));
const sleep = ms => new Promise(r => setTimeout(r, ms)), x = (...a) => execFileSync('xdotool', a.map(String), { encoding: 'utf8' }).trim();
async function until(what, f, ms = 15000) { const end = Date.now() + ms; let v; while (Date.now() < end) { v = await f(); if (v) return v; await sleep(120); } throw new Error('timed out: ' + what); }
function tone(file, hz) {
  const n = 22050, b = Buffer.alloc(44 + n * 2);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22);
  b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) b.writeInt16LE(Math.round(Math.sin(i / 44100 * 2 * Math.PI * hz) * 16000), 44 + i * 2);
  fs.mkdirSync(path.dirname(file), { recursive: true }); fs.writeFileSync(file, b);
}
// the "DAW": a window that writes down the files dropped on it
fs.mkdirSync(home + '/daw'); fs.writeFileSync(home + '/daw/package.json', '{"main":"m.js"}');
fs.writeFileSync(home + '/daw/m.js', `const {app,BrowserWindow}=require('electron');app.whenReady().then(()=>{const w=new BrowserWindow({x:1300,y:0,width:380,height:900,title:'DAW',webPreferences:{preload:__dirname+'/p.js',sandbox:false}});w.loadURL('data:text/html,<title>DAW</title><h1>Drop here')})`);
fs.writeFileSync(home + '/daw/p.js', `const{webUtils}=require('electron'),fs=require('fs');addEventListener('dragover',e=>{e.preventDefault();e.dataTransfer.dropEffect='copy'});addEventListener('drop',e=>{e.preventDefault();fs.appendFileSync(${JSON.stringify(home + '/drops')},[...e.dataTransfer.files].map(f=>webUtils.getPathForFile(f)+'|'+f.size).join('\\n')+'\\n')})`);
const drops = () => { try { return fs.readFileSync(home + '/drops', 'utf8').trim().split('\n'); } catch { return []; } };
const env = { ...process.env, HOME: home, XDG_CONFIG_HOME: home + '/.config', XDG_RUNTIME_DIR: home, CRATE_TEST: '1', NODE_OPTIONS: '' }, kids = [], el = require('electron');
const errors = [];
(async () => {
  kids.push(spawn('openbox', [], { env, stdio: 'ignore' }));
  execFileSync('pulseaudio', ['--start', '--exit-idle-time=-1', '--disallow-exit=0'], { env, stdio: 'ignore' });
  execFileSync('pactl', ['load-module', 'module-null-sink', 'sink_name=out'], { env, stdio: 'ignore' }); execFileSync('pactl', ['set-default-sink', 'out'], { env });
  tone(home + '/Desktop/Opened Kick.wav', 60); tone(home + '/tone.wav', 440);
  const ud = '--user-data-dir=' + home + '/ud';
  const app = await _electron.launch({ executablePath: el, args: [ROOT, '--no-sandbox', ud], env });
  const child = app.process(), p = await app.firstWindow(); p.on('pageerror', e => errors.push(e.message)); p.on('console', m => m.type() === 'error' && errors.push(m.text()));
  const shot = async (n, w = p) => { if (SHOTS) await w.screenshot({ path: path.join(SHOTS, n + '.png') }); };
  await p.waitForSelector('#xrec'); await until('features ready', () => p.evaluate(() => !!window.__crateX && __crateApp.app && !!__crateApp.home)); await sleep(1500);
  await p.evaluate(() => { const n = document.querySelector('#whatsnew,.wn'); if (n) n.remove(); });
  const win = await app.browserWindow(p); await win.evaluate(w => w.setBounds({ x: 0, y: 0, width: 1240, height: 860 }));
  kids.push(spawn(el, [home + '/daw', '--no-sandbox', '--user-data-dir=' + home + '/ud2'], { env, stdio: 'ignore' })); await until('DAW window', () => { try { return x('search', '--name', '^DAW$'); } catch { return ''; } }); await sleep(900);
  // screen position of an element in a window
  const origin = async (page, bw) => {   // where the page's top left corner is on the screen, asked from the mouse itself
    const c = await bw.evaluate(w => w.getContentBounds()); await page.evaluate(() => { window.__at = null; if (!window.__am) addEventListener('mousemove', window.__am = e => { window.__at = [e.clientX, e.clientY]; }, true); });
    x('mousemove', c.x + 200, c.y + 100); await sleep(60); x('mousemove', c.x + 210, c.y + 110); await sleep(200);
    const m = await until('mouse', () => page.evaluate(() => window.__at)); return [c.x + 210 - m[0], c.y + 110 - m[1]];
  };
  const still = (page, sel) => { let last = ''; return until('layout settles', async () => { const b = JSON.stringify(await page.locator(sel).first().boundingBox()), same = b === last; last = b; await sleep(250); return same; }); };
  const at = async (page, bw, sel) => { await still(page, sel); const o = await origin(page, bw), b = await page.locator(sel).first().boundingBox(); return [Math.round(o[0] + b.x + Math.min(b.width / 2, 220)), Math.round(o[1] + b.y + b.height / 2)]; };
  async function drag(from, to) { x('mousemove', ...from); await sleep(100); x('mousedown', 1); await sleep(200); for (let i = 1; i <= 14; i++) { x('mousemove', Math.round(from[0] + (to[0] - from[0]) * i / 14), Math.round(from[1] + (to[1] - from[1]) * i / 14)); await sleep(i < 4 ? 160 : 40); } for (const d of [1, -1, 1, -1, 1]) { x('mousemove_relative', '--', d, 0); await sleep(130); } x('mouseup', 1); await sleep(500); x('mousemove_relative', 2, 2); await sleep(200); }

  // 1. a starter loop into another app: rendered, at the project tempo
  await p.fill('#q', 'acid line'); await until('row', () => p.evaluate(() => /Acid line/.test(document.querySelector('#list .row').innerText)));
  await drag(await at(p, win, '#list .row .nm'), [1480, 450]);
  const [d1] = await until('file dropped in the other app', () => drops().length && drops());
  assert.match(d1, /Music\/Crate\/Dragged\/Acid line 124bpm .*\.wav\|\d{5,}$/); assert.equal(fs.readFileSync(d1.split('|')[0]).toString('latin1', 0, 4), 'RIFF');
  console.log('ok   dragged into another app:', path.basename(d1.split('|')[0]));

  // 2. inside Crate the same drag still drops on a track, and tidies up its file
  const made = () => fs.readdirSync(home + '/Music/Crate/Dragged').length, before = made(), clips = () => p.evaluate(() => __crateApp.S.banks.reduce((n, b) => n + b.arr.length, 0));
  await p.fill('#q', 'open hat'); await until('open hat', () => p.evaluate(() => /Open hat/.test(document.querySelector('#list .row').innerText)));
  await drag(await at(p, win, '#list .row .nm'), await at(p, win, '#likedrop'));
  await until('dropped on “Sounds like”', () => p.evaluate(() => /most alike/.test(document.getElementById('count').textContent)));
  await p.fill('#q', 'open hat'); await sleep(500); await p.click('#list .row .nm'); await sleep(500); await p.click('#viewbtn'); await sleep(900);
  const c0 = await clips(), lane = await p.evaluate(() => { const t = [...document.querySelectorAll('[data-lane]')].filter(e => { const r = e.getBoundingClientRect(); return r.width > 400 && r.height > 10; }).pop().getBoundingClientRect(); return [t.x + t.width * .2, t.y + t.height / 2]; });
  const cb = await origin(p, win); await drag(await at(p, win, '.player .pm'), [Math.round(cb[0] + lane[0]), Math.round(cb[1] + lane[1])]);
  await until('clip on the track', async () => await clips() > c0); await shot('sketch'); await p.click('#viewbtn'); await sleep(600);
  assert.equal(made(), before, 'no leftover file'); console.log('ok   dragging inside Crate works as before, and leaves no files behind');

  // 3. files opened with Crate, handed over by a second launch
  const second = spawn(el, [ROOT, '--no-sandbox', ud, home + '/Desktop/Opened Kick.wav'], { env, stdio: 'ignore' });
  await until('opened file shown', () => p.evaluate(() => { const s = document.querySelector('#list .row.sel'); return s && /Opened Kick/.test(s.innerText) && /Opened Kick/.test(document.getElementById('pname').innerText); }));
  await until('second copy quits', () => second.exitCode !== null); await shot('opened'); console.log('ok   opened a file with Crate; only one Crate runs');
  // an untouched file goes out as the original
  await drag(await at(p, win, '#list .row.sel .nm'), [1480, 450]);
  await until('original dropped', () => drops().some(d => d.startsWith(home + '/Desktop/Opened Kick.wav|'))); console.log('ok   an unchanged sound is dragged as its original file');

  // 4. Quick Search from the global shortcut, over another app
  const opened = app.waitForEvent('window'); x('key', 'ctrl+shift+space'); const q = await opened; q.on('pageerror', e => errors.push(e.message)); const qw = await app.browserWindow(q);
  await q.waitForSelector('.r'); await until('focus', () => q.evaluate(() => document.activeElement.id === 'q' && document.hasFocus())); const inPage = await p.inputValue('#q');
  x('type', 'bass'); await until('results', () => q.evaluate(() => { const r = document.querySelector('.r'); return r && /Bass/.test(r.innerText) && document.querySelectorAll('.r').length < 49; }));
  x('key', 'Down'); await until('plays', () => q.evaluate(() => !!document.querySelector('.r.play')).then(v => v && p.evaluate(() => !!__crateApp.playing()))); await sleep(300); await shot('quick', q);
  assert.equal(await p.inputValue('#q'), inPage, 'the main window keeps its own search');
  const n = drops().length; await drag(await at(q, qw, '.r'), [1480, 700]); await until('dragged from Quick Search', () => drops().length > n); console.log('ok   Quick Search: finds, plays and drags', path.basename(drops().pop().split('|')[0]));
  x('mousemove', ...await at(q, qw, '#q')); x('click', 1); await sleep(300); x('key', 'Escape'); await until('closes', () => qw.evaluate(w => !w.isVisible()));
  await p.evaluate(() => __crateApp.stopPreview());

  // 5. record another program's sound
  await p.click('#xrec'); await until('recording', () => p.evaluate(() => document.getElementById('xrec').classList.contains('on')));
  await sleep(500); execFileSync('paplay', [home + '/tone.wav'], { env }); await sleep(300); await shot('recording'); await p.click('#xrec');
  const dir = home + '/Music/Crate/Recordings', f = await until('recording saved', () => fs.existsSync(dir) && fs.readdirSync(dir)[0]);
  await until('in the Sampler', () => p.evaluate(() => document.querySelector('#pane-chop').classList.contains('on') && /Sampler: Recording|Recording/.test(document.querySelector('#pane-chop').innerText)));
  const w = fs.readFileSync(path.join(dir, f)), s = new Float32Array(w.buffer.slice(w.byteOffset + 44, w.byteOffset + w.length - (w.length - 44) % 4)); let pk = 0;
  const L = s.filter((_, i) => !(i & 1)); for (const v of L) pk = Math.max(pk, Math.abs(v)); if (SHOTS) fs.copyFileSync(path.join(dir, f), path.join(SHOTS, 'rec.wav'));
  // strongest pitch in the middle of the tone, and how much of the sound it accounts for
  const mid = L.subarray(L.length / 2 - 7200 | 0, L.length / 2 + 7200 | 0), power = hz => { let a = 0, b = 0; mid.forEach((v, i) => { a += v * Math.cos(2 * Math.PI * hz * i / 48000); b += v * Math.sin(2 * Math.PI * hz * i / 48000); }); return 2 * (a * a + b * b) / mid.length; };
  let hz = 0, best = 0; for (let h = 100; h < 2000; h += 5) { const w = power(h); if (w > best) { best = w; hz = h; } } const pure = best / mid.reduce((n, v) => n + v * v, 0), secs = L.length / 48000;
  assert(secs > .45 && secs < .9, 'length ' + secs); assert.equal(hz, 440); assert(pure > .97, 'purity ' + pure); assert(pk > .3, 'level ' + pk);
  await sleep(600); await shot('sampler'); console.log(`ok   recorded the computer: ${secs.toFixed(2)} s, ${hz} Hz, ${(pure * 100).toFixed(1)}% pure, peak ${pk.toFixed(2)}, opened in the Sampler`);

  assert.deepEqual(errors.filter(e => !/Security Warning/.test(e)), []);
  await win.evaluate(w => w.close()); await until('closing the window quits Crate', () => child.exitCode !== null); console.log('ok   closing Crate quits it\nDESKTOP FEATURES OK');
})().catch(async e => { console.error('DESKTOP FEATURES FAILED', e.message, errors); try { execFileSync('import', ['-window', 'root', (SHOTS || home) + '/failed.png']); } catch {} process.exitCode = 1; })
  .finally(() => { for (const k of kids) k.kill(); try { execFileSync('pulseaudio', ['-k'], { env, stdio: 'ignore' }); } catch {} setTimeout(() => process.exit(process.exitCode || 0), 500); });
