#!/usr/bin/env python3
# Takes the drums out of the scores and writes the Chicago drill and Atlanta trap ones, note by note.
# usage: make-scores.py old-scores.json new-scores.json page-scores.js
# A part that is written out in notes is a string like "@4;0m8M3M10M;0,4,0,96 ...": how many bars, the chord each bar was written
# over, then start, length (both in sixteenths), semitones from the key's own note, and how hard.
import json, re, sys
N = {'C':0,'C#':1,'Db':1,'D':2,'D#':3,'Eb':3,'E':4,'F':5,'F#':6,'Gb':6,'G':7,'G#':8,'Ab':8,'A':9,'A#':10,'Bb':10,'B':11}
def pitch(t): m = re.fullmatch(r'([A-G][#b]?)(\d)', t); return N[m[1]] + 12 * (int(m[2]) + 1)
def base(lo, key): return lo - 5 + (key - (lo - 5)) % 12
CH = {'i':'0m','I':'0M','iv':'5m','IV':'5M','v':'7m','V':'7D','VI':'8M','VII':'10M','III':'3M','bII':'1M','vi':'9m','ii':'2m','iii':'4m'}
def num(x): s = f'{x:.3f}'.rstrip('0').rstrip('.'); return s
def roll(text, lo, key, prog):
    bars = [b.split() for b in text.strip().strip('|').split('|')]; out = []; pos = 0
    for i, b in enumerate(bars):
        for tok in b:
            vel = 94; 
            if tok[-1] == '!': vel, tok = 114, tok[:-1]
            elif tok[-1] == ',': vel, tok = 74, tok[:-1]
            n, d = tok.split(':'); d = eval(d)
            if n != 'r':
                acc = 6 if pos % 8 == 0 else 2 if pos % 4 == 0 else 0
                for p in n.split('+'): out.append(f'{num(pos)},{num(d)},{pitch(p) - base(lo, key)},{min(127, vel + acc)}')
            pos += d
        if abs(pos - 16 * (i + 1)) > 1e-6 and not (pos > 16 * (i + 1)): raise SystemExit(f'bar {i+1} ends at {pos}: {" ".join(b)}')
        pos = round(pos * 3) / 3
    n = len(bars); assert abs(pos - 16 * n) < 1e-6, (pos, n, text); assert n in (1, 2, 4, 8), n
    return f'@{n};' + ''.join(CH[prog[i % len(prog)]] for i in range(n)) + ';' + ' '.join(out)
T = '4/3'
def score(name, cat, mood, bpm, prog, key, parts):
    P = []
    for ins, lo, g, at, pan, nm, pats in parts:
        o = {}
        for k, t in pats.items(): o[k] = roll(t, lo, N[key], prog.split()) if ':' in t else t
        P.append([ins, lo, g, at, pan, o, nm])
    return [name, cat, mood, bpm, prog, P]
X = 'X' + '-' * 15; R = '0' + '-' * 15

