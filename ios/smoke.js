// Runs inside the page of a debug build on the simulator, as a function body with
// `phase` given (see Smoke in Host.swift). Phase 2 is a fresh launch after phase 1.
const say = text => crateAndroid.call('test.log', { text });
const sleep = ms => new Promise(r => setTimeout(r, ms));
const $ = id => document.getElementById(id);
const must = (v, what) => { if (!v) throw new Error(what); };
async function until(what, f, ms = 40000) { const end = Date.now() + ms; let v; while (Date.now() < end) { v = await f(); if (v) return v; await sleep(200); } throw new Error('timed out: ' + what); }
// the simulator test answers each SHOT with a file once the picture is taken
const shot = async n => { await sleep(900); await say('SHOT ' + n); const d = await claude.use('desktop'); await until('picture ' + n, () => d.fs.exists('/Crate/shot-' + n), 60000); };
const mine = () => document.querySelectorAll('#list .row[data-id^="u:"]');
const errors = []; window.addEventListener('error', e => errors.push(e.message));
try {
  const d = await claude.use('desktop');
  await until('phone layout', () => $('cnav') && getComputedStyle($('cnav')).display === 'grid' && mine);
  must(document.documentElement.scrollWidth <= innerWidth, 'fits the width');
  must(isSecureContext, 'secure page');
  if (phase === '2') {
    await until('both folders remembered', () => mine().length === 3);
    must((await d.fs.readFile('/Folders/Drive Pack/Picked Snare.wav')).length > 1000, 'picked folder still opens');
    await say('ok   library and picked folder remembered after restart');
    must(!errors.length, errors.join('; ')); await shot('restart');
    await say('IOS APP OK'); await crateAndroid.call('test.exit');
  }
  must(await d.os.homedir() === '/Crate', 'home');
  const u = new Uint8Array(6000001).map((_, i) => i * 7), t = performance.now();
  await d.fs.writeFile('~/Music/big', u); const r = await d.fs.readFile('/Crate/Music/big'); await d.fs.rm('/Crate/Music/big');
  must(r.length === u.length && r.every((x, i) => x === u[i]) && !await d.fs.exists('/Crate/Music/big'), 'big file round trip');
  await say(`ok   6 MB written and read back in ${Math.round(performance.now() - t)} ms`);
  const err = p => p.then(() => 'none', e => e.code);
  must(await err(d.fs.readFile('/Crate/nope')) === 'ENOENT', 'ENOENT'); must(await err(d.fs.readdir('/etc')) === 'ENOENT', 'outside refused');
  must(await err(d.fs.readFile('/Crate/../../../etc/hosts')) === 'ENOENT', 'climbing out refused'); must(await err(d.fs.rm('/Crate', { recursive: true })) === 'EPERM', 'home kept');
  must(await fetch('https://example.com/').then(() => false, () => true), 'no internet');

  const add = async path => {
    [...document.querySelectorAll('#side button')].find(b => b.textContent.includes('Add a folder')).click();
    await until('Files button', () => $('fdq').querySelector('.cpick'));
    if (path.endsWith('Pack') && path.startsWith('/Crate')) await shot('folders');
    $('fdp').value = path; $('fdgo').click(); await sleep(300); $('fdok').click();
  };
  await add('/Crate/Music/Pack'); await until('folder scanned', () => mine().length === 2);
  // Apple's picker can't be pressed by a test; this hands Host a folder the way the picker does
  await add(await crateAndroid.call('test.link', { p: '/Crate/Elsewhere/Drive Pack' })); await until('picked folder scanned', () => mine().length === 3);
  await until('sounds analysed', () => [...document.querySelectorAll('#list .row[data-id^="u:"] .lt')].every(x => /\d/.test(x.textContent)));
  await say('ok   folders added, scanned and analysed');

  let seen = 0; new MutationObserver(() => { if (document.querySelector('#list .row.playing')) seen++; }).observe($('list'), { subtree: true, childList: true, attributes: true });
  mine()[0].scrollIntoView({ block: 'center' }); mine()[0].querySelector('.nm').click();
  await until('playing', () => seen > 0 && /^(Test|Picked) /.test($('pname').innerText), 10000);
  const a = crateAndroid.audio(); await sleep(700); const b = crateAndroid.audio();
  must(b.state === 'running' && b.time > a.time + 0.2, 'audio clock ' + JSON.stringify([a, b])); must(!navigator.audioSession || navigator.audioSession.type === 'playback', 'audio session');
  await say('ok   plays a sound'); await shot('sounds');

  // hold a finger on a sound: its menu opens, and letting go presses nothing
  const row = mine()[1], at = row.getBoundingClientRect(), pe = n => row.querySelector('.nm').dispatchEvent(new PointerEvent(n, { bubbles: true, cancelable: true, pointerType: 'touch', isPrimary: true, clientX: at.x + 90, clientY: at.y + 20 }));
  pe('pointerdown'); await until('menu on hold', () => !$('ctxmenu').hidden, 3000); pe('pointerup');
  const was = $('pname').innerText; row.querySelector('.nm').click(); must($('pname').innerText === was && !$('ctxmenu').hidden, 'letting go presses nothing'); await shot('menu');
  must(crateBack(), 'menu closes'); await say('ok   holding a sound opens its menu');

  $('pexp').click();
  await until('share sheet', async () => /Activity/.test(await crateAndroid.call('test.presented') || '')); await shot('share');
  await crateAndroid.call('test.presented', { close: true });
  must((await d.fs.readdir('/Crate/Music/Crate Exports')).some(f => f.name.endsWith('.wav')), 'export saved'); await say('ok   exported and offered to share');

  document.querySelector('#cnav [data-n="tools"]').click(); await until('tools', () => document.body.classList.contains('docked')); await shot('tools');
  document.querySelector('#cnav [data-n="sketch"]').click(); await until('sketch', () => document.body.classList.contains('view-sketch')); must(document.documentElement.scrollWidth <= innerWidth, 'sketch fits'); await shot('sketch');
  document.querySelector('#cnav [data-n="sounds"]').click(); await sleep(2500);
  must(!errors.length, errors.join('; '));
  await say('PHASE 1 OK'); await crateAndroid.call('test.exit');
} catch (e) { await shot('failed'); await say('IOS APP FAILED ' + e.message + ' ' + errors.join('; ')); await crateAndroid.call('test.exit'); }
