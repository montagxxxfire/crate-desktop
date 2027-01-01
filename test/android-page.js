'use strict';
// Runs the Crate page at phone size with Android's bridge and layout, against a
// stand-in for Host.java backed by a temporary folder. Checks the page side;
// the emulator test (android/emulator-test.sh) checks the real app.
//   node test/android-page.js [screenshot-folder]
const http = require('node:http'), fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const assert = require('node:assert');
const { chromium, devices } = require('playwright');
const ROOT = path.join(__dirname, '..'), HOME = fs.mkdtempSync(path.join(os.tmpdir(), 'crate-android-')), SHOTS = process.argv[2];
const ORIGIN = ['app', 'android/app/src/main/assets'].map(d => path.join(ROOT, d));

function tone(file, hz) {
  const n = 22050, b = Buffer.alloc(44 + n * 2);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22);
  b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) b.writeInt16LE(Math.round(Math.sin(i / 44100 * 2 * Math.PI * hz) * 20000 * (1 - i / n)), 44 + i * 2);
  fs.writeFileSync(file, b);
}
fs.mkdirSync(path.join(HOME, 'Music/Pack'), { recursive: true });
tone(path.join(HOME, 'Music/Pack/Test Kick.wav'), 60); tone(path.join(HOME, 'Music/Pack/Test Lead A.wav'), 440);