NEW = []
# ---- Chicago drill: cold bells over a stubborn bass, strings that stutter in threes
NEW.append(score('Lake Effect', 'Chicago drill', 'Icy', 138, 'i i VI VII', 'A', [
 ['bell~Music box', 72, 0.95, 0, .3, 'Frozen bells', {
  'I': 'A5:2 E5:2 C5:2 E5:2 B5:3 C6:3 A5:2 | A5:2 E5:2 C5:2 E5:2 F5:3 E5:3 r:2 | A5:2 F5:2 C5:2 F5:2 C6:3 B5:3 A5:2 | B5:2 G5:2 D5:2 G5:2 D6:3 B5:3 G5:2',
  'A': 'A5:2 E5:2 C5:2 E5:2 B5:3 C6:3 A5:2 | A5:2 E5:2 C5:2 E5:2 F5:3 E5:3 r:2 | A5:2 F5:2 C5:2 F5:2 C6:3 B5:3 A5:2 | B5:2 G5:2 D5:2 G5:2 D6:3 B5:3 G5:2',
  'B': 'A5:2! E5:2 C6:2 E5:2 B5:3! C6:3 E6:2 | A5:2! E5:2 C6:2 E5:2 F6:3! E6:3 C6:2 | A5:2! F5:2 C6:2 F5:2 E6:3! C6:3 A5:2 | B5:2! G5:2 D6:2 G5:2 D6:%s E6:%s D6:%s B5:4' % (T,T,T),
  'O': 'A5:2 E5:2 C5:2 E5:2 B5:3 C6:3 A5:2 | A5:2, E5:2, C5:2, E5:2, F5:3, E5:5, | A5:2, F5:2, C5:12, | B5:2, G5:2, D5:12,' }],
 ['808~Dirty', 29, 0.6, .05, 0, '808', {
  'A': 'A1:7! r:3 A1:2 C2:2 B1:2 | A1:7! r:3 E1:2 G1:2 A1:2 | F1:7! r:3 F1:2 A1:2 C2:2 | G1:7! r:3 G1:2 B1:2 G1:2',
  'B': 'A1:5! r:1 A1:2 r:2 A1:2 C2:2 B1:2 | A1:5! r:1 A1:2 r:2 E1:2 G1:2 A1:2 | F1:5! r:1 F1:2 r:2 F1:2 A1:2 C2:2 | G1:5! r:1 G1:2 r:2 D2:2 B1:2 G1:2' }],
 ['strs', 55, 0.95, .25, -.35, 'Stuttering strings', {
  'A': 'A4:2! r:2 A4:{t} A4:{t} A4:{t} r:2 E4:2 r:2 C5:2 | A4:2! r:2 A4:{t} A4:{t} A4:{t} r:2 F4:2 r:2 E4:2 | A4:2! r:2 A4:{t} A4:{t} A4:{t} r:2 C5:2 r:2 A4:2 | B4:2! r:2 B4:{t} B4:{t} B4:{t} r:2 D5:2 r:2 B4:2'.format(t=T),
  'B': 'A4:2! E4:2 A4:{t} A4:{t} A4:{t} E5:2! A4:2 C5:2 E5:2 | A4:2! E4:2 A4:{t} A4:{t} A4:{t} F5:2! E5:2 C5:2 A4:2 | A4:2! F4:2 A4:{t} A4:{t} A4:{t} C5:2! A4:2 F5:2 C5:2 | B4:2! G4:2 B4:{t} B4:{t} B4:{t} D5:2! B4:2 G5:2 D5:2'.format(t=T) }],
 ['choir~Monks', 45, 0.4, .3, -.1, 'Low choir', { 'A': 'A2+E3:16 | A2+E3:16 | F3+C3:16 | G3+D3:16', 'B': 'A2+E3+A3:16 | A2+E3+A3:16 | F3+C3+A3:16 | G3+D3+B3:16', 'O': 'A2+E3:16, | A2+E3:16, | F3+C3:16, | G3+D3:16,' }],
 ['str', 50, 0.95, .5, .25, 'Cellos', {
  'B': 'E4:6 C4:2 B3:4 C4:4 | A3:10 C4:2 D4:4 | C4:6 A3:2 F4:8 | D4:6 B3:2 G4:6 E4:2' }],
 ['brass', 45, 0.6, .6, .35, 'Low brass', {
  'B': 'A2+E3+A3:3! r:3 A2+E3+A3:2 r:8 | A2+E3+A3:3! r:3 A2+E3+A3:2 r:2 C4+E3:3 B3+E3:3 | F3+C4+A3:3! r:3 F3+C4+A3:2 r:8 | G3+D4+B3:3! r:3 G3+D4+B3:2 r:2 G3+D4+B3:6' }],
 ['str~Horror tremolo', 69, 0.6, .7, -.2, 'High shiver', { 'B': 'E5:16, | E5:10, C5:6, | F5:16, | D5:8, E5:8,' }]]))
