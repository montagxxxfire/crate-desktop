#!/usr/bin/env python3
"""Turns bank.txt into Source/Presets.h. levels.json holds the measured volume trims."""
import re, json, os, math
here = os.path.dirname(os.path.abspath(__file__)); src = here + '/../Source/'
raw = open(src + 'Params.h').read()
waves = dict(re.findall(r'#define (GUN_\w+)\s+"([^"]+)"', raw))
P = {}; order = []
def add(e, i, lo, hi, d, mid, ch):
    f = lambda s: float(s.strip().rstrip('f'))
    c = None if ch.strip() == 'nullptr' else (waves.get(ch.strip()) or ch.strip().strip('"')).split('|')
    P[i] = dict(e='P_' + e, lo=f(lo), hi=f(hi), d=f(d), mid=f(mid), ch=[x.replace(' ', '').lower() for x in c] if c else None); order.append(i)
osc = re.search(r'#define GUN_OSC.*?\n\n', raw, re.S).group(0)
for U, l, lev in (('A', 'a', '1'), ('B', 'b', '0')):
    for m in re.finditer(r'X\(U##(\w+),\s*l "(\w+)",\s*"[^"]*",\s*G,\s*([^,]+),([^,]+),([^,]+),([^,]+),\s*"[^"]*",\s*(\w+|"[^"]*")\)', osc):
        add(U + m[1], l + m[2], m[3], m[4], lev if m[1] == 'Lev' else m[5], m[6], m[7])
for m in re.finditer(r' X\((\w+)\s*,\s*"(\w+)"\s*,\s*"[^"]*"\s*,\s*"[^"]*"\s*,\s*([^,]+),([^,]+),([^,]+),([^,]+),\s*"[^"]*"\s*,\s*(\w+|"[^"]*")\)', raw[raw.index('#define GUN_PARAMS'):]):
    add(*m.groups())
assert len(order) == 73, len(order)

def val(k, v):
    p = P[k]
    if p['ch'] and not re.match(r'^-?[\d.]+$', v): return float(p['ch'].index(v.lower()))
    x = float(v); assert p['lo'] <= x <= p['hi'], (k, v); return x
def parse(s): return {k: val(k, v) for k, v in (t.split('=') for t in s.split())}

def norm(k, v):
    p = P[k]; t = (v - p['lo']) / (p['hi'] - p['lo'])
    return t ** (-1 / math.log2((p['mid'] - p['lo']) / (p['hi'] - p['lo']))) if p['mid'] and t > 0 else t

cats = []; presets = []
for line in open(here + '/bank.txt'):
    line = line.rstrip('\n')
    if line.startswith('## '):
        n, sh, b = [x.strip() for x in line[3:].split('|')]; cats.append((n, int(sh), len(presets))); base = parse(b)
    elif line:
        n, h, o = line.split('|'); v = dict(base); v.update(parse(o)); presets.append((n, h, len(cats) - 1, v))
assert len({p[0] for p in presets}) == len(presets) == 293

