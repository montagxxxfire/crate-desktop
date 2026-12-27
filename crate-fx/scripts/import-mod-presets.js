// The modulators' curves and presets, from web/kernel.js, for the engine.   node import-mod-presets.js > ../engine/mod_data.h
const fs=require('fs'),path=require('path');const src=fs.readFileSync(path.join(__dirname,'../web/kernel.js'),'utf8');const K=new Function(src+';return makeMods()')();
const f=v=>{const t=String(+(+v).toFixed(4));return (t.includes('.')?t:t+'.')+'f'},curves=L=>{let at=[0],P=[];for(const c of L){for(const p of c)P.push(`{${f(p[0])},${f(p[1])},${f(p[2]||0)}}`);at.push(P.length)}return[at,P]};
const [sa,sp]=curves(K.SHS.map(k=>K.MODSH[k][1])),[pa,pp]=curves(K.PSH.map(p=>p[1]));
let pr=[],first=[0];for(const ty of K.TYS){for(const n in K.MODPR[ty]){const o=K.modNew(ty);K.modPreset(o,K.MODPR[ty][n]);if(o.div==='0')continue;o.tg=[];pr.push(`    { ${JSON.stringify(n)}, ${JSON.stringify(K.modText(o,()=>''))} },`)}first.push(pr.length)}
console.log(`// Made by scripts/import-mod-presets.js. Don't edit by hand.
struct Pt { float x, y, c; };
constexpr int NSH = ${K.SHS.length}, NPSH = ${K.PSH.length}, NMDIV = ${K.MODD.length}, NMODP = ${pr.length};
inline const Pt* shapePts(int k, int& n) { static const Pt p[] = { ${sp.join(', ')} }; static const uint8_t a[] = { ${sa.join(', ')} }; n = a[k + 1] - a[k]; return p + a[k]; }
inline const Pt* stepPts(int k, int& n) { static const Pt p[] = { ${pp.join(', ')} }; static const uint8_t a[] = { ${pa.join(', ')} }; n = a[k + 1] - a[k]; return p + a[k]; }
inline const char* shapeName(int k) { static const char* n[] = { ${K.SHS.map(k=>JSON.stringify(K.MODSH[k][0])).join(', ')}, "Drawn" }; return n[k]; }
inline const char* stepName(int k) { static const char* n[] = { ${K.PSH.map(p=>JSON.stringify(p[0])).join(', ')} }; return n[k]; }
inline float modDiv(int k) { static const float d[] = { ${K.MODD.map(d=>{const v=[1/12,1/6,1/3,2/3,4/3].find(q=>Math.abs(q-d[0])<1e-5)??+d[0];return v.toFixed(9)+'f'}).join(', ')} }; return d[k]; }
inline const char* modDivName(int k) { static const char* n[] = { ${K.MODD.map(d=>JSON.stringify(d[1])).join(', ')} }; return n[k]; }
struct ModPreset { const char *name, *text; };
inline const ModPreset& modPreset(int i) { static const ModPreset t[NMODP] = {
${pr.join('\n')}
}; return t[i]; }
constexpr int modPresetFirst(int ty) { constexpr int f[] = { ${first.join(', ')} }; return f[ty]; }`);
