'use strict';
// Drives the real app on a running emulator (adb must see one device).
//   node android/emulator-test.js <debug.apk> <release.apk>
// Uses adb plus the WebView's own debugging port; no packages needed.
process.exitCode = 1;   // only reaching the last line counts as a pass
const { execFileSync } = require('node:child_process');
const assert = require('node:assert'), fs = require('node:fs');
const [DEBUG, RELEASE] = process.argv.slice(2), PKG = 'app.crate.android';
const adb = (...a) => execFileSync('adb', a, { encoding: 'utf8', maxBuffer: 1 << 28 });
const sh = c => adb('shell', c).trim();
const sleep = ms => new Promise(r => setTimeout(r, ms));
async function until(what, f, ms = 45000) {
  let last; const end = Date.now() + ms;
  while (Date.now() < end) { try { last = await f(); if (last) return last; } catch (e) { last = e; } await sleep(400); }
  throw new Error(`timed out: ${what} (${last && last.message || last})`);
}
async function page() {
  const pid = await until('app running', () => sh(`pidof ${PKG}`));
  adb('forward', 'tcp:9333', `localabstract:webview_devtools_remote_${pid}`);
  const t = await until('page target', async () => (await (await fetch('http://127.0.0.1:9333/json')).json()).find(x => x.type === 'page' && x.url.includes('crate.html')));
  const ws = new WebSocket(t.webSocketDebuggerUrl), wait = new Map(); let n = 0;
  await new Promise((r, j) => { ws.onopen = r; ws.onerror = () => j(new Error('devtools')); });
  ws.onmessage = e => { const m = JSON.parse(e.data); if (wait.has(m.id)) { wait.get(m.id)(m); wait.delete(m.id); } };
  let closed = false;
  ws.onclose = () => { closed = true; for (const f of wait.values()) f({ error: 'the page went away' }); wait.clear(); };
  return async (f, ...args) => {
    if (closed) throw new Error('the page went away');
    const r = await new Promise(res => { wait.set(++n, res); ws.send(JSON.stringify({ id: n, method: 'Runtime.evaluate', params: { expression: `(${f})(...${JSON.stringify(args)})`, awaitPromise: true, returnByValue: true, userGesture: true } })); });
    if (r.error || r.result.exceptionDetails) throw new Error(JSON.stringify(r.error || r.result.exceptionDetails.exception.description));
    return r.result.result.value;
  };
}
// Screenshots go into the log as text: this repo's artifact storage is full.
async function shot(name) { const b = execFileSync('adb', ['exec-out', 'screencap', '-p'], { maxBuffer: 1 << 28 }); await new Promise(r => process.stdout.write(`SHOT ${name} BEGIN\n${b.toString('base64').replace(/(.{4000})/g, '$1\n')}\nSHOT ${name} END\n`, r)); }
function tone(hz) {
  const n = 22050, b = Buffer.alloc(44 + n * 2);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22);
  b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) b.writeInt16LE(Math.round(Math.sin(i / 44100 * 2 * Math.PI * hz) * 20000 * (1 - i / n)), 44 + i * 2);
  return b;
}
const launch = () => sh(`am start -W -n ${PKG}/.MainActivity`);