NEW.append(score('Night on Halsted', 'Chicago drill', 'Menacing', 142, 'i bII i VII', 'A', [
 ['piano~Rain window', 48, 0.7, 0, -.1, 'Low piano', {
  'I': 'A3:2 A3:2 E4:2 A3:2 F4:3 E4:3 C4:2 | Bb3:2 Bb3:2 F4:2 Bb3:2 D4:3 F4:3 D4:2 | A3:2 A3:2 E4:2 A3:2 C4:3 Bb3:3 A3:2 | G3:2 G3:2 D4:2 G3:2 B3:3 D4:3 G4:2',
  'A': 'A3:2! A3:2 E4:2 A3:2 F4:3! E4:3 C4:2 | Bb3:2! Bb3:2 F4:2 Bb3:2 D4:3! F4:3 D4:2 | A3:2! A3:2 E4:2 A3:2 C4:3! Bb3:3 A3:2 | G3:2! G3:2 D4:2 G3:2 B3:3! D4:3 G4:2',
  'B': 'A3+A4:2! A3:2 E4:2 A3:2 F4+F5:3! E4+E5:3 C4+C5:2 | Bb3+Bb4:2! Bb3:2 F4:2 Bb3:2 D4+D5:3! F4+F5:3 D4+D5:2 | A3+A4:2! A3:2 E4:2 A3:2 C4+C5:3! Bb3+Bb4:3 A3+A4:2 | G3+G4:2! G3:2 D4:2 G3:2 B3+B4:3! D4+D5:3 G4+G5:2',
  'O': 'A3:2 A3:2 E4:2 A3:2 F4:3 E4:5 | Bb3:2, Bb3:2, F4:12, | A3:2, A3:2, E4:12, | G3:16,' }],
 ['808~Slide king', 29, 0.6, .05, 0, '808', {
  'A': 'A1:9! r:3 A1:2 r:2 | Bb1:9! r:3 Bb1:2 C2:2 | A1:9! r:3 A1:2 Bb1:2 | G1:9! r:1 D2:2 B1:2 G1:2',
  'B': 'A1:5! r:1 A1:2 r:4 A1:2 C2:2 | Bb1:5! r:1 Bb1:2 r:4 D2:2 C2:2 | A1:5! r:1 A1:2 r:4 E1:2 A1:2 | G1:5! r:1 G1:2 r:2 G1:2 B1:2 D2:2' }],
 ['strs', 43, 1, .2, -.35, 'Cello gallop', {
  'A': 'A2:1! r:1 A2:1 A2:1 r:4 A2:1 r:1 A2:1 A2:1 r:4 | Bb2:1! r:1 Bb2:1 Bb2:1 r:4 Bb2:1 r:1 Bb2:1 Bb2:1 r:4 | A2:1! r:1 A2:1 A2:1 r:4 A2:1 r:1 A2:1 A2:1 r:4 | G2:1! r:1 G2:1 G2:1 r:4 G2:{t} G2:{t} G2:{t} B2:2 D3:2'.format(t=T),
  'B': 'A2:1! r:1 A2:1 A2:1 E3:1 r:1 A2:1 A2:1 F3:1! r:1 A2:1 A2:1 E3:1 r:1 C3:2 | Bb2:1! r:1 Bb2:1 Bb2:1 F3:1 r:1 Bb2:1 Bb2:1 F3:1! r:1 Bb2:1 Bb2:1 D3:1 r:1 F3:2 | A2:1! r:1 A2:1 A2:1 E3:1 r:1 A2:1 A2:1 C3:1! r:1 A2:1 A2:1 E3:1 r:1 C3:2 | G2:1! r:1 G2:1 G2:1 D3:1 r:1 G2:1 G2:1 B2:{t}! B2:{t} B2:{t} D3:2 G3:2'.format(t=T) }],
 ['choir', 57, 0.35, .35, .1, 'Choir', { 'A': 'A3+C4:16 | Bb3+D4:16 | A3+C4:16 | G3+B3:16', 'B': 'A3+C4+A4:16 | Bb3+D4+Bb4:16 | A3+C4+A4:16 | G3+B3+G4:16', 'O': 'A3+C4:16, | Bb3+D4:16, | A3+C4:16, | G3+B3:16,' }],
 ['brass~Drop stab', 50, 0.5, .5, .35, 'Brass hits', {
  'B': 'A3+E4:2! r:4 A3+E4:2 r:8 | Bb3+F4:2! r:4 Bb3+F4:2 r:2 Bb3+F4:2 r:2 D4+F4:2 | A3+E4:2! r:4 A3+E4:2 r:8 | G3+D4:2! r:4 G3+D4:2 r:2 B3+D4:6' }],
 ['str', 64, 0.85, .6, -.2, 'Violins', { 'B': 'A5:6 G5:2 F5:3 E5:5 | F5:6 D5:2 Bb4:8 | E5:6 F5:2 E5:8 | D5:6 B4:2 G5:4 F5:4' }],
 ['organ~Crypt', 36, 0.4, .7, 0, 'Organ pedal', { 'B': R, 'O': R }]]))
