'use strict';
// Desktop-only features, run beside the page: dragging sounds into other apps,
// Quick Search's answers, recording the computer's sound, and opened files.
// Uses window.__crateApp (hook.js) and window.crateDesktop (preload.js).
(() => {
  const C = window.__crateApp, X = window.crateDesktop, $ = id => document.getElementById(id);
  if (!C || !X) return;
  const DIR = 'Music/Crate/Dragged', REC = 'Music/Crate/Recordings';
  const clean = s => s.replace(/[\\/:*?"<>|\x00-\x1f]+/g, ' ').replace(/\s+/g, ' ').trim().slice(0, 90) || 'Sound';
  const hash = s => { let h = 5381; for (let i = 0; i < s.length; i++) h = (h * 33 ^ s.charCodeAt(i)) >>> 0; return h.toString(36).padStart(4, '0').slice(-5); };

  // ---------- a real file for any sound ----------
  // What you hear in the player is what you get: the original file when Crate isn't changing
  // it, otherwise a WAV at the tempo, key and effects you hear. Those WAVs stay in
  // Music/Crate/Dragged, because a DAW project goes on using the file it was given.
  const files = new Map();   // key -> Promise<{ path, name, made, left }>
  function fileFor(id) {
    const s = C.byId.get(id), S = C.S;
    if (!s) return Promise.reject(new Error('that sound has gone'));
    const nice = s.path ? s.path.split(/[\\/]/).pop() : s.name;
    if (s.midi && s.path) return Promise.resolve({ path: s.path, name: nice });
    const sync = S.sync && s.kind === 'loop' && (s.bpm || s.midi || s.src === 'made');
    const bpm = sync ? S.bpm * (S.tmul || 1) : (s.bpm || S.bpm);
    const pitch = (s.key || s.src !== 'starter') ? S.pitch || 0 : 0, moved = C.ktoSemis(s), semis = moved + pitch;
    if (s.path && !C.fxActive(id) && (!s.bpm || Math.abs(bpm - s.bpm) < .01) && Math.abs(semis) < .01) return Promise.resolve({ path: s.path, name: nice });
    const key = JSON.stringify([id, s.name, bpm, semis, S.fx && S.fx[id], s.recipe]);
    if (!files.has(key)) {
      const p = (async () => {
        const dir = `${C.home}/${DIR}`, tone = s.key && !pitch ? ' ' + (moved ? (S.kto && S.kto[id]) || S.pkey : s.key) + (s.maj ? '' : 'm') : pitch ? ` ${pitch > 0 ? '+' : ''}${pitch}st` : '';
        const name = `${clean(s.name)}${s.kind === 'loop' ? ` ${Math.round(bpm * 100) / 100}bpm` : ''}${tone} ${hash(key)}.wav`, path = `${dir}/${name}`;
        if (await C.fs.exists(path)) return { path, name };
        const wav = C.wavF(await C.playBuf(s, bpm, semis));
        await C.fs.mkdir(dir, { recursive: true });
        await C.fs.writeFile(path + '.part', wav);
        await C.fs.rename(path + '.part', path);
        return { path, name, made: true };
      })();
      p.key = key; files.set(key, p); p.catch(() => files.delete(key));
    }
    return files.get(key).then(async f => {   // someone may have emptied the folder since
      if (await C.fs.exists(f.path)) return f;
      files.delete(key); return fileFor(id);
    });
  }

  // MIDI and stems the page builds itself and offers as a download
  async function fileFromPage(spec) {
    const m = spec.match(/^([^:]+):([^:]+):(.+)$/s), dir = `${C.home}/${DIR}`;
    const bytes = new Uint8Array(await (await fetch(m[3])).arrayBuffer()), dot = m[2].lastIndexOf('.');
    let h = bytes.length; for (let i = 0; i < bytes.length; i++) h = (h * 33 ^ bytes[i]) >>> 0;
    const name = `${clean(m[2].slice(0, dot))} ${h.toString(36).slice(-5)}${m[2].slice(dot)}`, path = `${dir}/${name}`;
    await C.fs.mkdir(dir, { recursive: true });
    if (!await C.fs.exists(path)) await C.fs.writeFile(path, bytes);
    return { path, name };
  }

  function pill(name) {
    const c = document.createElement('canvas'), g = c.getContext('2d'), font = '600 13px Inter, sans-serif';
    g.font = font; const w = Math.min(230, Math.ceil(g.measureText(name).width) + 44); c.width = w; c.height = 32;
    g.fillStyle = '#ff5d73'; g.beginPath(); g.roundRect(0, 0, w, 32, 9); g.fill();
    g.fillStyle = '#1a0c10'; [[9, 6], [14, 14], [19, 9]].forEach(([x, h]) => g.fillRect(x, 16 - h / 2, 3, h));
    g.font = font; g.textBaseline = 'middle'; g.fillText(name, 30, 17, w - 38);
    return c.toDataURL();
  }

  // ---------- dragging ----------
  // A drag that starts on a sound becomes a system drag of its file. While that drag is over
  // Crate's own window, the page is shown the drag it expects (its private "s:<id>" text).
  let nd = null, down = false;
  addEventListener('pointerdown', e => {
    end(); down = e.button === 0;
    const r = down && X.dragOn() && e.target.closest && e.target.closest('#list .row');
    if (r && !e.target.closest('button')) { clearTimeout(warm); warm = setTimeout(() => down && fileFor(r.dataset.id).catch(() => {}), 120); }   // held, so a drag is likely
  }, true);
  let warm = 0;
  addEventListener('pointerup', () => { down = false; end(); }, true);
  addEventListener('pointermove', e => { if (!e.buttons) { down = false; end(); } }, true);
  function end() {
    if (!nd) return;
    const n = nd; nd = null;
    n.el.dispatchEvent(new DragEvent('dragend', { bubbles: true }));
    // dropped inside Crate without ever leaving it: the page keeps its own copy, so tidy up
    if (n.inside && n.file && n.file.made && !n.file.left) { files.delete(n.file.key); C.fs.rm(n.file.path, { force: true }).catch(() => {}); }
  }
  addEventListener('dragstart', async e => {
    if (e.defaultPrevented || !X.dragOn() || !e.isTrusted) return;
    const data = [...e.dataTransfer.types].filter(t => t !== 'Files').map(t => [t, e.dataTransfer.getData(t)]);
    const text = (data.find(d => d[0] === 'text/plain') || [])[1] || '', dl = (data.find(d => d[0].toLowerCase() === 'downloadurl') || [])[1] || e.dataTransfer.getData('DownloadURL');
    if (!text.startsWith('s:') && !dl) return;
    e.preventDefault();
    const n = nd = { el: e.target.nodeType === 1 ? e.target : e.target.parentElement, data: data.filter(d => d[0].toLowerCase() !== 'downloadurl') };
    const slow = setTimeout(() => nd === n && C.toast('Getting the sound ready…'), 500);
    try {
      const f = text.startsWith('s:') ? await fileFor(text.slice(2)) : await fileFromPage(dl);
      n.file = f;
      if (nd !== n || !down) { if (nd === n) end(); C.toast('Ready now: drag it again'); return; }
      n.live = true;
      await X.startDrag(f.path, pill(f.name));
    } catch (err) { if (nd === n) end(); C.toast('Couldn’t make a file to drag: ' + err.message); }
    finally { clearTimeout(slow); }
  });
  for (const type of ['dragenter', 'dragover', 'dragleave', 'drop']) addEventListener(type, e => {
    if (!nd || !nd.live || !e.isTrusted) return;
    e.stopImmediatePropagation();
    if (type === 'dragleave' && !e.relatedTarget && nd.file) nd.file.left = true;
    const dt = new DataTransfer(); for (const [k, v] of nd.data) dt.setData(k, v);
    const o = { bubbles: true, cancelable: true, composed: true, dataTransfer: dt, relatedTarget: e.relatedTarget };
    for (const k of ['clientX', 'clientY', 'screenX', 'screenY', 'altKey', 'shiftKey', 'ctrlKey', 'metaKey']) o[k] = e[k];
    const taken = !e.target.dispatchEvent(new DragEvent(type, o));
    if (type === 'drop') { e.preventDefault(); nd.inside = true; down = false; end(); } else if (type !== 'dragleave') { e.preventDefault(); e.dataTransfer.dropEffect = taken ? 'copy' : 'none'; }
  }, true);

  // ---------- Quick Search asks through these ----------
  const row = s => ({ id: s.id, name: s.name, color: C.COL[s.inst] || C.COL.Other, info: [s.inst, s.sub, s.genre !== 'Unsorted' && s.genre, C.label(s), s.bpm && Math.round(s.bpm) + ' BPM', s.key && s.key + (s.maj ? ' maj' : ' min')].filter(Boolean).join(' · ') });
  function quick(q) { const r = C.search(String(q || ''), 60); return { total: r.total, items: r.items.map(row), playing: C.playing(), rec: !!rec }; }

  // ---------- recording what the computer plays ----------
  let rec = null;
  const css = document.createElement('style');
  css.textContent = '#xrec.on{background:var(--ac);color:#1a0c10;border-color:var(--ac)}#xrec i{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--ac);margin-right:7px}#xrec.on i{background:#1a0c10;transform:scale(var(--lv,1))}';
  document.head.append(css);
  const btn = document.createElement('button');
  btn.className = 'btn'; btn.id = 'xrec'; btn.title = 'Record whatever your computer is playing, then open it in the Sampler';
  $('viewbtn').before(btn);
  function draw() { const t = rec ? Math.floor((Date.now() - rec.t0) / 1000) : 0; btn.classList.toggle('on', !!rec); btn.setAttribute('aria-pressed', !!rec); btn.innerHTML = '<i></i>' + (rec ? `Stop ${Math.floor(t / 60)}:${String(t % 60).padStart(2, '0')}` : 'Record computer'); }
  draw(); btn.addEventListener('click', () => toggleRecord());

  let starting = false;
  async function toggleRecord() {
    if (starting) return;
    if (rec) return stopRecord();
    starting = true;
    let stream = null, ac = null;
    try {
      const st = await X.loopback();   // lets the next request through, and asks macOS for permission
      if (st === 'denied') throw new Error('denied');
      stream = await navigator.mediaDevices.getDisplayMedia({ video: true, audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
      stream.getVideoTracks().forEach(t => { t.stop(); stream.removeTrack(t); });
      if (!stream.getAudioTracks().length) throw new Error('this computer didn’t offer its sound');
      ac = new AudioContext({ sampleRate: 48000 });
      const mod = URL.createObjectURL(new Blob(['registerProcessor("tap",class extends AudioWorkletProcessor{process(i){const c=i[0];if(c&&c[0]){const l=c[0].slice(),r=(c[1]||c[0]).slice();this.port.postMessage([l,r],[l.buffer,r.buffer])}return true}})'], { type: 'text/javascript' }));
      await ac.audioWorklet.addModule(mod); URL.revokeObjectURL(mod);
      const tap = new AudioWorkletNode(ac, 'tap', { numberOfOutputs: 0 }), r = { t0: Date.now(), stream, ac, parts: [], n: 0 };
      tap.port.onmessage = e => {
        r.parts.push(e.data); r.n += e.data[0].length;
        let p = 0; for (const v of e.data[0]) { const a = Math.abs(v); if (a > p) p = a; } r.lv = Math.max(p, (r.lv || 0) * .97);
        if (r.n > 48000 * 600 && rec === r) stopRecord();   // ten minutes is plenty for a sample
      };
      ac.createMediaStreamSource(stream).connect(tap); await ac.resume();
      stream.getAudioTracks()[0].addEventListener('ended', () => rec === r && stopRecord());
      rec = r; r.timer = setInterval(() => { draw(); btn.style.setProperty('--lv', (.7 + Math.min(1, r.lv || 0)).toFixed(2)); }, 150);
      draw(); C.toast('Recording your computer’s sound. Press Stop when you have it');
    } catch (e) {
      if (stream) stream.getTracks().forEach(t => t.stop()); if (ac) ac.close().catch(() => {});
      if (X.platform === 'darwin') C.toastAct('macOS isn’t letting Crate hear your computer yet. Turn on Crate under Screen & System Audio Recording, then reopen Crate', 'Open settings', () => X.openPrivacy());
      else C.toast('Couldn’t record: ' + e.message);
    } finally { starting = false; }
  }
  async function stopRecord() {
    const r = rec; if (!r) return null;
    rec = null; clearInterval(r.timer); draw(); r.stream.getTracks().forEach(t => t.stop()); r.ac.close().catch(() => {});
    const L = new Float32Array(r.n), R = new Float32Array(r.n); let o = 0; for (const [l, q] of r.parts) { L.set(l, o); R.set(q, o); o += l.length; }
    let a = 0, b = r.n; const quiet = i => Math.abs(L[i]) < .001 && Math.abs(R[i]) < .001;
    while (a < b && quiet(a)) a++; while (b > a && quiet(b - 1)) b--;
    if (b - a < 480) { C.toast('Nothing was playing, so nothing was saved'); return null; }
    a = Math.max(0, a - 48); b = Math.min(r.n, b + 2400);
    const buf = new AudioBuffer({ length: b - a, numberOfChannels: 2, sampleRate: 48000 }); buf.copyToChannel(L.subarray(a, b), 0); buf.copyToChannel(R.subarray(a, b), 1);
    try {
      const d = new Date(), z = n => String(n).padStart(2, '0'), dir = `${C.home}/${REC}`;
      const path = `${dir}/Recording ${d.getFullYear()}-${z(d.getMonth() + 1)}-${z(d.getDate())} ${z(d.getHours())}.${z(d.getMinutes())}.${z(d.getSeconds())}.wav`;
      await C.fs.mkdir(dir, { recursive: true }); await C.fs.writeFile(path, C.wavF(buf));
      if (!C.S.folders.includes(dir)) { C.S.folders.push(dir); C.save(); }
      await C.scan(dir);
      const s = C.byId.get('u:' + path);
      if (s) { C.show(s.id); C.toSampler(s); }
      C.toast(`Recorded ${((b - a) / 48000).toFixed(1)} seconds. It’s in the Sampler and in Music/Crate/Recordings`);
      return path;
    } catch (e) { C.toast('Couldn’t save the recording: ' + e.message); return null; }
  }

  // ---------- files opened with Crate ----------
  async function open(list) {
    for (const d of list.filter(x => x.dir)) await C.addFolder(d.path);
    const ids = C.add(list.filter(x => !x.dir).map(x => x.path));
    if (ids.length) { await new Promise(r => setTimeout(r, 150)); /* the list redraws on the next frame */ C.show(ids[0]); C.preview(ids[0], true); }
  }

  window.__crateX = {
    quick, open, toggleRecord, stopRecord, show: id => C.show(id),
    file: async id => { const f = await fileFor(id); f.left = true; return { path: f.path, icon: pill(f.name) }; },
    play: id => { C.preview(id); return true; }, stop: () => C.stopPreview()
  };
  const wait = setInterval(() => { if (!C.app) return; clearInterval(wait); (C.home ? Promise.resolve() : new Promise(r => setTimeout(r, 1500))).then(() => X.ready()); }, 100);
})();
