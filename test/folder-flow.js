// Drives Add folder → scan → audition → save arrangement in the real app.
const { _electron } = require('playwright');
const path = require('node:path');
(async () => {
  const app = await _electron.launch({ executablePath: require('electron'), args: [path.join(__dirname, '..'), '--no-sandbox'], env: { ...process.env, NODE_OPTIONS: '' } });
  const logs = [];
  const win = await app.firstWindow();
  win.on('console', m => { if (m.type() === 'error') logs.push('error: ' + m.text()); });
  win.on('pageerror', e => logs.push('pageerror: ' + e.message));
  await win.waitForLoadState('load'); await win.waitForTimeout(2500);
  await win.evaluate(() => addFolderFlow());
  await win.waitForTimeout(800);
  await win.fill('#fdp', require('os').homedir() + '/Music/TestKit'); await win.click('#fdgo'); await win.waitForTimeout(600);
  const fdText = await win.textContent('#fdl');
  await win.click('#fdok'); await win.waitForTimeout(5000);
  const names = await win.$$eval('#list .row .nm b', bs => bs.map(b => b.textContent));
  const mine = names.filter(n => /Dark Bass|Punchy Kick/.test(n));
  const side = await win.textContent('#side');
  // audition the user file
  const row = await win.$('#list .row:has-text("Dark Bass")');
  if (row) { await row.click(); await win.waitForTimeout(1500); }
  const player = await win.textContent('#pname');
  await win.screenshot({ path: process.argv[2] || 'folder.png' });
  // persistence across restart
  await app.close();
  const app2 = await _electron.launch({ executablePath: require('electron'), args: [path.join(__dirname, '..'), '--no-sandbox'], env: { ...process.env, NODE_OPTIONS: '' } });
  const w2 = await app2.firstWindow(); await w2.waitForLoadState('load'); await w2.waitForTimeout(5000);
  const names2 = await w2.$$eval('#list .row .nm b', bs => bs.map(b => b.textContent)).catch(() => []);
  await app2.close();
  console.log(JSON.stringify({ fdText, mine, sideHasKit: side.includes('TestKit'), player, afterRestart: names2.filter(n => /Dark Bass|Punchy Kick/.test(n)) }, null, 1));
  console.log(logs.join('\n') || 'no console errors');
})().catch(e => { console.error(e); process.exit(1); });