NEW.append(score('Summer on the Block', 'Chicago drill', 'Bright bop', 150, 'I V vi IV', 'C', [
 ['pluck~Liquid pluck', 64, 0.8, 0, .25, 'Bright pluck', {
  'I': 'E5:2 G5:2 C6:2 G5:2 E5:2 G5:2 D6:2 C6:2 | D5:2 G5:2 B5:2 G5:2 D5:2 G5:2 D6:2 B5:2 | C5:2 E5:2 A5:2 E5:2 C5:2 E5:2 C6:2 B5:2 | C5:2 F5:2 A5:2 F5:2 C6:2 A5:2 G5:2 A5:2',
  'A': 'E5:2 G5:2 C6:2! G5:2 E5:2 G5:2 D6:2! C6:2 | D5:2 G5:2 B5:2! G5:2 D5:2 G5:2 D6:2! B5:2 | C5:2 E5:2 A5:2! E5:2 C5:2 E5:2 C6:2! B5:2 | C5:2 F5:2 A5:2! F5:2 C6:2 A5:2 G5:2! A5:2',
  'B': 'E5:1 G5:1 C6:2! G5:2 E6:2 D6:2! C6:2 G5:2 C6:2 | D5:1 G5:1 B5:2! G5:2 D6:2 E6:2! D6:2 B5:2 G5:2 | C5:1 E5:1 A5:2! E5:2 C6:2 E6:2! D6:2 C6:2 A5:2 | C5:1 F5:1 A5:2! F5:2 C6:2 A5:2! C6:2 D6:2 G5:2',
  'O': 'E5:2 G5:2 C6:2 G5:2 E5:8 | D5:2 G5:2 B5:2 G5:2 D5:8 | C5:2, E5:2, A5:2, E5:2, C5:8, | C5:2, F5:2, A5:12,' }],
 ['piano', 52, 0.5, .1, -.2, 'Bouncing piano', {
  'A': 'C4+E4+G4:3! r:3 C4+E4+G4:2 r:2 C4+E4+G4:2 r:2 D4+G4:2 | B3+D4+G4:3! r:3 B3+D4+G4:2 r:2 B3+D4+G4:2 r:2 D4+G4:2 | C4+E4+A4:3! r:3 C4+E4+A4:2 r:2 C4+E4+A4:2 r:2 B3+E4:2 | C4+F4+A4:3! r:3 C4+F4+A4:2 r:2 C4+F4+A4:2 r:2 C4+F4+G4:2',
  'B': 'C4+E4+G4:2! r:1 C4+E4+G4:2 r:1 C4+E4+G4:2 r:2 C4+E4+G4:2 C5:2 D4+G4:2 | B3+D4+G4:2! r:1 B3+D4+G4:2 r:1 B3+D4+G4:2 r:2 B3+D4+G4:2 B4:2 D4+G4:2 | C4+E4+A4:2! r:1 C4+E4+A4:2 r:1 C4+E4+A4:2 r:2 C4+E4+A4:2 C5:2 B3+E4:2 | C4+F4+A4:2! r:1 C4+F4+A4:2 r:1 C4+F4+A4:2 r:2 C4+F4+A4:2 A4:2 C4+F4+G4:2',
  'O': 'C4+E4+G4:16 | B3+D4+G4:16 | C4+E4+A4:16, | C4+F4+A4:16,' }],
 ['808~Short', 29, 0.6, .1, 0, '808', {
  'A': 'C2:3! r:3 C2:2 r:2 E2:2 G1:2 C2:2 | G1:3! r:3 G1:2 r:2 B1:2 D2:2 G1:2 | A1:3! r:3 A1:2 r:2 C2:2 E2:2 A1:2 | F1:3! r:3 F1:2 r:2 A1:2 C2:2 B1:2',
  'B': 'C2:2! r:1 C2:2 r:1 C2:2 E2:2 G1:2 A1:2 B1:2 | G1:2! r:1 G1:2 r:1 G1:2 B1:2 D2:2 E2:2 D2:2 | A1:2! r:1 A1:2 r:1 A1:2 C2:2 E2:2 D2:2 C2:2 | F1:2! r:1 F1:2 r:1 F1:2 A1:2 C2:2 A1:2 G1:2' }],
 ['pizz', 55, 0.8, .3, -.4, 'Pizzicato', {
  'A': 'r:2 G4:2 r:2 G4:2 r:2 G4:2 E4:2 G4:2 | r:2 G4:2 r:2 G4:2 r:2 G4:2 D4:2 G4:2 | r:2 A4:2 r:2 A4:2 r:2 A4:2 E4:2 A4:2 | r:2 A4:2 r:2 A4:2 r:2 A4:2 C5:2 A4:2',
  'B': 'r:2 G4:2 C5:2 G4:2 r:2 G4:2 E4:2 G4:2 | r:2 G4:2 B4:2 G4:2 r:2 G4:2 D5:2 B4:2 | r:2 A4:2 C5:2 A4:2 r:2 A4:2 E5:2 C5:2 | r:2 A4:2 C5:2 A4:2 r:2 F4:2 A4:2 C5:2' }],
 ['bell~Vibraphone', 72, 0.75, .45, .4, 'Vibraphone', { 'B': 'G5:3 E5:3 C5:2 D5:4 E5:4 | G5:3 D5:3 B4:2 D5:4 G5:4 | A5:3 E5:3 C5:2 E5:4 C5:4 | A5:3 F5:3 C5:2 A5:4 G5:4' }],
 ['str', 64, 0.65, .6, -.25, 'Strings', { 'B': 'E5+C5:16 | D5+B4:16 | E5+C5:16 | C5+A4:12 D5+B4:4', 'O': 'E5+C5:16, | D5+B4:16, | C5+A4:16, | C5+A4:16,' }]]))