(async () => {
  sh('settings put secure immersive_mode_confirmations confirmed; wm size 720x1560; wm density 280');
  // this phone's camera cutout, off for now so the taps below land where they were measured
  const on = sh("cmd overlay list | grep -E '^\\[x\\] com.android.internal.(emulation|display.cutout.emulation)' || true"); console.log('cutouts on:', on || 'none'); if (on) for (const o of on.split('\n')) sh(`cmd overlay disable ${o.slice(4).trim()}`);
  adb('install', '-r', DEBUG); adb('logcat', '-c'); launch();
  let ev = await page();
  await until('asks for files', () => ev(() => !!document.querySelector('#cask [data-y]')));
  assert.equal(await ev(async () => (await claude.use('desktop')).permissions.state('full-access')), 'prompt');
  assert.match(await ev(async () => { const d = await claude.use('desktop'); return d.fs.readdir(await d.os.homedir()).then(() => 'opened', e => e.message); }), /^EACCES/);
  await shot('ask');
  // the Continue button opens Android's own settings screen, and Crate notices the answer on return
  await ev(() => { document.querySelector('#cask [data-y]').click(); });
  await until('settings screen', () => /com\.android\.settings/.test(sh('dumpsys activity activities | grep -i ResumedActivity')));
  sh(`appops set --uid ${PKG} MANAGE_EXTERNAL_STORAGE allow`);
  sh('input keyevent 4');
  ev = await page();
  await until('ask closed', () => ev(() => !document.getElementById('cask')));
  console.log('ok   file access asked and granted');

  for (const [f, hz] of [['Test Kick.wav', 60], ['Test Lead A.wav', 440]]) { fs.writeFileSync('/tmp/t.wav', tone(hz)); sh('mkdir -p /sdcard/Music/Pack'); adb('push', '/tmp/t.wav', `/sdcard/Music/Pack/${f}`); }
  await ev(() => { [...document.querySelectorAll('#side button')].find(b => b.textContent.includes('Add a folder')).click(); });
  await until('Pack listed', () => ev(() => { const b = document.querySelector('#fdl [data-dir="Pack"]'); if (b) b.click(); return !!b; }));
  await until('2 files seen', () => ev(() => /2 audio files/.test(document.getElementById('fdl').innerText)));
  await ev(() => { document.getElementById('fdok').click(); });
  await until('folder scanned', () => ev(() => document.querySelectorAll('#list .row[data-id^="u:"]').length === 2));
  await until('sounds analysed', () => ev(() => [...document.querySelectorAll('#list .row[data-id^="u:"] .lt')].every(x => /\d/.test(x.textContent))));
  console.log('ok   folder added, scanned and analysed');

  await ev(() => {
    window.__seen = 0; new MutationObserver(() => { if (document.querySelector('#list .row.playing')) window.__seen++; }).observe(document.getElementById('list'), { subtree: true, childList: true, attributes: true });
    const r = document.querySelector('#list .row[data-id^="u:"]'); r.scrollIntoView({ block: 'center' }); r.querySelector('.nm').click(); });
  await until('playing', () => ev(() => /^Test /.test(document.getElementById('pname').innerText) && window.__seen > 0), 8000);
  const clock = () => ev(() => crateAndroid.audio()), c0 = await clock(); await sleep(700); const c1 = await clock();
  assert(c1.state === 'running' && c1.time > c0.time + 0.2, 'audio clock runs: ' + JSON.stringify([c0, c1]));
  console.log('ok   plays a sound from storage'); await shot('sounds');

  await ev(() => { document.getElementById('pexp').click(); });
  const front = () => sh('dumpsys window | grep mCurrentFocus');
  await until('share sheet', () => /(chooser|resolver)/i.test(front()));
  await sleep(2500);
  const out = sh('ls -l "/sdcard/Music/Crate Exports"'); assert.match(out, /Test .*\.wav/); console.log('ok   exported and offered to share:', out.split('\n').pop());
  await shot('share'); sh('input keyevent 4'); await until('Crate in front again', () => front().includes(PKG), 10000); await sleep(800);

  const big = await ev(async () => {
    const d = await claude.use('desktop'), p = await d.os.homedir() + '/Music/Crate/big', u = new Uint8Array(6000001).map((_, i) => i * 7), t = performance.now();
    await d.fs.writeFile(p, u); const r = await d.fs.readFile(p); await d.fs.rm(p);
    return { same: r.length === u.length && r.every((x, i) => x === u[i]), gone: !(await d.fs.exists(p)), ms: Math.round(performance.now() - t) };
  }); assert(big.same && big.gone); console.log('ok   6 MB written and read back in', big.ms, 'ms');
  // the page's own change-check command, as it writes it
  const found = await ev(async () => { const d = await claude.use('desktop'), h = await d.os.homedir(); await d.fs.writeFile(h + '/Music/old', '1'); await new Promise(r => setTimeout(r, 1500)); await d.fs.writeFile(h + '/Music/Pack/new.txt', '1'); return (await d.childProcess.exec(`find '${h}/Music' -type d -newer '${h}/Music/old' -not -path '*/.*' 2>/dev/null | head -n 5000`)).stdout; });
  assert.match(found, /Music\/Pack\n/); console.log('ok   changed folders are found');
  assert.match(await ev(() => fetch('https://example.com/').then(r => 'status ' + r.status, () => 'refused')), /refused|status 403/);

  // a real touch on the bottom bar, then Android's back
  const at = await ev(() => { const r = document.querySelector('#cnav [data-n="tools"]').getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height / 2, devicePixelRatio]; });
  const top = Number((sh('dumpsys window | grep -m1 -oE "type=statusBars frame=\\[0,0\\]\\[720,[0-9]+" || true').match(/,(\d+)$/) || [0, 0])[1]);
  sh(`input tap ${Math.round(at[0] * at[2])} ${Math.round(top + at[1] * at[2])}`);
  await until('tools open', () => ev(() => document.body.classList.contains('docked')), 8000); await sleep(1500); await shot('tools');
  sh('input keyevent 4'); await until('back to sounds', () => ev(() => !document.body.classList.contains('docked')), 8000);
  console.log('ok   touch and back button');

  // PocketKit: the plug-in itself, on its own screen
  adb('logcat', '-c'); await ev(() => { document.getElementById('cpk').click(); });
  const pk = () => { const l = adb('logcat', '-d', '-s', 'PocketKit:I').split('\n').filter(x => x.includes('STATE ')).pop() || ''; const m = l.match(/scale ([\d.]+) playing (\d) step (-?\d+) audio (\d) sounds (\d+) music (.*)/); return m && { scale: +m[1], playing: +m[2], step: +m[3], audio: +m[4], sounds: +m[5], music: m[6].trim() }; };
  await until('PocketKit open with its sounds', () => { const s = pk(); return s && s.audio === 1 && s.sounds > 300 && s.scale > .5 && s; }, 60000); await sleep(1500); await shot('pocketkit');
  assert.match(pk().music, /^\/storage\/emulated\/0\/Music\/PocketKit/);
  const H = 720, strip = 60 * 1.75;   // the test's screen on its side, at 280 dpi; a camera cutout may move it a little
  sh(`input tap ${Math.round(strip / 2)} ${Math.round(H * 1.5 / 7)}`); await until('PocketKit plays', () => { const s = pk(); return s.playing === 1 && s.step >= 0; }, 10000); const s1 = pk().step; await sleep(1100); assert.notEqual(pk().step, s1, 'the beat moves');
  sh(`input tap ${Math.round(strip / 2)} ${Math.round(H * 3.5 / 7)}`); await sleep(1200); await shot('pocketkit-beat');
  sh('input tap 1043 656'); await until('PocketKit shares MIDI', () => /(chooser|resolver)/i.test(front()), 15000); await shot('pocketkit-share'); sh('input keyevent 4'); await until('PocketKit in front again', () => front().includes('PocketKitActivity'), 10000); await sleep(800);
  sh(`input tap ${Math.round(strip / 2)} ${Math.round(H * 0.5 / 7)}`); await until('back in Crate', () => front().includes('MainActivity'), 10000);
  assert(!/FATAL|Fatal signal/.test(adb('logcat', '-d', '-s', 'AndroidRuntime:E', 'libc:F'))); assert(!/JNI DETECTED ERROR/.test(adb('logcat', '-d')), 'PocketKit closes cleanly'); console.log('ok   PocketKit opens, plays and returns'); await sleep(1500);

  // the same screen with a camera cutout: the buttons move clear of it and still work
  sh('cmd overlay enable-exclusive --category com.android.internal.display.cutout.emulation.tall || true'); await sleep(4000); launch(); ev = await page();
  await until('Crate ready', () => ev(() => !!document.getElementById('cpk'))); await sleep(1500); adb('logcat', '-c'); await ev(() => { document.getElementById('cpk').click(); });
  await until('PocketKit open beside a cutout', () => { const s = pk(); return s && s.sounds > 300 && s.scale > .5; }, 60000); await sleep(2000);
  const left = Number((adb('logcat', '-d', '-s', 'PocketKit:I').match(/LEFT (\d+)(?![\s\S]*LEFT)/) || [0, 0])[1]); await shot('pocketkit-cutout');
  assert(left > 20, 'the cutout is seen: ' + left); sh(`input tap ${Math.round(left + strip / 2)} ${Math.round(H * 1.5 / 7)}`); await until('PocketKit plays beside a cutout', () => pk().playing === 1, 10000);
  sh(`input tap ${Math.round(left + strip / 2)} ${Math.round(H * 0.5 / 7)}`); await until('back in Crate', () => front().includes('MainActivity'), 10000);
  sh('cmd overlay disable com.android.internal.display.cutout.emulation.tall || true'); await sleep(4000); ev = await page(); console.log('ok   PocketKit keeps clear of a camera cutout', left);

  sh('input keyevent 3'); await until('quiet when put away', async () => (await clock()).state === 'suspended', 8000);
  launch(); await until('sound back on return', async () => (await clock()).state === 'running', 8000); console.log('ok   quiet in the background');

  await sleep(2500); sh(`am force-stop ${PKG}`); launch(); ev = await page();
  await until('folder remembered', () => ev(() => document.querySelectorAll('#list .row[data-id^="u:"]').length === 2)); console.log('ok   folder remembered after restart');

  const bad = adb('logcat', '-d', '-s', 'Crate:E', 'AndroidRuntime:E').split('\n').filter(l => /Uncaught|FATAL/.test(l)); assert.deepEqual(bad, []);
  // the build people download installs over this one and starts
  adb('install', '-r', RELEASE); adb('logcat', '-c'); launch();
  // it can't be inspected like the debug build, so read the screen the way a screen reader does
  const screen = () => { sh('uiautomator dump /sdcard/ui.xml'); return sh('cat /sdcard/ui.xml'); }, t0 = Date.now();
  await until('phone layout in the release build', () => { const x = screen(); return x.includes('Sketchpad') && x.includes('Details') && x.includes('Pack') && !x.includes('DAW key'); }, 60000);
  console.log('ok   release build installs over it, keeps the library and shows the phone layout after', Date.now() - t0, 'ms');
  assert(sh(`pidof ${PKG}`)); assert(!/FATAL/.test(adb('logcat', '-d', '-s', 'AndroidRuntime:E'))); await shot('release');
  console.log('ANDROID APP OK'); process.exit(0);
})().catch(async e => { console.error('ANDROID APP FAILED', e.message); try { console.error('pid now:', sh(`pidof ${PKG} || true`)); console.error(adb('logcat', '-d', '-v', 'time').split('\n').filter(l => /app\.crate|lowmemorykiller|lmkd|FATAL|Fatal signal|DEBUG  |died|Crate/.test(l)).slice(-120).join('\n')); await shot('failed'); console.error(adb('logcat', '-d', '-t', '150', '-s', 'Crate', 'AndroidRuntime:E', 'chromium')); } catch {} process.exit(1); });
