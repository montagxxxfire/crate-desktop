# The drummer's ways of playing and every named groove. Run it after a change: python3 Presets/grooves.py
# A bar is "kick|snare": X hard, x medium, o ghost, f flam, d drag, 2 a fast double, . nothing
# hats: X loud, x normal, o soft, O open, . nothing. hand: what the right hand is on. foot: the hat pedal
import os
GR=['Jungle and breaks','Drum and bass','Funk and soul','Hip-hop','Rock and punk','House and disco','Latin and Caribbean','Jazz','Pop and electronic']
OLD=[0,0,1,1,0,2,1,1,3,2,0,1]   # groups of the twelve it started with
# turnarounds to share, by feel
T={'funk':["X..X......X.....|....X..o.x..X.xx","X.x.......X.X...|....X..o.x..f.x.","X.....X...X.....|.o..X..o.o.xX.2."],
'rock':["X.......X.X.....|....X.......XxXx","X...X...X.......|....X...X.x.XXxx","X.X.....X...X...|....X..x..x.f.ff"],
'half':["X..x......x.....|........X..x.x.x","X.....x.........|...o....X..d..2.","X..x..x..x......|........X...x2x2"],
'four':["X...X...X...X...|....X..o.x..X.xx","X...X...X.......|....X...x.x.f.xx","X...X...X...X.X.|....X......xX.2."],
'soft':["X.........x.....|....x..o.o..x.ox","X..x......x.....|....x.....o.x..d","X......x..x.....|....x..o.o..f..."],
'dnb':["X.........X.....|....X..o.x..X.xx","X..x......X.x...|.o..X..x.o..Xoxo","X......X..X.....|....X.....x.X.2."],
'latin':["X..x..x.X..x..x.|x..x..x...x.x.xx","X.....x.X.......|..x..x..x.x.xx2.","X..x..X...x.....|x..x..x.2.x.f..."],
'jazz':["x.........x.....|..o..x.o..x.oXox","x.....o.........|.o.x..o.x.o.x.xx","x..x............|...o.x...x.x2x2."],
'wild':["X.x.X.x.X.......|.x.x.x.x.2222222","X..X..X..X..X.X.|..x..x..x..x.x.2","XXXX....XXXX....|....XXXX....2222"]}
# name, about, group, keeper, tempo it's played at, swing, busy, ghosts, loose, kit, tape, feel, [mains], [answers], extras
F=[
('Darkside','Cold, ride up front, a snare that arrives early',0,1,(132,146),.03,.5,.6,.35,3,2,'dnb',["X.X.......X..X..|....X..o.o..X...","X..X......X.....|...oX....o.oX..x","X.X....x..X.....|....X..x.o..X..o"],["X.X.......X..X..|....X..o.oX.....","X..X....x.X.....|.o..X..o.o..X.x.","X......X..X..x..|....X..o.x..X..o"]),
('Atmospheric','Airy breaks with space left for pads',0,1,(130,144),.06,.35,.75,.45,6,4,'dnb',["X.........X.....|....X..o.o..x..o","X.x.......X.....|....X..o.o.o.x..","X.........x.X...|.o..X..o....X..o"],["X......x..X.....|....X....o..x.o.","X.x.........X...|....X..o.o..x..o","X.........X..x..|.o..X..o.o......"]),
('Ragga chop','Kicks in clumps, snares on the run',0,2,(126,140),.04,.7,.5,.4,1,1,'wild',["X.XX......X.X...|....X..X....X..X","X..X..X...X.....|....X..x.X..X...","XX....X...X..X..|....X.......X.X."],["X.X...X.X.X.....|....X..X....X.X.","X..X......XX....|..x.X..X.x..X..X","X.X.X.....X.....|....X..x..X.X..x"]),
('Edit rush','Sounds like someone had a sampler and no patience',0,1,(150,168),0,.85,.8,.3,3,3,'wild',["X.x..x..X..x.x..|....X.o2.o.X..o.","X..x.xX...x..X..|..o.X..o2..oX.x.","X.x.X...x.X...x.|...xX..o.X..2..o"],["X...x.X..x..X...|.o..X.2..o.X..oo","..X..x..X.x...x.|X..o..X..o2.X..o","X.xx....X..x....|....X..X.o.oX2.."]),
('Slow break','The same funk, before anyone sped it up',0,1,(96,110),.12,.5,.8,.5,0,0,'funk',["X.X.......XX....|....X..o.o..X..o","X.X.....x.X.....|....X..o.oo.X..o","X..X......X.....|.o..X..o.o..X.o."],["X.X.......X.....|....X..o.o....X.","X..x..X...X.....|.o..X..o.o.oX..o","X.X....x..X..x..|....X..o.o..X..o"]),
('Jump-up','A bouncing kick and a snare like a door',1,0,(164,176),.02,.45,.3,.15,2,6,'dnb',["X......X..X.....|....X.......X...","X..X......X.....|....X.......X..x","X.....X...X.....|....X.......X..."],["X......X..X..X..|....X.......X...","X..X...X..X.....|....X.......X.x.","X.....X..X......|....X..o....X..x"]),
('Neuro engine','Machine-tight, kicks between the kicks',1,3,(168,178),0,.65,.4,.08,2,6,'dnb',["X..x......X..x..|....X....o..X..o","X.....x...X.x...|....X..o....X...","X.x.......X....x|....X.......X.o."],["X..x...x..X.....|....X..o.o..X..o","X.....x...X..x..|....X....o..X.oo","X.x..x....X.....|....X..o....X..x"]),
('Liquid drive','Ride and ghosts, smooth as glass',1,1,(164,176),.06,.45,.85,.25,6,4,'dnb',["X.........X.....|.o..X..o.o.oX..o","X..x......X.....|....X.oo.o..X.o.","X.........X...x.|.o..X..o.oo.X..o"],["X......x..X.....|.o..X..o.o..X.oo","X..x......X..x..|....X..o.o.oX...","X.........x.X...|.o..X.o..o..X..o"]),
('Minimal','Hardly there, and that is the point',1,4,(164,174),.04,.2,.2,.15,2,6,'soft',["X.........x.....|....X.......X...","X...............|....X.......X...","X.........x.....|....X..........."],["X......x........|....X.......X...","X.........x..x..|....X.......X...","X.........x.....|....X.......x..o"]),
('Jungle techno','Four to the floor underneath, chaos on top',1,2,(136,150),.03,.6,.6,.25,4,2,'four',["X...X...X...X...|..o.X..x.o..X..x","X...X...X..xX...|....X..o.X..X.o.","X..xX...X...X...|..x.X..o.o.xX..o"],["X...X..xX...X...|....X..X.o..X.o.","X...X...X...X.x.|.o..X..o.x..X..X","X...X...X...X...|..o.X..o.ox.X..o"]),
('On the one','The downbeat is the law. Everything else answers it',2,0,(98,114),.08,.5,.7,.35,1,1,'funk',["X..X..x...X.....|....X..o.o..X..o","X.x...X...X..x..|....X..o....X.o.","X.....X..x......|....X..o.o.oX..."],["X..X......x..X..|.o..X..o....X..o","X.....x...X.X...|....X..o.oo.X...","X.x...X......x..|....X....o..X.oo"]),
('Second line','A parade going round the corner',2,0,(92,108),.2,.6,.85,.55,0,0,'latin',["X..x..X...x.X...|x.oxo.X.o.X.o.xo","X..x..X..x..X...|o.x.ox.o.Xo.x.o.","X...x.X...X..x..|x.oxo.x.oX.ox.o."],["X..x..X...x.....|.ox.ox.oX.ox.oX.","X.....X..x..X...|x.ox..x.o.Xo.ox.","X..x....x.X.X...|o.xo.xo.X.o.xoX."]),
('Linear funk','One thing at a time, never two together',2,0,(94,108),.05,.55,.5,.3,1,6,'funk',["X..X..X...X..X..|.o..X..o.o..X.o.","X...x.X..X..x...|..o.X..o..o.X..o","X..x....X..x.X..|.o..X.o..o..X..o"],["X.X...X..X....X.|...oX..o..o.X.o.","X..X..x...X.X...|.o..X..o.o.o.X..","X....X..X.X.....|..o.X.o....oX.oo"],{'hats':'.xo..xo.x.ox..x.'}),
('Go-go','Swung hard, congas implied, never stops',2,0,(96,106),.28,.5,.6,.4,1,1,'funk',["X..X..X...X.....|....X..x....X..o","X..X....X.X.....|....X..o.o..X..x","X.....XX..X.....|....X..o....X.o."],["X..X..X...X..X..|....X..x.o..X..o","X..X..x.X.......|....X..o.o..X.x.","X.....X...XX....|....X..x....X..o"]),
('Boogaloo','Rim, cowbell arm, and a push into the one',2,1,(112,126),.06,.5,.5,.35,0,0,'funk',["X..x..X...X...x.|....x..x....x.x.","X.....X..x....X.|...x..x....x..x.","X..X......X...X.|....X..o.x..X..."],["X..x..X.....X...|....x..x.x..x...","X.....X...X...X.|...x..x.x..x..x.","X..X..x...X.....|....X..o.x..X.x."]),
('Northern stomp','Snare on all four, a tambourine in your head',2,0,(120,134),.02,.3,.2,.2,1,1,'rock',["X.......X.X.....|X...X...X...X...","X...x...X...x...|X...X...X...X..o","X.X.....X.X.....|X...X...X...X..."],["X.......X.X...x.|X...X...X...X.x.","X...X...X.X.....|X...X...X...X...","X..x....X.......|X...X...X..xX..."]),
('Slow soul','Late, soft, and entirely sure of itself',2,0,(66,80),.14,.3,.5,.45,5,1,'soft',["X.........X.....|....X.......X..o","X..x......X.....|....X..o....X...","X.......X.X.....|....X.......X.o."],["X......x..X.....|....X..o....X..o","X.........X..x..|....X....o..X...","X..x....X.......|....X..o.o..X..."]),
('Ghost-note shuffle','Half-time shuffle with a whole second drummer in the ghosts',2,0,(84,98),.33,.35,1,.35,1,5,'half',["X.....x...x.....|.o..o...X.o...o.","X..x......X.....|..o...o.X..o..o.","X.....x.....x...|.o.o....X.o..o.o"],["X..x..x.........|..o..o..X..o.o..","X.........x..x..|.o..o...X.o...oo","X.....x...x.....|..o...o.X..o..d."]),
('Boom bap','Kick, snare, head nod',3,0,(86,96),.18,.3,.35,.35,5,1,'funk',["X.......x.X.....|....X.......X...","X..X......X.....|....X.......X..o","X.....x...X.....|....X.......X..."],["X.......x.X..x..|....X..o....X...","X..X....x.......|....X.......X.o.","X.X.......X.....|....X.......X..o"]),
('Drunk pocket','Everyone arrives at a different time, on purpose',3,0,(78,92),.22,.45,.6,1,5,1,'funk',["X..x....x.X.....|....X..o....X..o","X......x..X..x..|....X....o..X...","X.x.....X..x....|....X..o.o..X..."],["X..x......X...x.|....X.......X.oo","X.....x..xX.....|....X..o....X..o","X.......x..X.x..|....X....oo.X..."]),
('West coast','Laid back, kicks that roll forward',3,0,(88,98),.08,.45,.3,.25,2,5,'funk',["X..x..X...X.....|....X.......X...","X.....X.X..x....|....X.......X..x","X..X..x.X.......|....X..o....X..."],["X..x..X...X..x..|....X.......X.o.","X.....X.X.X.....|....X..o....X...","X..X....X..x..x.|....X.......X..."]),
('Trap kit','Live drums doing what the machine does',3,3,(70,78),0,.45,.15,.1,4,6,'half',["X.....x..X......|........X.......","X..x......X..X..|........X.......","X.....X....x....|........X......x"],["X..X..x.........|........X.....x.","X.........X..x..|........X.......","X.....x..X...X..|........X..o...."],{'hats':'xxxxxxOxxxxxxxxx'}),
('Drill kit','Snares where you least want them',3,0,(70,74),.02,.5,.2,.15,4,6,'half',["X.....x....X....|......X.......X.","X..x......X.....|......X.....x.X.","X.....X..x......|......X..x....X."],["X..X......x..x..|......X.......X.","X.....x...X..X..|......X...x...X.","X..x.....X......|......X......xX."],{'hats':'x..x..x.x..x..xo'}),
('Trip-hop','Slow, dusty, ride cymbal and regret',3,1,(74,88),.12,.35,.6,.5,5,1,'soft',["X.x.......X.....|....X..o....X..o","X......x..X.....|....X..o.o..X...","X.........X.x...|....X..o....X.o."],["X.x....x..X.....|....X....o..X..o","X......x......x.|....X..o.o..X..o","X..x......X.....|....X..o....X..."]),
('Arena rock','One big kick, one big snare, one big room',4,0,(104,122),0,.25,.1,.2,4,7,'rock',["X.......X.X.....|....X.......X...","X.....X.X.......|....X.......X...","X.X.....X.......|....X.......X..."],["X.......X.X...X.|....X.......X...","X.....X.X.X.....|....X.......X...","X.X.....X..X....|....X.......X.x."]),
('Garage punk','Too fast, slightly wrong, perfect',4,2,(160,184),0,.5,.1,.5,4,3,'rock',["X.X...X.X.X...X.|....X.......X...","X.....X.X.X.....|....X.......X...","X.X...X.X.......|....X.......X.X."],["X.X...X.X.X.....|....X.......X.X.","X.....X.X.....X.|....X...X...X...","X.X.X...X.X...X.|....X.......X..."]),
('Heavy half-time','The riff is slow. The feet are not',4,0,(132,150),0,.55,.1,.15,4,7,'half',["X.XX......X.X...|........X.......","X..X..X...XX....|........X.......","XX....X.....X.X.|........X......."],["X.XX..X...X.....|........X...x...","X..X..X..X..X...|........X.......","XX.X......XX....|........X.....x."]),
('Motorik','A road with no corners',4,0,(132,146),0,.25,.05,.08,2,4,'rock',["X.X...X.X.X...X.|....X.......X...","X.X.X...X.X.X...|....X.......X...","X.X...X.X.X...X.|....X.......X..."],["X.X...X.X.X.X...|....X.......X...","X.X...X.X.X...X.|....X.......X..o","X.X.X.X.X.X...X.|....X.......X..."]),
('Surf','Double snare, wet hair',4,1,(148,168),0,.3,.05,.25,0,4,'rock',["X.......X.......|....X.X.....X...","X.......X.X.....|....X.X.....X...","X.......X.......|....X.X.....X.X."],["X.......X.......|....X.X...x.X...","X..X....X.......|....X.X.....X...","X.......X.X.....|....X.......X.X."]),
('Indie dance','Hats wide open, shoes untied',4,2,(112,126),0,.35,.15,.2,2,6,'four',["X...X...X...X...|....X.......X...","X..xX...X..xX...|....X.......X...","X...X...X.X.X...|....X.......X..."],["X...X..xX...X...|....X.......X..o","X...X...X...X.x.|....X.......X...","X..xX...X...X...|....X..o....X..."]),
('Shuffle boogie','Twelve bars long and it smells of beer',4,0,(112,132),.33,.3,.15,.3,0,0,'rock',["X...x...X...x...|....X.......X...","X.....x.X.....x.|....X.......X...","X.......X.....x.|....X.......X..."],["X.....x.X...x...|....X.......X..o","X...x...X.....x.|....X.......X...","X.......X.....x.|....X.....x.X..."]),
('Blast','Both feet, both hands, no mercy',4,1,(188,210),0,.9,0,.1,2,6,'wild',["X.X.X.X.X.X.X.X.|.X.X.X.X.X.X.X.X","XXXXXXXXXXXXXXXX|....X.......X...","X.X.X.X.X.X.X.X.|X.X.X.X.X.X.X.X."],["XXXXXXXXXXXXXXXX|....X.......X.X.","X.X.X.X.XXXXXXXX|.X.X.X.X....X...","XX.XXX.XXX.XXX.X|....X.......X..."]),
('Disco four','Mirror ball, open hats, strings arriving late',5,2,(112,124),.02,.35,.2,.15,1,5,'four',["X...X...X...X...|....X.......X...","X...X...X...X...|....X.......X..o","X...X...X..xX...|....X.......X..."],["X...X...X...X..x|....X.......X...","X...X...X...X...|....X..o....X.o.","X..xX...X...X...|....X.......X..."],{'hats':'x.O.x.O.x.O.x.O.'}),
('House, live','A kick you can lean on and a drummer having fun',5,2,(118,126),.1,.45,.45,.2,2,5,'four',["X...X...X...X...|....X..o....X..o","X...X...X...X...|....X..o.o..X...","X...X..xX...X...|....X....o..X..o"],["X...X...X...X.x.|....X..o.o..X..o","X...X...X...X...|.o..X..o....X.o.","X...X...X..xX...|....X..o.o..X..o"]),
('UK garage, live','Skips the second kick and winks at you',5,0,(126,134),.24,.4,.5,.2,2,6,'four',["X.........X.....|....X.......X..o","X.....x...X.....|....X..o....X...","X..x......X..x..|....X.......X..o"],["X......x..X.....|....X..o.o..X...","X.........X..x..|....X....o..X.x.","X.....x......x..|....X..o....X..o"],{'hats':'x.Ox.xO.x.Ox..O.'}),
('Broken beat','West London, five in the morning, wrong foot first',5,0,(118,130),.16,.6,.7,.3,2,5,'funk',["X..x..X......X..|....x..X..o.X..o","X.....x..X..x...|...oX..o.X...o..","X..X....x.X.....|..o...X..o..X..o"],["X..x......X..x..|....X..o.X..o..X","X.....X..x......|..o.X..o...X..o.","X..X..x......X..|...o..X.o..oX..."]),
('Breakbeat house','A break wearing a house suit',5,2,(122,132),.05,.5,.5,.25,1,2,'funk',["X.X.......X.....|....X..o....X..o","X..X....X.X.....|....X..o.o..X...","X.X...X...X.....|....X.......X..o"],["X.X.......X..X..|....X..o.o..X..o","X..X......X.....|....X..x....X.o.","X.X...X.x.X.....|....X..o....X..."]),
('Techno, live','Nobody can do this for an hour. He can',5,3,(128,140),0,.3,.25,.08,2,6,'four',["X...X...X...X...|....x..o....x..o","X...X...X...X...|..o....o..o....o","X...X...X...X...|....x.......x..."],["X...X...X...X..x|....x..o.o..x..o","X...X...X.X.X...|..o....o..o.x..o","X...X...X...X...|....x..o....x.o."]),
('Bossa','Cross-stick and a foot that never stops',6,4,(120,140),.03,.35,0,.2,6,4,'soft',["X..xX..xX..xX..x|x..x..x...x..x..","X..xX..xX..xX..x|..x..x..x..x..x.","X...X..xX...X..x|x..x..x...x..x.."],["X..xX..xX..xX..x|..x.x..x..x..x..","X...X..xX..xX...|x..x..x..x..x...","X..xX..xX...X..x|x...x.x...x.x..."]),
('Samba','Snare rolls downhill, kick is a heartbeat',6,0,(100,118),.1,.5,.9,.3,6,4,'latin',["x..xX..xx..xX..x|XooxooXooxXooxoo","x..xX..xx..xX..x|ooXooXooXoXooXoo","x..xX..xx..xX..x|XooXooXoXooXoXoo"],["x..xX..xx..xX..x|oXooXooXoXooXooX","x..xX...x..xX..x|XooxooXoXooXooXo","x..xX..xx..xX...|ooXoXooXooXoXoXo"]),
('Songo','Everything falls between the beats',6,1,(96,112),.02,.55,.6,.25,6,5,'latin',["...X..X....X..X.|....x..o.x..x..o","...X..x...X...X.|..o.X..o.o.ox...","X..X..X......X..|....X.oo.x..o..o"],["...X..X....X..X.|..o.x..oX...x.o.","...X..X...x..X..|....X..o.o.oX..o","X..x..X....X..X.|..o.x..o.x..o..o"]),
('Afrobeat','Kick and snare in a long argument, both right',6,0,(104,120),.06,.65,.75,.35,0,0,'latin',["X..x..X...X..x..|..o..oX..o..x..o","X.x...X..X....x.|...o.oX.o..oX...","X.....X.x.X..X..|..o.x..o.oX..o.o"],["X..x..X....X..x.|..o..oX..ox...o.","X.x..X....X.x...|...o..X.o..ox..o","X..X..x...X..X..|.o..oX..o..oX..o"],{'hats':'x.xxx.xxx.xxx.xO'}),
('One drop','The one is missing. That is where it lives',6,0,(68,80),.16,.3,.3,.4,0,0,'soft',["........X.......|........X.......","........X.......|...o....X......o","........X.....x.|........X......."],["........X.......|......o.X...o...","........X..x....|........X.......","......x.X.......|........X.....o."],{'stick':1}),
('Steppers dub','Four kicks, one rimshot, an echo that lasts all night',6,0,(68,78),.14,.3,.4,.35,0,0,'soft',["X...X...X...X...|........X.......","X...X...X...X...|...o....X...o...","X...X...X...X...|........X.....o."],["X...X...X...X...|......o.X..o....","X...X...X...X.x.|........X.......","X...X...X...X...|........X...x..."],{'stick':1}),
('Dancehall','Three against four until your hips get it',6,0,(92,104),.02,.4,.2,.2,2,6,'latin',["X..x..X.X..x..X.|......x.......x.","X.....X.X.....X.|...X..x....X..x.","X..X..X...X...X.|......X.......X."],["X..x..X.X..x..X.|......x....x..x.","X.....X.X..X..X.|...X..x....X....","X..X..X.....X...|......X...x...X."]),
('Dembow','Boom, chk, boom, chk, forever',6,0,(88,98),0,.3,.15,.12,2,6,'latin',["X...X...X...X...|...X..X....X..X.","X...X...X...X...|...X..X....X..X.","X...X...X...X..x|...X..X....X..X."],["X...X...X...X...|...X..X....X..Xo","X...X...X.X.X...|...X..X....X..X.","X...X...X...X...|...X..X..o.X..X."]),
('Baile','Rio, a sound truck, a beat with its elbows out',6,0,(126,134),0,.5,.15,.15,2,3,'latin',["X..X....X.......|...X..X.X..X..X.","X..X..X.........|......X.X..X..X.","X.....X.X.......|...X..X....X.XX."],["X..X....X..X....|...X..X.X..X..X.","X..X..X...X.....|......X.X..X.XX.","X.....X.X..X....|...X..X....X..X."]),
('Soca','Jump, and do not stop jumping',6,0,(150,164),0,.35,.3,.15,2,6,'four',["X...X...X...X...|...x..X....x..X.","X...X...X...X...|..xX..X...xX..X.","X...X...X...X...|...x..X....x..Xo"],["X...X...X...X...|...x..X.o..x..X.","X...X...X...X.X.|..xX..X...xX..X.","X...X...X...X...|...x..X....x.xX."]),
('Swing ride','Ting, ting-a-ting, and comments from the left hand',7,1,(150,190),.33,.3,.5,.4,6,4,'jazz',["o...o...o...o...|......o.........","o...o...o...o..x|..........x.....","o...o...o...o...|...x......o....."],["o...o...o.x.o...|......x.......o.","o...o...o...o...|..o........x....","o..xo...o...o...|......o...x....."],{'hats':'X...X.x.X...X.x.','foot':'....x.......x...'}),
('Hard bop','The left hand has opinions and will be heard',7,1,(180,220),.3,.45,.7,.45,6,4,'jazz',["x.....x.........|...x..o...x...o.","x..x......x.....|......x..x...x..","x.........x..x..|..x...x.....x..."],["x......x........|..x..x....o.x...","x..x............|......x...x..x.x","x.....x...x.....|...x..x..x......"],{'hats':'X...X.x.X...X.x.','foot':'....x.......x...'}),
('Brushes','A slow dance in an empty bar',7,4,(62,76),.3,.1,.3,.35,6,4,'soft',["x.........x.....|....x.......x...","x...............|....x..o....x...","x.......x.......|....x.......x..o"],["x.........x.....|....x....o..x...","x......o........|....x.......x...","x.......x.......|....x..o....x..o"]),
('Nu-jazz','Ride, rim and a break that went to music school',7,1,(112,132),.1,.6,.85,.35,6,4,'jazz',["X..x..x...X..x..|..o.X.oo.o..x..o","X.....x..x..x...|.oo.x..o.oX..o.o","x..X......x..X..|..o.X..o.oo.X.o."],["X..x......x.x...|.o..X.oo..o.X..o","X.....x..X......|..o.X..o.ox..oo.","x..x..X......x..|.oo.X..o..X..o.o"]),
('Straight pop','Does its job so well you forget it is there',8,0,(96,118),0,.25,.05,.1,2,6,'rock',["X.......X.X.....|....X.......X...","X.....X.X.......|....X.......X...","X.......X.......|....X.......X..."],["X.......X.X.....|....X.......X..o","X.....X.X.X.....|....X.......X...","X.......X..X....|....X.......X..."]),
('Ballad','Big snare, long room, lighters up',8,0,(62,76),0,.2,.1,.2,4,7,'soft',["X.........X.....|....X.......X...","X.......X.X.....|....X.......X...","X.....x...X.....|....X.......X..."],["X.........X..x..|....X.......X...","X.......X.......|....X.......X..o","X.....x.X.......|....X.......X..."]),
('Synth-pop','Locked to the sequencer, slightly in love with it',8,0,(112,128),0,.3,.05,.03,2,5,'four',["X...X...X...X...|....X.......X...","X.....X.X.....X.|....X.......X...","X...X.X.X...X...|....X.......X..."],["X...X...X...X.X.|....X.......X...","X.....X.X...X...|....X.......X...","X...X...X...X...|....X.......X.X."]),
('Tribal toms','Right hand on the floor tom, lights low',8,0,(96,116),0,.5,.2,.25,4,7,'rock',["X.......X.X.....|....X.......X...","X..X..X...X.....|............X...","X.....X.X.......|....X.......X..x"],["X.......X.X...X.|....X.......X...","X..X..X..X......|............X.x.","X.....X.X..X....|....X.......X..."],{'hats':'X.xoX.xxX.xoX.xx','hand':'lnTomLo'}),
('Post-rock swell','Quiet, quiet, quiet, then all of it',8,1,(108,128),0,.4,.35,.3,0,4,'rock',["X.......x.......|........X.......","X.....x.X.......|........X....o.o","X.......X.X.....|....o...X......."],["X.......x..x....|........X...o...","X.....x.X.....x.|....o...X.......","X...X...X.X.....|........X..o.o.o"]),
('Footwork kit','Triplets arguing with sixteenths at 160',8,3,(152,162),0,.75,.3,.12,2,6,'wild',["X..X..X.X..X..X.|........X.......","X..X..X..X..X...|......x.X.....x.","XX..X...XX..X...|....x...X...x..."],["X..X..X.X..XX.X.|........X...x...","X..X..X..X..X.X.|....x...X.......","XX..X..XX...X..X|........X.....x."]),
('Glitch hop','Falls down the stairs and lands on its feet',8,2,(84,98),.1,.65,.4,.2,3,3,'wild',["X..xX.....X..x..|....X..2....X.o.","X.X....x.XX.....|....X.......X2.o","X.....xX..x.X...|....X..o.2..X..."],["X..x..XX..X.....|....X.2...o.X..o","X.X..x....X.X...|....X..o..2.X...","X....xX.x..X....|..o.X.......X.22"]),
]
# named grooves: which player, then what's different. b busy, g ghosts, f fills, s swing, l loose, v vary, d dynamics, k kit, t tape, n bars, c crash
NOLD=12
names={f[0]:NOLD+i for i,f in enumerate(F)}; O=['Jungle tumble','Old-school hardcore','Two-step','Rollers','Drumfunk','Tambourine funk','Steppers','Halftime','Hip-hop break','Jazz funk','Rush','Rimshot liquid']
for i,n in enumerate(O): names[n]=i
S={
'Jungle tumble':'Tumble dry|Leave the ride on,g=.9 l=.7|Warehouse stairs,k=3 t=3 b=.7|Six in the morning,g=.5 b=.3 t=4|Tape of a tape,t=1 l=.8',
'Old-school hardcore':'Foghorn lullaby|Smiley badge,b=.7 f=.9|White gloves,k=2 t=2|Motorway rave,b=.35 s=0|Chemist’s break,t=3 k=4',
'Two-step':'Straight down the line|Commuter,g=.2 b=.25|Shop shutter,k=4 t=5|Last train,g=.75 s=.08|Clean slate,t=4 g=.1 n=2',
'Rollers':'Ball bearing|Conveyor,g=1 b=.4|Nightclub carpet,k=5 t=1|Treadle,s=.16|Low gear,b=.3 g=.7 n=2',
'Drumfunk':'Sentence fragment|Footnotes,g=1 v=1|Tape splice,t=3 b=.95|Argument in a lift,k=3|Marginalia,b=.5 g=.9 t=4',
'Tambourine funk':'Gospel bus|Church fete,k=0 t=0|Sunday best,t=6 k=2|Hand me downs,t=1 l=.7|Tin roof,k=3 b=.7',
'Steppers':'Kerb crawler|Pallet jack,b=.6|March of the bins,k=4 t=7|Soft boots,g=.9 t=4|Metronome’s cousin,g=.1 l=.05 n=1',
'Halftime':'Long corridor|Empty car park,g=.3 t=7|Slow lift,k=5 b=.3|Overpass,b=.8|Lead boots,k=4 t=3',
'Hip-hop break':'Stoop|Corner shop,k=1 t=1|Cassette only,t=0 l=.9|Flat tyre,l=1 s=.24|Fresh crease,k=2 t=5 l=.2',
'Jazz funk':'Smoke ring|Left hand talking,g=1|Cufflinks,t=5 k=6|After the second set,b=.35 l=.7|Window seat,t=4 b=.5 n=2',
'Rush':'Fire drill|Dropped cutlery,v=1|Too much coffee,b=1 f=1|Alarm clock,k=3|Three minutes left,t=2 n=2',
'Rimshot liquid':'Dew|Ferry crossing,g=.7|Glasshouse,t=4 k=6|Quiet carriage,b=.2|Tide table,b=.6 s=.1',
'Darkside':'Cold store|Fog lamp,t=3|Blackout blind,b=.75|Under the arches,t=7 k=4|Strip light,k=2 g=.3',
'Atmospheric':'Low cloud|Weather station,g=1|Glider,b=.2 t=4|First frost,k=6|Drift net,s=.12 b=.5',
'Ragga chop':'Sound clash|Loud hailer,t=3|Dubplate,t=1 k=1|Wheel up,f=1 b=.9|Yard sale,b=.5 n=2',
'Edit rush':'Scissors|Cut and shut,v=1 b=1|Paper jam,t=3|Hiccups,n=2 b=.7|Shredder,k=4 t=2',
'Slow break':'Before the speed|Forty-five,t=1|Dust jacket,t=0 k=5|Barbershop,g=1|Long way home,b=.3 s=.18',
'Jump-up':'Space hopper|Bouncy castle,b=.6|Rubber stamp,k=4 t=5|Elbow,g=.5|Lunch money,n=2 b=.3',
'Neuro engine':'Torque|Servo,g=.1 l=0|Ball joint,b=.85|Black box,t=3|Cold weld,k=4 b=.5',
'Liquid drive':'Coast road|Bottle green,g=1|Wet tarmac,t=5|Open window,t=4 b=.6|Afterglow,b=.3 l=.4',
'Minimal':'One chair|White wall,b=.1|Dial tone,g=.5|Spare key,n=2|Blank page,t=4 b=.25',
'Jungle techno':'Two clubs at once|Steam room,t=3|Lorry park,k=4 b=.8|Night bus,g=.9|Conveyor fire,f=1',
'On the one':'Press the one|Horn section not included,k=0 t=0|Tight trousers,k=1 b=.7|Good foot,g=1|Say it once,b=.3 n=2',
'Second line':'Umbrella|Funeral going home,b=.4|Brass not included,k=0 l=.8|Parade route,f=1|Porch,g=1 t=0',
'Linear funk':'One at a time|Single file,b=.35|Zip,k=2 t=5|Turnstile,v=1|Typewriter,g=.9 l=.1',
'Go-go':'District line|Lunch hour,s=.33|Conga line,b=.75|Long set,n=2 g=.8|Block party,t=1 k=5',
'Boogaloo':'New suit|Latin quarter,b=.7|Two-tone,t=1|Side door,g=.2 b=.35|Cha-cha heels,k=3',
'Northern stomp':'Talc on the floor|All-nighter,b=.5|Bowling shoes,t=1|Hand claps not included,k=2 t=5|Last coach,n=2',
'Slow soul':'Candle end|Sorry,b=.15|Velvet,t=4 k=6|Two in the morning,g=.8|Rain on a bonnet,l=.8 t=1',
'Ghost-note shuffle':'Ghost town|Rocking chair,s=.28|Loaded dice,b=.55|Second drummer,g=1 t=5|Sunday gravy,k=5 t=1',
'Boom bap':'Headnod|Sixteen bars,n=4 b=.45|Crate digger,t=1 k=0|Cold lamp,k=1|Notebook,g=.7 s=.24',
'Drunk pocket':'Left on read|Loose change,b=.7|Cardigan,t=0 k=6|Kitchen floor,k=5 t=1 g=.9|Not quite,s=.3 l=.8',
'West coast':'Palm shadow|Hydraulics,b=.65|Ocean view,t=4|Parking lot,k=4|Gold rims,n=2 g=.5',
'Trap kit':'Marble floor|Big coat,k=4 t=7|Strobe,b=.7|Chandelier,t=4 n=2|Gate code,g=.4',
'Drill kit':'Stairwell|Grey tracksuit,b=.35|South side,k=2|Sliding door,s=.08 b=.7|Concrete,t=3',
'Trip-hop':'Harbour|Wet wool,l=.8|Ashtray,t=1 k=0|Blue lamp,g=.9|Slow lift down,b=.2 n=2',
'Arena rock':'Row Z|Stadium,t=7 c=.9|Leather jacket,b=.45|Practice amp,t=5 k=2|Encore,f=1',
'Garage punk':'Broken string|Three chords,b=.3|Bus shelter,t=0|House show,k=0 l=.8|Borrowed van,f=1 b=.7',
'Heavy half-time':'Tectonic|Basement,t=3|Slow bulldozer,b=.35|Iron gate,k=4 t=5|Landslide,f=1 b=.8',
'Motorik':'Autumn autobahn|Lay-by,n=2|Dashboard,t=5|Cruise control,l=0 b=.1|Petrol station,t=1',
'Surf':'Board wax|Lifeguard,b=.5|Pier,t=0|Undertow,t=7|Postcard,n=2',
'Indie dance':'Student union|Cloakroom,b=.55|Glitter,t=5|Fire exit,t=7 k=4|Sticky floor,g=.5',
'Shuffle boogie':'Jukebox|Bar fight,b=.55|Long neck,t=0|Truck stop,k=4 t=7|Peanut shells,l=.6',
'Blast':'Snowstorm|Both barrels,t=3|Cold church,t=7|Paint stripper,k=3|Thirty seconds,n=2',
'Disco four':'Roller rink|Satin,t=4|Coat check,b=.55|Champagne socialist,k=2 t=6|Last dance,f=1',
'House, live':'Terrace|Deep end,g=.8|Ice bucket,b=.25|Sunday roast,s=.18 t=1|Loft party,t=4 k=6',
'UK garage, live':'Champagne trainers|Sunday scene,s=.3|Taxi office,b=.6|Kebab shop,g=.8|Smart shoes only,k=2 t=5',
'Broken beat':'Wrong foot|Upstairs room,g=1|West end of the line,b=.8|Co-op,t=1|Odd socks,s=.24',
'Breakbeat house':'Brighton rock|Piano not included,b=.7|Hot water,t=3|Green fields,t=4|Van full of speakers,k=4',
'Techno, live':'Shift work|Hangar,t=7|Nine to five,b=.5|Steel toe,k=4|Tunnel,g=.6 n=2',
'Bossa':'Small hours|Balcony,b=.55|Paper umbrella,t=5|Shade,b=.15|Linen suit,s=.1',
'Samba':'Downhill|Feathers,g=1 b=.7|Six deep,k=0|Beach football,t=0|Day two,l=.6',
'Songo':'Between|Mango,b=.75|Wrong side of the clave,v=1|Shirt sleeves,t=4|Domino table,g=.9',
'Afrobeat':'Long argument|Shrine,t=0 b=.8|Generator,l=.6|Market day,g=1|Twelve minutes,n=4 v=.9',
'One drop':'Missing|Veranda,g=.6|Zinc fence,t=1|Hammock,b=.15|Coconut water,s=.24',
'Steppers dub':'Echo chamber|String vest,t=1|Siren optional,t=3|Heavy boots,k=4 t=7|Lion’s yard,g=.7',
'Dancehall':'Bashment|Gas,b=.6|Street corner,t=1|Hip injury,v=.9|School run,n=2',
'Dembow':'Forever|Summer fling,b=.5|Balaclava,t=3|Rooftop,t=4|Wet hair,g=.4',
'Baile':'Sound truck|Elbows,b=.75|Alley,t=1|Flip-flops,k=3|Red light,n=2',
'Soca':'Road march|Glitter in the eyes,f=1|Fete,b=.6|Two flags,g=.6|Carnival Tuesday,t=1',
'Swing ride':'Ting|Walking home,b=.15|Club sandwich,g=.8|Cigarette burn,t=0|Upright,t=5',
'Hard bop':'Opinionated|Blue label,t=0|Fast talker,b=.7|Narrow tie,t=5|Second solo,v=1 g=.9',
'Brushes':'Empty bar|Coat on,b=.25|Snow outside,t=4|Ice melting,l=.6|Goodnight,n=2',
'Nu-jazz':'Music school|Turtleneck,b=.4|Night class,g=1|Record shop cafe,t=1|Glass elevator,t=5',
'Straight pop':'Radio edit|Chorus one,b=.4|Chorus two,t=6 c=.9|Verse,b=.1 n=2|Bridge,g=.5',
'Ballad':'Key change|Rain scene,t=4|Power cut,b=.35|Slow clap,f=1|End credits,t=7',
'Synth-pop':'Shoulder pads|Neon,t=6|Night drive,b=.5|Chrome,k=3|Calculator,l=0 n=1',
'Tribal toms':'Torchlight|Bonfire,b=.75|War room,t=7 k=4|Rain dance,g=.6|Low ceiling,t=5',
'Post-rock swell':'Nearly|Lighthouse,t=7|Fog signal,b=.2|All of it,f=1 b=.7 c=1|Shoreline,g=.7',
'Footwork kit':'Hallway battle|Quick feet,b=1|Gym floor,t=4|Ankle weights,b=.5|South side stairs,t=3',
'Glitch hop':'Stairs|Loose wire,t=3|Magnet,b=.9|Trip hazard,v=1|Reboot,n=2 k=2',
}
TAG={'b':'dBusy','g':'dGhosts','f':'dFills','s':'dSwing','l':'dLoose','v':'dVary','d':'dDynamics','c':'dCrash'}
def chk(p,w):
  assert len(p)==33 and p[16]=='|',(w,p,len(p)); assert set(p[:16])<=set('Xxo.') and set(p[17:])<=set('Xxofd2.'),(w,p)
