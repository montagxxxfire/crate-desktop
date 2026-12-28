#!/usr/bin/env python3
"""Reads measure's output and updates levels.json: preset volumes, then macro volume trims."""
import json, sys, os, math
here = os.path.dirname(os.path.abspath(__file__)); m = json.load(open(sys.argv[1])); path = here + '/levels.json'
old = json.load(open(path)) if os.path.exists(path) else {}
e = -1 / math.log2(27 / 48); norm = lambda d: ((max(-36, min(12, d)) + 36) / 48) ** e
TARGET = -17.0; new = {}
for x in m:
    step = TARGET - x['lu']
    if step > 0 and x['pk'] > .96: step = 0          # already at the ceiling: louder would only clip more
    out = max(-15, min(11, x['out'] + step)); mc = []
    for d, o, w in x['mc']:
        want = 0
        if d > 2.5: want = 1.5 - d
        elif d < -4: want = min(8, -2.5 - d)
        cur = w + (out - x['out'])                      # total volume with the macro up
        mc.append(round(norm(cur + want) - norm(out), 4) if (o or want) else 0)
    new[x['name']] = dict(out=round(out, 1), mc=mc)
json.dump(new, open(path, 'w'))