# ---- Atlanta trap: a brass line you can march to, church keys, and night music
NEW.append(score('Peachtree Brass', 'Atlanta trap', 'Triumphant', 140, 'i VI III VII', 'A', [
 ['brass', 52, 0.7, 0, -.2, 'Horn line', {
  'I': 'A3+C4+E4:6 r:2 A3+C4+E4:2 C4+E4:2 B3+D4:2 A3+C4:2 | A3+C4+F4:6 r:2 A3+C4+F4:2 C4+F4:2 B3+E4:2 A3+D4:2 | G3+C4+E4:6 r:2 G3+C4+E4:2 C4+E4:2 D4+F4:2 E4+G4:2 | G3+B3+D4:10 B3+D4:2 C4+E4:2 D4+G4:2',
  'A': 'A3+C4+E4:5! r:1 A3+C4+E4:2 r:2 C4+E4:2 B3+D4:2 A3+C4:2 | A3+C4+F4:5! r:1 A3+C4+F4:2 r:2 C4+F4:2 B3+E4:2 A3+D4:2 | G3+C4+E4:5! r:1 G3+C4+E4:2 r:2 C4+E4:2 D4+F4:2 E4+G4:2 | G3+B3+D4:5! r:1 G3+B3+D4:2 r:2 B3+D4:2 C4+E4:2 D4+G4:2',
  'B': 'A3+E4+A4:5! r:1 A3+E4+A4:2 r:1 C4+E4+C5:3! B3+E4+B4:2 A3+E4+A4:2 | A3+F4+A4:5! r:1 A3+F4+A4:2 r:1 C4+F4+C5:3! B3+F4+B4:2 A3+F4+A4:2 | G3+E4+G4:5! r:1 G3+E4+G4:2 r:1 C4+E4+G4:3! C4+F4+A4:2 E4+G4+C5:2 | G3+D4+B4:5! r:1 G3+D4+B4:2 r:1 B3+D4+G4:3! C4+E4+A4:2 D4+G4+B4:2',
  'O': 'A3+C4+E4:16 | A3+C4+F4:16 | G3+C4+E4:16, | G3+B3+D4:16,' }],
 ['808~Knock', 29, 0.6, .05, 0, '808', {
  'A': 'A1:6! r:2 A1:2 r:2 E1:2 A1:2 | F1:6! r:2 F1:2 r:2 C2:2 F1:2 | C2:6! r:2 C2:2 r:2 G1:2 C2:2 | G1:6! r:2 G1:2 r:2 D2:2 B1:2',
  'B': 'A1:4! r:2 A1:2 r:1 A1:3 E1:2 A1:2 | F1:4! r:2 F1:2 r:1 F1:3 C2:2 A1:2 | C2:4! r:2 C2:2 r:1 C2:3 G1:2 C2:2 | G1:4! r:2 G1:2 r:1 G1:3 D2:2 B1:2' }],
 ['strs', 64, 0.95, .3, .35, 'Running strings', {
  'A': 'A4:1! C5:1 E5:1 C5:1 A4:1 C5:1 E5:1 C5:1 A4:1! C5:1 E5:1 C5:1 B4:1 C5:1 D5:1 E5:1 | A4:1! C5:1 F5:1 C5:1 A4:1 C5:1 F5:1 C5:1 A4:1! C5:1 F5:1 C5:1 A4:1 B4:1 C5:1 D5:1 | G4:1! C5:1 E5:1 C5:1 G4:1 C5:1 E5:1 C5:1 G4:1! C5:1 E5:1 C5:1 C5:1 D5:1 E5:1 F5:1 | G4:1! B4:1 D5:1 B4:1 G4:1 B4:1 D5:1 B4:1 G4:1! B4:1 D5:1 G5:1 F5:1 E5:1 D5:1 B4:1',
  'B': 'A4:1! C5:1 E5:1 A5:1 E5:1 C5:1 A4:1 C5:1 E5:1! A5:1 C6:1 A5:1 E5:1 C5:1 D5:1 E5:1 | A4:1! C5:1 F5:1 A5:1 F5:1 C5:1 A4:1 C5:1 F5:1! A5:1 C6:1 A5:1 F5:1 C5:1 D5:1 F5:1 | G4:1! C5:1 E5:1 G5:1 E5:1 C5:1 G4:1 C5:1 E5:1! G5:1 C6:1 G5:1 E5:1 C5:1 D5:1 E5:1 | G4:1! B4:1 D5:1 G5:1 D5:1 B4:1 G4:1 B4:1 D5:1! G5:1 B5:1 G5:1 F5:1 E5:1 D5:1 B4:1' }],
 ['horn', 57, 1, .45, .3, 'Answering horns', {
  'A': 'r:8 E4:3 C4:3 E4:2 | F4:12 r:4 | r:8 G4:3 E4:3 C4:2 | D4:12 r:4',
  'B': 'r:6 E5:4! D5:2 C5:2 B4:2 | C5:10 A4:2 C5:4 | r:6 G5:4! E5:2 D5:2 C5:2 | D5:10 B4:2 G4:4' }],
 ['organ~Rave organ', 57, 0.25, .35, -.35, 'Organ stabs', {
  'A': 'r:2 A4+C5+E5:2 r:2 A4+C5+E5:2 r:2 A4+C5+E5:2 r:2 A4+C5+E5:2 | r:2 A4+C5+F5:2 r:2 A4+C5+F5:2 r:2 A4+C5+F5:2 r:2 A4+C5+F5:2 | r:2 G4+C5+E5:2 r:2 G4+C5+E5:2 r:2 G4+C5+E5:2 r:2 G4+C5+E5:2 | r:2 G4+B4+D5:2 r:2 G4+B4+D5:2 r:2 G4+B4+D5:2 r:2 G4+B4+D5:2',
  'B': 'r:2 A4+C5+E5:2! r:2 A4+C5+E5:2! r:2 A4+C5+E5:2! r:2 A4+C5+E5:2! | r:2 A4+C5+F5:2! r:2 A4+C5+F5:2! r:2 A4+C5+F5:2! r:2 A4+C5+F5:2! | r:2 G4+C5+E5:2! r:2 G4+C5+E5:2! r:2 G4+C5+E5:2! r:2 G4+C5+E5:2! | r:2 G4+B4+D5:2! r:2 G4+B4+D5:2! r:2 G4+B4+D5:2! r:2 G4+B4+D5:2!' }],
 ['choir', 57, 0.4, .65, 0, 'Choir', { 'B': 'E4+A4+C5:16 | F4+A4+C5:16 | E4+G4+C5:16 | D4+G4+B4:16', 'O': 'E4+A4:16, | F4+A4:16, | E4+G4:16, | D4+G4:16,' }],
 ['bell~Cathedral toll', 60, 0.6, .75, .2, 'Church bell', { 'B': 'A4:16 | F4:16 | C5:16 | G4:16' }]]))