WANT = {
 'Calls': 'Rip Growl Table Mangle Tone Dive Length Zap Fatter Speed',
 'Responses': 'Rip Growl Table Mangle Dive Tone Length Zap Speed Talk',
 'Tear-Out Guns': 'Rip Speed Mangle Growl Table Dive Zap Tone Punch Length',
 'Growls': 'Talk Growl Table Rip Mangle Speed Dive Length Tone',
 'Foghorn Stabs': 'Tone Mangle Growl Dive Length Rip Weight Table Swell',
 'Neuro Stabs': 'Comb Growl Rip Mangle Zap Table Tone Length Ring Fatter',
 'Jump-Up': 'Tone Speed Growl Rip Mangle Dive Table Length Bounce',
 'Reese Hits': 'Comb Fatter Tone Mangle Rip Growl Length Weight Speed',
 'Future Hits': 'Air Zap Growl Mangle Ring Comb Length Dive Rip Bitrot',
 'Screeches and Lasers': 'Dive Growl Warp Rip Table Ring Length Speed Mangle',
 'Machine Fills': 'Speed Rip Mangle Table Bitrot Dive Growl Tone Ring',
 'Chord and Rave Stabs': 'Tone Length Fatter Dive Mangle Growl Punch Bitrot Rip',
 'Sub Hits': 'Weight Length Dive Mangle Punch Growl Table Tone',
 'Building Blocks': 'Table Growl Mangle Rip Tone Fatter Zap Ring Length Dive',
}
# how hard each category slams, unless a preset says otherwise
SLAM = {'Calls': .7, 'Responses': .7, 'Tear-Out Guns': .75, 'Foghorn Stabs': .7, 'Jump-Up': .7, 'Sub Hits': .45, 'Chord and Rave Stabs': .35, 'Building Blocks': 0, 'Screeches and Lasers': .5}
def macro(kind, x):
    g = lambda k: x.get(k, P[k]['d'])
    pat = any(g(k) for k in ('ppos', 'pfm', 'ppit', 'pcut', 'pamp')); f1, f2 = int(g('f1')), int(g('f2'))
    if kind == 'Slam': return ('Slam', dict(slam=1 - g('slam'), pnch=.3))
    if kind == 'Growl':  return ('Growl', dict(fm=.32 if g('fm') < .6 else .2, hfm=.1)) if g('fm') < .74 else ('Calm', dict(fm=-.45, hfm=-.15))
    if kind == 'Table':
        d = .55 if g('apos') <= .5 else -.55
        return ('Table', dict(apos=d, bpos=d * .7) if g('blev') else dict(apos=d))
    if kind == 'Tone':
        if not f1: return None
        n = norm('c1', g('c1')); t = {k: d for k, d in (('c1', 1),)}
        if f1 == 3: return ('Thin', dict(c1=min(.45, .85 - n), sub=-.3))
        return ('Muffle', dict(c1=-min(.45, n - .12), q1=.15)) if n > .52 else ('Open up', dict(c1=.4, q1=.1))
    if kind == 'Talk': return ('Talk', dict(c2=.3 if norm('c2', g('c2')) < .5 else -.3, q2=.3, fol=.15)) if f2 == 7 else None
    if kind == 'Comb': return (('Comb' if f2 in (5, 6) else 'Phase' if f2 == 8 else 'Notch'), dict(c2=.3 if norm('c2', g('c2')) < .55 else -.3, q2=.25)) if f2 in (4, 5, 6, 8) else ((('Comb' if f1 in (5, 6) else 'Phase' if f1 == 8 else 'Notch'), dict(c1=.3 if norm('c1', g('c1')) < .55 else -.3, q1=.25)) if f1 in (4, 5, 6, 8) else None)
    if kind == 'Dive':
        h = g('hpit')
        return ('Dive', dict(hpit=.22, hdec=.12)) if -8 < h < 18 else ('Settle', dict(hpit=-h / 96 * .85))
    if kind == 'Rip': return ('Rip', dict(tear=.7)) if g('tear') < .55 else ('Rip speed', dict(trat=.28))
    if kind == 'Mangle': return ('Mangle', dict(mngl=.55, drv=.15, sq=.1)) if g('mngl') < .65 else ('Behave', dict(mngl=-.6, drv=-.2))
    if kind == 'Zap': return ('Zap', dict(disp=.55)) if g('disp') < .5 else ('Zap up', dict(dfrq=.35))
    if kind == 'Ring': return ('Ring', dict(ring=.7, bsem=.27 if g('bsem') < 5 else 0)) if g('ring') < .4 else ('Unring', dict(ring=-g('ring')))
    if kind == 'Filth': return ('Filth', dict(drv=.4 if g('drv') < 20 else .2, sq=.25, crsh=.15))
    if kind == 'Fatter': return ('Fatter', dict(auni=.67, adet=.16, wid=.35)) if g('auni') < 4 else ('Slimmer', dict(auni=-.5, wid=-.45))
    if kind == 'Length' and g('psh') == 1 and g('pamp') > .7: return None
    if kind == 'Length': return ('Longer', dict(hold=.4, dec=.12, rel=.1)) if g('hold') < 300 and g('sus') < .5 else ('Shorter', dict(hold=-.45, dec=-.1, sus=-g('sus')))
    if kind == 'Speed': return (('Faster', dict(prt=.34)) if g('prt') < 5 else ('Slower', dict(prt=-.34))) if pat else None
    if kind == 'Chop':
        if g('psh') in (3, 4, 5, 6, 7, 9): return ('Chop', dict(pamp=1 - g('pamp'))) if g('pamp') < .6 else ('Smooth', dict(pamp=-g('pamp') * .85))
        return ('Pump', dict(pamp=.8)) if g('pamp') < .3 and g('plp') else None
    if kind == 'Warp': return ('Warp', dict(aamt=.45 if g('aamt') < .55 else -.45)) if g('awrp') else None
    if kind == 'Punch': return ('Punch', dict(pnch=.7, nois=.18)) if g('pnch') < .8 else ('Soften', dict(pnch=-.8, atk=.35))
    if kind == 'Weight': return ('Weight', dict(sub=.45, soct=-.0)) if g('sub') <= .55 else ('Lift off', dict(sub=-g('sub') * .9))
    if kind == 'Swell': return ('Swell', dict(atk=.5, dec=.12))
    if kind == 'Bounce': return ('Bounce', dict(ppit=.13))
    if kind == 'Bitrot': return ('Bit rot', dict(crsh=.6)) if g('crsh') < .3 else ('Clean up', dict(crsh=-g('crsh')))
    if kind == 'Metal': return ('Metal', dict(frat=.22, fm=.15))
    if kind == 'Air': return ('Air', dict(nois=.3 if g('nois') < .7 else -.5, ndec=.15))
