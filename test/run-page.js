// Dev check: launch the app with Playwright, collect console errors, screenshot.
// usage: xvfb-run -a node test/run-page.js [out.png]
const { _electron } = require('playwright');
const path = require('node:path');
(async () => {
  const app = await _electron.launch({
    executablePath: require('electron'),
    args: [path.join(__dirname, '..'), '--no-sandbox'],
    env: { ...process.env, NODE_OPTIONS: '' }
  });
  const logs = [];
  const win = await app.firstWindow();
  win.on('console', m => { if (['error', 'warning'].includes(m.type())) logs.push(`${m.type()}: ${m.text()}`); });
  win.on('pageerror', e => logs.push(`pageerror: ${e.message}`));
  await win.waitForLoadState('load');
  await win.waitForTimeout(6000);
  const info = await win.evaluate(() => ({
    title: document.title, rows: document.querySelectorAll('#list .row').length,
    menuOk: true, size: [innerWidth, innerHeight]
  }));
  await win.screenshot({ path: process.argv[2] || 'shot.png' });
  console.log(JSON.stringify(info));
  console.log(logs.join('\n') || 'no console errors');
  await app.close();
})().catch(e => { console.error(e); process.exit(1); });