NEW.append(score('Perimeter', 'Atlanta trap', 'After dark', 146, 'i i VI v', 'A', [
 ['flute~Lo-fi flute', 69, 0.6, 0, -.2, 'Dusty flute', {
  'I': 'E5:5 r:1 D5:2 C5:4 B4:4 | A4:6 B4:2 C5:8 | A5:5 r:1 G5:2 F5:4 C5:4 | B4:6 C5:2 B4:8',
  'A': 'E5:5! r:1 D5:2 C5:4 B4:4 | A4:6 B4:2 C5:8 | A5:5! r:1 G5:2 F5:4 C5:4 | B4:6 C5:2 B4:8',
  'B': 'E5:5! r:1 D5:2 C5:2 D5:2 E5:4 | A5:6! G5:2 E5:6 C5:2 | A5:5! r:1 G5:2 F5:2 E5:2 F5:4 | G5:6! F#5:2 E5:4 B4:4',
  'O': 'E5:5 r:1 D5:2 C5:8 | A4:16, | A5:5, r:1 G5:2, F5:8, | B4:16,' }],
 ['pad~Dread', 48, 0.38, 0, .1, 'Dark pad', { 'I': 'A3+C4+E4:16 | A3+C4+E4:16 | A3+C4+F4:16 | G3+B3+E4:16', 'A': 'A3+C4+E4:16 | A3+C4+E4:16 | A3+C4+F4:16 | G3+B3+E4:16', 'B': 'A3+C4+E4:16 | A3+C4+E4:16 | A3+C4+F4:16 | G3+B3+E4:16', 'O': 'A3+C4+E4:16 | A3+C4+E4:16 | A3+C4+F4:16 | G3+B3+E4:16' }],
 ['808', 29, 0.62, .05, 0, '808', {
  'A': 'A1:10! r:2 A1:2 r:2 | A1:10! r:2 G1:2 E1:2 | F1:10! r:2 F1:2 A1:2 | E1:10! r:2 B1:2 G1:2',
  'B': 'A1:7! r:1 A1:2 r:2 A1:2 C2:2 | A1:7! r:1 A1:2 r:2 G1:2 E1:2 | F1:7! r:1 F1:2 r:2 C2:2 A1:2 | E1:7! r:1 E1:2 r:2 B1:2 G1:2' }],
 ['pizz~Dusty', 57, 0.55, .3, .35, 'Pizzicato', {
  'A': 'A4:{t} C5:{t} E5:{t} r:4 C5:{t} A4:{t} E4:{t} r:4 | A4:{t} C5:{t} E5:{t} r:4 B4:{t} C5:{t} A4:{t} r:4 | A4:{t} C5:{t} F5:{t} r:4 C5:{t} A4:{t} F4:{t} r:4 | G4:{t} B4:{t} E5:{t} r:4 B4:{t} G4:{t} E4:{t} r:4'.format(t=T),
  'B': 'A4:{t}! C5:{t} E5:{t} C5:{t} A4:{t} E4:{t} A4:{t}! C5:{t} E5:{t} r:4 | A4:{t}! C5:{t} E5:{t} C5:{t} A4:{t} E4:{t} B4:{t}! C5:{t} D5:{t} r:4 | A4:{t}! C5:{t} F5:{t} C5:{t} A4:{t} F4:{t} A4:{t}! C5:{t} F5:{t} r:4 | G4:{t}! B4:{t} E5:{t} B4:{t} G4:{t} E4:{t} G4:{t}! B4:{t} E5:{t} r:4'.format(t=T) }],
 ['str', 45, 0.85, .5, -.35, 'Violas', { 'B': 'C4:12 D4:4 | C4:8 E4:8 | F4:12 C4:4 | E4:8 D4:4 B3:4' }],
 ['bell~Cathedral toll', 60, 0.8, .6, .4, 'Far bell', { 'B': 'A4:16 | r:8 E5:8 | F4:16 | r:8 B4:8' }],
 ['ep~Lo-fi', 60, 0.45, .4, .15, 'Late keys', {
  'A': 'r:6 C4+E4+G4:2 r:4 C4+E4+G4:4 | r:6 C4+E4+G4:2 r:8 | r:6 C4+E4+A4:2 r:4 C4+E4+A4:4 | r:6 B3+D4+G4:2 r:8',
  'B': 'r:6 C4+E4+G4:2 r:2 C4+E4+G4:2 B3+E4+G4:4 | r:6 C4+E4+G4:2 r:2 C4+E4+G4:6 | r:6 C4+E4+A4:2 r:2 C4+E4+A4:2 C4+F4+A4:4 | r:6 B3+D4+G4:2 r:2 B3+D4+G4:6' }]]))