let granted = false; const shared = [], opened = [];
const ops = {
  'perm.state': () => granted, 'perm.request': () => (granted = true), 'window.color': () => null, 'os.home': () => HOME, 'os.volumes': () => [{ name: 'SD card', path: HOME }],
  'pocketkit.open': a => { opened.push(a.folders); return null; },
  'shell.show': a => { shared.push(a.p); return null; },
  exec: a => { const r = require('node:child_process').spawnSync('/bin/sh', ['-c', a.c]); return { code: r.status, signal: null, stdout: String(r.stdout), stderr: String(r.stderr), truncated: false }; },
  'fs.tmp': a => path.join(path.dirname(a.p), '.crate-tmp-' + Math.random()), 'fs.append': a => { fs.appendFileSync(a.p, Buffer.from(a.d, 'base64')); return null; },
  'fs.rename': a => { if (!fs.existsSync(a.p)) fs.writeFileSync(a.p, ''); fs.renameSync(a.p, a.to); return null; },
  'fs.readdir': a => fs.readdirSync(a.p, { withFileTypes: true }).map(d => [d.name, d.isDirectory() ? 'd' : 'f']), 'fs.exists': a => fs.existsSync(a.p),
  'fs.mkdir': a => { fs.mkdirSync(a.p, { recursive: a.recursive }); return null; }, 'fs.rm': a => { fs.rmSync(a.p, a); return null; }
};
const server = http.createServer((q, r) => {
  const u = new URL(q.url, 'http://x');
  if (u.pathname === '/__fs/read') { try { const b = fs.readFileSync(u.searchParams.get('p')); r.end(b); } catch (e) { r.statusCode = 404; r.end(JSON.stringify({ code: e.code, msg: e.message })); } return; }
  const f = ORIGIN.map(d => path.join(d, u.pathname)).find(x => fs.existsSync(x) && fs.statSync(x).isFile());
  if (!f) { r.statusCode = 404; r.end(); return; }
  let b = fs.readFileSync(f);
  if (f.endsWith('crate.html')) {   // the same two insertions as Host.page()
    b = String(b).replace(/<head[^>]*>/i, m => m + '<script src="/android/shim.js"></script>');
    const i = b.lastIndexOf('</body>'), tail = '<link rel="stylesheet" href="/android/phone.css"><script src="/android/phone.js"></script>';
    b = i < 0 ? b + tail : b.slice(0, i) + tail + b.slice(i);
  }
  r.setHeader('content-type', { '.html': 'text/html', '.css': 'text/css', '.js': 'text/javascript' }[path.extname(f)] || 'font/woff2'); r.end(b);
}).listen(0, '127.0.0.1', async () => {
  const browser = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
  const cx = await browser.newContext({ ...devices['Pixel 7'], deviceScaleFactor: 1 });
  const p = await cx.newPage(), errors = [];
  p.on('pageerror', e => errors.push(e.message));
  await p.exposeBinding('__native', (_s, s) => { const m = JSON.parse(s); try { return JSON.stringify({ id: m.id, ok: true, v: ops[m.op](m) }); } catch (e) { return JSON.stringify({ id: m.id, ok: false, code: e.code || 'EIO', msg: e.message }); } });
  await p.addInitScript(() => { window.CrateNative = { postMessage: s => window.__native(s).then(d => window.CrateNative.onmessage({ data: d })) }; });
  const shot = async n => { if (SHOTS) await p.screenshot({ path: path.join(SHOTS, `android-${n}.png`) }); };
  try {
    await p.goto(`http://127.0.0.1:${server.address().port}/crate.html`);
    await p.waitForSelector('#cask'); await shot('ask');
    await p.tap('#cask [data-y]'); await p.waitForSelector('#cask', { state: 'detached' });
    await p.waitForSelector('#list .row'); await shot('sounds');
    const fit = () => p.evaluate(() => document.documentElement.scrollWidth <= innerWidth);
    assert(await fit(), 'sounds fit the width');
    const row = await p.locator('#list .row').first().boundingBox();
    assert(row.width > 350, 'rows use the width');

    await p.getByText('Add a folder…').first().tap(); await p.waitForSelector('#fdq [data-vol]');
    await p.locator('#fdl [data-dir="Pack"]').tap(); await p.waitForFunction(() => /2 audio files/.test(document.getElementById('fdl').innerText)); await shot('folders');
    await p.tap('#fdok');
    await p.waitForFunction(() => document.querySelectorAll('#list .row[data-id^="u:"]').length === 2, null, { timeout: 20000 });
    await p.waitForTimeout(1500);
    await p.locator('#list .row[data-id^="u:"]').first().locator('.nm').tap();
    await p.waitForFunction(() => /^Test /.test(document.getElementById('pname').innerText)); await shot('added');
    await p.tap('#cnav [data-n="info"]'); await p.waitForTimeout(300); await shot('details');
    assert(await p.locator('#insp').isVisible());
    assert.equal(await p.evaluate(() => crateBack()), true); assert(!await p.locator('#insp').isVisible(), 'back closes details');

    await p.tap('#cpk'); await p.waitForTimeout(200); assert.deepEqual(opened, [[HOME + '/Music/Pack']], 'PocketKit opens with the folders Crate has');
    await p.tap('#cpl'); await p.tap('#pexp');
    await p.waitForFunction(() => document.body.innerText.includes('Saved to Music/Crate Exports'), null, { timeout: 20000 });
    const out = fs.readdirSync(HOME + '/Music/Crate Exports'); assert.equal(out.length, 1);
    assert(fs.statSync(HOME + '/Music/Crate Exports/' + out[0]).size > 4e4, 'export written'); await p.waitForTimeout(200); assert.equal(shared.length, 1);

    await p.tap('#cnav [data-n="tools"]'); await p.waitForTimeout(600); await shot('sampler'); assert(await p.locator('#pane-chop').isVisible()); assert(await fit(), 'tools fit');
    await p.evaluate(async h => {   // a write longer than one piece arrives whole
      const d = await claude.use('desktop'), u = new Uint8Array(3000001).map((_, i) => i * 7);
      await d.fs.writeFile(h + '/big', u); const r = await d.fs.readFile(h + '/big');
      if (r.length !== u.length || r.some((x, i) => x !== u[i])) throw new Error('big file differs');
    }, HOME);
    for (const t of ['dp', 'pat', 'fx', 'hc', 'flip', 'stack', 'sc']) { await p.evaluate(t => setTab(t), t); await p.waitForTimeout(400); await shot('tool-' + t); assert(await fit(), t + ' fits'); }
    await p.tap('#cnav [data-n="sketch"]'); await p.waitForTimeout(700); await shot('sketch'); assert(await p.locator('#pane-arr').isVisible()); assert(await fit(), 'sketch fits');
    // touch: a swipe over a clip only scrolls, a tap picks it, then it drags; undo puts it back; two fingers zoom
    const cdp = await cx.newCDPSession(p), T = (type, pts) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: pts.map(([x, y], id) => ({ x, y, id })) });
    const drag = async (a, b, n = 10) => { await T('touchStart', a); for (let i = 1; i <= n; i++) { await T('touchMove', a.map(([x, y], k) => [x + (b[k][0] - x) * i / n, y + (b[k][1] - y) * i / n])); await p.waitForTimeout(16); } await T('touchEnd', []); await p.waitForTimeout(350); };
    const clips = () => p.evaluate(() => crateTouch.S.banks[crateTouch.S.bank].arr.map(c => c.u + '/' + c.lane + '/' + c.bar).join(' ')), first = clips0 => clips0.split(' ')[0];
    const box = async () => { const b = await p.locator('.track .blk').first().boundingBox(); return [b.x + b.width / 2, b.y + 22, b.width]; };
    const before = await clips(); let [bx, by] = await box(); await drag([[bx, by]], [[bx + 70, by + 3]]); assert.equal(await clips(), before, 'a swipe moves no clip');
    await p.touchscreen.tap(bx, by); await p.waitForTimeout(300); assert(await p.locator('#clipbar').isVisible(), 'a tap picks the clip'); await shot('clip');
    [bx, by] = await box(); await drag([[bx, by]], [[bx, by + 65]]); assert.notEqual(first(await clips()), first(before), 'a picked clip drags to another lane');
    await p.tap('#cbar [data-b="undo"]'); await p.waitForTimeout(300); assert.equal(await clips(), before, 'undo puts it back');
    await drag([[200, by], [240, by]], [[130, by], [320, by]], 14); assert(await p.evaluate(() => crateTouch.ZOOM()) > 2, 'two fingers zoom'); await p.evaluate(() => { crateTouch.S.zoom = 1; crateTouch.renderArr(); });
    await p.tap('#cnav [data-n="sounds"]');
    await p.tap('#xybtn'); await p.waitForTimeout(600); await shot('xy'); assert(await fit(), 'XY fits'); await p.tap('[data-xyx]');
    await p.tap('#pgrow'); await p.waitForSelector('#growp'); await p.waitForTimeout(1200); await shot('grow'); assert(await fit(), 'Grow fits');
    assert.equal(await p.evaluate(() => crateBack()), true); assert(!await p.locator('#growp').count(), 'back closes Grow');
    assert.equal(await p.evaluate(() => crateBack()), true); assert(!await p.locator('#pexp').isVisible(), 'back folds the player');
    await p.tap('#cnav [data-n="sketch"]');
    await p.evaluate(() => openPrefs()); await p.waitForTimeout(300); await shot('prefs');
    assert.equal(await p.evaluate(() => crateBack()), true); assert.equal(await p.evaluate(() => crateBack()), true);
    assert(await p.locator('#list').isVisible(), 'back returns to sounds'); assert.equal(await p.evaluate(() => crateBack()), false);
    assert.deepEqual(errors, []);
    console.log('ANDROID PAGE OK');
  } catch (e) { await shot('failed'); console.error('ANDROID PAGE FAILED', e.message, errors); process.exitCode = 1; }
  await browser.close(); server.close(); fs.rmSync(HOME, { recursive: true, force: true });
});
