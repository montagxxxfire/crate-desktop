#pragma once
// Generated from Crate's Stack styles, so the plugin builds stacks the same way.
namespace styles {
struct Style { const char* name; int lo, hi; const char* roles; const char* related; const char* vibes; const char* pat; const char* note; int chords; };
inline const Style* all (int& count) {
    static const Style s[] = {
        { "Trap", 130, 150, "Drums,Bass,Keys,Synth,Percussion", "Trap,Hip Hop,Drill", "Dark,Punchy", "trap|808|roll", "808s, rolling hats, dark keys", 0 },
        { "Drill", 138, 146, "Drums,Bass,Keys,Pads", "Drill,Trap,Hip Hop", "Dark", "drill|trap", "sliding 808s, skippy hats, sinister keys", 8 },
        { "Boom bap", 84, 96, "Drums,Bass,Keys,Vox", "Hip Hop,Lo-fi,Boom bap", "Warm,Groovy", "boom|swung|lazy", "dusty drums, upright bass, chopped keys", 3 },
        { "Lo-fi", 70, 90, "Drums,Keys,Bass,Pads", "Lo-fi,Hip Hop,Jazz", "Lo-fi,Warm,Mellow", "lo-?fi|lazy|swung", "tape-warm drums, jazzy keys, soft bass", 3 },
        { "Jazz hop", 80, 95, "Drums,Keys,Bass,Synth", "Lo-fi,Hip Hop,Jazz", "Mellow,Warm", "swung|lazy|neo", "brushy drums, Rhodes, walking bass", 2 },
        { "R&B", 60, 90, "Drums,Bass,Keys,Pads,Vox", "R&B,Soul,Hip Hop", "Mellow,Warm", "neo|ghost|rim", "snappy drums, lush keys, vocals", 1 },
        { "Neo soul", 70, 95, "Drums,Bass,Keys,Synth", "Soul,R&B,Jazz", "Warm,Groovy", "neo|ghost|swung", "laid-back drums, extended chords", 1 },
        { "Pop", 95, 125, "Drums,Bass,Synth,Keys,Vox", "Pop,Dance", "Bright,Clean", "backbeat|pop|clap", "tight drums, bright synths, hooks", 1 },
        { "House", 120, 126, "Drums,Bass,Keys,Percussion", "House,Deep House,Disco", "Groovy,Warm", "four|house|open|shaker", "four on the floor, piano stabs, shakers", 6 },
        { "Deep house", 118, 124, "Drums,Bass,Pads,Keys", "House,Deep House", "Deep,Warm", "four|house|shaker", "deep bass, warm pads, shuffled hats", 6 },
        { "Tech house", 124, 128, "Drums,Bass,Percussion,FX", "Tech House,House,Techno", "Groovy,Punchy", "four|house|perc|shaker", "rolling bass, percussion, FX", 6 },
        { "Techno", 128, 138, "Drums,Bass,Synth,FX", "Techno", "Dark,Energetic", "techno|rumble|four", "driving kick, rumble, hypnotic synths", 6 },
        { "Melodic techno", 120, 126, "Drums,Bass,Synth,Pads", "Techno,Melodic Techno,House", "Atmospheric,Dark", "four|techno", "arps, big pads, rolling bass", 4 },
        { "Drum & bass", 170, 176, "Drums,Bass,Pads,Synth", "DnB,Drum & Bass,Jungle", "Energetic,Deep", "dnb|break|amen|two-step", "breaks, reese bass, atmospheres", 11 },
        { "Jump up", 172, 178, "Drums,Bass,Synth,Vox,FX", "Jump Up,DnB,Drum & Bass", "Energetic,Punchy", "jump up|dnb two-step|backbeat", "two-step drums and cheeky basses that call and answer", 11 },
        { "Neurofunk", 170, 176, "Drums,Bass,Percussion,Pads,FX", "Neurofunk,DnB,Drum & Bass", "Dark,Gritty", "neuro|dnb", "tight rolling drums, twisted reeses trading phrases", 11 },
        { "Jungle", 160, 172, "Drums,Bass,Pads,Vox", "DnB,Jungle", "Gritty,Energetic", "amen|jungle|break", "chopped breaks, sub bass, ragga vox", 11 },
        { "Dubstep", 140, 150, "Drums,Bass,Synth,FX", "Dubstep,Bass", "Gritty,Dark", "half|backbeat", "half-time drums, growl bass", 4 },
        { "UK garage", 130, 138, "Drums,Bass,Keys,Vox", "Garage,UK Garage,House", "Groovy,Bright", "garage|skippy|2-step", "skippy 2-step, chopped vocals", 6 },
        { "Future bass", 140, 160, "Drums,Synth,Pads,Bass,Vox", "Future Bass,EDM,Pop", "Bright,Energetic", "trap|backbeat|clap", "supersaws, chops, big claps", 1 },
        { "Afrobeats", 100, 115, "Drums,Percussion,Bass,Keys,Synth", "Afrobeats,Afro,Dancehall", "Groovy,Bright", "afro|shaker|tresillo|bell", "log drums, shakers, plucky keys", 7 },
        { "Amapiano", 110, 115, "Drums,Percussion,Bass,Keys,Pads", "Amapiano,Afro,House", "Deep,Groovy", "amapiano|log|shaker", "log drum bass, shakers, airy keys", 7 },
        { "Afro house", 118, 124, "Drums,Percussion,Bass,Pads,Vox", "Afro,House", "Groovy,Atmospheric", "afro|shaker|conga|bell", "congas, chants, rolling bass", 7 },
        { "Reggaeton", 88, 100, "Drums,Bass,Synth,Percussion", "Reggaeton,Latin,Dancehall", "Punchy,Groovy", "dembow|reggaeton", "dembow, plucks, sub bass", 7 },
        { "Dancehall", 90, 105, "Drums,Bass,Percussion,Synth", "Dancehall,Reggaeton,Afrobeats", "Groovy,Punchy", "dembow|one drop|rim", "riddim drums, sub bass, rims", 7 },
        { "Baile funk", 125, 135, "Drums,Percussion,Vox,Bass", "Baile,Latin,Funk", "Punchy,Energetic", "baile|tresillo", "tamborzão, vocal chops", 7 },
        { "Jersey club", 135, 145, "Drums,Vox,Bass,FX", "Jersey,Club", "Energetic,Punchy", "jersey|bounce", "bed-squeak kicks, vocal chops", 0 },
        { "Phonk", 130, 145, "Drums,Bass,Vox,Keys", "Phonk,Trap,Hip Hop", "Dark,Gritty", "trap|cowbell|drift", "cowbells, distorted 808s", 0 },
        { "Hyperpop", 140, 170, "Drums,Synth,Bass,Vox", "Hyperpop,Pop,EDM", "Bright,Glitchy", "rage|trap|glitch", "glitchy drums, bright synths", 10 },
        { "Synthwave", 95, 118, "Drums,Synth,Bass,Pads", "Synthwave,Retro,Pop", "Bright,Warm", "backbeat|8ths|synth", "gated drums, arps, analogue bass", 10 },
        { "Funk & disco", 110, 125, "Drums,Bass,Keys,Synth,Percussion", "Disco,Funk,House", "Groovy,Bright", "disco|funk|16ths", "open hats, slap bass, strings", 6 },
        { "Gospel", 70, 100, "Drums,Keys,Bass,Vox", "Gospel,Soul,R&B", "Warm,Energetic", "gospel|chop|backbeat", "organ, chops, big claps", 5 },
        { "Rock", 100, 140, "Drums,Bass,Synth,Keys", "Rock,Indie,Pop", "Energetic,Gritty", "backbeat|8ths", "live drums, guitars", 1 },
        { "Ambient", 60, 100, "Pads,Keys,Synth,FX", "Ambient,Cinematic", "Atmospheric,Airy", "sparse|soft", "drones, textures, soft keys", 4 },
        { "Cinematic", 70, 110, "Pads,Percussion,Synth,FX,Bass", "Cinematic,Ambient,Orchestral", "Dark,Atmospheric", "sparse|build|perc", "big drums, risers, strings", 4 },
    };
    count = (int) (sizeof (s) / sizeof (s[0]));
    return s;
}
}