NEW.append(score('Sunday Service', 'Atlanta trap', 'Soulful', 134, 'i iv VI V', 'A', [
 ['organ', 53, 0.6, 0, -.1, 'Church organ', {
  'I': 'A3+C4+E4+G4:12 A3+D4+G4:4 | A3+D4+F4:12 A3+C4+F4:4 | F3+A3+C4+E4:12 A3+C4+F4:4 | G#3+B3+E4:8 G#3+D4+E4:8',
  'A': 'A3+C4+E4+G4:6! r:2 A3+C4+E4:3 B3+D4+F4:3 C4+E4+G4:2 | A3+D4+F4:6! r:2 D4+F4+A4:3 C4+E4+G4:3 A3+D4+F4:2 | F3+A3+C4+E4:6! r:2 A3+C4+F4:3 B3+D4+G4:3 C4+F4+A4:2 | G#3+B3+E4:6! r:2 B3+D4+E4:4 G#3+D4+E4:4',
  'B': 'C4+E4+G4+A4:4! r:2 C4+E4+A4:2 E4+G4+C5:3! D4+F4+B4:3 C4+E4+A4:2 | D4+F4+A4+C5:4! r:2 D4+F4+A4:2 F4+A4+D5:3! E4+G4+C5:3 D4+F4+A4:2 | C4+F4+A4+E5:4! r:2 C4+F4+A4:2 C4+F4+A4:3! D4+G4+B4:3 C4+F4+A4:2 | B3+E4+G#4:4! r:2 B3+E4+G#4:2 D4+E4+B4:4! D4+G#4+E5:4',
  'O': 'A3+C4+E4+G4:16 | A3+D4+F4:16, | F3+A3+C4+E4:16, | G#3+B3+E4:16,' }],
 ['808~Clean', 29, 0.62, .1, 0, '808', {
  'A': 'A1:6! r:2 A1:2 C2:2 D2:2 E2:2 | D2:6! r:2 D2:2 C2:2 A1:2 G1:2 | F1:6! r:2 F1:2 A1:2 C2:2 D2:2 | E1:6! r:2 E1:2 G#1:2 B1:2 E1:2',
  'B': 'A1:4! r:2 A1:2 A1:2 C2:2 D2:2 E2:2 | D2:4! r:2 D2:2 F1:2 A1:2 C2:2 D2:2 | F1:4! r:2 F1:2 A1:2 C2:2 D2:2 C2:2 | E1:4! r:2 E1:2 G#1:2 B1:2 D2:2 G#1:2' }],
 ['piano', 64, 0.75, .3, .3, 'Gospel piano', {
  'A': 'r:8 E5:1 G5:1 A5:2 G5:1 E5:3 | r:8 A5:1 C6:1 D6:2 C6:1 A5:3 | r:8 A5:1 G5:1 F5:2 E5:1 C5:3 | r:6 B4:1 D5:1 E5:2 G#5:2 B5:4',
  'B': 'A5+E5:2! C5:1 D5:1 E5:2 G5:2 A5:1 C6:1 A5:2 G5:1 E5:3 | A5+F5:2! D5:1 E5:1 F5:2 A5:2 C6:1 D6:1 C6:2 A5:1 F5:3 | C6+A5:2! F5:1 G5:1 A5:2 C6:2 E6:1 C6:1 A5:2 G5:1 F5:3 | B5+G#5:2! E5:1 G#5:1 B5:2 D6:2 C6:1 B5:1 G#5:2 E5:4' }],
 ['choir', 57, 0.5, .35, .1, 'Choir', { 'A': 'E4+A4+C5:16 | F4+A4+D5:16 | E4+A4+C5:16 | E4+G#4+B4:16', 'B': 'E4+A4+C5:8 G4+C5+E5:8 | F4+A4+D5:8 A4+D5+F5:8 | E4+A4+C5:8 A4+C5+E5:8 | E4+G#4+B4:8 G#4+B4+E5:8', 'O': 'E4+A4+C5:16, | F4+A4+D5:16, | E4+A4+C5:16, | E4+G#4+B4:16,' }],
 ['brass', 53, 0.55, .6, -.35, 'Brass answers', { 'B': 'r:10 A3+E4+G4:2! r:2 A3+E4+A4:2! | r:10 A3+F4+A4:2! r:2 D4+F4+C5:2! | r:10 C4+F4+A4:2! r:2 A3+F4+C5:2! | r:8 B3+E4+G#4:4 D4+E4+B4:4!' }],
 ['str', 64, 0.85, .7, -.15, 'Strings', { 'B': 'A5:8 G5:4 E5:4 | F5:8 A5:8 | C6:6 A5:2 F5:8 | E5:8 G#5:4 B5:4' }]]))

