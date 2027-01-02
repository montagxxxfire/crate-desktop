# Writes Source/Presets.h from bank.py and levels.txt (how much each sound is turned up or down so they all sit together)
import re,os
H=os.path.dirname(os.path.abspath(__file__));exec(open(H+'/bank.py').read())
t=open(H+'/../Source/Params.h').read();defs=dict(re.findall(r'#define (HL_\w+)\s+"([^"]*)"',t))
ids=[];ch={}
def add(i,c):ids.append(i);ch[i]=c.split('|') if c else None
body=t[t.index('#define HL_PARAMS(X)'):t.index('enum Param')]
T=lambda c:None if c=='nullptr' else defs[c] if c.startswith('HL_') else c.strip('"')
mac={m[1]:m[0] for m in re.findall(r'(#define HL_(OSC|LFO|STEP)\(.*?)(?=\n#define|\n//|\n\n)',t,re.S)}
for line in re.finditer(r'HL_(OSC|LFO)\(X, \w+, "(\w+)"|HL_STEP\(X, (\d+)|X\(\w+,\s*"(\w+)",[^\n]*?,\s*(nullptr|HL_\w+|"[^"]*")\)',body):
    if line[1]:
        for q in re.finditer(r'X\(U##\w+,\s*l "(\w+)",[^\n]*?,\s*(nullptr|HL_\w+|"[^"]*")\)',mac[line[1]]):add(line[2]+q[1],T(q[2]))
    elif line[3]:
        for q in 'sgv':add(q+line[3],None)
    else:add(line[4],T(line[5]))
for k in range(1,9):add(f'x{k}s',defs['HL_SRCS']);add(f'x{k}d',defs['HL_DESTS']);add(f'x{k}a',None)
N={k:i for i,k in enumerate(ids)};al={'a':'awav','b':'bwav','cut':'fcut','res':'fres','k':'ktyp'}
try:lev=dict((l.rsplit('\t',1)[0],float(l.rsplit('\t',1)[1])) for l in open(H+'/levels.txt').read().strip().split('\n'))
except FileNotFoundError:lev={}
o=['// Made by Presets/gen.py from Presets/bank.py. Edit that instead.','#pragma once','#include "Params.h"','namespace hil','{','struct PV { int p; float v; };','struct MacroDef { const char* name; PV to[4]; };','struct Preset { const char* name; const char* hint; int group; const MacroDef* macro; const PV* set; };','struct Group { const char* name; int shift; };']
f=lambda v:('%.5g'%v)+('f' if '.' in '%.5g'%v or 'e' in '%.5g'%v else '')
for i,M in enumerate(MACROS):o.append(f'inline const MacroDef kSet{i}[8] = {{ '+', '.join('{ "%s", { %s{ -1, 0 } } }'%(n,''.join('{ %d, %s }, '%(N[a],f(v)) for a,v in to if a in N)) for n,to in M)+' };')
for i,(nm,hint,g,mc,d) in enumerate(P):
    s={}
    for k,v in d.items():
        if k=='ph':
            s[N['phr']]=1;n=0
            for q,x in enumerate(v.split()):        # "3" a note, "3-" held a step longer, "3~" slides on, "3'" loud, "3," soft, "." rests
                n=q+1;m=re.match(r"(\d+|\.)(-*)(~?)(['!,]?)",x);s[N[f's{q+1}']]=0 if m[1]=='.' else int(m[1]);s[N[f'g{q+1}']]=1+len(m[2])+(8 if m[3] else 0);s[N[f'v{q+1}']]={"'":1,'!':1,',':.4,'':.7}[m[4]]
            s[N['plen']]=n
        elif k=='m':
            for q,(a,b,x) in enumerate([z for z in v if z[2]]):s[N[f'x{q+1}s']]=ch['x1s'].index(a);s[N[f'x{q+1}d']]=ch['x1d'].index(b);s[N[f'x{q+1}a']]=x
        else:
            k=al.get(k,k)
            s[N[k]]=ch[k].index(v) if isinstance(v,str) else v
    s[N['vol']]=round(s.get(N['vol'],0)+lev.get(nm,0),2)
    o.append(f'inline const PV kP{i}[] = {{ '+', '.join('{ %d, %s }'%(a,f(b)) for a,b in sorted(s.items()))+', { -1, 0 } };')
o.append(f'constexpr int NumPresets = {len(P)}, NumGroups = {len(GROUPS)};')
o.append('inline const Group kGroups[NumGroups] = { '+', '.join('{ "%s", %d }'%g for g in GROUPS)+' };')
o.append('inline const Preset kPresets[NumPresets] = {\n'+',\n'.join('    { "%s", "%s", %d, kSet%d, kP%d }'%(n,h,g,m,i) for i,(n,h,g,m,d) in enumerate(P))+'\n};')
o+=['inline void loadPreset (int i, float* v) { for (int p = 0; p < NumParams; ++p) v[p] = kParams[p].def; for (const PV* q = kPresets[i].set; q->p >= 0; ++q) v[q->p] = q->v; }','inline int macroOf (int i, int m, int* to, float* amt) { int n = 0; for (const PV* q = kPresets[i].macro[m].to; q->p >= 0 && n < 6; ++q, ++n) { to[n] = q->p; amt[n] = q->v; } return n; }','} // namespace hil']
open(H+'/../Source/Presets.h','w').write('\n'.join(o)+'\n');print(len(P),'sounds',len(ids),'controls')
