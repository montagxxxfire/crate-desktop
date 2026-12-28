'use strict';
// Adds "Crate's plug-ins" (PocketKit, Crate FX, Solstice, Gunfinger and Crate Bridge, which
// ship inside Crate.app) to the page's Preferences → Plugins section, with Install /
// Update / Remove buttons. The page itself is never edited: this watches the
// Preferences body (#prefb) and appends the block whenever the page draws
// the Plugins section, so it survives page updates.
const { ipcRenderer } = require('electron');

const ID = 'crate-own-plugins';
let busy = null;        // id of the plug-in being installed/removed
let note = {};          // id -> { text, err }

const esc = (s) => String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

function onPlugins() {
  const on = document.querySelector('#prefnav button.on');
  return on && on.dataset.ps === 'plug';
}

function rowHTML(p, supported) {
  const label = { missing: 'Not installed', installed: 'Installed', different: 'A different version is installed' }[p.state];
  let buttons = '';
  if (!supported) buttons = '';
  else if (!p.available) buttons = '<small>Not included in this copy of Crate</small>';
  else if (busy === p.id) buttons = '<button class="btn sm" disabled>Working…</button>';
  else {
    const main = p.state === 'missing' ? 'Install' : p.state === 'different' ? 'Update' : 'Reinstall';
    buttons = `<button class="btn sm${p.state === 'installed' ? '' : ' on'}" data-cop="install" data-id="${p.id}">${main}</button>`;
    if (p.state !== 'missing') buttons += ` <button class="btn sm" data-cop="reveal" data-id="${p.id}">Show in Finder</button> <button class="btn sm" data-cop="remove" data-id="${p.id}">Remove</button>`;
  }
  const n = note[p.id];
  const dot = { missing: '#8a8499', installed: '#7fe0a8', different: '#ffc46b' }[p.state];
  return `<div class="cop-row" style="padding:10px 12px;margin:8px 0;border-radius:10px;background:var(--pn2,#ffffff0a)">
    <div style="display:flex;align-items:baseline;gap:8px;flex-wrap:wrap"><b style="font-size:14px">${esc(p.name)}</b>
      ${supported ? `<small style="display:inline-flex;align-items:center;gap:5px;opacity:.85"><i style="width:7px;height:7px;border-radius:50%;background:${dot};display:inline-block"></i>${esc(label)}</small>` : ''}
      <small style="opacity:.55;margin-left:auto">VST3 + AU</small></div>
    <p class="hint" style="margin:3px 0 0">${esc(p.about)}</p>
    ${n ? `<p class="hint" style="margin:6px 0 0;color:${n.err ? '#ff8a8a' : '#7fe0a8'}">${esc(n.text)}</p>` : ''}
    ${buttons ? `<div style="display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin-top:8px">${buttons}</div>` : ''}</div>`;
}

async function render(box) {
  const st = await ipcRenderer.invoke('plugins:status');
  if (!st || !onPlugins()) return;
  let el = document.getElementById(ID);
  if (!el) {
    if (!box.isConnected) return;
    el = document.createElement('div');
    el.id = ID;
    el.style.marginBottom = '18px';
    box.prepend(el);
  }
  el.innerHTML = `<h4>Crate’s plug-ins</h4>
    <p class="hint">These come with Crate. Install puts them in your plug-in folders so Live, Logic and other DAWs can load them. Close your DAW before updating one.</p>
    ${st.supported ? '' : '<p class="hint">Crate installs its plug-ins on the Mac.</p>'}
    ${st.plugins.map(p => rowHTML(p, st.supported)).join('')}`;
}

let pending = false;
function check() {
  if (pending) return;
  pending = true;
  queueMicrotask(() => {
    pending = false;
    const box = document.getElementById('prefb');
    if (box && onPlugins() && !document.getElementById(ID)) render(box);
  });
}

async function act(op, id) {
  if (op === 'reveal') { ipcRenderer.invoke('plugins:reveal', id); return; }
  busy = id; note[id] = null;
  await render(document.getElementById('prefb'));
  const r = await ipcRenderer.invoke(op === 'install' ? 'plugins:install' : 'plugins:remove', id);
  busy = null;
  if (r && r.ok) note[id] = { text: op === 'install' ? `Installed. ${r.after}` : 'Removed.' };
  else if (r && !r.cancelled) note[id] = { text: r.error || 'Something went wrong.', err: true };
  await render(document.getElementById('prefb'));
}

window.addEventListener('DOMContentLoaded', () => {
  new MutationObserver(check).observe(document.body, { childList: true, subtree: true, attributes: true, attributeFilter: ['class'] });
  document.addEventListener('click', (e) => {
    const b = e.target.closest && e.target.closest(`#${ID} [data-cop]`);
    if (b && !busy) act(b.dataset.cop, b.dataset.id);
  });
});
