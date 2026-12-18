'use strict';
// `npm run smoke`: loads the page, exercises the desktop API from inside the
// renderer, prints a JSON report and exits (code 1 if anything failed).
const { app } = require('electron');

const PROBE = `(async () => {
  const out = {}, t = async (k, f) => { try { out[k] = await f(); } catch (e) { out[k] = 'ERR ' + e.message; } };
  const d = await claude.use('desktop');
  out.hasFs = !!d?.fs;
  out.other = await claude.use('db');
  const tmp = await d.os.tmpdir(), f = tmp + '/crate-smoke-' + Date.now() + '.txt';
  await t('write', () => d.fs.writeFile(f, 'hello crate').then(() => 'ok'));
  await t('read', () => d.fs.readFile(f, 'utf8'));
  await t('bytes', async () => (await d.fs.readFile(f)).length);
  await t('stat', async () => (await d.fs.stat(f)).isFile);
  await t('missing', () => d.fs.readFile('/nope/none.txt', 'utf8'));
  await t('rm', () => d.fs.rm(f).then(() => 'ok'));
  await t('exec', async () => (await d.childProcess.exec('echo hi')).stdout.trim());
  await t('spawn', () => new Promise(res => { const p = d.childProcess.spawn('sh', ['-c', 'read x; echo got $x']); let s=''; p.stdout.on('data', c => s += c); p.on('close', c => res(s.trim() + ' code ' + c)); p.stdin.write('beat\\n'); p.stdin.end(); }));
  await t('perm', () => d.permissions.state('full-access'));
  await t('bounds', async () => Object.keys(await d.window.getBounds()).join(','));
  await t('menu', () => d.Menu.setApplicationMenu([{ label: 'File', submenu: [{ label: 'Open', accelerator: 'CmdOrCtrl+O', click() {} }, { type: 'separator' }] }, { role: 'editMenu' }]).then(() => 'ok'));
  await t('badAccel', () => d.Menu.setApplicationMenu([{ label: 'X', submenu: [{ label: 'Y', accelerator: 'E' }] }]));
  return out;
})()`;

function run(win) {
  win.webContents.once('did-finish-load', async () => {
    let fail = false;
    try {
      const r = await win.webContents.executeJavaScript(PROBE);
      console.log(JSON.stringify(r, null, 2));
      const expect = {
        hasFs: true, other: null, write: 'ok', read: 'hello crate', bytes: 11, stat: true, rm: 'ok',
        exec: 'hi', spawn: 'got beat code 0', perm: 'granted', bounds: 'x,y,width,height', menu: 'ok'
      };
      for (const [k, v] of Object.entries(expect)) if (r[k] !== v) { console.error(`FAIL ${k}: ${JSON.stringify(r[k])}`); fail = true; }
      if (!String(r.missing).startsWith('ERR ENOENT:')) { console.error('FAIL missing: ' + r.missing); fail = true; }
      if (!String(r.badAccel).startsWith('ERR EINVAL:')) { console.error('FAIL badAccel: ' + r.badAccel); fail = true; }
    } catch (e) { console.error(e); fail = true; }
    console.log(fail ? 'SMOKE FAILED' : 'SMOKE OK');
    app.exit(fail ? 1 : 0);
  });
}
module.exports = { run };
