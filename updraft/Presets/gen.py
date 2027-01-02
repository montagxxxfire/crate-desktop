# Updraft's sounds. Run it after changing one: python3 Presets/gen.py
# each: name, hint, mode, beats, tail, gap, [tension heat air width pulse chaos space impact], rises [type level a b start curve oct], hits [type level a b oct]
import os
R={k:i for i,k in enumerate('noise saws endless siren roll metal voices ticks engine tremolo wind data climb own'.split())};H={k:i for i,k in enumerate('boom slam subdrop crash clang stab braam glass thunder blast own'.split())};M={k:i for i,k in enumerate('risehit rise hit fall hitfall whoosh'.split())}
r=lambda t,l=.7,a=.5,b=.4,s=0,c=.5,o=0:(R[t],l,a,b,s,c,o)
h=lambda t,l=.7,a=.5,b=.4,o=0:(H[t],l,a,b,0,.5,o)
# a drawn curve on a layer: which (loud, high, open), its shape, and how far down and up it goes
W={k:i for i,k in enumerate('straight late early steps waves hill down'.split())};V={'loud':0,'high':1,'open':2}
d=lambda layer,*c:layer+tuple((V[a],W[b],(list(x)+[0,1])[0] if x else 0,x[1] if len(x)>1 else 1) for a,b,*x in c)
G=[('Festival',[
 ('Hands Up','Saws, snares, and everyone knows what’s next','risehit',32,3,.5,[.6,.25,.6,.65,0,0,.4,.6],[r('saws',.7,.55,.5),r('noise',.6,.6,.2),r('roll',.75,.6,.3)],[h('boom',.8,.5,.5),h('crash',.7,.7,.6),h('stab',.5,.5,.6)]),
 ('Main Stage','Sixteen beats of pure noise and hope','risehit',16,3,0,[.7,.35,.65,.7,0,0,.45,.65],[r('noise',.75,.7,.35),r('saws',.65,.6,.6),r('siren',.35,.5,.3,.3)],[h('slam',.8,.4,.5),h('crash',.75,.8,.7)]),
 ('Confetti','Bright and sweet, with a plucked climb','risehit',16,3,.25,[.5,.1,.8,.6,0,0,.5,.45],[r('climb',.75,.6,.5),r('noise',.5,.7,.1),r('voices',.45,.6,.4)],[h('crash',.7,.8,.8),h('glass',.5,.6,.7),h('boom',.6,.4,.3)]),
 ('Pulse Check','Chopped faster until it can’t be','risehit',16,2.5,0,[.55,.3,.6,.6,.85,0,.3,.6],[r('saws',.75,.6,.5),r('noise',.6,.6,.3)],[h('slam',.8,.5,.6),h('crash',.65,.6,.6)]),
 ('Two Bar Warning','Short and to the point','risehit',8,2,0,[.65,.3,.6,.6,0,0,.35,.55],[r('noise',.75,.6,.3),r('roll',.7,.6,.3),r('saws',.45,.5,.4)],[h('boom',.8,.4,.5),h('crash',.7,.6,.6)]),
 ('Endless Summer','It never stops going up','risehit',32,3.5,.5,[.5,.15,.6,.6,0,0,.5,.5],[r('endless',.75,.6,.5),r('voices',.5,.6,.5),r('noise',.45,.6,.1,.4)],[h('crash',.75,.8,.6),h('stab',.5,.6,.6),h('boom',.7,.5,.3)]),
 ('Sing It Back','A choir on the way up','risehit',16,4,.5,[.35,.05,.6,.7,0,0,.65,.5],[r('voices',.8,.6,.6),r('tremolo',.5,.5,.3),r('noise',.35,.6,0,.5)],[h('stab',.7,.7,.5),h('crash',.6,.8,.5),h('boom',.6,.5,.2)]),
 ('Snare Ladder','All drums, no apologies','risehit',16,2,.25,[.6,.3,.55,.45,0,0,.3,.6],[r('roll',.9,.7,.5,0,.35),r('roll',.5,.3,.7,.5,.5,0),r('noise',.4,.5,.1,.5)],[h('slam',.85,.5,.6),h('crash',.6,.5,.6)])]),
('Drum and bass',[
 ('Amber Alert','A siren over the breaks','risehit',32,2.5,.5,[.6,.4,.5,.5,0,.15,.35,.6],[r('siren',.7,.5,.5),r('noise',.6,.5,.4),r('roll',.5,.5,.3,.5)],[h('slam',.85,.6,.5),h('subdrop',.7,.5,.5),h('crash',.5,.5,.5)]),
 ('Engine Trouble','Revs, misfires, lets go','risehit',16,2.5,.25,[.7,.6,.45,.45,0,.35,.25,.7],[r('engine',.8,.6,.5),r('noise',.45,.5,.5,.2),r('data',.35,.5,.5,.4)],[h('slam',.9,.7,.5),h('subdrop',.75,.6,.6)]),
 ('Reload','Pull up and go again','risehit',8,2,0,[.75,.5,.5,.5,0,.5,.3,.65],[r('siren',.6,.6,.7),r('noise',.6,.5,.4),r('engine',.5,.5,.4)],[h('blast',.8,.5,.5),h('boom',.8,.5,.5)]),
 ('Night Bus Home','Wet, slow, blue','risehit',32,4,.5,[.35,.1,.45,.7,0,0,.7,.4],[r('wind',.7,.6,.4),r('voices',.5,.4,.5),r('endless',.4,.4,.2)],[h('boom',.7,.6,.2),h('crash',.45,.8,.4)]),
 ('Neuro Window','Cold, chopped and precise','risehit',16,2,0,[.65,.55,.5,.55,.6,.3,.2,.65],[r('engine',.7,.7,.3),r('data',.5,.6,.4,.25),r('metal',.5,.6,.6)],[h('slam',.85,.7,.7),h('clang',.5,.4,.3)]),
 ('Liquid Air','Soft strings and a big breath','risehit',16,4,.25,[.3,0,.7,.7,0,0,.65,.35],[r('tremolo',.65,.5,.2),r('noise',.6,.6,0),r('climb',.35,.5,.5)],[h('crash',.65,.9,.7),h('boom',.55,.5,.1)]),
 ('Jungle Gate','Gated noise and a dub hit','risehit',16,4,0,[.45,.35,.5,.5,.7,.2,.6,.55],[r('noise',.75,.5,.5),r('ticks',.55,.5,.4)],[h('thunder',.7,.7,.5),h('boom',.8,.6,.3)]),
 ('One Bar Panic','There isn’t time for anything else','risehit',4,1.5,0,[.9,.5,.65,.6,0,.3,.25,.6],[r('noise',.8,.7,.4,0,.3),r('siren',.5,.6,.6,0,.3)],[h('slam',.85,.5,.7),h('crash',.55,.4,.6)])]),
('Cinematic',[
 ('Trailer One','The door opens. It’s very big','risehit',16,6,.5,[.4,.3,.45,.7,0,0,.65,.85],[r('metal',.7,.5,.4),r('tremolo',.6,.5,.6),r('wind',.4,.5,.3)],[h('braam',.8,.7,.5),h('boom',.9,.9,.4),h('crash',.5,.9,.4)]),
 ('In a World','Low brass and not much else','hit',16,8,0,[.5,.35,.4,.6,0,0,.6,.9],[],[h('braam',.9,.9,.5),h('boom',.9,1,.3),h('thunder',.5,.8,.5)]),
 ('Ticking Clock','Something is about to happen','risehit',16,5,1,[.4,.1,.5,.5,0,0,.5,.75],[r('ticks',.8,.5,.5),r('tremolo',.55,.4,.7),r('endless',.35,.3,.3,.3)],[h('boom',.9,.8,.5),h('clang',.45,.8,.2)]),
 ('Held Breath','Rises, stops, waits, lands','risehit',16,6,2,[.35,.1,.5,.7,0,0,.55,.85],[r('metal',.75,.6,.3),r('voices',.5,.4,.6),r('noise',.4,.5,0,.3)],[h('boom',1,.9,.4),h('crash',.5,.9,.3),h('stab',.4,.7,.3)]),
 ('Glass Ceiling','Strings up to it, then through it','risehit',8,5,0,[.6,.2,.7,.7,0,0,.6,.6],[r('tremolo',.75,.7,.7),r('metal',.6,.7,.5)],[h('glass',.9,.8,.9),h('boom',.7,.7,.3),h('clang',.35,.6,.7)]),
 ('Cathedral','Voices in a very large room','risehit',16,9,.5,[.3,0,.55,.8,0,0,.95,.6],[r('voices',.8,.5,.7),r('wind',.4,.4,.2)],[h('stab',.7,.9,.3),h('boom',.7,.9,.1)]),
 ('Storm Front','Wind first, then the weather','risehit',32,9,.25,[.4,.25,.45,.8,0,.1,.7,.8],[r('wind',.85,.6,.8),r('noise',.4,.3,.2,.3),r('endless',.35,.2,.2)],[h('thunder',1,1,.8),h('crash',.35,.8,.2)]),
 ('Small Hero','Quiet, but it means it','risehit',8,5,.25,[.3,0,.5,.6,0,0,.6,.45],[r('tremolo',.7,.4,.3),r('climb',.5,.4,.6)],[h('stab',.7,.8,.4),h('boom',.5,.7,.1)])]),
('Dark',[
 ('Below Deck','Metal under pressure','risehit',16,5,.5,[.35,.45,.3,.5,0,.15,.55,.75],[r('engine',.7,.3,.4),r('metal',.6,.3,.6,0,.5,-1)],[h('clang',.7,.9,.1,-1),h('boom',.9,.8,.2)]),
 ('It Followed Me','Whispers and something low','risehit',32,6,1,[.3,.2,.35,.8,0,.25,.75,.7],[r('voices',.6,.2,.9,0,.5,-1),r('wind',.6,.8,.7),r('ticks',.35,.3,.2,.3)],[h('thunder',.7,.8,.6),h('braam',.6,.8,.7)]),
 ('Insect Wing','Thin, close, unpleasant','risehit',8,3,0,[.7,.35,.75,.75,0,.35,.35,.5],[r('tremolo',.6,.9,1,0,.5,1),r('data',.5,.8,.7),r('noise',.4,.7,.9)],[h('blast',.7,.4,.8),h('boom',.7,.5,.3)]),
 ('Black Box','The last thing it recorded','risehit',16,4,.25,[.5,.7,.4,.5,.3,.8,.35,.6],[r('data',.7,.5,.8),r('siren',.45,.4,.8),r('noise',.5,.4,.5)],[h('blast',.85,.6,.9),h('subdrop',.8,.7,.6)]),
 ('Drowning','Slowly, from underneath','risehit',16,7,0,[.25,.3,.1,.6,0,0,.8,.7],[r('endless',.8,.1,.15,0,.3),r('engine',.45,.1,.2,0,.5,-1)],[h('boom',1,1,0),h('subdrop',.7,1,.3)]),
 ('Exorcism','Everybody at once','risehit',16,5,.25,[.8,.6,.55,.8,0,.5,.65,.75],[r('voices',.85,.7,1),r('siren',.4,.5,1),r('metal',.5,.6,.8)],[h('braam',.8,.8,.9),h('blast',.6,.6,.6),h('crash',.4,.7,.4)])]),
('Techno',[
 ('Warehouse Air','Noise, and lots of room','risehit',32,4,0,[.45,.3,.5,.55,0,0,.65,.5],[r('noise',.85,.5,.45),r('endless',.35,.4,.2)],[h('boom',.8,.5,.2),h('crash',.5,.7,.4)]),
 ('Strobe','On, off, on, off','risehit',16,2,0,[.5,.45,.6,.5,1,0,.3,.5],[r('noise',.75,.6,.4),r('siren',.5,.5,.1)],[h('slam',.85,.6,.4)]),
 ('Acid Drip','Runs up the wall','risehit',16,2.5,0,[.7,.65,.55,.45,0,.15,.3,.5],[r('climb',.8,.7,.3),r('engine',.45,.6,.2,.3)],[h('slam',.8,.5,.5),h('clang',.35,.4,.5)]),
 ('Assembly Line','Clockwork in a hurry','risehit',16,3,.25,[.5,.4,.5,.5,0,.2,.45,.6],[r('ticks',.85,.6,.7),r('metal',.55,.5,.7)],[h('clang',.75,.6,.3),h('slam',.8,.5,.4)]),
 ('Steam Valve','Lets go sideways','risehit',8,3,0,[.6,.35,.75,.7,0,0,.5,.45],[r('noise',.85,.8,.7),r('wind',.4,.9,.5)],[h('blast',.85,.7,.2),h('boom',.6,.5,.2)]),
 ('Long Tunnel','Thirty-two beats with no lights','risehit',32,5,.5,[.4,.25,.35,.7,.2,0,.8,.6],[r('wind',.7,.5,.3),r('noise',.6,.4,.3,.2),r('roll',.35,.3,.6,.6)],[h('boom',.9,.7,.2),h('thunder',.4,.7,.4)])]),
('Glitch',[
 ('Bad Cable','It comes and goes','risehit',8,2,0,[.6,.5,.6,.65,.4,.9,.25,.55],[r('data',.75,.7,.8),r('noise',.5,.6,.4)],[h('blast',.8,.3,.8),h('slam',.8,.5,.6)]),
 ('Buffer Overflow','Repeats itself, repeats itself','risehit',16,2,.25,[.65,.4,.6,.6,0,1,.3,.6],[r('saws',.7,.6,.5),r('roll',.6,.6,.3),r('data',.4,.6,.5)],[h('slam',.85,.5,.7),h('glass',.5,.3,.6)]),
 ('Dial Up','Shaking hands with a modem','risehit',8,2,0,[.5,.3,.7,.5,0,.6,.2,.45],[r('data',.8,.9,.6),r('siren',.5,.7,.9)],[h('blast',.7,.2,.9),h('clang',.4,.2,.9)]),
 ('Tape Eater','Chewed on the way up','risehit',16,3,0,[.45,.55,.3,.5,.2,.75,.5,.5],[r('voices',.7,.4,.6),r('endless',.5,.4,.5)],[h('thunder',.6,.4,.7),h('boom',.75,.5,.3)]),
 ('Arcade Fire Exit','Coins everywhere','risehit',8,2,0,[.8,.2,.85,.6,0,.4,.3,.4],[r('climb',.8,.9,.7),r('data',.5,.9,.3)],[h('glass',.8,.4,1),h('slam',.6,.3,.6)])]),
('Going down',[
 ('Power Cut','Everything winds down','fall',8,1.5,0,[.6,.3,.5,.6,0,0,.5,.5],[r('saws',.75,.6,.4),r('noise',.5,.5,.2)],[]),
 ('After the Drop','A hit, and the air leaving','hitfall',16,1.5,0,[.45,.2,.55,.7,0,0,.6,.6],[r('noise',.7,.5,.2),r('endless',.4,.4,.3)],[h('boom',.85,.7,.4),h('crash',.7,.9,.6)]),
 ('Falling Lift','Floor by floor','fall',16,1.5,0,[.8,.35,.4,.5,0,.1,.5,.5],[r('siren',.6,.4,.4),r('engine',.6,.4,.4)],[]),
 ('Exhale','Soft landing','fall',16,1.5,0,[.25,0,.6,.8,0,0,.75,.3],[r('wind',.7,.5,.3),r('voices',.45,.5,.4)],[]),
 ('Shattered','Breaks, then drips','hitfall',8,1.5,0,[.5,.15,.8,.75,0,.1,.65,.55],[r('metal',.6,.7,.7),r('ticks',.5,.8,.3)],[h('glass',.95,.9,1),h('clang',.4,.7,.7)]),
 ('Sub Station','All weight','hitfall',8,1.5,0,[.5,.4,.15,.3,0,0,.3,.9],[r('endless',.7,0,.3,0,.3)],[h('subdrop',1,1,.7),h('slam',.7,.4,.3)])]),
('Hits and passes',[
 ('Front Door','Kicked in','hit',4,2,0,[.5,.4,.5,.5,0,0,.3,.8],[],[h('slam',1,.6,.6),h('blast',.6,.4,.5),h('boom',.7,.5,.3)]),
 ('Meteor','From a long way up','hit',4,7,0,[.5,.4,.45,.8,0,0,.75,1],[],[h('boom',1,1,.5),h('thunder',.8,1,.7),h('crash',.5,1,.4)]),
 ('Gong Show','Struck once','hit',4,8,0,[.5,.1,.5,.7,0,0,.7,.6],[],[h('clang',.9,1,.1,-1),h('boom',.6,.8,.1)]),
 ('Champagne','Cheers','hit',4,3,0,[.5,0,.85,.8,0,0,.5,.4],[],[h('glass',.8,.6,.9),h('crash',.6,.6,.9),h('stab',.4,.5,.8)]),
 ('Orchestra Hit','That one, but ours','hit',4,2.5,0,[.5,.2,.6,.6,0,0,.5,.6],[],[h('stab',1,.6,.7),h('slam',.5,.3,.4),h('crash',.35,.5,.5)]),
 ('Fly By','Left to right, quickly','whoosh',4,1,0,[.6,.15,.6,.9,0,0,.35,.5],[r('noise',.85,.6,.3,0,.4),r('wind',.5,.6,.3)],[]),
 ('Camera Move','A small swish','whoosh',2,.5,0,[.4,0,.7,.7,0,0,.2,.3],[r('noise',.8,.6,.1,0,.3)],[]),
 ('Ship Passing','Slow and heavy','whoosh',8,2,0,[.35,.3,.3,.8,0,0,.6,.6],[r('engine',.7,.3,.3,0,.4,-1),r('wind',.5,.4,.3)],[])]),
('From the keys',[
 ('Key Lift','Saws that climb from the note you hold','rise',16,1,0,[.45,.2,.6,.65,0,0,.45,.5],[r('saws',.8,.55,.5),r('noise',.45,.6,.2)],[],'keys'),
 ('Play Me Up','Two bars, and every key is a new one','risehit',8,3,0,[.5,.2,.6,.6,0,0,.45,.55],[r('climb',.8,.6,.5),r('saws',.5,.5,.4)],[h('stab',.8,.6,.6),h('boom',.7,.5,.3)],'keys'),
 ('Brass Keys','Low brass on every note','hit',4,5,0,[.5,.3,.45,.6,0,0,.55,.8],[],[h('braam',.95,.75,.5),h('boom',.6,.7,.2)],'keys'),
 ('Stab Organ','A chord that lands where you press','hit',4,2,0,[.5,.15,.6,.6,0,0,.45,.5],[],[h('stab',1,.55,.65),h('crash',.25,.4,.6)],'keys'),
 ('Bell Tower','Struck metal, tuned','hit',4,6,0,[.5,.05,.55,.7,0,0,.7,.5],[],[h('clang',1,.95,.4),h('glass',.25,.6,.3)],'keys'),
 ('Sub on Keys','A floor for each note','hit',4,2.5,0,[.5,.3,.3,.2,0,0,.15,.8],[],[h('subdrop',1,.7,.3),h('slam',.45,.3,.4)],'keys'),
 ('Choir on Keys','Ooh to ahh to eee, in your key','rise',8,1.5,0,[.2,0,.6,.75,0,0,.7,.4],[d(r('voices',.9,.6,.5),('loud','early',.15,1)),r('tremolo',.35,.5,.2)],[],'keys'),
 ('Slow Siren Keys','Follows your hand and then runs off','fall',8,1.5,0,[.5,.3,.5,.55,0,0,.5,.4],[r('siren',.8,.5,.4),r('endless',.4,.5,.4)],[],'keys')]),
('Drawn by hand',[
 ('Staircase','Four steps, each one louder','risehit',16,3,0,[.6,.25,.6,.6,0,0,.4,.6],[d(r('saws',.8,.6,.4),('loud','steps',.15,1),('high','steps')),d(r('noise',.5,.6,.2),('loud','steps',.05,1))],[h('slam',.8,.5,.5),h('crash',.6,.6,.6)]),
 ('Tide','Comes in and goes out on the way','risehit',32,4,.5,[.4,.1,.6,.75,0,0,.65,.5],[d(r('wind',.8,.5,.4),('loud','waves')),d(r('tremolo',.6,.5,.3),('loud','waves',.1,1),('open','waves',.35,1))],[h('crash',.6,.9,.5),h('boom',.7,.6,.2)]),
 ('Up and Over','Goes up, comes down, lands anyway','risehit',16,3,0,[.6,.2,.55,.6,0,0,.5,.6],[d(r('siren',.6,.5,.2),('high','hill')),d(r('noise',.7,.6,.3),('open','straight',.25,1))],[h('boom',.9,.6,.4),h('crash',.6,.7,.6)]),
 ('Opening Night','A dark filter, all the way open by the drop','risehit',16,3,0,[.3,.35,.65,.7,0,0,.4,.6],[d(r('saws',.85,.9,.5),('open','late',.2,1),('loud','early',.3,1)),d(r('roll',.45,.6,.3),('open','late',.3,1))],[h('stab',.75,.6,.7),h('slam',.7,.4,.5)]),
 ('Closing Door','Shuts on you, then opens the floor','risehit',8,3,.25,[.3,.2,.6,.6,0,0,.5,.8],[d(r('noise',.9,.8,.3),('open','down',.15,1),('loud','early',.2,1))],[h('boom',1,.8,.4),h('clang',.4,.6,.2)]),
 ('Backwards Ladder','Falls while it gets louder','risehit',16,3,0,[.75,.3,.55,.6,0,0,.45,.6],[d(r('climb',.8,.6,.5),('high','down')),r('metal',.55,.6,.4)],[h('thunder',.7,.7,.4),h('boom',.8,.6,.3)]),
 ('Morse','Three swells and a slam','risehit',8,2,0,[.5,.5,.6,.5,.3,0,.3,.7],[d(r('engine',.8,.6,.4),('loud','waves')),d(r('data',.5,.6,.3),('loud','waves'))],[h('slam',1,.6,.6),h('blast',.5,.5,.4)]),
 ('Long Fuse','Nothing, nothing, nothing, everything','risehit',32,4,0,[.7,.4,.6,.7,0,0,.5,.8],[d(r('noise',.9,.7,.3),('loud','late',0,1),('open','late',.2,1)),d(r('endless',.5,.5,.4),('loud','late')),r('ticks',.35,.4,.5)],[h('boom',1,.9,.5),h('crash',.7,.9,.6)])]),
('Jungle and breaks',[
 ('Rewind Selecta','Sirens and a dub chamber','risehit',16,5,.5,[.5,.35,.5,.65,0,.2,.7,.6],[r('siren',.65,.5,.7),d(r('noise',.55,.5,.5),('loud','waves'))],[h('thunder',.7,.8,.5),h('subdrop',.8,.6,.5)]),
 ('Sub Pressure','It gets lower as it gets closer','risehit',8,2.5,0,[.6,.45,.3,.4,0,0,.3,.85],[d(r('engine',.8,.35,.3,0,.4,-1),('high','down')),r('noise',.3,.3,.1,.3)],[h('subdrop',1,.8,.7),h('slam',.6,.5,.5)]),
 ('Dust and Steel','Old cymbals, played the wrong way','risehit',8,2,0,[.3,.4,.55,.55,0,.15,.4,.5],[r('metal',.85,.45,.5),r('roll',.5,.4,.6,.4)],[h('crash',.8,.6,.5),h('boom',.7,.4,.5)]),
 ('Ragga Alarm','Short, loud, twice as fast by the end','risehit',4,2,0,[.6,.5,.6,.5,.5,0,.35,.6],[r('siren',.8,.7,.6),r('ticks',.45,.6,.5)],[h('blast',.8,.5,.4),h('boom',.85,.5,.5)]),
 ('Deep Water','A pad that surfaces','rise',32,2,0,[.2,0,.5,.8,0,0,.75,.3],[d(r('voices',.6,.4,.6),('open','late',.25,1)),r('wind',.5,.4,.3),r('endless',.35,.3,.1)],[])]),
('Trap and hip-hop',[
 ('Two Beat Tag','In and out before the line starts','risehit',2,1.5,0,[.6,.3,.6,.6,0,0,.3,.6],[r('noise',.85,.7,.3)],[h('boom',.9,.5,.5),h('glass',.4,.4,.6)]),
 ('Eight Oh Hate','A sub that slides off the table','hit',4,3,0,[.5,.6,.3,.3,0,0,.1,1],[],[h('subdrop',1,.9,.9),h('slam',.7,.5,.6)]),
 ('Haunted Hallway','A music box going upstairs','risehit',8,4,.5,[.35,0,.6,.7,0,0,.75,.5],[r('climb',.7,.7,.9),r('voices',.4,.3,.8)],[h('clang',.6,.8,.6),h('boom',.8,.7,.2)]),
 ('Tape Stop','Runs out of battery','fall',4,1,0,[.9,.4,.45,.4,0,0,.2,.4],[r('saws',.8,.5,.3),r('engine',.5,.4,.2)],[]),
 ('Drill Sergeant','A roll that turns into a wall','risehit',8,2,.25,[.7,.4,.5,.5,0,0,.25,.7],[d(r('roll',.95,.6,.3),('high','down')),r('noise',.4,.5,.1,.5)],[h('slam',.9,.6,.7),h('subdrop',.8,.7,.6)]),
 ('Money Counter','Ticks, faster, gone','risehit',4,1.5,0,[.6,.1,.75,.7,0,.2,.3,.45],[r('ticks',.9,.7,.7),r('data',.4,.7,.5,.4)],[h('clang',.6,.4,.8),h('boom',.7,.4,.4)])])]