q=lambda s:'"'+s.replace('"','\\"')+'"'
f=lambda v:('%g'%v)+('f' if '.' in '%g'%v else '.0f')
o=['// Made by Presets/grooves.py. Change that, not this.','#pragma once','namespace pkit','{','inline const char* const* grooveGroups() { static const char* const g[] = { '+', '.join(map(q,GR))+', nullptr }; return g; }',f'constexpr int kGrooveGroups = {len(GR)};','inline void morePlayers (std::vector<Family>& v)','{','    static const int old[] = { '+', '.join(map(str,OLD))+' }; for (size_t i = 0; i < v.size() && i < std::size (old); ++i) v[i].group = old[i];']
for x in F:
  n,a,g,k,t,s,b,gh,l,kit,tape,feel,m,alt=x[:14];ex=x[14] if len(x)>14 else {}
  for p in m+alt+T[feel]: chk(p.replace('o','o'),n)
  for h in ('hats','foot'):
    if h in ex: assert len(ex[h])==16,(n,h)
  L=lambda v:'{ '+', '.join(map(q,v))+' }'
  o.append(f'    v.push_back ({{ {q(n)}, {q(a)}, {k}, {{ {t[0]}, {t[1]} }}, {f(s)}, {f(b)}, {f(gh)}, {f(l)}, {kit}, {tape}, {L(m)}, {L(alt)}, {L(T[feel])}, {g}, '+(q(ex['hats']) if 'hats' in ex else 'nullptr')+', '+ex.get('hand','-1')+', '+(q(ex['foot']) if 'foot' in ex else 'nullptr')+f", {'true' if ex.get('stick') else 'false'} }});")
o+=['}','','// a groove is a player, a take of theirs, and what was asked for','struct Groove { const char* name; int family; unsigned seed; int kit, tape, bars; std::vector<std::pair<int, float>> set; };','inline const std::vector<Groove>& grooves()','{','    static const std::vector<Groove> v = {']
N=0;used=set()
for who in sorted(S,key=lambda w:names[w]):
  for i,e in enumerate(S[who].split('|')):
    nm,_,rest=e.partition(',');
    assert nm not in used,nm; used.add(nm);kit=tape=-1;bars=4;st=[]
    for w in rest.split():
      a,v=w.split('=')
      if a=='k': kit=int(v)
      elif a=='t': tape=int(v)
      elif a=='n': bars=int(v)
      else: st.append(f'{{ {TAG[a]}, {f(float(v))} }}')
    o.append(f'        {{ {q(nm)}, {names[who]}, {1009+names[who]*53+i*7}u, {kit}, {tape}, {bars}, {{ '+', '.join(st)+' } },');N+=1
assert set(S)==set(names),set(names)-set(S)
o+=['    };','    return v;','}','} // namespace pkit','']
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../Source/Grooves.h'),'w').write('\n'.join(o));print(len(F)+12,'players',N,'grooves')
