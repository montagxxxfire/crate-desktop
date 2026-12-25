'use strict';
// The phone side of window.claude.use('desktop'): the same calls the desktop
// app offers (src/preload/preload.js), answered by Host.java on Android and
// Host.swift on iPhone (ios/, which also sets window.CratePlatform).
// Calls go over the origin-bound CrateNative message port as JSON; file reads
// come back as plain responses from /__fs/read, so sounds never pass as text.
(() => {
  // Keep the first moments dark: the phone layout loads after the page's own.
  const veil = document.createElement('style');
  veil.id = 'cveil';
  veil.textContent = 'body{visibility:hidden}';
  document.head.appendChild(veil);
  const port = window.CrateNative;
  let seq = 0;
  const waiting = new Map();
  port.onmessage = (e) => {
    const m = JSON.parse(e.data), w = waiting.get(m.id);
    if (!w) return;
    waiting.delete(m.id);
    if (m.ok) w.resolve(m.v); else w.reject(fail(m.code, m.msg));
  };
  function fail(code, msg) {
    const err = new Error(`${code}: ${msg}`);
    err.code = code;
    if (code === 'EACCES' || code === 'EPERM') window.dispatchEvent(new CustomEvent('crate-denied'));
    return err;
  }
  const call = (op, args) => new Promise((resolve, reject) => {
    const id = ++seq;
    waiting.set(id, { resolve, reject });
    port.postMessage(JSON.stringify({ id, op, ...args }));
  });

  // ---------- files ----------
  const CHUNK = 768 * 1024;             // a multiple of 3, so pieces join cleanly
  function b64(u8) {
    let s = '';
    for (let i = 0; i < u8.length; i += 0x8000) s += String.fromCharCode.apply(null, u8.subarray(i, i + 0x8000));
    return btoa(s);
  }
  function bytes(d) {
    if (typeof d === 'string') return new TextEncoder().encode(d);
    if (d instanceof ArrayBuffer) return new Uint8Array(d);
    if (ArrayBuffer.isView(d)) return new Uint8Array(d.buffer, d.byteOffset, d.byteLength);
    throw fail('EINVAL', 'data must be text or bytes');
  }
  async function readFile(path, enc) {
    const r = await fetch('/__fs/read?p=' + encodeURIComponent(path), { cache: 'no-store' });
    if (!r.ok) { const e = await r.json().catch(() => ({ code: 'EIO', msg: 'read failed' })); throw fail(e.code, e.msg); }
    const want = typeof enc === 'object' && enc ? enc.encoding : enc;
    return want ? r.text() : new Uint8Array(await r.arrayBuffer());
  }
  // Written beside the target and moved into place, so a file is never half there.
  async function writeFile(path, data) {
    const u = bytes(data), tmp = await call('fs.tmp', { p: path });
    try {
      for (let i = 0; i < u.length; i += CHUNK) await call('fs.append', { p: tmp, d: b64(u.subarray(i, i + CHUNK)) });
      await call('fs.rename', { p: tmp, to: path });
    } catch (e) { call('fs.rm', { p: tmp, force: true }).catch(() => {}); throw e; }
  }
  const fs = {
    readFile, writeFile,
    appendFile: async (p, d) => { const u = bytes(d); for (let i = 0; i < u.length; i += CHUNK) await call('fs.append', { p, d: b64(u.subarray(i, i + CHUNK)) }); },
    readdir: async p => (await call('fs.readdir', { p })).map(([name, t]) => ({ name, isFile: t === 'f', isDirectory: t === 'd', isSymbolicLink: t === 'l' })),
    stat: p => call('fs.stat', { p }), lstat: p => call('fs.stat', { p }),
    exists: p => call('fs.exists', { p }),
    mkdir: (p, o) => call('fs.mkdir', { p, recursive: !!(o && o.recursive) }),
    rm: (p, o) => call('fs.rm', { p, recursive: !!(o && o.recursive), force: !!(o && o.force) }),
    rename: (p, to) => call('fs.rename', { p, to })
  };

  // ---------- no programs to start on a phone ----------
  function spawn() {
    const on = { error: [], exit: [], close: [] };
    setTimeout(() => on.error.forEach(f => f(fail('ENOENT', 'this needs the Mac or Windows app'))), 0);
    const quiet = { on() {} };
    return { pid: Promise.resolve(null), stdout: quiet, stderr: quiet, stdin: { write: async () => {}, end: async () => {} }, on: (e, f) => { if (on[e]) on[e].push(f); }, kill: async () => {} };
  }

  const nothing = async () => {};
  const desktop = {
    install: { state: async () => 'installed', request: async () => 'installed', open: async () => 'opened' },
    permissions: {
      state: async () => (await call('perm.state')) ? 'granted' : 'prompt',
      request: async names => { const ok = await call('perm.request'); return Object.fromEntries([].concat(names).map(n => [n, ok ? 'granted' : 'denied'])); }
    },
    window: { setOptions: async o => { if (o && o.backgroundColor) await call('window.color', { c: o.backgroundColor }); } },
    Menu: { setApplicationMenu: nothing, popup: nothing },
    app: { dock: { setIcon: nothing, setBadge: nothing, setProgress: nothing, setMenu: nothing } },
    fs,
    childProcess: { exec: (c, o) => call('exec', { c: String(c), timeout: (o && o.timeout) || 0 }), spawn },
    os: { platform: async () => window.CratePlatform || 'android', homedir: () => call('os.home') },
    shell: { openPath: p => call('shell.show', { p }), showItemInFolder: p => call('shell.show', { p }) }
  };
  window.claude = { use: name => new Promise(r => setTimeout(() => r(name === 'desktop' ? desktop : null), 0)) };
  window.crateAndroid = { call };

  // Quiet when the app is put away: nothing on screen could stop the sound.
  const Native = window.AudioContext, live = new Set(), slept = new Set();
  window.crateAndroid.audio = () => { const c = [...live].pop(); return c ? { state: c.state, time: c.currentTime } : null; };   // for the emulator test
  window.AudioContext = class extends Native { constructor(...a) { super(...a); live.add(this); } };
  // iPhone: play like a music app, even with the ring switch on silent.
  if (window.CratePlatform === 'ios' && navigator.audioSession) navigator.audioSession.type = 'playback';
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) { for (const c of live) if (c.state === 'running') { slept.add(c); c.suspend(); } else if (c.state === 'closed') live.delete(c); }
    else { for (const c of slept) c.resume(); slept.clear(); }
  });
})();