spare = 'Mangle Rip Zap Filth Length Punch Bitrot Swell Weight Dive Growl Fatter Table'.split()
def macros(x, cat):
    out = []; names = set()
    for k in ['Slam'] + WANT[cat].split() + spare:
        m = macro(k, x)
        if m is None or m[0] in names or len(out) == 7: continue
        t = {}                                # drop targets that can't move, so no macro is a dud
        for p, a in m[1].items():
            n = norm(p, x.get(p, P[p]['d'])); mv = max(0, min(1, n + a)) - n
            if abs(mv) > .015: t[p] = round(a, 3)
        if not t: continue
        names.add(m[0]); out.append([m[0], t])
    if x.get('spc', 0) < .6: out.append(['Space', dict(spc=.6, wid=.25, rel=.12)])
    else: out.append(['Dry', dict(spc=-x['spc'] * .9)])
    assert len(out) == 8, (cat, x); return out

lv = json.load(open(here + '/levels.json')) if os.path.exists(here + '/levels.json') else {}
f = lambda v: ('%d' % v) if v == int(v) else ('%.4g' % v) + 'f'
o = ['''// Every factory preset, grouped the way the browser shows them. Made by Presets/gen.py
// from Presets/bank.txt: change that file and run the script, not this one.
// A preset lists only what differs from the defaults in Params.h.
#pragma once
#include "Params.h"

namespace gun
{
struct PV { int p; float v; };
struct PresetGroup { const char* name; int first; int demoShift; };   // demoShift: semitones the test riff moves up
struct Macro { const char* name; PV to[7]; };   // each target: control and how far it moves, list ends at p = -1
struct Preset { const char* name; const char* hint; int group; PV v[48]; Macro macro[8]; };   // list ends at p = -1

inline constexpr int NumMacros = 8;

inline const PresetGroup kPresetGroups[] = {''']
o += [' { "%s", %d, %d },' % (n, a, s) for n, s, a in cats]
o += ['};', 'inline constexpr int NumPresetGroups = sizeof (kPresetGroups) / sizeof (kPresetGroups[0]);', '', 'inline const Preset kPresets[] = {']
last = -1
for n, h, g, v in presets:
    if g != last: o.append('\n // ---- ' + cats[g][0]); last = g
    v = dict(v); v.setdefault('slam', SLAM.get(cats[g][0], .6)); L = lv.get(n, {}); v['out'] = L.get('out', 0)
    pv = ','.join('{%s,%s}' % (P[k]['e'], f(v[k])) for k in order if k in v and v[k] != P[k]['d'])
    ms = []
    for i, (mn, t) in enumerate(macros(v, cats[g][0])):
        c = L.get('mc', [0] * 8)[i]
        if abs(c) > .02: t = dict(t); t['out'] = round(c, 3)
        assert len(t) <= 6
        ms.append('{"%s",{%s,{-1,0}}}' % (mn, ','.join('{%s,%s}' % (P[k]['e'], f(a)) for k, a in t.items())))
    o.append(' { "%s", "%s", %d, {%s,{-1,0}},\n   {%s} },' % (n, h, g, pv, ', '.join(ms)))
