// The presets for each single effect: Crate's own, turned into Crate FX settings, and some for the effects only Crate FX has.
//   node import-fx-presets.js > ../engine/fx_presets.h
const fs=require('fs'),path=require('path');const src=fs.readFileSync(path.join(__dirname,'import-crate-chains.js'),'utf8');
const cut=src.slice(src.indexOf('const DV='),src.indexOf('const out=[]')),pre=src.slice(src.indexOf('cl=('),src.indexOf('const DV=')).replace(/^/,'const ');   // the same conversion the chains use
const conv=new Function(pre.replace(/const cl=/,'const cl=')+cut+';return conv')();
const P=JSON.parse(fs.readFileSync(path.join(__dirname,'crate-fx-presets.json'),'utf8')),K=[...'SDNCFBOPRWATLEVI'].concat([...'EQCLGHFPTVSRNWYU'].map(c=>'$'+c)),out=K.map(()=>[]);
const add=(m,n,v)=>{if(!out[m].some(x=>x[0]===n||x[1]===v))out[m].push([n,v])},clean=n=>n.replace(/[^\x20-\x7e]/g,'').slice(0,23);
for(const t in P)for(const n in P[t]){const m=P[t][n];if(t==='tapestop'||t==='reverse')continue;const q=conv('x',[m],-1);if(!q)continue;const [,o,v]=/;o ([^;]*);v ([^"]*)"/.exec(q),k=K.indexOf(o);if(k<0)throw new Error(t+' '+n+' '+o);add(k,clean(t==='ring'?'Ring: '+n:n),v.split(' ').filter(Boolean).map(x=>x.replace(o,'')).join(' '));if(t==='filter')add(14,clean(n),v.split(' ').filter(Boolean).map(x=>x.replace(o,'')).join(' '))}
// effects Crate has no presets for, and a few more
const own={S:{'Dusty 12-bit':'0=.72 1=.6 2=.4','Telephone':'0=.35 1=.35 2=.8','Broken DAC':'0=.2 1=.15 2=1','Half on':'0=.45 1=.3 3=.45'},
N:{'Slow peak':'0=.45 1=.35 2=.5','Deep notch':'0=.5 1=.6 2=.75','Low growl':'0=.3 1=.5 2=.6','High shimmer':'0=.72 1=.3 2=.35','Still notch':'0=.5 1=0 2=.6','Vocal cut':'0=.58 1=.25 2=.85'},
C:{'Metal pipe':'0=.45 1=.75 2=.1 3=.5','Tuned drone':'0=.25 1=.9 2=0 3=.45','Robot throat':'0=.35 1=.7 2=.5 3=.6','Short slap':'0=.1 1=.35 2=0 3=.35','Jet comb':'0=.55 1=.6 2=.8 3=.5','Glass':'0=.8 1=.8 2=.15 3=.35'},
F:{'Wobble':'0=.45 1=.45 2=0 3=.85','Reverse wobble':'0=.7 1=.4 2=0 3=.15','Telephone band':'0=.62 1=.35 2=.5 3=.5'},
B:{'Slow drift':'0=.6 1=.2 2=.3 3=.5','Up and away':'0=.68 1=.7 2=.2 3=.45','Down the drain':'0=.32 1=.7 2=.2 3=.45','Barber pole':'0=.56 1=.55 2=1 3=.5','Alien':'0=.8 1=.3 2=.5 3=.6','Widen':'0=.53 1=0 2=1 3=.35'},
O:{'Glue it':'0=.25 1=.5 2=.5 3=.5','Bright crush':'0=.6 1=.3 2=.4 3=.75','Heavy body':'0=.6 1=.35 2=.75 3=.45'},
P:{'Boom':'0=.55 1=.55 2=.6 3=0','Clipped knock':'0=.75 1=.4 2=.25 3=.6','Sub thump':'0=.5 1=.35 2=.9 3=.1'},
R:{'Gated 80s':'0=.55 1=.55 2=.9 3=.45','Tiny room':'0=.12 1=.1 2=0 3=.3'},
W:{'Mono bass':'0=0 1=.5 2=.6 3=.5','Wide top':'0=.3 1=.75 2=.45 3=.5','Fat detune':'0=.7 1=.6 2=.3 3=.45','Full mono':'0=0 1=0 2=1 3=.5','Huge':'0=.55 1=1 2=.35 3=.42','Just a touch':'0=.12 1=.58 2=.4 3=.5'},
T:{'32nds':'0=.45 1=1 2=.1 3=0','Ping-pong':'0=.2 1=.9 2=.25 3=1','Side to side':'0=.06 1=.5 2=.6 3=.8'},
L:{'Eighth repeat':'0=.4 1=0 2=0','Sixteenth repeat':'0=.6 1=0 2=0','Buzz roll':'0=.95 1=0 2=0','Quarter repeat':'0=.2 1=0 2=0','Tape stop':'0=0 1=.8 2=0','Half stop':'0=0 1=.4 2=0','Repeat and scatter':'0=.6 1=0 2=.4'},
E:{'Dark dub':'0=.45 1=.65 2=.35 3=.35','Bright taps':'0=.7 1=.5 2=.95 3=.3'},
'$E':{'More low':'0=.68 1=.5 2=.5','Phone':'0=.05 1=.75 2=.1 3=.5','Mid push':'0=.5 1=.68 2=.5 3=.45'},
'$C':{'Slow and smooth':'0=.6 1=.25 2=.7 3=.75 4=.2 5=1','Parallel':'0=.35 1=.7 2=.1 3=.35 4=.35 5=.45'},
'$G':{'Chop the tail':'0=.6 1=1 2=.05 3=.05 4=.1','Slow open':'0=.45 1=.9 2=.8 3=.3 4=.6'},
'$S':{'Climbing':'0=.4 1=.6 2=.8 3=1','Always':'0=.4 1=1 2=0 3=1'},
'$R':{'Eighths':'0=.125 1=1','Quarters':'0=.375 1=1','Halves':'0=.625 1=1','Whole bar':'0=.875 1=1','Half and half':'0=.375 1=.5'},
'$Y':{'Slow vowels':'0=.121 1=.083 2=.417 3=.6 4=.1 5=.5 6=.8','Deep voice':'0=.259 1=.583 2=.25 3=.6 4=.1 5=.2 6=.9','Fast chatter':'0=.5 1=.25 2=.75 3=.5 4=.9 5=.6 6=.8'},
'$V':{'Just crackle':'0=.7 1=0 2=.1 3=1','Bent tape':'0=.05 1=.9 2=.5 3=1'},
'$H':{'Slow and wide':'0=.6 1=.6 2=1 3=.45'},'$T':{'Fast flutter':'0=.5 1=.5 2=.1 3=0 4=.2','Random chop':'0=.43 1=.9 2=.9 3=0 4=.1'},'$W':{'Auto wah':'0=.3 1=.05 2=.35 3=.55 4=.5 5=.1 6=.2 7=.95 8=1'}};
for(const k in own)for(const n in own[k])add(K.indexOf(k),n,own[k][n]);out.forEach((l,m)=>{if(l.length<5)console.error('only '+l.length+' for '+K[m])});
const n=out.reduce((a,l)=>a+l.length,0);console.error(n+' presets');
console.log(`// Made by scripts/import-fx-presets.js. Don't edit by hand.
struct FxPreset { uint8_t mod; const char* name; const char* text; };   // text: setting=value, the rest stay at their defaults
constexpr int NFXP = ${n};
inline const FxPreset& fxPreset(int i) { static const FxPreset t[NFXP] = {
${out.map((l,m)=>l.map(([a,b])=>`    { ${m}, ${JSON.stringify(a)}, ${JSON.stringify(b)} },`).join('\n')).join('\n')}
}; return t[i]; }
constexpr int fxFirst(int m) { constexpr int f[] = { ${out.map((l,m)=>out.slice(0,m).reduce((a,x)=>a+x.length,0)).join(', ')}, ${n} }; return f[m]; }`);
