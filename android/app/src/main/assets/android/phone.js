'use strict';
// Phone layout for the Crate page: a bottom bar to move between sounds, a
// sound's details, the tools and the sketchpad, plus Android's back button and
// file permission. It only presses the page's own buttons and calls its own
// functions, so a new page drops in without edits here.
(() => {
  document.getElementById('cveil')?.remove();
  // an app's screen doesn't zoom as a whole: two fingers zoom the clips and notes instead
  { let m = document.querySelector('meta[name=viewport]'); if (!m) { m = document.createElement('meta'); m.name = 'viewport'; document.head.append(m); } m.content = 'width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'; }
  const ios = window.CratePlatform === 'ios';
  document.documentElement.classList.toggle('ios', ios);
  const C = window.crateTouch, { S, KW, RHI, undoArr, ZOOM, renderArr, cbarUI, save, seqDev, rollGeom, drawRoll2 } = C;      // what the page shares with this layout
  const $ = id => document.getElementById(id), body = document.body;
  const svg = d => `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${d}"/></svg>`;
  const nav = document.createElement('nav');
  nav.id = 'cnav';
  nav.setAttribute('aria-label', 'Main');
  nav.innerHTML = [
    ['sounds', 'Sounds', 'M4 10v4M8 6v12M12 9v6M16 4v16M20 10v4'],
    ['info', 'Details', 'M12 11v6M12 7.5v.01M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z'],
    ['tools', 'Tools', 'M5 4v7M5 15v5M12 4v3M12 11v9M19 4v9M19 17v3M3 13h4M10 9h4M17 15h4'],
    ['sketch', 'Sketchpad', 'M3 5h10v4H3zM8 10h13v4H8zM5 15h9v4H5z']
  ].map(([k, l, d]) => `<button data-n="${k}">${svg(d)}${l}</button>`).join('');
  body.appendChild(nav);

  let tool = 'chop';
  const docked = () => body.classList.contains('docked'), sketch = () => body.classList.contains('view-sketch');
  const at = () => sketch() ? 'sketch' : docked() ? 'tools' : body.classList.contains('c-info') ? 'info' : 'sounds';
  function go(k) {
    body.classList.toggle('c-info', k === 'info' && at() !== 'info');
    if ((k === 'sketch') !== sketch()) $('viewbtn').click();
    if (k === 'tools') { if (!docked()) setTab(tool); } else if (docked()) setTab('arr');
    paint();
  }
  let was = '';
  function paint() {
    const now = at();
    if (docked()) { const t = document.querySelector('#tabs [data-tab].on'); if (t && t.dataset.tab !== tool) { tool = t.dataset.tab; t.scrollIntoView({ block: 'nearest', inline: 'center' }); } }
    if (now === was) return;
    was = now;
    nav.querySelectorAll('button').forEach(b => { const on = b.dataset.n === now; b.classList.toggle('on', on); b.setAttribute('aria-current', on ? 'page' : 'false'); });
  }
  nav.addEventListener('click', e => { const b = e.target.closest('[data-n]'); if (b) go(b.dataset.n); });
  new MutationObserver(paint).observe(body, { attributes: true, attributeFilter: ['class'] });
  $('tabs').addEventListener('click', () => setTimeout(paint));
  document.addEventListener('pointerdown', e => {
    if (body.classList.contains('c-info') && !e.target.closest('#insp,#cnav,.player,.modal,[role="menu"]')) { body.classList.remove('c-info'); }
  });
  paint();

  // ---------- sounds: filters fold into one button, and the player opens up when you want more of it ----------
  const phone = matchMedia('(max-width:760px)');
  const filters = document.querySelector('.filters');
  if (filters) {
    const b = document.createElement('button');
    b.className = 'chip'; b.id = 'cfil'; b.setAttribute('aria-expanded', 'false');
    const count = () => (+($('bmin') || {}).value > 60) + (+($('bmax') || {}).value < 200) + !!(($('kf') || {}).selectedIndex > 0);
    const label = () => { const n = count(); b.textContent = (filters.classList.contains('cfon') ? 'Fewer filters' : 'Filters') + (n ? ' · ' + n : ''); b.classList.toggle('on', n > 0); };
    b.onclick = () => { const on = filters.classList.toggle('cfon'); b.setAttribute('aria-expanded', on); if (!on && $('subtog').getAttribute('aria-expanded') === 'true') $('subtog').click(); label(); };
    $('types') ? $('types').before(b) : filters.append(b);
    filters.addEventListener('change', label); label();
  }
  {
    const b = document.createElement('button');
    b.id = 'cpl'; b.textContent = '⌃'; b.setAttribute('aria-label', 'More player controls'); b.setAttribute('aria-expanded', 'false');
    b.onclick = () => b.setAttribute('aria-expanded', body.classList.toggle('c-pl'));
    document.querySelector('.player .pm').after(b);
  }

  // ---------- sketchpad: transport, undo and zoom under your thumb ----------
  const bar = document.createElement('div');
  bar.id = 'cbar'; bar.setAttribute('role', 'toolbar'); bar.setAttribute('aria-label', 'Sketchpad');
  bar.innerHTML = [['play', 'Play', 'M7 4v16l13-8z', 'p'], ['loop', 'Loop', 'M4 12V9a3 3 0 0 1 3-3h12M16 3l3 3-3 3M20 12v3a3 3 0 0 1-3 3H5M8 21l-3-3 3-3'], ['undo', 'Undo', 'M8 5L4 9l4 4M4 9h10a6 6 0 0 1 0 12h-3'], ['redo', 'Redo', 'M16 5l4 4-4 4M20 9H10a6 6 0 0 0 0 12h3'], ['out', 'Zoom out', 'M5 12h14'], ['in', 'Zoom in', 'M5 12h14M12 5v14']]
    .map(([k, l, d, c]) => `<button data-b="${k}" aria-label="${l}"${c ? ` class="${c}"` : ''}>${svg(d)}</button>`).join('');
  body.appendChild(bar);
  const rollOpen = () => phone.matches && sketch() && !!$('rollcv') && !$('seqed').hidden;
  bar.addEventListener('click', e => {
    const b = e.target.closest('[data-b]'); if (!b) return;
    const k = b.dataset.b;
    if (k === 'play') $('arrplay').click(); else if (k === 'loop') $('arrloop').click();
    else if (k === 'undo' || k === 'redo') undoArr(k === 'redo');
    else if (rollOpen()) rollZoom(k === 'in' ? 1.35 : 1 / 1.35);
    else $(k === 'in' ? 'zin' : 'zout').click();
    barUI();
  });
  let barWas = '';
  function barUI() {
    if (!sketch()) return;
    const on = C.arr.on, loop = S.loop !== false, u = C.UND.length > 0, r = C.RED.length > 0, k = [on, loop, u, r].join();
    if (k === barWas) return; barWas = k;
    const q = n => bar.querySelector(`[data-b="${n}"]`);
    q('play').innerHTML = svg(on ? 'M7 5h10v14H7z' : 'M7 4v16l13-8z'); q('play').setAttribute('aria-label', on ? 'Stop' : 'Play');
    q('loop').setAttribute('aria-pressed', loop); q('undo').disabled = !u; q('redo').disabled = !r;
  }
  setInterval(barUI, 200);

  // ---------- touch in the arrangement ----------
  // Swipe anywhere to scroll. Tap a clip to pick it; then drag it, or pull the grips at its ends. Two fingers zoom.
  const grid = $('grid'), buzz = n => { try { navigator.vibrate && navigator.vibrate(n); } catch { /* no motor */ } };
  const again = (type, e, x, y, el) => (el || e.target).dispatchEvent(new PointerEvent(type, { bubbles: true, cancelable: true, composed: true, pointerId: e.pointerId, pointerType: 'touch', isPrimary: true, button: type === 'pointermove' ? -1 : 0, buttons: type === 'pointerup' ? 0 : 1, clientX: x, clientY: y, view: window }));
  let g = null, tapAt = null, pinch = null;
  document.addEventListener('pointerdown', e => {
    if (!e.isTrusted || e.pointerType !== 'touch' || !phone.matches) return;
    if (pinch || !e.isPrimary) { if (e.target.closest && e.target.closest('#grid,#rollwrap')) e.stopImmediatePropagation(); return; }
    const t = e.target.closest && e.target.closest('#grid');
    if (!t || e.target.closest('button,input,select,.autor,#ruler')) return;
    const clip = e.target.closest('.blk');
    if (clip && clip.classList.contains('sel')) {
      // the ends of a picked clip are easy to catch: a touch near one counts as on it
      const r = clip.getBoundingClientRect(), z = Math.min(24, r.width / 3);
      const x = e.clientX > r.right - z ? r.right - 3 : e.clientX < r.left + z ? r.left + 3 : e.clientX;
      g = { id: e.pointerId, drag: true, dx: x - e.clientX, x: e.clientX, y: e.clientY, moved: false, clip };
      e.stopImmediatePropagation(); buzz(8);
      again('pointerdown', e, x, e.clientY);
      return;
    }
    g = { id: e.pointerId, x: e.clientX, y: e.clientY, t: performance.now(), el: e.target };
    e.stopImmediatePropagation();
  }, true);
  document.addEventListener('pointermove', e => {
    if (!g || !e.isTrusted || e.pointerId !== g.id) return;
    if (Math.hypot(e.clientX - g.x, e.clientY - g.y) > 9) g.moved = true;
    e.stopImmediatePropagation();
    if (g.drag && g.moved) { again('pointermove', e, e.clientX + g.dx, e.clientY, grid); edgeScroll(e); }
  }, true);
  const lift = e => {
    if (!g || !e.isTrusted || e.pointerId !== g.id) return;
    const q = g; g = null; e.stopImmediatePropagation();
    if (q.drag) { again(e.type, e, q.moved ? e.clientX + q.dx : q.x + q.dx, e.clientY, grid); if (!q.moved && e.type === 'pointerup') dbl(e, q); setTimeout(cbarUI); return; }
    if (e.type !== 'pointerup' || q.moved || performance.now() - q.t > 450) return;
    const el = document.elementFromPoint(q.x, q.y) || q.el;
    again('pointerdown', e, q.x, q.y, el); again('pointerup', e, q.x, q.y, grid); dbl(e, q); setTimeout(cbarUI);
  };
  document.addEventListener('pointerup', lift, true); document.addEventListener('pointercancel', lift, true);
  function dbl(e, q) {
    const now = performance.now(), two = tapAt && now - tapAt.t < 340 && Math.hypot(q.x - tapAt.x, q.y - tapAt.y) < 26;
    tapAt = two ? null : { t: now, x: q.x, y: q.y };
    if (two) { const el = document.elementFromPoint(q.x, q.y); if (el) el.dispatchEvent(new MouseEvent('dblclick', { bubbles: true, cancelable: true, clientX: q.x, clientY: q.y, view: window })); }
  }
  // the browser's own double-tap would do it a second time
  document.addEventListener('dblclick', e => { if (e.isTrusted && phone.matches && e.target.closest && e.target.closest('#grid,#rollwrap,#tls')) { e.preventDefault(); e.stopImmediatePropagation(); } }, true);
  function edgeScroll(e) {
    const r = grid.getBoundingClientRect(), d = e.clientX > r.right - 30 ? 9 : e.clientX < r.left + 110 ? -9 : 0;
    if (d) grid.scrollLeft += d;
  }

  // two fingers: zoom around the point between them
  const spread = t => Math.hypot(t[0].clientX - t[1].clientX, t[0].clientY - t[1].clientY), mid = t => [(t[0].clientX + t[1].clientX) / 2, (t[0].clientY + t[1].clientY) / 2];
  document.addEventListener('touchstart', e => {
    if (e.touches.length !== 2 || !phone.matches) return;
    const inGrid = e.target.closest('#grid'), inRoll = e.target.closest('#rollwrap'), inTl = e.target.closest('#tls');
    if (!inGrid && !inRoll && !inTl) return;
    if (e.cancelable) e.preventDefault();
    if (g && g.drag) return;
    g = null; rg = null;
    // the page redraws the clips as they grow; what the fingers landed on may be gone, but it still hears them
    for (const t of e.touches) { t.target.addEventListener('touchmove', pinching, { passive: false }); t.target.addEventListener('touchend', unpinch); t.target.addEventListener('touchcancel', unpinch); }
    const m = mid(e.touches);
    tg = null;
    if (inTl) pinch = { tl: true, d: spread(e.touches), z: ZOOM(), sb: C.tlXY({ clientX: m[0], clientY: m[1] }).sb };
    else if (inRoll) pinch = { roll: true, d: spread(e.touches), z: C.RZX, h: C.RH, m };
    else {
      const tr = grid.querySelector('.track'), r = tr.getBoundingClientRect();
      pinch = { d: spread(e.touches), z: ZOOM(), at: (m[0] - r.left) / r.width };
    }
  }, { passive: false, capture: true });
  let pf = 0;
  const pinching = e => {
    if (!pinch || e.touches.length !== 2) return;
    if (e.cancelable) e.preventDefault();
    const k = spread(e.touches) / Math.max(20, pinch.d), m = mid(e.touches);
    if (pf) return;
    pf = requestAnimationFrame(() => {
      pf = 0; if (!pinch) return;
      if (pinch.roll) { rollZoom(pinch.z * k / C.RZX, m[0]); return; }
      const z = Math.max(1, Math.min(32, pinch.z * k));
      if (Math.abs(z - ZOOM()) < .03) return;
      if (pinch.tl) { S.zoom = z; C.tlRender(); $('tls').scrollLeft += (pinch.sb - C.tlXY({ clientX: m[0], clientY: m[1] }).sb) * ($('tlsp').offsetWidth / Math.max(1, S.banks.reduce((n, b) => n + (b.bars || 8), 0))); return; }
      S.zoom = z; renderArr();
      const tr = grid.querySelector('.track'), box = grid.getBoundingClientRect();
      grid.scrollLeft = tr.offsetLeft + pinch.at * tr.offsetWidth - (m[0] - box.left);
    });
  };
  document.addEventListener('touchmove', pinching, { passive: false, capture: true });
  const unpinch = e => { if (pinch && e.touches.length < 2) { const r = pinch.roll; pinch = null; if (!r) save(); } };
  document.addEventListener('touchend', unpinch, true); document.addEventListener('touchcancel', unpinch, true);

  // ---------- touch in the timeline: the same rules. Swipe to look around, tap to pick, then drag ----------
  let tg = null;
  document.addEventListener('pointerdown', e => {
    if (!e.isTrusted || e.pointerType !== 'touch' || !phone.matches || e.target.id !== 'tlc') return;
    if (!e.isPrimary || pinch) { e.stopImmediatePropagation(); return; }
    const h = C.tlHit(C.tlXY(e));
    if (h.t === 'clip' && C.picked(h.b.u)) { buzz(8); return; }
    tg = { id: e.pointerId, x: e.clientX, y: e.clientY, lx: e.clientX, ly: e.clientY, t: performance.now() }; e.stopImmediatePropagation();
  }, true);
  document.addEventListener('pointermove', e => {
    if (!tg || !e.isTrusted || e.pointerId !== tg.id) return;
    e.stopImmediatePropagation(); if (pinch) return;
    if (!tg.go && Math.hypot(e.clientX - tg.x, e.clientY - tg.y) < 8) return;
    tg.go = true; $('tls').scrollLeft -= e.clientX - tg.lx; document.querySelector('.app').scrollTop -= e.clientY - tg.ly; tg.lx = e.clientX; tg.ly = e.clientY;
  }, true);
  const tup = e => {
    if (!tg || !e.isTrusted || e.pointerId !== tg.id) return;
    const q = tg; tg = null; e.stopImmediatePropagation();
    if (e.type === 'pointerup' && !q.go && performance.now() - q.t < 450) { again('pointerdown', e, q.x, q.y); again('pointerup', e, q.x, q.y); dbl(e, q); }
  };
  document.addEventListener('pointerup', tup, true); document.addEventListener('pointercancel', tup, true);

  // ---------- touch in the piano roll ----------
  // Tap an empty spot for a note, drag a note to move it, its end to stretch it. Swipe empty space to look around.
  if (phone.matches) C.RH = 24;
  let rg = null, glide = 0, box = false;
  const wrap = () => $('rollwrap');
  function look(dx, dy) { const w = wrap(); if (!w) return; w.scrollLeft -= dx; w.scrollTop -= dy; const v = $('rvelw'); if (v) v.scrollLeft = w.scrollLeft; }
  function rollZoom(k, x) {
    const w = wrap(); if (!w) return;
    const r = w.getBoundingClientRect(), px = (x == null ? r.left + r.width / 2 : x) - r.left, a = (w.scrollLeft + px - KW) / rollGeom().cw;
    C.RZX = Math.max(.35, Math.min(6, C.RZX * k)); drawRoll2(false); w.scrollLeft = Math.max(0, a * rollGeom().cw + KW - px); look(0, 0);
  }
  const noteAt = (x, y) => { const d = seqDev(), { cw } = rollGeom(), p = RHI - Math.floor(y / C.RH), s = (x - KW) / cw; let n = d.notes.find(n => n.p === p && s >= n.s && s < n.s + n.l); if (!n) n = d.notes.find(n => n.p === p && s >= n.s - 10 / cw && s < n.s + n.l + 14 / cw); return n; };
  document.addEventListener('pointerdown', e => {
    if (!e.isTrusted || e.pointerType !== 'touch' || !phone.matches || !e.isPrimary || pinch || e.target.id !== 'rollcv') return;
    const c = e.target.getBoundingClientRect(), x = e.clientX - c.left, y = e.clientY - c.top, { cw } = rollGeom();
    cancelAnimationFrame(glide); C.ROLLF = true;
    if (x < KW) { rg = { id: e.pointerId, keys: true }; return; }
    const n = noteAt(x, y);
    e.stopImmediatePropagation();
    if (n) {
      const end = c.left + KW + (n.s + n.l) * cw, grab = Math.min(18, n.l * cw / 2.5);
      const to = e.clientX > end - grab ? end - 3 : Math.max(c.left + KW + n.s * cw + 1, Math.min(end - 8, e.clientX));
      rg = { id: e.pointerId, note: true, dx: to - e.clientX }; again('pointerdown', e, to, e.clientY);
    } else if (box) { rg = { id: e.pointerId, note: true, dx: 0 }; again('pointerdown', e, e.clientX, e.clientY); }
    else rg = { id: e.pointerId, x: e.clientX, y: e.clientY, lx: e.clientX, ly: e.clientY, vx: 0, vy: 0, t: performance.now(), t0: performance.now() };
  }, true);
  document.addEventListener('pointermove', e => {
    if (!rg || !e.isTrusted || e.pointerId !== rg.id || rg.keys) return;
    e.stopImmediatePropagation();
    if (pinch) return;
    if (rg.note) { again('pointermove', e, e.clientX + rg.dx, e.clientY, $('rollcv')); return; }
    if (!rg.go && Math.hypot(e.clientX - rg.x, e.clientY - rg.y) < 8) return;
    rg.go = true;
    const dx = e.clientX - rg.lx, dy = e.clientY - rg.ly, now = performance.now(), dt = Math.max(1, now - rg.t);
    look(dx, dy); rg.vx = .7 * dx / dt + .3 * rg.vx; rg.vy = .7 * dy / dt + .3 * rg.vy; rg.lx = e.clientX; rg.ly = e.clientY; rg.t = now;
  }, true);
  const rup = e => {
    if (!rg || !e.isTrusted || e.pointerId !== rg.id) return;
    const q = rg; rg = null;
    if (q.keys) return;
    e.stopImmediatePropagation();
    if (q.note) { again(e.type === 'pointercancel' ? 'pointerup' : e.type, e, e.clientX + q.dx, e.clientY, $('rollcv') || undefined); setTimeout(rollUI); return; }
    if (e.type !== 'pointerup') return;
    if (!q.go) { if (performance.now() - q.t0 < 450) addNote(q.x, q.y); return; }
    let { vx, vy } = q, last = performance.now(); if (last - q.t > 80) return;
    const step = () => { const now = performance.now(), dt = now - last; last = now; look(vx * dt, vy * dt); const f = Math.pow(.994, dt); vx *= f; vy *= f; if (Math.hypot(vx, vy) > .03 && $('rollcv')) glide = requestAnimationFrame(step); };
    glide = requestAnimationFrame(step);
  };
  document.addEventListener('pointerup', rup, true); document.addEventListener('pointercancel', rup, true);
  function addNote(cx, cy) {
    if (C.RSEL.size > 1) { C.RSEL.clear(); drawRoll2(); rollUI(); return; }       // first tap lets go of a selection
    $('rollcv').dispatchEvent(new MouseEvent('dblclick', { bubbles: true, cancelable: true, clientX: cx, clientY: cy, view: window })); buzz(6); setTimeout(rollUI);
  }
  const press = (key, o = {}) => { C.ROLLF = true; document.body.dispatchEvent(new KeyboardEvent('keydown', { key, bubbles: true, cancelable: true, ...o })); rollUI(); };
  const RT = [['del', 'Delete', () => press('Delete'), 1], ['dup', 'Duplicate', () => press('d', { ctrlKey: true }), 1], ['box', 'Select', () => { box = !box; }, 0], ['all', 'All', () => press('a', { ctrlKey: true }), 0], ['up', '▲', () => press('ArrowUp'), 1, 'Up a semitone'], ['dn', '▼', () => press('ArrowDown'), 1, 'Down a semitone'], ['ou', 'Oct +', () => press('ArrowUp', { shiftKey: true }), 1, 'Up an octave'], ['od', 'Oct −', () => press('ArrowDown', { shiftKey: true }), 1, 'Down an octave'], ['lt', '◀', () => press('ArrowLeft'), 1, 'Earlier'], ['rt', '▶', () => press('ArrowRight'), 1, 'Later'], ['more', 'Tools', () => $('seqed').classList.toggle('more'), 0]];
  function rollUI() {
    const ed = $('seqed'), on = phone.matches && !!$('rollcv') && !ed.hidden;
    ed.classList.toggle('cr', on); if (!on) return;
    let t = $('crt');
    if (!t) {
      t = document.createElement('div'); t.id = 'crt'; t.setAttribute('role', 'toolbar'); t.setAttribute('aria-label', 'Notes');
      t.innerHTML = RT.map(([k, l, , , a]) => `<button data-r="${k}"${a ? ` aria-label="${a}"` : ''}>${l}</button>`).join('');
      t.addEventListener('pointerdown', e => e.stopPropagation());
      t.addEventListener('click', e => { const b = e.target.closest('[data-r]'); if (!b) return; RT.find(r => r[0] === b.dataset.r)[2](); rollUI(); });
      ed.append(t); box = false; requestAnimationFrame(() => drawRoll2(true));
    }
    for (const [k, , , need] of RT) { const b = t.querySelector(`[data-r="${k}"]`); if (need) b.disabled = !C.RSEL.size; }
    t.querySelector('[data-r=box]').setAttribute('aria-pressed', box); t.querySelector('[data-r=more]').setAttribute('aria-pressed', ed.classList.contains('more'));
  }
  new MutationObserver(rollUI).observe($('seqed'), { childList: true, attributes: true, attributeFilter: ['hidden'] });
  phone.addEventListener('change', () => { C.RH = phone.matches ? 24 : 14; barWas = ''; rollUI(); if ($('rollcv') && !$('seqed').hidden) drawRoll2(true); });

  // Android: the whole PocketKit plug-in is in the app, on a screen of its own. It is offered Crate's folders for its sound map.
  if (!ios) {
    const b = document.createElement('button');
    b.className = 'btn'; b.id = 'cpk'; b.textContent = 'PocketKit'; b.title = 'Open the PocketKit drum machine';
    b.onclick = () => {
      let folders = [];
      try { folders = (JSON.parse(localStorage.getItem('crate.v2')).S.folders || []).map(f => typeof f === 'string' ? f : f && f.path).filter(f => typeof f === 'string' && f[0] === '/'); } catch { /* nothing saved yet */ }
      crateAndroid.call('pocketkit.open', { folders });
    };
    document.querySelector('.top .proj').prepend(b);
  }

  // First run on a phone: start with the genre and vibe filters folded, so sounds come first.
  if (matchMedia('(max-width:760px)').matches && !localStorage.getItem('crate-phone')) {
    localStorage.setItem('crate-phone', '1');
    if ($('subtog').getAttribute('aria-expanded') === 'true') $('subtog').click();
  }

  // Android's back: close what is open, then step back to the sounds. False = leave the app.
  const shown = el => el && !el.hidden && getComputedStyle(el).display !== 'none' && el.getClientRects().length > 0;
  window.crateBack = () => {
    if ($('cask')) { $('cask').remove(); return true; }
    const m = [...document.querySelectorAll('.modal.on')].pop();
    if (m) { m.classList.remove('on'); return true; }
    if ([...document.querySelectorAll('[role="menu"],[role="dialog"]')].some(shown)) {
      const n = () => [...document.querySelectorAll('[role="menu"],[role="dialog"]')].filter(shown).length, before = n();
      (document.activeElement || body).dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true, cancelable: true }));
      if (n() < before) return true;
      const x = [...document.querySelectorAll('[role="menu"],[role="dialog"]')].filter(shown).pop();
      const close = x && x.querySelector('.x,[aria-label^="Close"]');
      if (close) { close.click(); return true; }
    }
    if (sketch() && !$('seqed').hidden) { const c = $('seqed').querySelector('[data-sq="close"]'); if (c) { c.click(); return true; } }
    if (sketch() && $('kited') && !$('kited').hidden) { const c = [...$('kited').querySelectorAll('button')].find(b => /^close$/i.test(b.textContent.trim())); if (c) { c.click(); return true; } }
    if (at() === 'sounds' && body.classList.contains('c-pl')) { $('cpl').click(); return true; }
    if (at() !== 'sounds') { go('sounds'); return true; }
    return false;
  };

  // Files: Android asks for this once, in its own settings screen.
  let asked = false;
  async function ask() {
    if ($('cask') || asked || await crateAndroid.call('perm.state')) return;
    asked = true;
    const d = document.createElement('div');
    d.id = 'cask';
    d.setAttribute('role', 'dialog'); d.setAttribute('aria-modal', 'true');
    d.innerHTML = `<div><h3>Let Crate use your files</h3><p>Crate reads your sample folders and saves exports to Music/Crate. Android will open a settings screen: turn on access for Crate, then come back.</p><button class="btn pri" data-y>Continue</button><button class="btn" data-n>Not now</button></div>`;
    body.appendChild(d);
    d.querySelector('[data-n]').onclick = () => d.remove();
    d.querySelector('[data-y]').onclick = async () => {
      const ok = await crateAndroid.call('perm.request');
      d.remove();
      if (!ok) return;
      document.querySelectorAll('.banner .btn.pri').forEach(b => b.click());
      if ($('fd').classList.contains('on')) $('fdgo').click();
    };
  }
  window.addEventListener('crate-denied', () => { if (navigator.userActivation && navigator.userActivation.isActive) { asked = false; ask(); } });
  setTimeout(ask, 900);

  // SD cards and USB drives, next to the folder picker's shortcuts
  new MutationObserver(async () => {
    if ($('fdq').querySelector('[data-vol]') || !$('fdq').children.length) return;
    const vols = await crateAndroid.call('os.volumes');
    if ($('fdq').querySelector('[data-vol]')) return;
    for (const v of vols) {
      const b = document.createElement('button');
      b.className = 'chip'; b.dataset.vol = v.path; b.textContent = v.name;
      b.onclick = async e => {
        e.stopPropagation();
        // iPhone: Apple's own Files picker gives Crate the folder; adding it needs no second tap
        const path = v.pick ? await crateAndroid.call('folder.pick') : v.path;
        if (!path) return;
        $('fdp').value = path; $('fdgo').click();
        if (v.pick) $('fdok').click();
      };
      if (v.pick) { b.classList.add('cpick'); $('fdq').prepend(b); } else $('fdq').appendChild(b);
    }
  }).observe($('fdq'), { childList: true });

  // iPhones don't send the page a right-click when a finger is held down, so do it here.
  if (ios) {
    let t = 0, x = 0, y = 0, fired = false;
    const stop = () => { clearTimeout(t); t = 0; };
    document.addEventListener('pointerdown', e => {
      stop(); fired = false;
      if (e.pointerType !== 'touch' || !e.isPrimary || e.target.closest('input,select,textarea,canvas')) return;
      x = e.clientX; y = e.clientY;
      t = setTimeout(() => { fired = !e.target.dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true, clientX: x, clientY: y, button: 2, view: window })); }, 500);
    }, true);
    document.addEventListener('pointermove', e => { if (t && Math.hypot(e.clientX - x, e.clientY - y) > 10) stop(); }, true);
    for (const n of ['pointerup', 'pointercancel']) document.addEventListener(n, stop, true);
    // lifting the finger after a menu opened must not also press what was under it
    document.addEventListener('click', e => { if (fired) { fired = false; e.preventDefault(); e.stopImmediatePropagation(); } }, true);
  }

  // The page says "Show in Finder"; here the same button shares the file.
  $('ca-daw') && ($('ca-daw').textContent = 'Share');
  const reword = () => document.querySelectorAll('[data-reveal],[data-srcm="reveal"] b,[role="menuitem"]').forEach(el => {
    for (const n of el.childNodes) if (n.nodeType === 3 && n.data.includes('Show in Finder')) n.data = n.data.replace('Show in Finder', el.closest('[data-srcm]') || el.matches('[data-reveal]') ? 'Open in Files' : 'Share…');
  });
  const share = () => document.querySelectorAll('#inspIn .iact button').forEach(b => { if (b.textContent === 'To DAW') b.textContent = 'Share'; });
  new MutationObserver(() => { reword(); share(); }).observe(body, { childList: true, subtree: true });
})();