o.append('''};
inline constexpr int NumPresets = sizeof (kPresets) / sizeof (kPresets[0]);

inline void loadPreset (int i, float* values)
{
    for (int p = 0; p < NumParams; ++p) values[p] = kParams[p].def;
    for (const PV* v = kPresets[i].v; v->p >= 0; ++v) values[v->p] = v->v;
}

// ---- what the preset browser filters by, worked out from each preset's own settings
inline const char* const kTagNames[] = { "Short", "Long", "Burst", "Talking", "Falling", "Filthy", "Clean", "Wide" };
inline constexpr int NumTags = 8;
inline float absf (float x) { return x < 0 ? -x : x; }

inline unsigned presetTags (const float* v)
{
    const bool shots = v[P_PatShape] >= 3 && v[P_PatShape] != 8;
    const bool on[NumTags] = {
        v[P_Sustain] < .1f && v[P_Hold] + v[P_Decay] <= 260, v[P_Sustain] >= .9f || v[P_Hold] + v[P_Decay] >= 560,
        shots && v[P_PatAmp] >= .4f, v[P_F1Type] == 7 || v[P_F2Type] == 7 || v[P_ATable] == 6 || v[P_ATable] == 15,
        v[P_HitPit] >= 5 || (v[P_PatPit] >= 5 && v[P_PatShape] != 1), v[P_Mangle] >= .5f || v[P_Drive] >= 24 || v[P_Crush] >= .3f,
        v[P_Drive] <= 9 && v[P_Crush] < .1f, v[P_Width] >= .6f };
    unsigned bits = 0;
    for (int t = 0; t < NumTags; ++t) if (on[t]) bits |= 1u << t;
    return bits;
}

inline const char* const kMeterNames[] = { "Bite", "Movement", "Dirt", "Size" };
inline float presetMeter (const float* v, int k)   // 0..1
{
    float x = 0;
    if (k == 0) x = .55f * v[P_Punch] + .7f * v[P_Fm] + .5f * absf (v[P_HitFm]) + .3f * v[P_Noise] + .4f * v[P_Tear];
    if (k == 1) x = .5f * absf (v[P_PatPos]) + .4f * absf (v[P_PatFm]) + .12f * absf (v[P_PatCut]) + .4f * v[P_PatAmp] + .02f * absf (v[P_HitPit]) + .02f * absf (v[P_PatPit]);
    if (k == 2) x = v[P_Drive] / 50 + .5f * v[P_Mangle] + .4f * v[P_Crush];
    if (k == 3) x = .5f * v[P_Width] + .6f * v[P_Space];
    return x > 1 ? 1 : x;
}
} // namespace gun''')
open(src + 'Presets.h', 'w').write('\n'.join(o) + '\n')
print(len(presets), 'presets,', len(cats), 'categories,', len(order), 'controls')
