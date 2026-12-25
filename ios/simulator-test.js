'use strict';
// Drives a debug build of the real app on an iPhone simulator (macOS with Xcode):
//   node ios/simulator-test.js <Crate.app>
const { execFileSync, spawn } = require('node:child_process');
const fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const APP = process.argv[2], ID = 'app.crate.ios', tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'crate-ios-'));
const run = (c, ...a) => execFileSync(c, a, { encoding: 'utf8', maxBuffer: 1 << 28 });
const sim = (...a) => run('xcrun', 'simctl', ...a);
const phones = Object.entries(JSON.parse(sim('list', 'devices', 'available', '-j')).devices).filter(([k]) => k.includes('iOS')).sort(([a], [b]) => a.localeCompare(b, 'en', { numeric: true })).flatMap(([k, v]) => v.filter(d => /^iPhone \d+( Pro)?$/.test(d.name)).map(d => ({ ...d, os: k.split('.').pop() })));
const phone = phones.pop();
let docs;
console.log('using', phone.name, phone.os);

function tone(hz) {
  const n = 22050, b = Buffer.alloc(44 + n * 2);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22);
  b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) b.writeInt16LE(Math.round(Math.sin(i / 44100 * 2 * Math.PI * hz) * 20000 * (1 - i / n)), 44 + i * 2);
  return b;
}
// Screenshots go into the log as text: this repo's artifact storage is full.
function shot(name) {
  const f = path.join(tmp, name + '.jpg');
  sim('io', phone.udid, 'screenshot', '--type=jpeg', f); run('sips', '-Z', '1100', f);
  return `SHOT ${name} BEGIN\n${fs.readFileSync(f).toString('base64').replace(/(.{4000})/g, '$1\n')}\nSHOT ${name} END\n`;
}
const phase = (n, want) => new Promise((resolve, reject) => {
  const p = spawn('xcrun', ['simctl', 'launch', '--console-pty', '--terminate-running-process', phone.udid, ID], { env: { ...process.env, SIMCTL_CHILD_CRATE_SMOKE: path.join(__dirname, 'smoke.js'), SIMCTL_CHILD_CRATE_PHASE: String(n) } });
  let all = '', rest = '';
  const timer = setTimeout(() => { process.stdout.write(shot('stuck')); p.kill(); reject(new Error('no answer in phase ' + n + '\n' + all.slice(-3000))); }, 240000);
  p.stdout.on('data', d => {
    all += d; rest += d;
    const lines = rest.split(/\r?\n/); rest = lines.pop();
    for (const l of lines) { if (l.startsWith("SHOT ")) { const n = l.slice(5).trim(); process.stdout.write(shot(n)); fs.writeFileSync(path.join(docs, 'shot-' + n), ''); } else if (/^(ok |PHASE|IOS APP)/.test(l)) console.log(l); }
  });
  p.on('exit', () => { clearTimeout(timer); if (all.includes(want)) resolve(); else reject(new Error('phase ' + n + ' failed\n' + all.slice(-3000))); });
});
(async () => {
  sim('boot', phone.udid); sim('bootstatus', phone.udid, '-b');
  sim('install', phone.udid, APP);
  docs = path.join(sim('get_app_container', phone.udid, ID, 'data').trim(), 'Documents');
  for (const [f, hz] of [['Music/Pack/Test Kick.wav', 60], ['Music/Pack/Test Lead A.wav', 440], ['Elsewhere/Drive Pack/Picked Snare.wav', 200]]) { fs.mkdirSync(path.dirname(path.join(docs, f)), { recursive: true }); fs.writeFileSync(path.join(docs, f), tone(hz)); }
  await phase(1, 'PHASE 1 OK');
  await phase(2, 'IOS APP OK');
})().catch(e => { console.error('SIMULATOR TEST FAILED', e.message); process.exitCode = 1; });