o=['// Made by Presets/gen.py. Change that, not this.','#pragma once','#include "Core.h"','namespace up','{','inline Layer drawn (Layer q, int lane, int k, float lo, float hi) { for (int i = 0; i < Pts; ++i) q.c[lane][i] = lo + (hi - lo) * shapeAt (k, (float) i / (Pts - 1)); q.drawn |= 1 << lane; return q; } inline State fromKeys (State s) { s.follow = true; return s; }','struct Preset { const char* name; const char* hint; int group; State s; };',f'constexpr int NumGroups = {len(G)}, NumPresets = {sum(len(g[1]) for g in G)};','static const char* const kGroup[NumGroups] = { '+', '.join(f'"{g[0]}"' for g in G)+' };','inline const Preset& preset (int i)','{','    static const auto L = [] (int t, float l, float a, float b, float st, float c, int oct) { Layer q; q.type = t; q.on = l > 0; q.level = l > 0 ? l : 0.7f; q.a = a; q.b = b; q.start = st; q.curve = c; q.oct = oct; return q; };','    static const auto S = [] (int mode, int beats, float tail, float gap, float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, Layer a, Layer b, Layer c, Layer d, Layer e, Layer f, Layer g) { State s; s.mode = mode; s.beats = beats; s.tail = tail; s.gap = gap; const float m[Macros] = { m0, m1, m2, m3, m4, m5, m6, m7 }; for (int i = 0; i < Macros; ++i) s.m[i] = m[i]; const Layer l[Layers] = { a, b, c, d, e, f, g }; for (int i = 0; i < Layers; ++i) s.l[i] = l[i]; return s; };','    static const Preset P[NumPresets] = {']
f=lambda v:(('%g'%v)+('' if '.' in '%g'%v else '.')+'f')
for gi,(gn,P) in enumerate(G):
  for n,hint,mode,beats,tail,gap,m,rs,hs,*more in P:
    assert len(m)==8,n; rs=list(rs)+[(0,0,.5,.4,0,.5,0)]*(4-len(rs)); hs=list(hs)+[(0,0,.5,.4,0,.5,0)]*(3-len(hs))
    for k,x in enumerate(rs):
      if x[1]==0: rs[k]=([0,1,4,2][k],0,.5,.4,0,.5,0)
    for k,x in enumerate(hs):
      if x[1]==0: hs[k]=([0,3,5][k],0,.5,.4,0,.5,0)
    def one(x):
      t,l,a,b,s,c,oc=x[:7];q='L (%d, %s, %s, %s, %s, %s, %d)'%(t,f(l),f(a),f(b),f(s),f(c),oc)
      for lane,k,lo,hi in x[7:]: q=f'drawn ({q}, {lane}, {k}, {f(lo)}, {f(hi)})'
      return q
    q=f'S ({M[mode]}, {beats}, {f(tail)}, {f(gap)}, '+', '.join(f(x) for x in m)+', '+', '.join(map(one,rs+hs))+')'
    if more: q=f'fromKeys ({q})'
    o.append(f'        {{ "{n}", "{hint}", {gi}, {q} }},')
o+=['    };','    return P[i < 0 || i >= NumPresets ? 0 : i];','}','} // namespace up','']
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../Source/Presets.h'),'w').write('\n'.join(o));print(sum(len(g[1]) for g in G),'sounds')
