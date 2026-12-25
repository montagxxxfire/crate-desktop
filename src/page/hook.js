// Pasted by src/main/extras.js inside the page's own script just before it starts,
// because everything below is private to that script. Desktop features (extras.js
// beside this file) reach the page only through window.__crateApp, so app/crate.html
// stays exactly as it was imported.
window.__crateApp = {
  get app() { return APP; }, get home() { return HOME; }, get fs() { return D.fs; }, S, LIB, byId, COL,
  ktoSemis, fxActive, playBuf, wavF, preview, stopPreview: () => stopPreview(), playing: () => cur && cur.id,
  toast: m => toast(m), toastAct: (m, l, f) => toastAct(m, l, f), show: id => showInBrowser(id), toSampler: s => toSampler(s),
  scan: dir => scanFolder(dir), save: () => save(), label: s => kindL(s),
  // the page's own search, without touching what its window shows
  search(q, n) {
    const keep = {}, like = LIKE, qc = QC;
    for (const [k, v] of Object.entries({ q, src: 'all', srcDir: '', inst: 'All', sub: 'All', genre: 'All', type: 'all', kf: 'Any', fav: false, unused: false, vibes: [], tags: [], bmin: 0, bmax: 999, sort: q ? 'match' : 'taste', sortDir: 'asc' })) { keep[k] = S[k]; S[k] = v; }
    LIKE = null; QC = { q: null };
    try { const all = filtered(); return { total: all.length, items: all.slice(0, n) }; }
    finally { Object.assign(S, keep); LIKE = like; QC = qc; }
  },
  // sounds opened from Finder or Explorer; they stay until Crate closes
  add(files) {
    const id = 'o:opened';
    if (!SRC.some(x => x.id === id)) SRC.push({ id, name: 'Opened files' });
    const ids = files.filter(p => AUD.test(p)).map(p => { if (!byId.has('u:' + p)) addUser({ path: p, rel: 'Opened files/' + p.split(/[\\/]/).pop() }, id); return 'u:' + p; });
    if (ids.length) { S.src = (byId.get(ids[0]) || {}).src || id; S.q = ''; document.getElementById('q').value = ''; }
    refresh(); analyzer();
    return ids;
  },
  async addFolder(p) { if (!S.folders.includes(p)) { S.folders.push(p); save(); } S.src = 'd:' + p; await scanFolder(p); }
};
