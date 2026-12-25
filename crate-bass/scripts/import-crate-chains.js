// Turns Crate's own bass resampling chains into Crate Dubplate patches: node import-crate-chains.js crate.html > engine/crate_chains.h
const fs=require('fs'),src=fs.readFileSync(process.argv[2],'utf8'),B=(...b)=>b.map(([t,f,g,q])=>({t,f,g:g||0,q}));
const grab=n=>{const a=src.indexOf(` const ${n}=[\n`),z=src.indexOf(']];',a);return new Function('B','return '+src.slice(src.indexOf('[',a),z+2))(B)};
const cl=(v,a=0,b=1)=>Math.min(b,Math.max(a,v)),l2=Math.log2,cut=v=>eval('('+src.match(/cutHz *= *(v *=> *[^;,\n]+)/)[1]+')')(v),myCut=h=>cl(l2(h/30)/9.3),modV=h=>cl(l2(h/20)/6.644),div=(b)=>{const d=[8,4,3,2,1,.75,.5,1/3,.25,1/6,.125];let k=0;d.forEach((x,i)=>{if(Math.abs(l2(x/b))<Math.abs(l2(d[k]/b)))k=i});return(k+.5)/11};
const GP={'x.x.x.x.x.x.x.x.':1,'xxx.xx.xxx.xx.x.':4,'x..x..x.x..x..x.':5,'xx.xx.x.xx.xx.x.':6,'x.xxx.x.x.xxx.xx':7};
function conv([name,chain],bass,i){const v={},on=[];let steps='',lfo=null;const use=(k,...p)=>{on.push(k);p.forEach((x,j)=>{if(x!=null)v[k+j]=x})},has=k=>on.includes(k);
 for(const[t,m]of chain){
  if(t==='filter'){const k=has('F')?'V':'F';use(k,myCut(cut(m.fc)),cl((1.5-1/(m.fq||1.5))/1.43,0,.92),{lp:0,bp:.5,hp:1}[m.ty],.5)}
  else if(t==='drive')use('D',cl(m.amt*.72+(m.sh==='fuzz'?.12:0)),{soft:0,tube:0,hard:1/3,fuzz:.2,fold:2/3,sine:1,rect:.5}[m.sh||'soft'],cl((myCut(1500+(m.tone??.6)*16000)-.45)/.55),m.mix??1);
  else if(t==='pd')use('A',m.amt,({self:0,sine:1,saw:2,sq:3}[m.mode||'self']+.5)/5,(m.mode||'self')==='self'?(m.tone??.6):modV(m.freq),m.mix??.8);
  else if(t==='ring')use(has('A')?'x':'A',1,.9,modV(m.freq),m.mix);
  else if(t==='comp'){const ott=m.mode==='ott',a=ott?(m.depth??.6)*.75:cl(-(m.th??-20)/40)*.6,tm=ott?1-(m.time??.5):.45;if(has('O')){v.O0=cl(Math.max(v.O0,a)+.1);if(!has('P'))use('P',.62,.55,0,.34)}else use('O',a,cl(tm*.7),.5,.5);if(!bass&&!ott&&!has('P'))use('P',.62,.55,0,.34)}
  else if(t==='flanger'){use('C',.62,cl(m.fb),cl(m.depth),m.mix);lfo=m.rate}
  else if(t==='phaser'){use('N',.5,cl(m.depth*.8),.35,m.mix);lfo=m.rate}
  else if(t==='chorus'||t==='vinyl')use(has('W')?'w':'W',t==='vinyl'?.1:cl(m.depth*m.mix*1.5));
  else if(t==='util'){if(!has('W'))use('W',0);v.W1=Math.min(.62,m.width/2)}
  else if(t==='crush')use('S',cl(l2(48000/m.ds/1500)/5.1),cl((m.bits-4)/12),.6,m.mix??1);
  else if(t==='gate')use('T',(GP[m.pat]+.5)/8,m.depth,m.soft,0);
  else if(t==='trem')use('T',({'1':0,'0.5':1,'0.25':2}[m.div]+.5)/8,m.depth,.55,m.pan?1:0);
  else if(t==='stutter'||t==='glitch'){if(!has('L'))use('L',0,0,0,1);v.L2=cl((v.L2||0)+m.amt)}
  else if(t==='pitch')use('I',m.mode==='oct'?.25:m.mode==='micro'?.5:(m.a+24)/48,m.mode==='harm'?(m.b+24)/48:.5,(m.det||0)/50,m.mix);
  else if(t==='delay')use('E',div(+m.div),m.fb,.7,m.mix);
  else if(t==='reverb')use('R',cl(.25+m.size/9),cl(.3+l2(m.size/.4)/6),0,m.mix);
  else if(t==='reverse')steps=';x '+[...Array(16)].map((_,j)=>(15-j)+'r').join(' ');
  else if(t==='peq')for(const b of m.bands){if(b.t==='hp')v.G8=cl(l2(b.f/10)/9.644);else if(b.t==='lp')v.G9=cl(l2(b.f/40)/8.966);else if(b.t==='bell'&&b.f>1000){}else{if((b.t==='hs'||b.f<=100||b.t==='ls')){if(!has('O'))use('O',.05,.4,.5,.5);const k=b.t==='hs'?'O3':'O2';v[k]=.5+b.g/24}}}}
 if(lfo!=null)v.G0=div(140/60/lfo);if(!/Sub|Mono|Rolling|Bunker/i.test(name))v.G2=.2;
 const ks=on.filter((k,j)=>k===k.toUpperCase()&&on.indexOf(k)===j);
 const drums=!bass&&!/bass|reese|growl|sub$|wobble|siren|pad|stab|Tech|Roller/i.test(name),s=drums?(/half/i.test(name)?5:4):/sine|sub|fold/i.test(name)?1:/growl|talk|yoi|wobble|riddim|dubstep|formant|tearout|halftime/i.test(name)?2:/mono/i.test(name)?3:0;
 return `        { ${drums?1:0}, ${s}, "n ${name};o ${ks.join('')};v ${Object.entries(v).filter(([k])=>k[0]===k[0].toUpperCase()).map(([k,x])=>k+'='+(+x).toFixed(3).replace(/^0/,'')).join(' ')}${steps}" },`}
const b=grab('bass'),d=grab('dnb').filter(x=>/bass|reese|growl|sub$|wobble|Tech|Roller/i.test(x[0]));
console.log(`// Made by scripts/import-crate-chains.js from Crate's own chains. Don't edit by hand.
constexpr int NBASS = ${b.length}, NCRATE = ${b.length+d.length};
inline const Preset& crateChain(int i) {
    static const Preset t[NCRATE] = {
${b.map((x,i)=>conv(x,true,i)).join('\n')}
${d.map((x,i)=>conv(x,false,i)).join('\n')}
    };
    return t[i];
}`);
