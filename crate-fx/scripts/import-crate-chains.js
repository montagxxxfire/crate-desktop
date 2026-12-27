// Turns every effect chain in Crate into a Crate FX patch.
//   node import-crate-chains.js chains.json > engine/crate_chains.h
// chains.json is { rows: [[group, [names], macroSet]], p: { name: { chain: [{ t, ... }] } } }, read out of a running Crate.
const d=JSON.parse(require('fs').readFileSync(process.argv[2],'utf8')),cl=(v,a=0,b=1)=>Math.min(b,Math.max(a,v)),l2=Math.log2;
const cut=v=>40*2**(v*l2(18000/40)),myCut=h=>cl(l2(h/30)/9.3),modV=h=>cl(l2(h/20)/6.644),eqF=h=>cl(l2(h/20)/9.9658),near=(L,x)=>{let k=0;L.forEach((v,i)=>{if(Math.abs(l2(v/x))<Math.abs(l2(L[k]/x)))k=i});return k};
const DV=[8,4,3,2,1,.75,.5,1/3,.25,1/6,.125],div=b=>(near(DV,b)+.5)/11,SY=[64,32,16,8,4,3,2,1.5,1,.75,2/3,.5,.375,1/3,.25,1/6,.125],HZ=[.05,.1,.2,.35,.6,1,1.6,2.5,4,6,9,14];
const rate=m=>(+(m.sy||0)?near(SY,+m.sy)+.5:17.5+near(HZ,m.rate||.5))/29,pk=(i,n)=>(i+.5)/n,shp=w=>pk({sine:0,triangle:0,sawtooth:2,square:3}[w||'sine'],5);
const GP={'x.x.x.x.x.x.x.x.':1,'xxx.xx.xxx.xx.x.':4,'x..x..x.x..x..x.':5,'xx.xx.x.xx.xx.x.':6,'x.xxx.x.x.xxx.xx':7};let lost=[];
function conv(name,chain,row){const v={},on=[];const has=k=>on.includes(k),use=(k,...p)=>{if(has(k)){lost.push(name+': second '+k);return}on.push(k);p.forEach((x,j)=>{if(x!=null&&!Number.isNaN(x))v[k+(j<10?j:'abcdef'[j-10])]=x})};
 for(const m of chain){const t=m.t;if(m.on===0||m.on===false)continue;
  if(t==='filter')use(has('F')?'V':'F',myCut(cut(m.fc)),cl((1.5-1/Math.max(.7,m.fq||1.5))/1.43,0,.92),{lp:0,bp:.5,hp:1}[m.ty],.5);
  else if(t==='eq')use('$E',cl(.5+m.lo/30),cl(.5+m.mid/30),cl(.5+m.hi/30),.49);
  else if(t==='drive')use('D',cl(m.amt*.72+(m.sh==='fuzz'?.12:0)),{soft:0,tube:0,hard:1/3,fuzz:.2,fold:2/3,sine:1,rect:.5}[m.sh||'soft'],cl((myCut(1500+(m.tone??.6)*16000)-.45)/.55),m.mix??1);
  else if(t==='pd')use('A',m.amt,({self:0,sine:1,saw:2,sq:3}[m.mode||'self']+.5)/5,(m.mode||'self')==='self'?(m.tone??.6):modV(m.freq),m.mix??.8);
  else if(t==='ring')use('A',1,.9,modV(m.freq),m.mix);
  else if(t==='comp'){if(m.mode==='ott')use('O',cl((m.depth??.6)*.75),cl((1-(m.time??.5))*.7),.5,.5);else use('$C',cl(((m.th??-20)+60)/60),cl(Math.sqrt(((m.ra||4)-1)/19)),.4,.35,cl((m.mk||0)/24),1)}
  else if(t==='flanger')use('$F',rate(m),cl(m.depth),cl(m.fb),.3,.3,m.mix);
  else if(t==='phaser')use('$P',rate(m),cl(m.depth),cl(l2((m.ce||700)/100)/6),.25,pk(near([4,6,8,12],+(m.n||6)),4),m.st||0,m.mix);
  else if(t==='chorus')use('$H',rate(m),cl(m.depth),1,m.mix);
  else if(t==='trem')use('$T',rate({sy:m.div}),cl(m.depth),pk(0,5),m.pan?1:0,.2);
  else if(t==='vinyl')use('$V',m.noise,m.wow,m.age,1);
  else if(t==='util')use('$U',cl(.5+(m.gain||0)/48),cl(.5+(m.pan||0)/2),cl((m.width??1)/2));
  else if(t==='crush')use('S',cl(l2(48000/m.ds/1500)/5.1),cl((m.bits-4)/12),.6,m.mix??1);
  else if(t==='gate')use('T',((GP[m.pat]??1)+.5)/8,m.depth,m.soft,0);
  else if(t==='stutter')use('$S',pk(near([.125,.25,.5,1],+m.div),4),m.amt,0,1);
  else if(t==='glitch')use('L',0,0,cl(m.amt),1);
  else if(t==='pitch')use('I',m.mode==='oct'?.25:m.mode==='micro'?.5:cl((m.a+24)/48),m.mode==='harm'?cl((m.b+24)/48):.5,(m.det||0)/50,m.mix);
  else if(t==='delay')use('E',div(+m.div),cl(m.fb),.7,m.mix);
  else if(t==='reverb')use('R',cl(.25+m.size/9),cl(.3+l2(m.size/.4)/6),0,m.mix);
  else if(t==='reverse')use('$R',pk(2,4),1);
  else if(t==='limit')use('$L',cl((m.gain||0)/24),cl(((m.ceil??-.3)+12)/12),cl(l2((m.rel||80)/5)/l2(160)),m.knee||0);
  else if(t==='trans')use('P',cl(.5+(m.att||0)/2),cl(.5+(m.sus||0)/2),0,0);
  else if(t==='ngate')use('$G',cl((m.th+60)/60),m.red??1,.1,cl((m.hold||40)/300),.3);
  else if(t==='sweep')use('$N',rate(m),cl(m.depth),myCut(cut(m.ce)),m.q,pk(near([1,2,3,4,6],+m.n),5),shp(m.w),.2,m.mix);
  else if(t==='autof')use('$W',rate(m),cl(m.depth),myCut(cut(m.fc)),cl(m.fq/18),pk({lp:0,bp:1,hp:2}[m.ty],3),shp(m.w),m.drive,.5,m.mix);
  else if(t==='talk')use('$Y',rate(m),pk(['ah','eh','ee','oh','oo'].indexOf(m.a),6),pk(['ah','eh','ee','oh','oo'].indexOf(m.b),6),m.q,shp(m.w),.5,m.mix);
  else if(t==='peq'){const p=[0,.25,.5,.4,.5,.4,.68,.5,.4,.85,.5,1,cl(.5+(m.out||0)/36)];let nb=0;for(const b of m.bands||[]){if(b.on===0||b.on===false)continue;const g=cl(.5+(b.g||0)/36);if(b.t==='hp')p[0]=Math.max(.02,eqF(b.f));else if(b.t==='lp')p[11]=Math.min(.99,eqF(b.f));else if(b.t==='ls'){p[1]=eqF(b.f);p[2]=g}else if(b.t==='hs'){p[9]=eqF(b.f);p[10]=g}else if(nb<2){const k=nb++?6:3;p[k]=eqF(b.f);p[k+1]=b.t==='notch'?0:g;p[k+2]=cl(l2((b.q||1)/.3)/5)}else lost.push(name+': extra EQ band')}use('$Q',...p)}
  else lost.push(name+': '+t)}
 if(!on.length)return null;if(row===0&&!/Sub|Mono|Rolling|Bunker/i.test(name)||/bass|reese|growl/i.test(name))v.G2=.2;
 const s=/sine|sub|fold/i.test(name)?1:/growl|talk|yoi|wobble|riddim|dubstep|formant|tearout|halftime/i.test(name)?2:/mono|808/i.test(name)?3:0;
 return `        { 0, ${s}, ${JSON.stringify(`n ${name.replace(/·/g,'-').replace(/[^\x20-\x7e]|[;=]/g,'').replace(/^Reverse shift /,'Rev shift ').slice(0,31)};o ${on.join('')};v ${Object.entries(v).map(([k,x])=>k+'='+(+x).toFixed(3).replace(/^0/,'')).join(' ')}`)} },`}
const out=[],grp=[],set=[];d.rows.forEach((r,i)=>{for(const n of r[1]){const p=d.p[n];if(!p)continue;const q=conv(n,p.chain,i);if(q){out.push(q);grp.push(i);set.push(r[2]==='bass'?0:r[2]==='dnb'?1:2)}}});
console.error(out.length+' chains. Left out: '+lost.join('; '));
console.log(`// Made by scripts/import-crate-chains.js from Crate's own chains. Don't edit by hand.
constexpr int NCRATE = ${out.length}, NGROUP = ${d.rows.length+1};
inline const char* groupName(int g) { static const char* n[NGROUP] = { ${d.rows.map(r=>JSON.stringify(r[0])).join(', ')}, "Originals" }; return n[g]; }
inline int chainGroup(int i) { static const uint8_t g[NCRATE] = { ${grp.join(',')} }; return g[i]; }
inline int chainMacros(int i) { static const uint8_t g[NCRATE] = { ${set.join(',')} }; return g[i]; }   // which macro set it opens with
inline const Preset& crateChain(int i) {
    static const Preset t[NCRATE] = {
${out.join('\n')}
    };
    return t[i];
}`);
