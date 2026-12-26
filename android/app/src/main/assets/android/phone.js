'use strict';
// Phone layout for the Crate page: a bottom bar to move between sounds, a
// sound's details, the tools and the sketchpad, plus Android's back button and
// file permission. It only presses the page's own buttons and calls its own
// functions, so a new page drops in without edits here.
(() => {
  document.getElementById('cveil')?.remove();
  const ios = window.CratePlatform === 'ios';
  document.documentElement.classList.toggle('ios', ios);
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
