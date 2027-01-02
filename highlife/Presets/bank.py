# Highlife's sounds. a/b: where the sound starts and where it goes. j: the journey's eight points. m: what moves what
GROUPS=[('Wide skies',0),('Shapeshifters',0),('Voices',0),('Glass and metal',12),('Dark and deep',-12),('Alive',0),('Strange',0),('Plain and simple',0),('Keys',0),('Synths',0),('Leads',0),('Plucks and bells',12),('Basses',-12)]
W=dict
P=[
# ---- Wide skies
('First Light','Strings opening into a choir',0,0,W(a='Strings',b='Choir ah',blur=.4,atk=1800,rel=4500,cut=5200,hall=.5,hals=.75,ens=.35,j=[0,.1,.3,.6,.9,1,.7,.3],jlen=2)),
('Above the Weather','Huge, slow and bright',0,0,W(a='Aurora',b='Strings',blur=.5,lay=3,sprd=16,atk=2600,rel=6000,cut=7000,hall=.6,hals=.9,shim=.35,locu=90,j=[.2,.5,.8,1,.7,.4,.2,0],jlen=1)),
('Mile High','One wide chord-shaped cloud',0,0,W(a='Saw',b='Aurora',blur=.55,lay=4,sprd=22,atk=1500,rel=4200,cut=3200,res=.1,ens=.4,hall=.5,hals=.7,m=[('Wander','Cutoff',.12)])),
('Slow Sun','Warms up over eight bars',0,0,W(a='Triangle',b='Brass',blur=.35,atk=3500,rel=5000,cut=1800,hall=.45,hals=.7,sub=.3,tape=.3,j=[0,.1,.2,.35,.55,.75,.9,1],jlen=2,jmod=0,m=[('Journey','Cutoff',.25)])),
('Contrail','A thin line that widens behind you',0,0,W(a='Flute',b='Strings',blur=.3,lay=3,sprd=12,atk=900,rel=7000,cut=6000,hall=.65,hals=.95,shim=.25,echo=.2)),
('Blue Hour','Soft and a little sad',0,0,W(a='Hollow pipe',b='Choir oo',blur=.42,atk=1600,rel=3800,cut=2600,hall=.5,hals=.65,tape=.35,sub=.25,l1hz=.08,m=[('LFO 1','Cutoff',.1)])),
('Endless Field','Breath over warm strings',0,0,W(a='Strings',b='Harmonium',blur=.45,atk=2200,rel=5200,cut=4200,air='Wind',airl=.3,airc=.45,hall=.5,hals=.8)),
('Silver Lining','Bright edge, soft middle',0,0,W(a='Glass',b='Strings',blur=.3,atk=1100,rel=4600,cut=8500,hall=.55,hals=.75,shim=.45,locu=140,ens=.3)),
('Altitude','Thin air and a long hall',0,0,W(a='Choir oo',b='Aurora',blur=.6,lay=3,sprd=14,atk=2800,rel=8000,cut=9000,locu=180,air='Breath',airl=.25,hall=.7,hals=1,shim=.3)),
('Wide Open','The big one. Play two notes',0,0,W(a='Saw',b='Strings',blur=.5,lay=4,sprd=28,wid=1,atk=700,rel=3600,cut=5200,ens=.5,hall=.5,hals=.8,sub=.35)),
('Horizon Line','A fifth hanging under every note',0,0,W(a='Cathedral',b='Strings',blur=.42,atk=2000,rel=5200,cut=3600,str=.35,strc2='Fifths',strd=.7,hall=.5,hals=.8)),
('Day Breaks','Shimmering swell for a build',0,0,W(a='Choir oo',b='Brass',blur=.4,lay=3,atk=4000,rel=3000,cut=1500,fenv=.5,hall=.5,hals=.7,shim=.5,j=[0,0,.1,.3,.5,.7,.9,1],jlen=2,jmod=0)),
# ---- Shapeshifters
('Chrysalis','Saw to glass and back',1,0,W(a='Saw',b='Glass',blur=.2,jmod=2,jlen=3,j=[0,.15,.3,.5,.65,.8,.95,1],jamt=1,atk=500,rel=2600,cut=7000,hall=.4,ens=.2)),
('Becoming','A bell that turns into a voice',1,0,W(a='Bell',b='Choir ah',blur=.25,j=[0,0,.2,.5,.8,1,1,1],jmod=0,jlen=4,jamt=1,atk=20,rel=3500,cut=9000,hall=.45,hals=.7)),
('Second Skin','Brass with another sound underneath',1,0,W(a='Brass',b='Swarm',blur=.35,l1hz=.07,m=[('LFO 1','Morph',.35)],jamt=.3,atk=800,rel=2600,cut=3200,hall=.4)),
('Mercury','Never quite the same metal',1,0,W(a='Bowed metal',b='Wine glass',blur=.3,wrat=.6,m=[('Wander','Morph',.5),('Wander','Pan',0)],jamt=0,mrph=.5,atk=1200,rel=4000,cut=6500,hall=.5,hals=.7)),
('Tide Tables','Eight bars out, eight bars in',1,0,W(a='Deep sea',b='Aurora',blur=.5,jlen=2,jmod=2,jamt=1,atk=1800,rel=5200,cut=5000,hall=.5,hals=.8,air='Undertow',airl=.3)),
('Two Minds','Steps between two sounds in time',1,0,W(a='Square',b='Choir ah',blur=.18,jamt=0,l1sh='Steps',l1sy='1/4',m=[('LFO 1','Morph',1)],mrph=.5,atk=200,rel=1600,cut=5000,echo=.3,echt='1/8D',hall=.35)),
('Slow Reveal','Starts as air, ends as an organ',1,0,W(a='Whisper',b='Organ',blur=.15,j=[0,.05,.15,.3,.5,.7,.9,1],jmod=0,jlen=3,jamt=1,atk=900,rel=2400,cut=8000,hall=.4)),
('Melting Point','Ice, until it isn’t',1,0,W(a='Ice',b='Deep sea',blur=.32,jmod=0,jlen=3,jamt=1,j=[0,0,.1,.3,.6,.85,1,1],atk=60,rel=4000,cut=9000,hall=.5,hals=.75,tape=.4,m=[('Journey','Pitch',-.02)])),
('Passing Through','A reed walking past a cathedral',1,0,W(a='Reed',b='Cathedral',blur=.3,jmod=1,jlen=3,j=[0,.2,.6,1,1,.6,.2,0],jamt=1,atk=900,rel=3600,cut=4500,hall=.5,hals=.9,m=[('Journey','Hall',.3)])),
('Half Remembered','A kalimba dissolving',1,0,W(a='Kalimba',b='Dust',blur=.3,jmod=0,jlen=4,jamt=1,j=[0,.1,.35,.6,.8,.9,1,1],atk=5,dec=3000,sus=.5,rel=4000,cut=8000,hall=.55,hals=.8,shim=.25,tape=.45)),
('Breathing Machine','Opens and shuts like a lung',1,0,W(a='Harmonium',b='Whisper',blur=.28,jmod=2,jlen=4,jamt=.9,m=[('Journey','Cutoff',-.25)],atk=700,rel=2000,cut=6500,hall=.4)),
('Moth to Flame','Flutters faster as it brightens',1,0,W(a='Flute',b='Rust',blur=.25,l1sh='Sine',l1hz=1.2,m=[('LFO 1','Morph',.2),('Envelope','LFO 1 rate',.35)],jamt=.5,atk=1500,rel=3000,cut=5200,hall=.5)),
# ---- Voices
('Small Choir','Eight people in a stone room',2,0,W(a='Choir ah',b='Choir oo',blur=.3,lay=3,sprd=12,atk=500,rel=1800,cut=7500,hall=.5,hals=.7,ens=.2,air='Breath',airl=.18)),
('Ooh to Ah','Mouths opening slowly',2,0,W(a='Choir oo',b='Choir ah',blur=.25,lay=3,jmod=2,jlen=4,jamt=1,atk=600,rel=2000,cut=8000,hall=.45,hals=.6)),
('Ghost Mass','Whispers under a choir',2,0,W(a='Choir oo',b='Whisper',blur=.45,atk=1800,rel=5000,cut=6000,air='Ghost choir',airl=.45,hall=.65,hals=.95,tape=.3)),
('Angel Dust','High voices that shimmer upward',2,0,W(a='Choir ah',b='Aurora',blur=.4,oct=1,atk=1300,rel=5500,cut=9000,locu=200,hall=.6,hals=.85,shim=.65)),
('Hum','Closed mouths, very close',2,0,W(a='Choir oo',b='Sine',blur=.22,atk=300,rel=900,cut=900,hall=.25,hals=.4,sub=.3,tape=.3)),
('Vowel Weather','The filter says the words',2,0,W(a='Saw',b='Strings',blur=.38,lay=3,ftyp='Vowel',cut=700,res=.35,wrat=.3,m=[('Wander','Cutoff',.3)],atk=900,rel=2600,hall=.5,hals=.7)),
('Talking in Sleep','Slow syllables, half time',2,0,W(a='Brass',b='Choir ah',blur=.25,ftyp='Vowel',cut=600,res=.5,l1sh='Drift',l1sy='1/2',m=[('LFO 1','Cutoff',.35)],atk=500,rel=2000,hall=.4,tape=.35)),
('Chapel Floor','Low voices, long stones',2,0,W(a='Choir oo',b='Cathedral',blur=.35,oct=-1,atk=1600,rel=6000,cut=2400,hall=.7,hals=1,hald=.6,sub=.25)),
('Radio Choir','Found on a shortwave',2,0,W(a='Radio',b='Choir ah',blur=.35,mrph=.3,air='Radio',airl=.35,tape=.7,locu=260,atk=700,rel=2500,cut=4200,hall=.35)),
('Mermaid','Voice, water, and something else',2,0,W(a='Choir ah',b='Whale',blur=.4,atk=1400,rel=5000,cut=3600,l1hz=.2,m=[('LFO 1','Pitch',.008)],hall=.6,hals=.85,shim=.35)),
('Breath First','Inhale, then the note',2,0,W(a='Whisper',b='Choir oo',blur=.3,jmod=0,jlen=5,j=[0,.1,.5,.9,1,1,1,1],jamt=1,atk=250,rel=1600,cut=7000,air='Breath',airl=.35,hall=.45)),
('Held Applause','A crowd with no words',2,0,W(a='Whisper',b='Dust',blur=.7,lay=4,sprd=40,atk=2500,rel=5000,cut=6500,air='Rain',airl=.25,aird=.8,hall=.6,hals=.9)),
# ---- Glass and metal
('Frozen Lake','Ice with light in it',3,0,W(a='Ice',b='Glass',blur=.22,atk=900,rel=6000,cut=9000,hall=.6,hals=.9,shim=.4,air='Sparkle',airl=.3,aird=.35)),
('Wine and Fingers','Rims of glasses, in tune',3,0,W(a='Wine glass',b='Glass',blur=.12,atk=1400,rel=4500,cut=8000,l1hz=.35,m=[('LFO 1','Volume',.03)],hall=.55,hals=.75)),
('Temple','One gong, a long way off',3,0,W(a='Gong',b='Bowed metal',blur=.25,atk=30,dec=7000,sus=.35,rel=8000,cut=3000,fenv=.3,hall=.65,hals=.95)),
('Wind Chimes','They play themselves',3,0,W(a='Bell',b='Wine glass',blur=.15,air='Sparkle',airl=.75,aird=.6,airc=.7,atk=800,rel=5000,cut=7000,hall=.55,hals=.8,vol=-1)),
('Bowed Rail','Metal under tension',3,0,W(a='Bowed metal',b='Rust',blur=.3,atk=1800,rel=4200,cut=4200,res=.25,wrat=.4,m=[('Wander','Cutoff',.15)],hall=.5,hals=.7)),
('Star Map','Small bright points, slowly turning',3,0,W(a='Glass',b='Ice',blur=.1,air='Sparkle',airl=.6,aird=.45,airc=.9,atk=1500,rel=6500,cut=11000,locu=250,hall=.65,hals=1,shim=.5,echo=.25,echt='1/4D')),
('Music Box Fog','Plucked, then smeared',3,0,W(a='Kalimba',b='Bell',blur=.12,mrph=.2,jamt=.4,atk=2,dec=2400,sus=.15,rel=3500,cut=9000,echo=.3,echt='1/8D',hall=.6,hals=.8,tape=.4)),
('Chandelier','Glass falling upward',3,0,W(a='Glass',b='Bell',blur=.18,lay=3,sprd=10,atk=40,dec=4000,sus=.4,rel=5000,cut=12000,shim=.7,hall=.6,hals=.8,locu=180)),
('Tin Cathedral','Resonating roof',3,0,W(a='Rust',b='Cathedral',blur=.3,str=.5,strc2='Bell',strd=.75,atk=700,rel=5000,cut=5000,hall=.55,hals=.9)),
('Cold Spring','Clear water over stones',3,0,W(a='Wine glass',b='Flute',blur=.15,air='Rain',airl=.45,aird=.45,airc=.7,atk=700,rel=3500,cut=9000,hall=.5,hals=.6)),
('Ringing Ears','After something very loud',3,0,W(a='Sine',b='Ice',blur=.1,lay=3,sprd=5,oct=1,atk=2500,rel=7000,cut=12000,l1hz=.15,m=[('LFO 1','Morph',.2)],hall=.5,hals=1)),
('Gamelan Moon','Struck bronze, a slow cloud behind',3,0,W(a='Gong',b='Choir oo',blur=.2,jmod=0,jlen=4,jamt=1,j=[0,.1,.3,.6,.8,1,1,1],atk=3,dec=5000,sus=.55,rel=5500,cut=6500,hall=.55,hals=.8)),
# ---- Dark and deep
('Trench','Pressure and not much light',4,0,W(a='Deep sea',b='Whale',blur=.5,atk=2500,rel=6000,cut=900,sub=.5,air='Undertow',airl=.5,hall=.5,hals=.9,hald=.7)),
('Nine Floors Down','A drone for a bad idea',4,0,W(a='Brass',b='Rust',blur=.45,lay=3,sprd=20,atk=2000,rel=4000,cut=700,res=.2,sub=.45,tape=.5,wrat=.2,m=[('Wander','Cutoff',.15)],hall=.45,hald=.7)),
('Whale Road','Calls from below',4,0,W(a='Whale',b='Deep sea',blur=.4,mode='Legato',glid=1400,atk=900,rel=5000,cut=1800,l1hz=.13,m=[('LFO 1','Pitch',.012)],hall=.65,hals=1,hald=.5)),
('Black Ice','Cold on top, nothing underneath',4,0,W(a='Deep sea',b='Ice',blur=.4,mrph=.25,atk=2200,rel=6500,cut=5500,hall=.6,hals=.9,hald=.3,locu=45)),
('The Long Corridor','Something at the far end',4,0,W(a='Hollow pipe',b='Bowed metal',blur=.5,atk=3000,rel=7000,cut=1400,hall=.8,hals=1,hald=.6,air='Wind',airl=.35,airc=.25)),
('Under Concrete','Sub-heavy bed for drum & bass',4,0,W(a='Saw',b='Deep sea',blur=.5,lay=3,sprd=18,atk=1200,rel=2500,cut=1100,sub=.6,ens=.35,hall=.35,hals=.5,locu=28)),
('Slow Engine','Turns over every two bars',4,0,W(a='Swarm',b='Brass',blur=.35,l1sh='Sine',l1sy='2 bars',m=[('LFO 1','Cutoff',.22)],atk=900,rel=2500,cut=900,res=.3,sub=.35,tape=.45,hall=.35)),
('Dread','A cluster that won’t settle',4,0,W(a='Bowed metal',b='Strings',blur=.55,lay=4,sprd=55,str=.45,strc2='Cluster',strd=.7,atk=3500,rel=6000,cut=2200,hall=.55,hals=.9,hald=.5)),
('Basement Organ','Old, low and out of breath',4,0,W(a='Organ',b='Harmonium',blur=.2,oct=-1,atk=150,rel=1200,cut=1600,tape=.65,sub=.3,hall=.35,hals=.5,hald=.6)),
('Ash','What’s left afterwards',4,0,W(a='Dust',b='Deep sea',blur=.8,atk=3000,rel=8000,cut=2600,air='Crackle',airl=.4,aird=.3,tape=.5,hall=.6,hals=.95)),
('Event Horizon','Everything falling in',4,0,W(a='Aurora',b='Deep sea',blur=.6,lay=4,sprd=35,jmod=0,jlen=2,jamt=1,j=[0,.1,.2,.35,.5,.7,.9,1],m=[('Journey','Pitch',-.03),('Journey','Cutoff',-.3)],atk=500,rel=7000,cut=7000,hall=.65,hals=1)),
('Cellar Door','Dark and oddly beautiful',4,0,W(a='Reed',b='Choir oo',blur=.4,atk=1700,rel=4800,cut=1300,sub=.3,hall=.55,hals=.8,hald=.55,tape=.3)),
# ---- Alive
('Beehive','Busy from a distance, busier up close',5,0,W(a='Swarm',b='Insect',blur=.4,lay=4,sprd=40,atk=1200,rel=2500,cut=3800,wrat=1.5,m=[('Wander','Spread',.2),('LFO 1','Volume',.02)],l1hz=7,hall=.4)),
('Night Garden','Crickets round a warm chord',5,0,W(a='Harmonium',b='Insect',blur=.35,mrph=.1,jamt=.35,air='Sparkle',airl=.35,aird=.8,airc=1,atk=1500,rel=4000,cut=3600,hall=.45,hals=.6)),
('Rainfall','A chord heard through a window',5,0,W(a='Strings',b='Deep sea',blur=.45,mrph=.3,air='Rain',airl=.6,aird=.75,airc=.6,atk=1800,rel=4200,cut=2200,hall=.5,hals=.6)),
('Northern Coast','Wind first, then the note',5,0,W(a='Flute',b='Whale',blur=.5,air='Wind',airl=.65,airc=.5,atk=2400,rel=5500,cut=3000,hall=.55,hals=.85)),
('Jellyfish','Pulses, drifts, glows',5,0,W(a='Choir oo',b='Glass',blur=.35,l1sh='Sine',l1hz=.45,m=[('LFO 1','Volume',.08),('LFO 1','Morph',.25)],atk=900,rel=4500,cut=5000,shim=.4,hall=.6,hals=.8)),
('Root System','Strings growing under the sound',5,0,W(a='Hollow pipe',b='Strings',blur=.3,str=.6,strc2='Octaves',strd=.85,atk=600,rel=5000,cut=2800,hall=.4,hals=.6)),
('Flock','Turns all at once',5,0,W(a='Flute',b='Reed',blur=.45,lay=4,sprd=45,l1sh='Drift',l1sy='1 bar',m=[('LFO 1','Spread',-.35),('LFO 1','Cutoff',.12)],atk=1000,rel=3200,cut=4600,hall=.5)),
('Coral','Bright, crowded, slow',5,0,W(a='Glass',b='Swarm',blur=.35,lay=3,air='Sparkle',airl=.4,aird=.6,wrat=.5,m=[('Wander','Morph',.3)],atk=1300,rel=4200,cut=6000,ens=.4,hall=.5)),
('Campfire','Close, with sparks',5,0,W(a='Harmonium',b='Reed',blur=.3,air='Crackle',airl=.6,aird=.35,airc=.4,tape=.45,atk=500,rel=1800,cut=2200,hall=.25,hals=.3)),
('Migration','Long calls, answered',5,0,W(a='Whale',b='Choir ah',blur=.35,echo=.5,echt='1/2',echf=.55,atk=1200,rel=4000,cut=3000,l1hz=.1,m=[('LFO 1','Pitch',.01)],hall=.6,hals=.9)),
('Moss','Soft all the way through',5,0,W(a='Sine',b='Choir oo',blur=.55,lay=3,sprd=14,atk=1600,rel=3800,cut=1400,tape=.35,hall=.4,hals=.5,sub=.3)),
('Thaw','Drips, then a flood',5,0,W(a='Ice',b='Strings',blur=.35,jmod=0,jlen=2,jamt=1,j=[0,0,.05,.15,.35,.6,.85,1],air='Rain',airl=.45,aird=.3,atk=400,rel=4500,cut=5500,hall=.5,hals=.7,m=[('Journey','Air density',.5)])),
# ---- Strange
('Wrong Room','Nearly in tune',6,0,W(a='Bell',b='Swarm',blur=.3,strc=.25,lay=3,sprd=30,atk=900,rel=3800,cut=4200,hall=.5,tape=.5)),
('Folded Paper','Stretched until it creaks',6,0,W(a='Square',b='Rust',blur=.2,strc=.6,atk=300,rel=2800,cut=3600,hall=.4,jmod=2,jlen=4,jamt=.8)),
('Dial Tone Prayer','Shortwave and a broken chord',6,0,W(a='Radio',b='Organ',blur=.25,air='Radio',airl=.55,airc=.4,l1sh='Steps',l1sy='1/8',m=[('LFO 1','Morph',.5),('LFO 1','Air tone',.3)],atk=250,rel=1800,cut=5000,echo=.35,echt='1/8D',hall=.4)),
('Reverse Gravity','Swells that fall off the top',6,0,W(a='Aurora',b='Insect',blur=.4,l1sh='Rise',l1sy='1 bar',m=[('LFO 1','Volume',.16),('LFO 1','Cutoff',.25)],atk=200,rel=2200,cut=2600,hall=.5,shim=.45)),
('Glass Stomach','Combs, bells, a bit of illness',6,0,W(a='Glass',b='Whale',blur=.3,str=.8,strc2='Cluster',strd=.55,wrat=.9,m=[('Wander','Pitch',.02)],atk=500,rel=3500,cut=4500,hall=.45)),
('Machine Dream','Gated in sixteenths, then smeared',6,0,W(a='Rust',b='Choir ah',blur=.25,l1sh='Square',l1sy='1/16',m=[('LFO 1','Volume',.18)],atk=150,rel=1800,cut=5200,echo=.35,echt='1/8D',hall=.5,hals=.7,shim=.3)),
('Time Lapse','A whole day in four bars',6,0,W(a='Insect',b='Cathedral',blur=.4,jmod=1,jlen=3,jamt=1,j=[1,.6,.2,0,0,.3,.7,1],m=[('Journey','Pitch',.02),('Journey','Shimmer',.5)],atk=800,rel=3500,cut=6000,hall=.55)),
('Interference','Two sounds fighting for one place',6,0,W(a='Radio',b='Swarm',blur=.15,l1sh='Triangle',l1hz=3.4,l2sh='Sine',l2hz=.21,m=[('LFO 1','Morph',.45),('LFO 2','LFO 1 rate',.25)],jamt=0,mrph=.5,atk=300,rel=1800,cut=5200,hall=.35)),
('Frost Giant','Slow, tall, cracking',6,0,W(a='Ice',b='Gong',blur=.45,oct=-1,strc=-.3,air='Crackle',airl=.45,aird=.2,atk=1400,rel=7000,cut=6000,hall=.65,hals=1)),
('Antimatter','The same chord inside out',6,0,W(a='Dust',b='Bell',blur=.5,strc=-.6,atk=1500,rel=5000,cut=500,ftyp='High',hall=.6,hals=.8,shim=.5,vol=2)),
('Lost Tape','Warped, dropped, kept anyway',6,0,W(a='Strings',b='Radio',blur=.3,mrph=.15,jamt=.2,tape=1,atk=600,rel=2500,cut=2800,air='Crackle',airl=.35,hall=.35,locu=120)),
('Hive Mind','Everyone says it at a different time',6,0,W(a='Whisper',b='Swarm',blur=.35,echo=.6,echt='1/8T',echf=.7,ftyp='Vowel',cut=900,res=.4,wrat=.8,m=[('Wander','Cutoff',.35)],atk=400,rel=2500,hall=.4)),
# ---- Plain and simple
('Warm Pad','The one you reach for first',7,1,W(a='Saw',b='Triangle',blur=.12,jamt=0,lay=3,sprd=10,atk=500,rel=1400,cut=1500,res=.06,ens=.35,hall=.25,hals=.45,tape=.15)),
('Soft Strings','An ensemble, not a synth',7,1,W(a='Strings',b='Strings',blur=.3,jamt=0,lay=3,sprd=11,atk=350,rel=900,cut=5200,ens=.45,hall=.3,hals=.5)),
('Slow Brass','Rises with the filter',7,1,W(a='Brass',b='Saw',blur=.1,jamt=0,lay=2,sprd=8,atk=220,dec=2500,sus=.8,rel=600,cut=700,fenv=.45,ens=.15,hall=.25)),
('Clean Choir','Ah, and nothing else',7,1,W(a='Choir ah',b='Choir oo',blur=.25,jamt=0,lay=3,sprd=9,atk=250,rel=900,cut=8000,hall=.35,hals=.5)),
('Drawbars','A plain organ',7,1,W(a='Organ',b='Square',blur=0,jamt=0,lay=1,atk=8,rel=120,cut=7000,ens=.35,ensr=1.2,hall=.2,hals=.35)),
('Glass Keys','Soft electric piano',7,1,W(a='Kalimba',b='Sine',blur=.02,mrph=.35,jamt=0,lay=2,sprd=4,atk=2,dec=2600,sus=0,rel=500,cut=4500,ens=.35,hall=.25,vel=.7)),
('Bell Tones','Simple, tuned and short',7,1,W(a='Wine glass',b='Bell',blur=.02,mrph=.2,jamt=0,lay=2,sprd=3,atk=2,dec=2800,sus=0,rel=1800,cut=9000,hall=.35,hals=.55,vel=.6)),
('Pure Sine','Nothing added',7,1,W(a='Sine',b='Triangle',blur=0,jamt=0,lay=1,wid=0,atk=15,rel=250,cut=18000,ens=0,hall=.1,tape=0)),
('Square Lead','Mono, with a little glide',7,1,W(a='Square',b='Saw',blur=.02,jamt=0,lay=2,sprd=6,mode='Legato',glid=70,atk=6,rel=180,cut=3200,l1hz=5.2,m=[('Mod wheel','Pitch',0),('LFO 1','Pitch',.003)],echo=.2,echt='1/8D',hall=.2)),
('Round Bass','A bass, because you’ll want one',7,1,W(a='Triangle',b='Saw',blur=.02,jamt=0,mrph=.2,lay=1,wid=0,oct=-1,mode='Legato',glid=30,atk=3,dec=900,sus=.7,rel=120,cut=700,fenv=.15,sub=.5,ens=0,hall=0,locu=24)),
('Supersaw','Wide and bright',7,1,W(a='Saw',b='Square',blur=.08,jamt=0,lay=4,sprd=26,wid=1,atk=12,rel=350,cut=9000,ens=.2,hall=.25)),
('Short Pluck','For arpeggios',7,1,W(a='Saw',b='Glass',blur=.04,jamt=0,lay=2,sprd=8,atk=1,dec=420,sus=0,rel=400,cut=1300,fenv=.55,echo=.3,echt='1/8D',hall=.3,vel=.5)),
# ---- Keys. k: what every one of them starts from
]
def k(nm,hint,g,base={},**d):P.append((nm,hint,g,1,{**dict(jamt=0,blur=.03,lay=1,sprd=3,atk=1,tape=0,ens=0,hall=.16,hals=.4),**base,**d}))
E=lambda x,to='Morph':('Envelope',to,x)
V=lambda x,to='Cutoff':('Velocity',to,x)
k('Upright','A piano in a small room',8,a='Guitar',b='Piano',mrph=.55,lay=2,sprd=2.5,dec=5200,sus=0,rel=260,cut=3800,fenv=.12,vel=.65,wid=.5,m=[E(.35),V(.12)])
k('Grand','Open lid, longer tail',8,a='Piano',b='Harpsichord',mrph=0,lay=2,sprd=2,dec=7500,sus=0,rel=380,cut=6500,fenv=.1,vel=.7,wid=.75,hall=.26,hals=.55,m=[E(.12),V(.14)])
k('Felt','The soft pedal, close up',8,a='Sine',b='Piano',mrph=.45,lay=2,sprd=3,dec=3800,sus=0,rel=420,cut=1300,fenv=.14,vel=.5,tape=.3,air='Breath',airl=.05,hall=.2)
k('Tape Piano','Warbles like an old cassette',8,a='Piano',b='Kalimba',mrph=.2,lay=2,sprd=7,dec=4200,sus=0,rel=500,cut=2400,tape=.85,vel=.5,air='Crackle',airl=.12,hall=.3)
k('House Piano','Bright and percussive',8,a='Piano',b='Harpsichord',mrph=.35,lay=3,sprd=7,dec=1900,sus=0,rel=140,cut=9000,vel=.35,locu=110,hall=.14,ens=.1)
k('Tines','Electric piano, straight',8,a='Sine',b='Electric piano',mrph=.55,lay=1,dec=3800,sus=0,rel=280,cut=6500,vel=.7,m=[E(.45),V(.1)])
k('Suitcase','Electric piano with a slow pan',8,a='Sine',b='Electric piano',mrph=.5,lay=2,sprd=5,dec=4200,sus=0,rel=320,cut=5200,vel=.6,ens=.5,ensr=.8,l1hz=4.2,m=[E(.4),('LFO 1','Width',.3)])
k('Barking Tines','Hit it hard and it growls',8,a='Electric piano',b='Clav',mrph=0,dec=2600,sus=0,rel=200,cut=5600,vel=.75,tape=.25,m=[('Velocity','Morph',.5),E(.15)])
k('Reed Piano','The smaller, woollier one',8,a='Triangle',b='Reed',mrph=.35,dec=2800,sus=0,rel=200,cut=2600,fenv=.2,vel=.65,ens=.15,ensr=3,m=[E(.3)])
k('Funk Clav','Short, dry and rude',8,a='Clav',b='Pulse',mrph=.15,dec=900,sus=0,rel=60,cut=3800,res=.35,fenv=.2,vel=.6,hall=.05)
k('Auto Clav','The filter opens as you dig in',8,a='Clav',b='Saw',mrph=.1,dec=1200,sus=0,rel=70,cut=500,res=.55,fenv=.35,ftyp='Low 12',vel=.5,hall=.06,m=[V(.3)])
k('Parlour Organ','Reeds and bellows',8,a='Harmonium',b='Organ',mrph=.35,blur=.06,lay=2,sprd=6,atk=45,sus=1,rel=160,cut=4200,hall=.2)
k('Full Drawbars','All the way out, spinning',8,a='Organ',b='Pulse',mrph=.2,blur=0,atk=3,sus=1,rel=60,cut=8000,ens=.6,ensr=3.4,hall=.16,tape=.15)
k('Gospel','Organ with a little dirt',8,a='Organ',b='Saw',mrph=.25,blur=.02,lay=2,sprd=3,atk=4,sus=1,rel=90,cut=5200,tape=.35,ens=.45,ensr=1.1,hall=.24)
k('Combo','Thin, cheap and brilliant',8,a='Square',b='Organ',mrph=.45,blur=0,atk=2,sus=1,rel=40,cut=9000,locu=180,ens=.3,ensr=2.2,hall=.1)
k('Quill','A plucked keyboard',8,a='Harpsichord',b='Clav',mrph=.15,lay=2,sprd=2,dec=2400,sus=0,rel=110,cut=12000,locu=130,vel=.1,hall=.24)
k('Toy Box','Tiny keys from a shelf',8,a='Vibraphone',b='Kalimba',mrph=.4,oct=1,dec=900,sus=0,rel=300,cut=7000,tape=.4,vel=.5,hall=.2)
k('Late Keys','Soft electric piano for 3am',8,a='Sine',b='Electric piano',mrph=.3,lay=2,sprd=5,atk=4,dec=3400,sus=0,rel=600,cut=1500,tape=.4,ens=.4,hall=.3,echo=.15,echt='1/8D')
k('Digital Ballad','Glassy, wide and a bit 1986',8,a='Electric piano',b='Glass',mrph=.4,lay=3,sprd=9,dec=4200,sus=0,rel=700,cut=11000,ens=.5,hall=.34,hals=.6,vel=.6,m=[E(.25)])
k('Lo-fi Chords','Dusty, for two chords on a loop',8,a='Kalimba',b='Electric piano',mrph=.5,lay=2,sprd=10,dec=2200,sus=.1,rel=350,cut=1800,tape=.9,air='Crackle',airl=.16,locu=120,hall=.14)
k('Piano and Strings','Two hands, one patch',8,a='Strings',b='Piano',mrph=0,blur=.1,lay=3,sprd=8,dec=5000,sus=.35,rel=900,cut=4800,ens=.25,hall=.34,hals=.6,m=[E(1)])
k('Celesta','Small bells under felt hammers',8,a='Vibraphone',b='Sine',mrph=.2,oct=1,lay=2,sprd=2,dec=1700,sus=0,rel=800,cut=12000,hall=.34,vel=.5)
k('Mallet Keys','Wood, round and quick',8,a='Sine',b='Vibraphone',mrph=.6,dec=620,sus=0,rel=240,cut=5200,vel=.7,hall=.2,m=[E(.4)])
k('Ambient Piano','A piano that leaves a cloud',8,a='Piano',b='Aurora',mrph=.06,lay=2,sprd=5,dec=5600,sus=0,rel=2600,cut=3000,hall=.6,hals=.95,shim=.25,tape=.25,vel=.5)
# ---- Synths
k('Poly Saw','Six voices, one filter, done',9,a='Saw',b='Square',lay=2,sprd=9,dec=900,sus=.65,rel=260,cut=2400,res=.12,fenv=.25,ens=.3,hall=.18)
k('Brass Section','Synth brass with a proper swell',9,a='Saw',b='Brass',mrph=.3,lay=3,sprd=10,atk=45,dec=900,sus=.75,rel=220,cut=800,fenv=.4,ens=.3,hall=.22)
k('Jump Brass','Big, loud and shameless',9,a='Saw',b='Brass',mrph=.15,lay=4,sprd=17,atk=8,dec=700,sus=.8,rel=200,cut=3600,fenv=.15,ens=.25,hall=.25)
k('Stadium','Wall of saws for the chorus',9,a='Saw',b='Saw',lay=4,sprd=32,wid=1,atk=6,sus=1,rel=420,cut=11000,sub=.25,ens=.25,hall=.32,hals=.6)
k('Trance Gate','Chops in sixteenths',9,a='Saw',b='Square',lay=4,sprd=24,wid=1,atk=3,sus=1,rel=200,cut=7000,l1sh='Square',l1sy='1/16',m=[('LFO 1','Volume',.35)],vol=-3,echo=.2,hall=.3)
k('Juno Skies','Pulse, chorus and nothing clever',9,a='Pulse',b='Saw',mrph=.4,lay=2,sprd=6,atk=90,sus=.9,rel=700,cut=2800,ens=.75,ensr=.55,sub=.25,hall=.22)
k('Hoover Chord','Play it low, play it wide',9,a='Pulse',b='Saw',mrph=.5,lay=4,sprd=40,wid=1,atk=10,sus=1,rel=250,cut=6000,ens=.6,sub=.4,glid=90,m=[('LFO 1','Pitch',.004)],l1hz=5.5,hall=.2)
k('Vapour','Slow chorus and a dull shine',9,a='Electric piano',b='Saw',mrph=.5,lay=3,sprd=13,atk=30,dec=1800,sus=.6,rel=800,cut=1700,tape=.7,ens=.6,hall=.38,hals=.6)
k('City Pop','Bright stabs with a smile',9,a='Saw',b='Electric piano',mrph=.4,lay=2,sprd=7,dec=700,sus=.35,rel=180,cut=6500,fenv=.2,ens=.4,hall=.2)
k('Night Drive','Steady, dark and analogue',9,a='Saw',b='Pulse',mrph=.3,lay=2,sprd=8,dec=600,sus=.5,rel=220,cut=900,res=.25,fenv=.35,tape=.25,echo=.22,echt='1/8D',hall=.2)
k('Chord Stab','House, one finger',9,a='Saw',b='Organ',mrph=.3,lay=3,sprd=12,dec=300,sus=0,rel=160,cut=1700,res=.2,fenv=.4,echo=.35,echt='1/8D',hall=.26)
k('Dub Stab','Lives in the echo',9,a='Square',b='Saw',mrph=.4,lay=2,sprd=7,dec=220,sus=0,rel=130,cut=950,res=.35,fenv=.4,tape=.5,echo=.65,echt='1/8D',echf=.7,hall=.35,hals=.7)
k('Rave Organ','Short, hollow and loud',9,a='Organ',b='Square',mrph=.35,blur=0,dec=380,sus=0,rel=70,cut=5200,hall=.14)
k('Resonant Sweep','The filter does the talking',9,a='Saw',b='Square',mrph=.2,lay=2,sprd=8,atk=6,sus=1,rel=400,cut=900,res=.6,l1sy='2 bars',m=[('LFO 1','Cutoff',.28)],hall=.22)
k('Sample and Hold','Burbles in eighths',9,a='Saw',b='Pulse',mrph=.3,lay=1,atk=3,sus=1,rel=180,cut=1400,res=.55,l1sh='Steps',l1sy='1/8',m=[('LFO 1','Cutoff',.25)],echo=.25,hall=.15)
k('Sync Chords','Hard edges that soften',9,a='Saw',b='Sync',mrph=.1,lay=2,sprd=6,dec=900,sus=.45,rel=180,cut=7000,m=[E(.7)],hall=.16)
k('Soft Square','Hollow and friendly',9,a='Triangle',b='Square',mrph=.5,lay=2,sprd=5,atk=14,sus=.85,rel=320,cut=2000,ens=.25,hall=.22)
k('Talk Synth','Vowels on a chord',9,a='Saw',b='Pulse',mrph=.2,lay=2,sprd=9,ftyp='Vowel',cut=900,res=.5,l1sy='1 bar',m=[('LFO 1','Cutoff',.3)],atk=6,sus=1,rel=220,hall=.2)
k('Cassette Poly','Two notes short of in tune',9,a='Pulse',b='Triangle',mrph=.4,lay=3,sprd=19,atk=12,sus=.8,rel=380,cut=1900,tape=1,ens=.35,locu=90,hall=.2)
k('Synth Strings','The cheap kind, on purpose',9,a='Saw',b='Strings',mrph=.35,blur=.08,lay=3,sprd=13,atk=120,sus=1,rel=480,cut=4800,locu=140,ens=.8,ensr=.9,hall=.24)
k('Future Chord','Ducks and swells in time',9,a='Saw',b='Pulse',mrph=.25,lay=4,sprd=27,wid=1,atk=4,sus=1,rel=260,cut=6500,l1sh='Rise',l1sy='1/4',m=[('LFO 1','Volume',.28)],vol=-2,hall=.24)
k('Arcade','Eight bits, if that',9,a='Square',b='Pulse',mrph=.5,blur=0,wid=0,dec=400,sus=.5,rel=40,cut=18000,hall=0,echo=.15,echt='1/16')
k('Dusty Poly','A bit worn, a bit warm',9,a='Saw',b='Triangle',mrph=.5,lay=2,sprd=11,atk=10,dec=1400,sus=.5,rel=400,cut=1500,res=.1,tape=.75,air='Crackle',airl=.08,hall=.22)
k('Big Octaves','One note fills the room',9,a='Saw',b='Square',mrph=.3,lay=4,sprd=15,sub=.55,atk=4,dec=1200,sus=.7,rel=260,cut=4200,fenv=.15,ens=.2,hall=.26)
# ---- Leads
L=dict(mode='Legato',glid=45,rel=140,vel=.25,l1hz=5.4)
k('Classic Saw Lead','Mono, glide, a touch of echo',10,base=L,a='Saw',b='Square',lay=2,sprd=8,atk=3,sus=1,cut=5200,res=.12,echo=.22,echt='1/8D',m=[('LFO 1','Pitch',.003)])
k('Super Lead','Seven of everything, near enough',10,base=L,a='Saw',b='Saw',lay=4,sprd=27,wid=.9,atk=3,sus=1,cut=12000,sub=.2,echo=.25,echt='1/8D',hall=.28)
k('Whistle','West coast, high and sliding',10,base={**L,'glid':120},a='Sine',b='Triangle',mrph=.25,oct=1,atk=8,sus=1,cut=9000,tape=.2,echo=.2,hall=.2,m=[('LFO 1','Pitch',.004)])
k('G Lead','Thin saw, long slide',10,base={**L,'glid':150},a='Saw',b='Pulse',mrph=.2,oct=1,atk=4,sus=1,cut=4600,locu=200,tape=.2,echo=.15,hall=.15)
k('Flute Lead','Breath first, then the note',10,base=L,a='Flute',b='Triangle',mrph=.15,atk=35,sus=1,cut=7000,air='Breath',airl=.25,hall=.26,m=[('LFO 1','Pitch',.003)])
k('Drill Flute','Dark, short and lonely',10,base={**L,'mode':'Poly'},a='Flute',b='Hollow pipe',mrph=.3,atk=12,dec=900,sus=.3,rel=260,cut=3200,air='Breath',airl=.18,tape=.3,hall=.34,echo=.2)
k('Sync Scream','Opens up as you hold it',10,base=L,a='Saw',b='Sync',mrph=.3,atk=3,sus=1,cut=8500,l2hz=.3,m=[E(.3),('LFO 2','Morph',.3)],echo=.2,hall=.15)
k('Acid Line','Square, squelch and slide',10,base={**L,'glid':60},a='Saw',b='Square',mrph=.3,blur=0,wid=0,atk=1,dec=260,sus=.1,rel=70,cut=420,res=.82,fenv=.5,echo=.2,hall=.05,m=[V(.2)])
k('Fifth Lead','Two notes for the price of one',10,base=L,a='Saw',b='Square',mrph=.4,lay=2,sprd=7,atk=3,sus=1,cut=4800,str=.35,strc2='Fifths',strd=.3,echo=.2,hall=.15)
k('Nasal','Cuts through anything',10,base=L,a='Pulse',b='Reed',mrph=.3,atk=3,sus=1,cut=6000,locu=220,echo=.18,hall=.12,m=[('LFO 1','Pitch',.003)])
k('Smooth Square','Round, hollow, polite',10,base=L,a='Square',b='Triangle',mrph=.35,blur=0,atk=6,sus=1,cut=2600,hall=.2,echo=.15,m=[('LFO 1','Pitch',.003)])
k('Theremin','All slide, all wobble',10,base={**L,'glid':260,'rel':300},a='Sine',b='Choir oo',mrph=.35,atk=70,sus=1,cut=5200,hall=.36,hals=.65,m=[('LFO 1','Pitch',.009)])
k('Vocal Lead','Almost singing',10,base=L,a='Saw',b='Choir ah',mrph=.45,ftyp='Vowel',cut=900,res=.45,atk=18,sus=1,hall=.24,echo=.18,m=[E(.2,'Cutoff'),('LFO 1','Pitch',.004)])
k('Distant Lead','Three rooms away',10,base=L,a='Triangle',b='Saw',mrph=.3,atk=40,sus=1,cut=1900,hall=.65,hals=.9,echo=.3,echf=.6,tape=.4)
k('Glass Lead','Clear and breakable',10,base=L,a='Wine glass',b='Glass',mrph=.35,atk=6,sus=1,cut=12000,rel=320,shim=.15,hall=.3,echo=.2)
k('Trumpet-ish','Brass, one player',10,base=L,a='Brass',b='Saw',mrph=.25,atk=28,dec=300,sus=.8,cut=1600,fenv=.35,hall=.22,m=[('LFO 1','Pitch',.003)])
k('Synthwave Lead','Red car, long road',10,base=L,a='Saw',b='Pulse',mrph=.35,lay=3,sprd=13,atk=5,sus=1,cut=3800,ens=.45,echo=.35,echt='1/8D',hall=.32)
k('Hyper','Pitched up and sparkling',10,base={**L,'glid':25},a='Saw',b='Square',mrph=.4,oct=1,lay=4,sprd=18,atk=2,dec=500,sus=.6,cut=14000,locu=300,air='Sparkle',airl=.12,hall=.22)
k('Bansuri','A bamboo flute by the river',10,base={**L,'glid':90},a='Flute',b='Choir oo',mrph=.2,atk=55,sus=1,cut=4800,air='Breath',airl=.32,airc=.4,hall=.42,hals=.7,m=[('LFO 1','Pitch',.005)])
k('Guitar Lead','Not fooling anyone, still great',10,base=L,a='Guitar',b='Sync',mrph=.35,atk=2,dec=2600,sus=.6,cut=4200,tape=.55,echo=.3,echt='1/4',hall=.22,m=[E(.15),('LFO 1','Pitch',.003)])
k('Solo Violin','One bow, close',10,base={**L,'glid':60},a='Strings',b='Saw',mrph=.3,blur=.04,atk=60,sus=1,cut=5200,locu=150,hall=.32,m=[('LFO 1','Pitch',.005)])
k('Buzz','A wasp with a melody',10,base=L,a='Pulse',b='Clav',mrph=.3,blur=0,wid=0,atk=2,sus=1,cut=7500,locu=250,tape=.3,echo=.15,hall=.08)
k('Morphing Lead','Turns into something else',10,base=L,a='Square',b='Sync',atk=3,sus=1,cut=6500,l2sy='2 bars',m=[('LFO 2','Morph',.5)],mrph=.5,echo=.25,hall=.2)
k('Portamento','Long slides, soft edges',10,base={**L,'glid':420},a='Triangle',b='Saw',mrph=.35,lay=2,sprd=7,atk=12,sus=1,cut=2600,ens=.2,hall=.3,echo=.2)
# ---- Plucks and bells
k('Muted Guitar','Palm on the strings',11,a='Guitar',b='Clav',mrph=.15,dec=320,sus=0,rel=90,cut=2300,fenv=.2,vel=.6,hall=.14)
k('Nylon','Fingers and a wooden box',11,a='Guitar',b='Triangle',mrph=.25,dec=1900,sus=0,rel=260,cut=3800,vel=.65,hall=.22,m=[E(-.15)])
k('Twelve String','Bright, doubled, open',11,a='Guitar',b='Harpsichord',mrph=.35,lay=3,sprd=8,oct=0,dec=2600,sus=0,rel=400,cut=9500,ens=.2,hall=.24)
k('Dark Pluck','For melodies over 808s',11,a='Guitar',b='Kalimba',mrph=.4,lay=2,sprd=4,dec=800,sus=0,rel=420,cut=1600,tape=.35,echo=.2,hall=.36,hals=.6)
k('Trap Bells','Cold, high and in tune',11,a='Vibraphone',b='Bell',mrph=.3,dec=1500,sus=0,rel=900,cut=9000,vel=.5,echo=.18,echt='1/8D',hall=.38,hals=.6)
k('Music Box','Wound up too far',11,a='Kalimba',b='Vibraphone',mrph=.45,dec=1300,sus=0,rel=800,cut=10000,tape=.45,hall=.3)
k('Vibes','Motor on',11,a='Vibraphone',b='Sine',mrph=.1,dec=3800,sus=0,rel=900,cut=9000,l1hz=5,m=[('LFO 1','Volume',.07)],hall=.28)
k('Marimba','Rosewood, soft mallets',11,a='Sine',b='Vibraphone',mrph=.5,dec=460,sus=0,rel=200,cut=3800,vel=.7,hall=.22,m=[E(.4)])
k('Steel Pan','Sun out',11,a='Vibraphone',b='Bell',mrph=.15,dec=900,sus=0,rel=420,cut=6000,vel=.6,strc=.15,ens=.15,hall=.24)
k('Koto','A long string and a sharp nail',11,a='Guitar',b='Harpsichord',mrph=.55,dec=1700,sus=0,rel=500,cut=6500,hall=.26,m=[E(.3),('Envelope','Pitch',.008)])
k('Pizzicato','The whole section, plucked',11,a='Strings',b='Guitar',mrph=.55,blur=.06,lay=3,sprd=7,dec=300,sus=0,rel=220,cut=2900,vel=.6,hall=.34,hals=.55)
k('Harp','Long, soft and rolling',11,a='Guitar',b='Sine',mrph=.4,lay=2,sprd=3,dec=3000,sus=0,rel=1500,cut=5600,vel=.6,hall=.4,hals=.65)
k('Tubular','A tall brass bell',11,a='Bell',b='Vibraphone',mrph=.2,dec=5200,sus=0,rel=2600,cut=7500,hall=.45,hals=.75)
k('Crystal Arp','Made for sixteenths',11,a='Glass',b='Vibraphone',mrph=.4,dec=380,sus=0,rel=420,cut=12000,echo=.35,echt='1/8D',shim=.2,hall=.34)
k('Synth Pluck','Short, bright and everywhere',11,a='Saw',b='Pulse',mrph=.3,lay=3,sprd=14,dec=260,sus=0,rel=200,cut=1500,fenv=.6,vel=.4,echo=.25,echt='1/8D',hall=.26)
k('Rain Pluck','Drops on a tin roof',11,a='Kalimba',b='Ice',mrph=.35,dec=520,sus=0,rel=600,cut=9000,air='Rain',airl=.12,echo=.3,hall=.42,hals=.7)
# ---- Basses
B=dict(mode='Legato',glid=25,wid=0,hall=0,locu=22,vel=.3,rel=90)
k('Plain Sub','A sine and nothing else',12,base=B,a='Sine',b='Triangle',blur=0,atk=4,sus=1,cut=900)
k('Finger Bass','Round and woody',12,base=B,a='Guitar',b='Triangle',mrph=.45,dec=1600,sus=.25,cut=900,fenv=.15,sub=.2)
k('Slap','Thumb and pop',12,base=B,a='Guitar',b='Clav',mrph=.35,dec=1100,sus=.1,cut=3200,fenv=.25,m=[V(.3)])
k('Synth Bass','Saw, filter, punch',12,base=B,a='Saw',b='Square',mrph=.3,dec=380,sus=.3,cut=420,res=.25,fenv=.45,sub=.35)
k('House Organ Bass','Short and hollow',12,base=B,a='Organ',b='Sine',mrph=.3,blur=0,dec=260,sus=0,cut=2200,sub=.2)
k('Rubber','Bends under your fingers',12,base={**B,'glid':110},a='Triangle',b='Square',mrph=.45,dec=700,sus=.45,cut=700,res=.3,fenv=.3,sub=.25)
k('FM-ish Bass','Hard, metallic attack',12,base=B,a='Sine',b='Electric piano',mrph=.35,dec=600,sus=.35,cut=5200,m=[E(.55)],sub=.2)
k('Warm Mono','Sits under everything',12,base=B,a='Saw',b='Triangle',mrph=.5,atk=6,sus=1,cut=520,res=.1,sub=.3,tape=.2)
k('Wide Bass','Mono below, wide above',12,base={**B,'wid':.8},a='Saw',b='Pulse',mrph=.3,lay=3,sprd=14,atk=4,sus=1,cut=1500,sub=.5,ens=.25)
k('Upright Bass','Strings, wood and air',12,base=B,a='Guitar',b='Hollow pipe',mrph=.35,dec=1200,sus=0,cut=1300,fenv=.12,air='Breath',airl=.05,m=[V(.12)])
k('Pulse Bass','Eighties, in eighths',12,base=B,a='Pulse',b='Saw',mrph=.2,dec=300,sus=.15,cut=1100,res=.2,fenv=.35,sub=.3)
k('Growl Mono','Leans in when you hold it',12,base=B,a='Saw',b='Sync',mrph=.3,atk=5,sus=1,cut=900,res=.3,l1sy='1/4',m=[('LFO 1','Morph',.3),('LFO 1','Cutoff',.15)],sub=.45,tape=.25)
MACROS=[
 [('Morph',[('mrph',1)]),('Open',[('fcut',.38),('fres',.08)]),('Drift',[('sprd',.4),('tape',.35),('blurx',0)]),('Air',[('airl',.6)]),('Space',[('hall',.45),('hals',.25)]),('Shimmer',[('shim',.7)]),('Resonance',[('str',.7)]),('Distance',[('fcut',-.3),('hall',.5),('locu',.25)])],
 [('Morph',[('mrph',1)]),('Open',[('fcut',.38),('fres',.08)]),('Warmth',[('tape',.45),('sub',.4)]),('Ensemble',[('ens',.6),('sprd',.25)]),('Air',[('airl',.5)]),('Space',[('hall',.55),('hals',.2)]),('Echo',[('echo',.55),('echf',.2)]),('Distance',[('fcut',-.3),('hall',.5),('locu',.25)])],
]