# ---- the drums in the others become players that hold a note
KEEP = {  # score: [instrument, lowest note, name, level]
 'Iron Coast': ['strs', 31, 'Short basses', .9], 'Cathedral of Glass': ['piano', 33, 'Low piano', .7], 'Last Stand': ['strs', 31, 'Short basses', 1], 'Rooftop Chase': ['piano', 36, 'Low piano', .7], 'The Long Goodbye': ['harp', 38, 'Low harp', .6],
 'Something in the Walls': ['piano', 28, 'Low piano heartbeat', .7], 'Cold Case': ['piano', 31, 'Low piano', .6], 'Countdown': ['brass', 36, 'Low brass hits', .7], 'Dragon Road': ['pizz', 43, 'Low pizzicato', .9], 'First Light on Kepler': ['piano', 33, 'Low piano', .6],
 'Machine Prayer': ['strs', 33, 'Short basses', .9], 'Small Town Summer': ['pizz', 52, 'Light pizzicato', .45], 'Crown of Smoke': ['strs', 33, 'Short basses', .7], 'Reactor': ['strs', 38, 'Cellos', .8], 'Clockwork Parade': ['bsn', 41, 'Bassoon', .7],
 'Vesper Bells': ['strs', 33, 'Short basses', .7], 'Concrete Choir': ['strs', 36, 'Cellos', .8], 'Amen Corner': ['pizz', 45, 'Low pizzicato', .8], 'Harbour Lights': ['pizz', 45, 'Low pizzicato', .65], 'Half Life': ['brass', 36, 'Low brass hits', .7],
 'Neon Mile': ['pluck', 48, 'Echo pluck', .5], 'Salt and Iron': ['strs', 33, 'Short basses', .9], 'Under the Floorboards': ['piano', 28, 'Knocking piano', .6], 'Paper Crown': ['strs', 33, 'Short basses', .7], 'Rain on Tin': ['pizz', 50, 'Soft pizzicato', .5] }
def tune(p): return {k: re.sub('[1-9]', lambda m: {'1': '2', '2': '3'}.get(m[0], m[0]), v) for k, v in p.items()}
old = json.load(open(sys.argv[1])); new = {s[0]: s for s in NEW}; was = {}
for s in old['scores']:
    if s[0] in new: was[s[0]] = [-1] * len(s[5]); s[2:] = new[s[0]][2:]; continue
    P = []; w = []; done = False
    for p in s[5]:
        b = p[0].split('~')[0]
        if b in ('kit', 'taiko', 'cym', 'timp'):
            k = KEEP.get(s[0])
            if b == 'cym' or done or k is None: w.append(-1); continue
            done = True; p = [k[0], k[1], k[3], p[3], p[4], tune(p[5]) if b == 'taiko' else p[5], k[2]]
        w.append(len(P)); P.append(p)
    s[5] = P
    if w != list(range(len(w))): was[s[0]] = w
old['was'] = was      # where each part of the older scores went, for songs saved before
json.dump(old, open(sys.argv[2], 'w'), ensure_ascii=False, separators=(',', ':'))
def js(x):
    if isinstance(x, dict): return '{' + ','.join(f'{k}:{js(v)}' for k, v in x.items()) + '}'
    if isinstance(x, list): return '[' + ','.join(js(v) for v in x) + ']'
    return json.dumps(x, ensure_ascii=False)
open(sys.argv[3], 'w').write('const SCORES=[\n' + ',\n'.join(' ' + js(s) for s in old['scores']) + '];\nconst SCWAS={' + ','.join(json.dumps(k) + ':' + js(v) for k, v in was.items()) + '};')
# a strong beat shouldn't hold two notes a semitone apart
CT = {'m': [0, 3, 7], 'M': [0, 4, 7], 'D': [0, 4, 7]}
for s in NEW:
    for sec in 'AB':
        hits = {}
        for p in s[5]:
            t = p[5].get(sec, '')
            if not t.startswith('@'): continue
            n, h, ev = t[1:].split(';')
            for e in ev.split(' '):
                a, l, q, v = map(float, e.split(','))
                for k in range(0, 64, 4):
                    k2 = k % (16 * int(n))
                    if a <= k2 < a + l - .01 and l >= 2: hits.setdefault(k, []).append((int(q) % 12, p[6], int(q)))
        for k, L in sorted(hits.items()):
            for i in range(len(L)):
                for j in range(i):
                    if (L[i][0] - L[j][0]) % 12 in (1, 11): print(s[0], sec, 'beat', k / 4, L[i][1], L[j][1])
print(len(old['scores']), 'scores')
