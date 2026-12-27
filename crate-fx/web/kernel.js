// Runs the WebAssembly engine. Loaded twice: in the page (printing, previews) and in the audio thread.
function makeKernel(bytes) {
  const x = new WebAssembly.Instance(new WebAssembly.Module(bytes), {}).exports; if (x._initialize) x._initialize(); else if (x.__wasm_call_ctors) x.__wasm_call_ctors();
  const k = { x, cap: x.cap(),
    f32: (which, c, n) => new Float32Array(x.memory.buffer, x.buf(which, c), n),
    get text() { const m = new Uint8Array(x.memory.buffer), a = x.text(); let s = '', i = a; while (m[i]) s += String.fromCharCode(m[i++]); return s; },
    set text(s) { const m = new Uint8Array(x.memory.buffer), a = x.text(); s = s.slice(0, 19000); for (let i = 0; i < s.length; i++) m[a + i] = s.charCodeAt(i) & 127; m[a + s.length] = 0; },
    patch(s) { k.text = s; x.setPatch(); },
    sample(c) { k.clip = c.L; k.peak = 1e-6; for (let i = 0; i < c.L.length; i += 3) k.peak = Math.max(k.peak, Math.abs(c.L[i])); k.f32(0, 0, c.L.length).set(c.L); k.f32(0, 1, c.R.length).set(c.R); x.setSample(c.L.length, c.sr, c.beats); },
    msg(m) { if (m.t === 'patch') k.patch(m.v); else if (m.t === 'sample') k.sample(m.v); else if (m.t === 'beats') x.setSample(m.n, m.sr, m.b); else if (m.t === 'macro') x.setMacro(m.i, m.v); else if (m.t === 'base') x.setBase(m.i, m.v); else if (m.t === 'cmd') x.cmd(m.c, m.a | 0); else if (m.t === 'bpm') k.bpm = m.v;
      if (m.t === 'cmd' && m.c === 1) k.time = 0; if (m.t === 'cmd' && m.c < 2) k.playing = m.c === 1;
    },
    // the modulators are part of the patch and run inside the engine
    run(n) { x.process(n, k.bpm); },
    playing: false, bpm: 140 };
  return k;
}
// the modulator shapes, shared with the page
function makeMods() {
/* ---------- modulators: drawn LFOs, a Performer, random, envelopes and followers that move settings and macros ----------
   In a chain of effects (a sound, a track, a stack layer, a chord part or the Master) they are rendered with the
   effect: every setting is followed 250 times a second. On macros they run live while anything plays. */
const MODT={lfo:['LFO','a curve you draw'],step:['Performer','16 steps, each with its own curve'],rnd:['Random','a new value every step'],env:['Envelope','rise and fall, retriggered'],follow:['Follow the level','loud parts push, quiet parts relax'],drift:['Drift','slow, never the same twice']};
const MODC=['#ff5d73','#5fd3b5','#f5c84b','#6fa8ff','#b48cff','#ff9f59','#7be06b','#ff7bd1'];
const MODD=[['0.0833333','1/32T'],['0.125','1/32'],['0.1666667','1/16T'],['0.25','1/16'],['0.375','1/16 dot'],['0.3333333','1/8T'],['0.5','1/8'],['0.75','1/8 dot'],['0.6666667','1/4T'],['1','1/4'],['1.5','1/4 dot'],['1.3333333','1/2T'],['2','1/2'],['3','1/2 dot'],['4','1 bar'],['8','2 bars'],['16','4 bars'],['32','8 bars'],['64','16 bars']];
// a curve is a list of points [x, y, bend]: bend (−1…1) shapes the line from that point to the next
const segY=(t,c)=>{if(!c)return t;const k=c*9;return (Math.exp(k*t)-1)/(Math.exp(k)-1)};
function ptsY(P,f){let i=0;while(i<P.length-1&&P[i+1][0]<=f)i++;const a=P[i],b=P[i+1];if(!b)return a[1];const w=b[0]-a[0];return w<1e-6?b[1]:a[1]+(b[1]-a[1])*segY((f-a[0])/w,a[2]||0)}
const MODSH={sine:['Sine',[[0,0,.3],[.25,.5,-.3],[.5,1,.3],[.75,.5,-.3],[1,0]]],tri:['Triangle',[[0,0],[.5,1],[1,0]]],up:['Ramp up',[[0,0],[1,1]]],down:['Ramp down',[[0,1],[1,0]]],sq:['Square',[[0,1],[.5,1],[.5,0],[1,0]]],exp:['Pluck',[[0,1,-.55],[1,0]]],swell:['Swell',[[0,0,.55],[1,1]]],hump:['Bounce',[[0,0,-.35],[.5,1,.35],[1,0]]],pump:['Sidechain',[[0,0,-.3],[.6,1],[1,1]]],pulse:['Short pulse',[[0,1],[.25,1],[.25,0],[1,0]]],saws:['Double saw',[[0,1],[.5,0],[.5,1],[1,0]]],stairs:['Stairs',[[0,0],[.25,0],[.25,.33],[.5,.33],[.5,.67],[.75,.67],[.75,1],[1,1]]]};
// the Performer's step curves
const PSH=[['Flat',[[0,1],[1,1]]],['Up',[[0,0],[1,1]]],['Down',[[0,1],[1,0]]],['Slow up',[[0,0,.5],[1,1]]],['Fast up',[[0,0,-.5],[1,1]]],['Pluck',[[0,1,-.5],[1,0]]],['Late fall',[[0,1,.5],[1,0]]],['Triangle',[[0,0],[.5,1],[1,0]]],['Bell',[[0,0,.3],[.25,.5,-.3],[.5,1,.3],[.75,.5,-.3],[1,0]]],['Dip',[[0,1,-.35],[.5,0,.35],[1,1]]],['Gate',[[0,1],[.5,1],[.5,0],[1,0]]],['Short gate',[[0,1],[.2,1],[.2,0],[1,0]]],['Double',[[0,1],[.25,1],[.25,0],[.5,0],[.5,1],[.75,1],[.75,0],[1,0]]],['Double pluck',[[0,1,-.4],[.5,0],[.5,1,-.4],[1,0]]],['Triplet',[[0,1,-.3],[.333,0],[.333,1,-.3],[.667,0],[.667,1,-.3],[1,0]]],['Ratchet',[[0,1],[.25,0],[.25,1],[.5,0],[.5,1],[.75,0],[.75,1],[1,0]]],['Two stairs',[[0,.5],[.5,.5],[.5,1],[1,1]]],['Stairs down',[[0,1],[.33,1],[.33,.66],[.67,.66],[.67,.33],[1,.33]]],['Wobble',[[0,0,.3],[.125,.5,-.3],[.25,1,.3],[.375,.5,-.3],[.5,0,.3],[.625,.5,-.3],[.75,1,.3],[.875,.5,-.3],[1,0]]],['Off',[[0,0],[1,0]]]];
const pq=(s,a=1,f=0)=>[s,a,f],PROW=(t,am)=>[...Array(16)].map((_,i)=>pq(typeof t==='function'?t(i):t[i%t.length],am?typeof am==='function'?am(i):am[i%am.length]:1));
const PFILL={'All flat':()=>PROW([0]),'All up':()=>PROW([1]),'All down':()=>PROW([2]),'All plucks':()=>PROW([5]),'All gates':()=>PROW([10]),'Rising levels':()=>PROW([0],i=>(i+1)/16),'Falling levels':()=>PROW([0],i=>1-i/16),'Accents':()=>PROW([5],[1,.4,.6,.4]),'Random levels':()=>PROW([0],()=>+Math.random().toFixed(2)),'Random curves':()=>PROW(()=>Math.random()*19|0,()=>+(.4+Math.random()*.6).toFixed(2)),'Clear':()=>PROW([19])};
const pst=v=>Array.isArray(v)?v:[0,+v||0,0];
function modNew(ty){return {u:'q'+Math.random().toString(36).slice(2,8),ty,on:1,sync:1,div:ty==='lfo'?'2':ty==='step'?'0.25':ty==='rnd'?'0.5':'4',rate:1,sh:'sine',pts:null,dir:'f',mode:'t',rise:0,del:0,rt:'0',gx:8,gy:4,snap:1,ph:0,uni:0,inv:0,sm:ty==='follow'?.25:ty==='rnd'?.1:0,seed:1+(Math.random()*98|0),st:PROW([5],[1,.5,.7,.5]),st2:PROW([1]),xf:0,ls:0,le:16,sw:0,br:5,a:.05,h:0,d:.5,cv:.5,att:.01,rel:.15,gn:1,tg:[]}}
const h01=(s,i)=>{let x=Math.imul(s*374761393+i*668265263|0,1274126177);x^=x>>>13;x=Math.imul(x,1103515245)^x>>>16;return (x>>>0)/4294967296};
const lfoPts=o=>o.pts||(MODSH[o.sh]||MODSH.sine)[1];
const stepY=(q,f)=>{q=pst(q);const v=ptsY(PSH[q[0]]?PSH[q[0]][1]:PSH[0][1],q[2]?1-f:f);return v*q[1]};
// the modulator's raw level at a moment: 0…1. sec = seconds, fol = level of the sound (0…1), tot = the sound's length in seconds
function modRaw(o,sec,bpm,fol,tot){let beat=sec*bpm/60;const rt=+o.rt||0;if(rt)beat=((beat%rt)+rt)%rt;const per=o.sync!==0?(+o.div||4):Math.max(.02,1/(+o.rate||1))*bpm/60,p0=beat/per;
 switch(o.ty){
  case 'lfo':{let p=p0+(o.ph||0);if(o.mode==='e')p=Math.min(p,1-1e-9);let i=Math.floor(p),f=p-i;if(o.dir==='r'||(o.dir==='p'&&(i&1)))f=1-f;if(!o.pts&&(o.sh||'sine')==='sine')return .5-.5*Math.cos(f*2*Math.PI);return ptsY(lfoPts(o),Math.min(1-1e-9,f))}
  case 'step':{const a=Math.max(0,Math.min(15,o.ls|0)),n=Math.max(1,(o.le==null?16:o.le)-a);let p=p0+(o.ph||0)*n,i=Math.floor(p),f=p-i;if(o.sw){const P=Math.floor(p/2),q=p-2*P,b=1+o.sw*.6;if(q<b){i=2*P;f=q/b}else{i=2*P+1;f=(q-b)/(2-b)}}const k=a+((i%n)+n)%n,x=o.xf||0,va=stepY(o.st[k],f);return x&&o.st2?va*(1-x)+stepY(o.st2[k],f)*x:va}
  case 'rnd':{const i=Math.floor(p0);return h01(o.seed|0,i)}
  case 'drift':{const i=Math.floor(p0),f=p0-i,a=h01(o.seed|0,i),b=h01(o.seed|0,i+1),k=.5-.5*Math.cos(f*Math.PI);return a+(b-a)*k}
  case 'env':{if(o.div==='0'&&tot){const x=sec/tot,s=(+o.a+ +o.h+ +o.d)||1,a=Math.max(.001,o.a/s),h=a+o.h/s;return x<a?x/a:x<h?1:Math.max(0,1-(x-h)/Math.max(.001,1-h))**(1+3*(o.cv??.5))}
   const t=(((p0%1)+1)%1)*per*60/bpm;if(t<o.a)return o.a?t/o.a:1;if(t<o.a+o.h)return 1;return Math.max(0,1-(t-o.a-o.h)/Math.max(.01,o.d))**(1+3*(o.cv??.5))}
  case 'follow':return Math.min(1,(fol||0)*(o.gn||1))}
 return 0}
const modUni=o=>o.uni||o.ty==='env'||o.ty==='follow';
const modOut=(o,v)=>{if(o.inv)v=1-v;return modUni(o)?v:v*2-1};
// delay, then a fade in
const modFade=(o,sec,bpm)=>{if(!o.del&&!o.rise)return 1;const rt=+o.rt||0;let t=sec;if(rt){const r=rt*60/bpm;t=((t%r)+r)%r}t-=o.del||0;return t<0?0:o.rise?Math.min(1,t/o.rise):1};
/* presets for modulators */
const X8=s=>[...s].map(c=>c==='x'?pq(5):c==='X'?pq(0):c==='g'?pq(10):c==='u'?pq(1):c==='d'?pq(2):c==='r'?pq(15):c==='t'?pq(14):c==='w'?pq(18):c==='b'?pq(8):c==='h'?pq(5,.5):c==='s'?pq(3):pq(19));
const MODPR={lfo:{'Wobble 1/8':{sh:'sine',div:'0.5'},'Wobble 1/4 triplet':{sh:'sine',div:'0.6666667'},'Slow sweep':{sh:'sine',div:'16'},'Sidechain pump':{sh:'pump',div:'1'},'Hard pump':{pts:[[0,0],[.12,0,-.2],[.55,1],[1,1]],div:'1'},'Half-time pump':{sh:'pump',div:'2'},'Gated 1/16':{sh:'sq',div:'0.25'},'Pluck filter':{sh:'exp',div:'0.5'},'Reverse suck':{sh:'swell',div:'1'},'Dubstep talk':{pts:[[0,0,-.4],[.25,1,.4],[.5,.15,-.3],[.72,.8,.5],[1,0]],div:'2'},'Growl 3+3+2':{pts:[[0,1,-.4],[.375,0],[.375,1,-.4],[.75,0],[.75,1,-.4],[1,0]],div:'2'},'Accelerate':{pts:[[0,1],[.4,0],[.4,1],[.65,0],[.65,1],[.8,0],[.8,1],[.9,0],[.9,1],[1,0]],div:'4'},'Slow down':{pts:[[0,1],[.1,0],[.1,1],[.2,0],[.2,1],[.35,0],[.35,1],[.6,0],[.6,1],[1,0]],div:'4'},'Staircase':{sh:'stairs',div:'4'},'Neuro stab':{pts:[[0,1,-.6],[.18,.1],[.25,.7,-.5],[.5,0],[.5,.9,-.6],[.62,.2],[.75,.5,-.3],[1,0]],div:'2'},'Heartbeat':{pts:[[0,1,-.7],[.2,0],[.25,.6,-.7],[.5,0],[1,0]],div:'2'},'One-time riser':{sh:'up',mode:'e',div:'16',uni:1},'One-time fall':{sh:'exp',mode:'e',div:'4',uni:1},'Vibrato (free)':{sh:'sine',sync:0,rate:5.5,rise:.5},'Delayed vibrato':{sh:'sine',sync:0,rate:6,del:.4,rise:.8},'Ping-pong ramp':{sh:'up',dir:'p',div:'2'},'Tremble':{sh:'tri',sync:0,rate:14}},
 step:{'Straight plucks':{st:X8('xhxhxhxhxhxhxhxh'),div:'0.25'},'Four on the floor':{st:X8('x---x---x---x---'),div:'0.25'},'Offbeats':{st:X8('--x---x---x---x-'),div:'0.25'},'3-3-2':{st:X8('x--x--x-x--x--x-'),div:'0.25'},'Trance gate':{st:X8('gg-gg-g-gg-gg-gg'),div:'0.25'},'Roll at the end':{st:X8('x-x-x-x-x-x-ttrr'),div:'0.25'},'Reese movement':{st:X8('bbwbdbwwbbwuddrr'),div:'0.5'},'Neuro bass 1':{st:X8('xx-uxd-wx-dxrrut'),div:'0.25'},'Neuro bass 2':{st:X8('uw-dxxr-uuw-dtx-'),div:'0.25',sm:.05},'Jump-up':{st:X8('X--uX--uX-X-wwww'),div:'0.25'},'Half-time growl':{st:X8('w---u-d-r---b-t-'),div:'0.5'},'Talking filter':{st:X8('bdubwbdubwtbudbr'),div:'0.5'},'Riddim':{st:X8('ttttttttttttrrrr'),div:'0.5'},'Rising row':{st:PROW([1],i=>(i+1)/16),div:'0.25'},'Falling plucks':{st:PROW([5],i=>1-i/18),div:'0.25'},'Swung hats':{st:X8('xhxhxhxhxhxhxhxh'),div:'0.25',sw:.35},'Two halves':{st:X8('uuuudddduuuudddd'),st2:X8('xxxxxxxxrrrrrrrr'),xf:.5,div:'0.25'},'Seven steps':{st:X8('xhuxhdt---------'),le:7,div:'0.25'},'Five over four':{st:X8('x-u-r-----------'),le:5,div:'0.25'},'Slow swells':{st:X8('ssdssdbbssdssdbb'),div:'2'}},
 rnd:{'Sample & hold 1/16':{div:'0.25',sm:0},'Soft 1/8':{div:'0.5',sm:.3},'Once a bar':{div:'4',sm:.05},'Jittery':{div:'0.125',sm:.05},'Lazy':{div:'2',sm:.6}},
 env:{'Pluck each beat':{div:'1',a:.002,h:0,d:.25,cv:.7},'Pluck each 1/8':{div:'0.5',a:.002,h:0,d:.12,cv:.7},'Bar swell':{div:'4',a:1.4,h:0,d:.3},'Open over the sound':{div:'0',a:4,h:0,d:.01},'Close over the sound':{div:'0',a:.01,h:0,d:4,cv:.2},'Hold then drop':{div:'4',a:.01,h:.9,d:.4}},
 follow:{'Tight':{att:.002,rel:.06,gn:1.5},'Smooth':{att:.02,rel:.35,gn:1.2},'Slow breath':{att:.15,rel:1.2,gn:1.4},'Duck':{att:.004,rel:.22,gn:1.4,inv:1}},
 drift:{'Tape':{div:'2'},'Slow weather':{div:'16'},'Nervous':{div:'0.5'}}};
const MODPK=['div','rate','sync','sh','pts','dir','mode','rise','del','rt','ph','uni','inv','sm','st','st2','xf','ls','le','sw','a','h','d','cv','att','rel','gn'];
function modPreset(o,p){const n=modNew(o.ty);for(const k of MODPK)o[k]=JSON.parse(JSON.stringify(k in p?p[k]:n[k]??null))}

/* a modulator as one line of a patch, the same line the plug-in and the engine read:
   kind, then what it moves (D0+.4 a setting, m2-.3 a macro), then its settings, points in ( ), the Performer's rows in [ ] and { } */
const TYS=['lfo','step','rnd','env','follow','drift'],SHS=Object.keys(MODSH),n4=v=>String(+(+v||0).toFixed(4)),c36=n=>n.toString(36);
function modText(o,tok){const d=modNew(o.ty),w=[TYS.indexOf(o.ty)];for(const t of o.tg||[]){const k=tok(t);if(k)w.push(k+(t.amt<0?'':'+')+n4(t.amt))}const put=(l,k,z)=>{const v=o[k]??d[k];if((k in d?d[k]:z)!==v)w.push(l+n4(v))};
 if(!o.on)w.push('o0');if(o.sync===0)w.push('f'+n4(o.rate||1));const dv=MODD.findIndex(x=>x[0]===String(o.div)),d0=MODD.findIndex(x=>x[0]===d.div);if(dv>=0&&dv!==d0)w.push('v'+dv);const T=o.ty;
 if(T==='lfo'){const k=o.pts?SHS.length:Math.max(0,SHS.indexOf(o.sh));if(k)w.push('s'+k);if(o.dir==='r')w.push('r1');if(o.dir==='p')w.push('r2');if(o.mode==='e')w.push('e1');put('y','gx');put('j','gy');put('l','snap');if(o.pts)w.push('('+o.pts.slice(0,48).map(p=>p.map(n4).join(',')).join('/')+')')}
 if(T==='lfo'||T==='step'){put('p','ph');put('i','rise');put('w','del');if(+o.rt)w.push('t'+ +o.rt)}
 if(T==='step'){put('b','ls');put('c','le');put('g','sw');put('x','xf');const row=R=>R.map(pst).map(q=>{const v=Math.round(Math.max(0,Math.min(1,q[1]))*1000);return c36(q[0])+c36(v/36|0)+c36(v%36)+(q[2]?1:0)}).join('');if(row(o.st)!==row(d.st))w.push('['+row(o.st)+']');if(row(o.st2)!==row(d.st2))w.push('{'+row(o.st2)+'}')}
 if(T==='rnd'||T==='drift')w.push('z'+(o.seed|0));if(T==='env'){put('a','a');put('h','h');put('d','d');put('q','cv')}if(T==='follow'){put('a','att');put('d','rel');put('g','gn')}if(o.uni)w.push('u1');if(o.inv)w.push('n1');put('k','sm');return w.join(' ')}
function modRead(t,unt){const W=t.trim().split(/ +/),o=modNew(TYS[+W[0]]||'lfo'),F=o.ty==='follow',M1={a:F?'att':'a',d:F?'rel':'d',g:F?'gn':'sw',h:'h',q:'cv',p:'ph',i:'rise',w:'del',b:'ls',c:'le',x:'xf',y:'gx',j:'gy',l:'snap',k:'sm',z:'seed',u:'uni',n:'inv'};for(const x of W.slice(1)){const c=x[0],v=+x.slice(1);if(c==='('){o.pts=x.slice(1,-1).split('/').map(p=>p.split(',').map(Number));o.sh='custom'}else if(c==='['||c==='{'){const R=[];for(let i=1;i+4<=x.length&&R.length<16;i+=4)R.push([parseInt(x[i],36),(parseInt(x[i+1],36)*36+parseInt(x[i+2],36))/1000,+x[i+3]]);while(R.length<16)R.push([19,1,0]);o[c==='['?'st':'st2']=R}else if(c==='o')o.on=v;else if(c==='f'){o.sync=0;o.rate=v}else if(c==='v')o.div=(MODD[v]||MODD[13])[0];else if(c==='s')o.sh=SHS[v]||'sine';else if(c==='r')o.dir=['f','r','p'][v]||'f';else if(c==='e')o.mode=v?'e':'t';else if(c==='t')o.rt=String(v);else if(M1[c])o[M1[c]]=v;else{const q=/^(m\d|\$?[A-Z][0-9a-f])([-+].*)$/.exec(x),g=q&&unt(q[1]);if(g)o.tg.push({...g,amt:+q[2]})}}return o}

return {modText,modRead,TYS,SHS,MODT,MODC,MODD,segY,ptsY,MODSH,PSH,PROW,PFILL,pst,modNew,lfoPts,stepY,modRaw,modUni,modOut,modFade,MODPR,MODPK,modPreset};
}
if (typeof registerProcessor !== 'undefined') registerProcessor('crate-bass', class extends AudioWorkletProcessor {
  constructor(o) { super(); this.k = makeKernel(o.processorOptions.bytes); this.k.x.prepare(sampleRate); this.n = 0; this.port.onmessage = e => this.k.msg(e.data); }
  process(_, out) { const o = out[0], n = o[0].length; this.k.run(n, sampleRate); o[0].set(this.k.f32(2, 0, n)); if (o[1]) o[1].set(this.k.f32(2, 1, n)); if (++this.n % 8 === 0) this.port.postMessage([this.k.x.phase(), this.k.x.beatNow(), this.k.x.peak()]); return true; }
});
