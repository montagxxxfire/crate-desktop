// PocketKit - what it knows about each genre: its sub-styles, the grooves they are built on, how loosely they are
// played, what the drums sound like and which percussion belongs. Framework-independent C++17.
//
// Grooves are written one drum per line, one character per 16th (16 or 32 of them):
//   X accent   x normal   o ghost   . nothing   1-9 a 10-90% chance of a normal hit
//   r t q  a hit split into 2, 3 or 4 fast ones (rolls)
// Drums: K kick, S snare, C clap, H closed hat, O open hat, T tom, R rim, P the percussion pad
#pragma once
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include "Genres.h"

namespace pkit
{
struct Style
{
    int genre;
    const char* name;
    const char* about;              // what makes it that style, in one line
    float bpmLo, bpmHi, swLo, swHi;
    float snareMs, hatMs;           // how far behind (+) or ahead (-) of the beat they sit
    float human, ghosts, rolls;     // looseness, extra ghost notes, hat rolls: 0..1
    // ---- how its drums sound ----
    const char* kicks; const char* snares;     // which designer presets to breed from
    float kickHz[2], snareHz[2], kickLen, snareLen;
    int hat;                        // 0 thin machine, 1 bright machine, 2 real cymbal, 3 dusty sampled
    float bright, dirt, crush;      // -1..1 tilt, saturation, old-sampler amount
    int roomType; float room;       // 0 small room, 1 plate, 2 gated, 3 hall
    float vinyl;
    const char* perc;               // percussion that fits, best first
    const char* cells;              // rhythm cells its percussion loops are woven from
    const char* grooves[3];
};

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> v = {
    // ---- Trap
    { 0, "Atlanta", "Half-time snare on 3, long tuned 808s and hats that break into rolls", 136, 150, 0, 0.03f, 0, 0, 0.05f, 0.05f, 0.8f, "2,3", "2,1", { 41, 52 }, { 190, 250 }, 1.5f, 0.8f, 0, 0.25f, 0.3f, 0, 1, 0.08f, 0, "clave,snap,woodblock,shaker,conga", "tresillo,trapperc,offbeat,shaker8",
      { "K=X..x..5...x..3..X.....x..x...4..|S=........X...............X.......|C=........x...............x.......|H=x.x.x.t.x.x.xrx.x.x.x.x.q.x.x.rt|O=......................2.......4.|R=...........3......2........3....", "K=X.....x...X..x..|S=........X.......|C=........x.......|H=x.xxx.x.xrx.x.tx|O=..............3.|P=...4......3....." } },
    { 0, "Dark", "Sparse 808 hits, sliding low notes, cold bells and lots of space", 128, 142, 0, 0, 2, 0, 0.05f, 0.05f, 0.6f, "2,5", "2,7", { 36, 46 }, { 170, 220 }, 1.8f, 0.9f, 0, -0.1f, 0.4f, 0, 3, 0.2f, 0, "bell,woodblock,clave,udu", "trapperc,tresillo,sparse",
      { "K=X.........x.....X.....x.......4.|S=........X...............X.......|H=x..x..x.x..x..t.x..x..x.x.q.x...|O=..............................3.|R=.......3...........4............|P=....2............3.........2....", "K=X..x......X.....|S=........X.......|H=x.x.x.x.xtx.x.x.|R=..3........3...." } },
    { 0, "Drill", "Snare on 3 then late on the 4, triplet hats and kicks that slide around them", 138, 146, 0, 0.02f, 0, 0, 0.05f, 0.1f, 0.5f, "2,3", "7,2", { 40, 52 }, { 210, 270 }, 1.6f, 0.6f, 0, 0.2f, 0.3f, 0, 0, 0.08f, 0, "clave,snap,woodblock", "tresillo,trapperc,offbeat",
      { "K=X.....x..x......X..x......x..4..|S=........X.....x.........X..x....|H=x..x..x.x..x..x.x..x..x.x..t..x.|C=........x...............x.......|R=...3..........................3.", "K=X..x......x..x..|S=......X.......x.|H=x..x..x.x..x..t.|O=..............2." } },
    // ---- Boom Bap
    { 1, "Golden era", "Swung 16ths, a fat sampled snare on 2 and 4, kicks that lean into it", 86, 96, 0.16f, 0.3f, 8, 4, 0.5f, 0.4f, 0, "8,9", "3,6", { 52, 66 }, { 165, 205 }, 0.8f, 0.9f, 3, -0.1f, 0.5f, 0.55f, 0, 0.18f, 0.3f, "tambourine,shaker,conga,cowbell", "tamb24,shaker16,conga,offbeat",
      { "K=X......x.xx.....X.x....x.x......|S=....X.......X..o....X..o....X...|H=x.x.x.x.x.x.x.xxx.x.x.x.x.x.x.x.|O=......................x.........|R=..........2...............2.....", "K=X.x....x..x.....|S=....X..o....X..2|H=x.x.x.x.x.x.x.x.|O=..............4." } },
    { 1, "Dusty", "Slow, dragged behind the beat, crunchy sampler drums and vinyl", 78, 90, 0.22f, 0.36f, 16, 10, 0.8f, 0.5f, 0, "8,9", "3,8", { 48, 60 }, { 155, 190 }, 0.9f, 1, 3, -0.45f, 0.65f, 0.8f, 0, 0.15f, 0.7f, "shaker,tambourine,woodblock,bongo", "shaker16,tamb24,sparse",
      { "K=X.....xx..x.....X.......x.x....3|S=....X..o....X.......X.....o.X..o|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x...|O=..............................x.", "K=X......x..x..3..|S=....X.......X.o.|H=x.x.x.xxx.x.x.x.|R=.2..............|P=......3........." } },
    { 1, "Hard", "Straight, loud and close: big kick, cracking snare, little decoration", 92, 104, 0.05f, 0.16f, 2, 0, 0.3f, 0.2f, 0, "8,0", "3,4", { 55, 70 }, { 185, 230 }, 0.7f, 0.8f, 1, 0.1f, 0.6f, 0.4f, 0, 0.1f, 0.1f, "cowbell,tambourine,rim", "tamb24,offbeat,cowbell4",
      { "K=X.x.......xx....X.x..x....x.....|S=....X.......X.......X.......X.xo|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "K=X..x..x...x.....|S=....X.......X...|H=xxxxxxxxxxxxxxxx" } },
    // ---- Lo-Fi
    { 2, "Study", "Soft kick, brushed or rimmed backbeat, everything a little late and warm", 72, 86, 0.18f, 0.32f, 14, 8, 0.7f, 0.35f, 0, "1,8", "8,3", { 48, 60 }, { 165, 200 }, 0.8f, 0.8f, 3, -0.6f, 0.45f, 0.6f, 0, 0.2f, 0.8f, "shaker,snap,woodblock,triangle", "shaker16,sparse,offbeat",
      { "K=X......x..x.....X.........x..x..|S=....x.......x.......x.......x..o|H=x.x.x.x.x.x.x.x.x.x.x.x.x...x.x.|R=..............2.........3.......", "K=X.....x...x.....|R=....x.......x...|H=x.xox.x.x.xox.x.|P=...3......2....." } },
    { 2, "Jazzhop", "Ride-like hats, ghosted snare and kicks that answer the bass", 80, 92, 0.24f, 0.38f, 10, 4, 0.7f, 0.7f, 0, "9,1", "6,8", { 55, 68 }, { 185, 220 }, 0.6f, 1, 2, -0.3f, 0.3f, 0.35f, 0, 0.25f, 0.5f, "shaker,conga,bongo,tambourine", "conga,shaker16,bossa",
      { "K=X......x..x...x...x....x..x.....|S=....X..o.o..X..o....X..o.o..X.o.|H=x..xx.x.x..xx.x.x..xx.x.x..xx.x.|O=......................3.........", "K=X..x....x.x.....|S=....X.o..o..X..o|H=x.xxx.xxx.xxx.xx" } },
    { 2, "Tape house", "Four soft kicks under dusty hats: house played through an old tape", 100, 114, 0.12f, 0.24f, 6, 6, 0.5f, 0.2f, 0, "1,0", "8,5", { 46, 55 }, { 180, 220 }, 0.8f, 0.8f, 3, -0.5f, 0.5f, 0.5f, 1, 0.2f, 0.6f, "shaker,conga,woodblock,clave", "shaker16,conga,offbeat",
      { "K=X...X...X...X...|C=....x.......x...|H=x.oxx.oxx.oxx.ox|O=..x...x...x...x.|R=...3..3...3.....", "K=X...X...X...X..3|S=....x.......x...|H=..x...x...x...x.|P=x..x..x...x..x.." } },
    // ---- House
    { 3, "Deep", "Round kick, soft claps, shuffled hats and warm congas", 119, 124, 0.1f, 0.22f, 2, 2, 0.35f, 0.25f, 0, "1,0", "5,8", { 44, 52 }, { 190, 230 }, 0.9f, 0.8f, 1, -0.2f, 0.2f, 0.1f, 1, 0.22f, 0.1f, "conga,shaker,bongo,clave,rim", "conga,shaker16,sonclave,offbeat",
      { "K=X...X...X...X...X...X...X...X..3|C=....x.......x.......x.......x...|H=o.xoo.xoo.xoo.xoo.xoo.xoo.xoo.xx|O=..x...x...x...x...x...x...x...x.|R=...x..x....x....|P=x..x...x..x...x.", "K=X...X...X...X...|C=....X.......X...|H=xoxoxoxoxoxoxoxo|O=..X...X...X...X.|R=.......x..x....." } },
    { 3, "Tech", "Rolling tops, a tight kick and percussion hooks that never sit still", 124, 129, 0.04f, 0.14f, 0, 0, 0.2f, 0.3f, 0.1f, "0,4", "5,7", { 48, 56 }, { 200, 260 }, 0.7f, 0.6f, 1, 0.15f, 0.35f, 0, 0, 0.1f, 0, "bongo,conga,shaker,cowbell,woodblock", "bongoroll,shaker16,euclid,offbeat",
      { "K=X...X...X...X...X...X...X...X.x.|C=....X.......X.......X.......X..o|H=x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx|O=..x...x...x...x...x...x...x...x.|T=.........x.........x......x..x..|R=...x......x..x..|P=x..x..x...x..x..", "K=X...X...X...X...|C=....X.......X...|H=xxoxxxoxxxoxxxox|O=..X...X...X...X.|P=..xx..x..xx..x.x" } },
    { 3, "Classic", "Machine drums: open hat off the beat, clap and snare together, cowbell riffs", 120, 126, 0, 0.12f, 0, 0, 0.1f, 0.1f, 0.05f, "0,4", "1,5", { 49, 58 }, { 180, 215 }, 0.8f, 0.9f, 1, 0.2f, 0.3f, 0.2f, 1, 0.12f, 0, "cowbell,tambourine,conga,clave", "cowbellriff,tamb24,conga,shaker16",
      { "K=X...X...X...X...|C=....X.......X...|S=....x.......x..3|H=x.xxx.xxx.xxx.xx|O=..X...X...X...X.|P=x..x..x..x..x.x.", "K=X...X...X...X...X...X...X..xX...|C=....X.......X.......X.......X.x.|H=xx.xxx.xxx.xxx.x|O=..X...X...X...X.|T=..........................x.xx.x" } },
    // ---- Techno
    { 4, "Peak time", "Driving kick with rumble under it, offbeat hats and a relentless ride", 130, 138, 0, 0.03f, 0, 0, 0.05f, 0.05f, 0.1f, "4,5", "5,7", { 44, 52 }, { 180, 230 }, 0.9f, 0.7f, 1, 0.1f, 0.6f, 0, 3, 0.18f, 0, "rim,woodblock,shaker,cowbell", "euclid,offbeat,shaker16",
      { "K=X...X...X...X...|C=....x.......x...|H=x.xxx.xxx.xxx.xx|O=..X...X...X...X.|R=...x..x..x..x...", "K=X...X...X...X...X...X...X...X...|H=..x...x...x...x...x...x...x...xx|O=..X...X...X...X.|P=x..x..x..x..x..xx..x..x..x..x..." } },
    { 4, "Hypnotic", "Deep and patient: few sounds, odd-length patterns turning over the kick", 126, 133, 0, 0.06f, 0, 0, 0.08f, 0.1f, 0, "1,5", "7,8", { 42, 50 }, { 220, 300 }, 1, 0.6f, 0, -0.2f, 0.3f, 0, 3, 0.35f, 0.05f, "woodblock,udu,clave,shaker,bongo", "euclid,sparse,shaker16",
      { "K=X...X...X...X...|H=..x...x...x...x.|R=x..x..x..x..x...|P=....x....x....x....x....x....x..|T=......o.......o.", "K=X...X...X...X...|H=oxoxoxoxoxoxoxox|T=..x....x....x...|R=.....x....x....." } },
    { 4, "Industrial", "Folded, distorted kicks, metal hits and broken claps", 134, 146, 0, 0, 0, 0, 0.1f, 0.1f, 0.25f, "6,4", "2,9", { 46, 58 }, { 170, 230 }, 0.9f, 1, 1, 0.2f, 0.95f, 0.3f, 2, 0.3f, 0, "bell,cowbell,woodblock,guiro", "euclid,offbeat,sparse",
      { "K=X...X...X...X.x.|S=....X..x....X...|H=x.x.x.x.xrx.x.x.|O=..x...x...x...x.|P=......x...x.....", "K=X..xX...X..xX...|C=....X.......X..x|H=xxxxxxxxxxxxxxxx|T=..........x..x.." } },
    // ---- Drum & Bass
    { 5, "Two-step", "Kick on 1 and just before 4, snares on 2 and 4, fast ghosted tops", 172, 176, 0, 0.06f, 0, 0, 0.2f, 0.6f, 0.15f, "7,0", "4,0", { 54, 66 }, { 195, 235 }, 0.7f, 0.8f, 1, 0.25f, 0.4f, 0, 0, 0.12f, 0, "shaker,tambourine,rim,bongo", "shaker16,offbeat,tamb24",
      { "K=X.........x.....X.........x..3..|S=....X..o.o..X..o....X..o.o..X.oo|H=x.x.x.x.x.x.x.xxx.x.x.x.x.x.x.x.|O=......................x.........", "K=X.........X.....|S=....X.......X...|H=xoxoxoxoxoxoxoxo|R=.......3.......2" } },
    { 5, "Jungle", "Chopped break energy: snares that tumble, kicks that double back", 160, 170, 0.04f, 0.14f, 0, 0, 0.5f, 0.9f, 0.1f, "7,9", "4,6", { 56, 72 }, { 200, 245 }, 0.6f, 0.9f, 2, 0, 0.5f, 0.5f, 0, 0.18f, 0.35f, "conga,shaker,bongo,cowbell", "conga,shaker16,euclid",
      { "K=X.x.......xx....X.x.......x.....|S=....X..o.o..X..o.o..X..o.o....X.|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.|O=..........................x.....", "K=X.x.......x..x..|S=....X..x.o..X..x|H=x.x.x.x.x.x.x.x.|T=..............o." } },
    { 5, "Rollers", "Smooth and endless: tight kick, soft snare, shakers carrying the motion", 173, 176, 0, 0.05f, 0, 0, 0.2f, 0.7f, 0.05f, "7,1", "0,4", { 50, 60 }, { 185, 215 }, 0.7f, 0.7f, 0, 0.1f, 0.25f, 0, 1, 0.12f, 0.1f, "shaker,woodblock,rim,udu", "shaker16,sparse,euclid",
      { "K=X.........x.....X..x......x.....|S=....X..o....X.o.....X..o.o..X...|H=xoxxxoxxxoxxxoxx|R=......2.......3.|P=..x...x...x..x..", "K=X......x..x.....|S=....X.......X..o|H=xxoxxxoxxxoxxxox" } },
    // ---- Reggaeton
    { 6, "Dembow", "The dembow: kick on every beat, snare on the 'a' of 1 and the 'and' of 2", 90, 98, 0, 0.04f, 0, 0, 0.1f, 0.1f, 0.05f, "0,3", "1,5", { 48, 58 }, { 195, 240 }, 0.8f, 0.6f, 0, 0.1f, 0.35f, 0.1f, 0, 0.08f, 0, "conga,timbale,guiro,cowbell,bongo", "dembow,guiro,conga,shaker16",
      { "K=X...X...X...X...|S=...x..x....x..x.|H=x.x.x.x.x.x.x.x.|P=...x..x....x..x.", "K=X...X...X...X...X...X...X...X.x.|S=...X..X....X..X....X..X....X..Xo|H=xoxoxoxoxoxoxoxo|T=............................x.xx|R=...x..x....x..x." } },
    { 6, "Perreo", "Harder and darker dembow with rolls into the bar line", 94, 102, 0, 0, 0, 0, 0.1f, 0.1f, 0.3f, "3,0", "2,1", { 45, 55 }, { 200, 260 }, 0.9f, 0.7f, 0, 0.2f, 0.5f, 0, 0, 0.08f, 0, "timbale,conga,cowbell,snap", "dembow,cowbellriff,shaker16",
      { "K=X..xX...X..xX...|S=...X..X....X..Xr|H=x.x.x.x.x.x.x.t.|C=...x..x....x..x.", "K=X...X..xX...X...|S=...X..X....X..X.|T=.............x.x|H=xxxxxxxxxxxxxxxx" } },
    { 6, "Moombah", "Dembow slowed into big room space, with toms and claps", 102, 110, 0, 0.05f, 0, 0, 0.15f, 0.1f, 0.15f, "0,2", "5,9", { 44, 54 }, { 185, 225 }, 1, 0.9f, 1, 0.15f, 0.4f, 0, 1, 0.2f, 0, "conga,timbale,tambourine,cowbell", "dembow,tresillo,shaker16",
      { "K=X...X...X...X...|C=...X..X....X..X.|H=x.xxx.xxx.xxx.xx|T=..........x..x..|O=..x...x...x...x.", "K=X..x..x.X..x..x.|S=....X.......X...|P=x..x..x...x.x..." } },
    // ---- Synthwave
    { 7, "Outrun", "Steady eighths, huge gated snare and tom fills round the kit", 100, 118, 0, 0, 0, 0, 0.03f, 0, 0, "0,4", "9,1", { 50, 60 }, { 165, 195 }, 0.8f, 1.2f, 1, 0.1f, 0.3f, 0.35f, 2, 0.4f, 0, "tambourine,cowbell,shaker", "tamb24,shaker8,offbeat",
      { "K=X.....x.X.......X.....x.X.x.....|S=....X.......X.......X.......X...|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.|T=............................x.xx", "K=X...X...X...X...|S=....X.......X...|H=xxxxxxxxxxxxxxxx|O=..............x." } },
    { 7, "Dark synth", "Pounding fours, distorted machine drums and cold space", 108, 126, 0, 0, 0, 0, 0.03f, 0, 0.05f, "4,6", "9,2", { 46, 56 }, { 160, 200 }, 0.9f, 1, 1, 0.1f, 0.7f, 0.3f, 2, 0.35f, 0, "cowbell,bell,tambourine", "offbeat,cowbell4,euclid",
      { "K=X...X...X...X...|S=....X.......X...|C=....x.......x...|H=..x...x...x...x.|T=..............xx", "K=X..xX...X..xX...|S=....X.......X...|H=x.xxx.xxx.xxx.xx" } },
    { 7, "Dream", "Slow drum machine, wide snare and soft shuffled percussion", 84, 100, 0, 0.08f, 2, 0, 0.05f, 0, 0, "1,2", "1,9", { 46, 56 }, { 170, 205 }, 1, 1.1f, 0, -0.15f, 0.2f, 0.25f, 3, 0.4f, 0.1f, "conga,cowbell,shaker,triangle", "conga,shaker8,sparse",
      { "K=X.........x.....X......x..x.....|S=....X.......X.......X.......X...|H=x.x.x.x.x.x.x.x.|P=......x.......x.|T=..........................x..x..", "K=X.....x...x.....|S=....X.......X...|H=xoxoxoxoxoxoxoxo|P=..x..x....x....." } },
    // ---- Motown
    { 8, "Four on the floor", "Snare on every beat, tambourine glued to it, kick dancing underneath", 112, 132, 0.03f, 0.12f, 2, 0, 0.5f, 0.1f, 0, "9,1", "6,3", { 60, 75 }, { 195, 230 }, 0.6f, 0.7f, 2, -0.2f, 0.45f, 0.2f, 0, 0.35f, 0.25f, "tambourine,snap,conga,shaker", "tamb16,tamb24,conga",
      { "K=X..x..x.X..x..x.|S=X...X...X...X...|H=x.x.x.x.x.x.x.x.|P=x.x.x.x.x.x.x.x.", "K=X.....x.x.x.....X.....x.x.x..x..|S=x...X...x...X...x...X...x...X.xx|H=x.x.x.x.x.x.x.x.|P=..x...x...x...x." } },
    { 8, "Backbeat", "Snare on 2 and 4 with tambourine, pushed kicks, a pickup fill", 100, 118, 0.06f, 0.16f, 4, 0, 0.5f, 0.25f, 0, "9,8", "6,3", { 58, 74 }, { 185, 220 }, 0.6f, 0.8f, 2, -0.2f, 0.45f, 0.2f, 0, 0.3f, 0.25f, "tambourine,conga,snap,shaker", "tamb24,conga,shaker8",
      { "K=X.....x.X.x.....X.....x.X.x.....|S=....X.......X.......X.......X.xx|H=x.x.x.x.x.x.x.x.|P=....x.......x...|T=............................x...", "K=X..x..x.x.......|S=....X.......X...|H=x.x.x.x.x.x.x.xo" } },
    { 8, "Soul ballad", "Slow triplet lilt, rim clicks and open space", 66, 84, 0.34f, 0.5f, 6, 0, 0.5f, 0.2f, 0, "9,1", "6,8", { 55, 68 }, { 180, 210 }, 0.7f, 1, 2, -0.3f, 0.3f, 0.15f, 1, 0.35f, 0.2f, "tambourine,triangle,shaker,snap", "tamb24,sparse,shaker8",
      { "K=X.........x.....|R=....x.......x...|H=x.xxx.xxx.xxx.xx", "K=X......xx.......X......xx.x.....|S=....X.......X.......X.......X..o|H=x.x.x.x.x.x.x.x." } },
    // ---- Breakbeat
    { 9, "Big beat", "Loud, compressed live drums playing a break with attitude", 118, 134, 0.02f, 0.1f, 0, 0, 0.4f, 0.4f, 0, "9,0", "3,4", { 56, 70 }, { 185, 225 }, 0.8f, 1, 2, 0.1f, 0.75f, 0.35f, 0, 0.25f, 0.2f, "tambourine,cowbell,conga,shaker", "tamb24,cowbell4,conga",
      { "K=X.x...x...xx....X.x......xx.....|S=....X.......X..o....X..o....X...|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.|O=..............x.................", "K=X..x..x...x.....|S=....X..o....X.o.|H=xxxxxxxxxxxxxxxx" } },
    { 9, "Nu-skool", "Syncopated kick and snare with crisp machine tops", 128, 138, 0, 0.08f, 0, 0, 0.15f, 0.4f, 0.15f, "0,7", "0,4", { 50, 62 }, { 195, 235 }, 0.7f, 0.7f, 1, 0.25f, 0.4f, 0.1f, 0, 0.1f, 0, "shaker,bongo,cowbell,rim", "shaker16,euclid,offbeat",
      { "K=X.........x..x..X.....x...x.....|S=....X.......X.......X.......X..o|H=x.xxx.xxx.xxx.xx|O=......x.......x.|R=...x...x........", "K=X..x......x.....|S=....X..o....X...|H=xoxxxoxxxoxxxoxx|P=......x...x....." } },
    { 9, "Hip-hop break", "Park-jam funk: ghost notes, open hats and a slightly late snare", 96, 112, 0.1f, 0.22f, 8, 2, 0.7f, 0.8f, 0, "9,8", "6,3", { 56, 70 }, { 190, 225 }, 0.7f, 0.9f, 2, -0.1f, 0.5f, 0.4f, 0, 0.22f, 0.5f, "conga,cowbell,tambourine,bongo", "conga,cowbell4,tamb24,bongoroll",
      { "K=X.x....x..x.....X.x.......xx....|S=....X..o.o..X..o....X..o.o..X.oo|H=x.x.x.x.x.x.x.x.|O=......................x.........", "K=X......x.xx.....|S=....X..o....X..o|H=x.x.x.xox.x.x.xo" } },
    // ---- Acoustic
    { 10, "Singer-songwriter", "Gentle real kit: rim clicks, soft kick, shaker eighths", 82, 104, 0.02f, 0.1f, 4, 0, 0.7f, 0.2f, 0, "9,1", "6,8", { 55, 68 }, { 185, 215 }, 0.7f, 0.9f, 2, -0.15f, 0.08f, 0, 0, 0.28f, 0, "shaker,tambourine,cajon,triangle", "shaker16,tamb24,cajon",
      { "K=X.......x.x.....X......xx.......|R=....x.......x.......x.......x...|H=x.x.x.x.x.x.x.x.|P=xoxoxoxoxoxoxoxo", "K=X.....x.x.......|S=....x.......x...|H=x.x.x.x.x.x.x.x." } },
    { 10, "Train beat", "Brushed snare 16ths with accents that chug along", 96, 124, 0.06f, 0.18f, 0, 0, 0.5f, 0, 0, "9,1", "8,6", { 58, 72 }, { 195, 225 }, 0.6f, 0.6f, 2, -0.1f, 0.08f, 0, 0, 0.22f, 0, "tambourine,shaker,cajon", "tamb24,shaker16,cajon",
      { "K=X.......X.......|S=ooooXoooooooXooo|H=....x.......x...", "K=X...x...X...x...|S=ooxoXooxooxoXoox|P=....x.......x..." } },
    { 10, "Indie folk", "Floor-tom pulse, stomps and claps instead of a normal kit", 92, 126, 0, 0.06f, 0, 0, 0.6f, 0.1f, 0, "9,1", "6,5", { 52, 64 }, { 175, 205 }, 0.9f, 1, 2, -0.1f, 0.12f, 0, 3, 0.35f, 0, "tambourine,shaker,cajon,woodblock", "tamb24,shaker8,cajon",
      { "K=X...X...X...X...|C=....X.......X...|T=x.x.x.xxx.x.x.xx|P=....x.......x...", "K=X.....x.X.......X.....x.X...x.x.|S=....X.......X.......X.......X...|H=x.x.x.x.x.x.x.x.|T=............................x.xx" } },
    // ---- Funk
    { 11, "Pocket", "Everything on the one, ghost notes between, a snare that whispers and cracks", 94, 108, 0.04f, 0.14f, 4, 0, 0.6f, 0.9f, 0, "9,8", "6,3", { 60, 75 }, { 200, 240 }, 0.5f, 0.7f, 2, 0, 0.25f, 0.1f, 0, 0.12f, 0.1f, "conga,cowbell,tambourine,clave", "conga,cowbellriff,tamb24,cascara",
      { "K=X.x.......x..x..X.x....x..x.....|S=....X..o.o..X..o....X..o.o..X..o|H=x.x.x.x.x.x.x.xxx.x.x.x.x.x.x.x.|O=......................x.........", "K=X..x..x...x..x..|S=.o..X..o.o..X..o|H=xxxxxxxxxxxxxxxx|O=..............x." } },
    { 11, "Disco", "Four on the floor with open-hat barks on every offbeat", 110, 122, 0, 0.06f, 0, 0, 0.35f, 0.25f, 0, "0,9", "6,0", { 55, 68 }, { 190, 225 }, 0.6f, 0.7f, 2, 0.15f, 0.2f, 0, 1, 0.15f, 0.05f, "conga,tambourine,cowbell,shaker", "conga,tamb16,cowbellriff",
      { "K=X...X...X...X...|S=....X.......X...|H=x.xxx.xxx.xxx.xx|O=..X...X...X...X.|P=..x..x....x..x..", "K=X...X...X...X...X...X...X...X...|S=....X.......X..o....X.......X.xx|H=xx.xxx.xxx.xxx.x|O=..X...X...X...X." } },
    { 11, "New Orleans", "Second-line street beat: syncopated snare, big-four kick, loose swing", 90, 106, 0.18f, 0.32f, 0, 0, 0.9f, 0.7f, 0, "9,8", "6,3", { 58, 72 }, { 190, 225 }, 0.6f, 0.8f, 2, -0.1f, 0.25f, 0.1f, 0, 0.25f, 0.15f, "cowbell,tambourine,conga,woodblock", "sonclave,tamb24,cowbellriff,cascara",
      { "K=X..x..x.....X...X..x..x.....X.x.|S=x.oXo.x.oXo.x.oxx.oXo.x.oXo.X.oo|H=....x.......x...|P=x..x..x...x.x...", "K=X..x..X...X.x...|S=o.xoo.xoo.xoX.oo|P=x.x..x.x.x..x.x." } },
    // ---- Rock
    { 12, "Straight", "Solid eighths, snare on 2 and 4, kick locked to the bass", 108, 136, 0, 0.02f, 0, 0, 0.35f, 0.1f, 0, "9,0", "6,9", { 55, 68 }, { 180, 210 }, 0.7f, 1, 2, 0.05f, 0.4f, 0, 0, 0.35f, 0, "tambourine,cowbell,shaker", "tamb24,cowbell4,shaker8",
      { "K=X.....x.X.x.....X.....x.X.x...x.|S=....X.......X.......X.......X...|H=X.x.X.x.X.x.X.x.|T=............................x.xx", "K=X.......X.x.....|S=....X.......X...|H=x.x.x.x.x.x.x.x.|O=..............x." } },
    { 12, "Garage", "Raw and fast: loud ride, thumping toms, no polish", 138, 165, 0, 0.03f, 0, 0, 0.6f, 0.05f, 0, "9,8", "3,6", { 58, 72 }, { 185, 220 }, 0.7f, 0.9f, 2, 0.1f, 0.8f, 0.2f, 0, 0.4f, 0.2f, "tambourine,cowbell", "tamb16,tamb24,cowbell4",
      { "K=X.x...x.X.x.....|S=....X.......X...|O=x...x...x...x...", "K=X.......X.......|S=....X.X.....X.X.|T=x.x...x.x.x...x.|O=..............x." } },
    { 12, "Half-time heavy", "Wide, slow snare on 3 and a kick that does the talking", 132, 156, 0, 0, 0, 0, 0.3f, 0.05f, 0, "9,4", "9,6", { 50, 62 }, { 165, 195 }, 0.9f, 1.3f, 2, 0, 0.6f, 0, 3, 0.4f, 0, "tambourine,cowbell,bell", "cowbell4,offbeat,sparse",
      { "K=X..x..x...x...x.|S=........X.......|O=X...x...x...x...", "K=X.x.....x.x...xxX.x.......x.x...|S=........X...............X.......|H=x...x...x...x...|T=............................xxxx" } },
    // ---- Jazz
    { 13, "Swing", "Ride pattern leads; the kick feathers and the snare comments", 120, 180, 0.4f, 0.5f, 0, 0, 0.8f, 0.8f, 0, "9,1", "8,6", { 65, 85 }, { 200, 240 }, 0.5f, 0.8f, 2, -0.1f, 0.05f, 0, 0, 0.3f, 0.05f, "shaker,triangle,clave,bongo", "sparse,ride,offbeat",
      { "K=o...o...o...o...|H=....x.......x...|O=x...x..xx...x..x|S=...o......o.....", "K=o...o...o...o..x|H=....x.......x...|O=x...x..xx...x..x|S=.......x..o....o" } },
    { 13, "Bossa", "Rim plays the bossa clave over a heartbeat kick and steady eighths", 118, 144, 0, 0.04f, 0, 0, 0.45f, 0, 0, "1,9", "7,8", { 60, 75 }, { 330, 420 }, 0.6f, 0.7f, 2, -0.2f, 0.05f, 0, 0, 0.25f, 0.05f, "shaker,clave,conga,triangle,caxixi", "bossa,shaker16,surdo,sparse",
      { "K=X..xX..xX..xX..x|R=x..x..x...x..x..|H=x.x.x.x.x.x.x.x.|P=xoxxxoxxxoxxxoxx", "K=x..xX..xx..xX..x|R=..x..x..x..x..x.|H=xxxxxxxxxxxxxxxx" } },
    { 13, "Broken", "Modern jazz: hip-hop swing, restless kick, snare always answering", 84, 104, 0.2f, 0.34f, 10, -2, 0.9f, 0.95f, 0.05f, "9,8", "6,7", { 58, 72 }, { 200, 250 }, 0.5f, 0.7f, 2, -0.1f, 0.2f, 0.15f, 0, 0.2f, 0.15f, "shaker,conga,woodblock,bell", "rumba,shaker16,euclid,conga",
      { "K=X..x...x..x..x....x..x....xx....|S=....X.oo.o....Xo.o..X..oo..x.X.o|H=x.xxx.x.xx.xx.xxx.x.xxx.x.xxx.x.", "K=X....x.x...x..x.|S=...oX..o.oX..o.o|H=xxx.xxx.xx.xxx.x" } },
    // ---- Afro
    { 14, "Afrobeats", "Kick leans off the grid, rim and shaker lock into a 3-2 feel", 98, 114, 0.05f, 0.16f, 0, 0, 0.35f, 0.3f, 0, "1,0", "7,5", { 48, 58 }, { 300, 400 }, 0.8f, 0.6f, 0, 0, 0.15f, 0, 0, 0.12f, 0, "shaker,conga,logdrum,rim,bell", "sonclave,shaker16,conga,offbeat",
      { "K=X......xX......x|R=...x..x....x..x.|H=x.xxx.xxx.xxx.xx|S=............x...|P=x..x..x...x.x...", "K=X..x....X..x....X..x....X....x..|R=......x...x.x.........x...x.x..x|H=xoxxxoxxxoxxxoxx|C=....x.......x..." } },
    { 14, "Amapiano", "Shakers and log drum carry it; the kick is soft and the bass talks", 110, 115, 0.04f, 0.14f, 0, 0, 0.3f, 0.3f, 0.05f, "1,2", "7,8", { 46, 54 }, { 280, 380 }, 0.8f, 0.6f, 0, 0, 0.15f, 0, 1, 0.2f, 0, "logdrum,shaker,conga,woodblock,snap", "logdrum,shaker16,offbeat,euclid",
      { "K=X...X...X...X...|H=x.xxx.xxx.xxx.xx|P=...x..x...x..x.x...x.x....x..xx.|R=......x...x.......x..x......x..x|S=............x..." , "K=X...x...X...x...|H=xoXoxoXoxoXoxoXo|P=x..x...x..x.x...|C=....x.......x..." } },
    { 14, "Afro house", "Four on the floor under layered hand drums and tribal toms", 119, 124, 0.03f, 0.12f, 0, 0, 0.4f, 0.4f, 0, "1,0", "7,5", { 46, 54 }, { 260, 340 }, 0.9f, 0.7f, 1, 0, 0.2f, 0, 1, 0.22f, 0, "djembe,conga,shaker,bell,udu,bongo", "djembe,bembe,shaker16,conga,sonclave",
      { "K=X...X...X...X...|H=xoxxxoxxxoxxxoxx|O=..x...x...x...x.|T=...x..x...x.x..xx..x..x....x.xx.|P=x.x.xx.x.x.x|R=x..x..x...x.x...", "K=X...X...X...X...|T=x..x..x.x..x.x..|H=..x...x...x...x.|C=....x.......x...|P=.xx..xx..xx..xx." } },
    // ---- UK Garage
    { 15, "2-step", "The third-beat kick is missing; swung hats and a snare that skips", 130, 136, 0.24f, 0.38f, 2, 0, 0.3f, 0.5f, 0.05f, "0,7", "0,7", { 50, 62 }, { 215, 270 }, 0.6f, 0.6f, 1, 0.25f, 0.25f, 0.1f, 1, 0.12f, 0, "woodblock,shaker,rim,snap", "shaker16,offbeat,euclid",
      { "K=X.........x.....X......x..x.....|S=....X.......X..o....X..o....X...|H=x.xxx.xxx.x.xxx.x.xxx.xxxxx.x.xx|O=......................x.........|R=.......x.x...........x.....x.x..", "K=X.....x...x.....|C=....X.......X...|H=xxxoxxxoxxxoxxxo|P=...x...x.x....x." } },
    { 15, "Speed garage", "Four on the floor with a heavy swing and organ-stab energy", 128, 134, 0.2f, 0.32f, 0, 0, 0.25f, 0.3f, 0, "0,4", "5,0", { 49, 58 }, { 200, 240 }, 0.7f, 0.7f, 1, 0.2f, 0.4f, 0.1f, 1, 0.12f, 0, "shaker,cowbell,conga,woodblock", "shaker16,cowbellriff,offbeat",
      { "K=X...X...X...X..x|C=....X.......X...|H=x.xxx.xxx.xxx.xx|O=..X...X...X...X.|R=...x..x....x.x..", "K=X...X...X...X...|S=....X..o....X..o|H=xxxxxxxxxxxxxxxx|O=..X...X...X...X." } },
    { 15, "Bassline / grime", "Eight-bar energy: square kicks, claps on 3 and gaps for the bass", 136, 142, 0, 0.12f, 0, 0, 0.1f, 0.1f, 0.2f, "0,3", "2,5", { 47, 58 }, { 190, 235 }, 0.8f, 0.6f, 0, 0.15f, 0.45f, 0.1f, 0, 0.06f, 0, "clave,woodblock,snap,cowbell", "tresillo,offbeat,trapperc",
      { "K=X.....x.....x...X..x..x.........|S=........X...............X.....x.|H=x.x.x.x.x.x.x.x.|C=........x...............x.......|P=...x......x..x..", "K=X..x..x.........|C=........X.......|H=x..x..x.x..x..x.|R=..x.......x..x.." } },
    // ---- Footwork
    { 16, "Footwork", "Triplet kicks against straight claps at 160, toms rolling through the gaps", 158, 162, 0, 0, 0, 0, 0.05f, 0, 0.7f, "2,3", "1,7", { 44, 56 }, { 200, 260 }, 0.9f, 0.5f, 0, 0.1f, 0.35f, 0.15f, 0, 0.05f, 0, "conga,cowbell,snap,clave,rim", "tresillo,euclid,trapperc",
      { "K=X..x..x..x..x..x|C=............X...|S=............x...|T=..x..x....x.xx.x|H=..x...x...x...x.", "K=X..x..x.X..x..x.X..x..x...x.x.xx|C=....X.......X.......X.......X...|H=..x...x...r...x.|T=..............t.......x.....q.x." } },
    { 16, "Jersey club", "Five kicks a bar in a 3-3-2 bounce, quick claps, bed-squeak energy", 132, 142, 0, 0.03f, 0, 0, 0.05f, 0, 0.25f, "3,0", "5,1", { 48, 58 }, { 210, 250 }, 0.7f, 0.6f, 0, 0.2f, 0.4f, 0, 0, 0.06f, 0, "snap,woodblock,cowbell,conga", "tresillo,trapperc,shaker16",
      { "K=X...X...X..x..x.|C=....X.......X...|H=..x...x...x...x.|R=...x..x....x..x.", "K=X...X...X..x..x.X...X...X.xx..x.|C=....X..o....X.......X..o....X.t.|H=x.x.x.x.x.x.x.x." } },
    { 16, "Juke", "Four-on-the-floor ghetto house sped up, with claps doubling and drum-machine toms", 150, 160, 0, 0, 0, 0, 0.05f, 0, 0.4f, "0,4", "1,5", { 50, 60 }, { 200, 240 }, 0.6f, 0.6f, 1, 0.2f, 0.45f, 0.2f, 0, 0.04f, 0, "cowbell,conga,snap", "cowbellriff,euclid,offbeat",
      { "K=X...X...X...X...|C=....X..x....X.x.|O=..x...x...x...x.|T=x..x..x..x..x.x.", "K=X.x.X.x.X.x.X.xr|S=....X.......X...|H=xxxxxxxxxxxxxxxx|P=x..x.x..x..x.x.." } },
    // ---- Jump up drum & bass
    { 17, "Bouncer", "A springy two-step with a hard, bright snare: made to jump to", 173, 176, 0, 0.03f, 0, 0, 0.1f, 0.2f, 0.1f, "7,0", "4,0", { 54, 66 }, { 205, 245 }, 0.7f, 0.8f, 1, 0.35f, 0.45f, 0, 0, 0.1f, 0, "shaker,tambourine,cowbell,rim", "offbeat,shaker16,tamb24",
      { "K=X.........x.....X.........x.....|S=....X.......X.......X.......X..o|C=....x.......x...|H=x.x.x.x.x.x.x.x.|O=..x...x...x...x.", "K=X.........x..x..|S=....X.......X..o|H=xoxoxoxoxoxoxoxo|O=......x.......x.|R=..o.......o....." } },
    { 17, "Call and answer", "The kick asks in one bar and answers in the next, leaving holes for the bass", 173, 176, 0, 0.03f, 0, 0, 0.1f, 0.25f, 0.15f, "7,3", "4,2", { 54, 66 }, { 205, 250 }, 0.7f, 0.8f, 1, 0.3f, 0.5f, 0, 0, 0.1f, 0, "cowbell,shaker,snap,rim", "offbeat,shaker16,cowbell4",
      { "K=X.........x.....X..x......x..x..|S=....X.......X.......X.......X.X.|H=x.x.x.x.x.x.x.x.|O=..x...x.......x...x...x...x...x.|T=..............................o.", "K=X.....x...x.....X.........x.xx..|S=....X.......X.......X.......X...|H=..x...x...x...x.|C=............x..................x" } },
    { 17, "Wobble roller", "Rides the ride: a steady roller with a second kick tucked under the bass", 172, 175, 0, 0.05f, 0, 0, 0.1f, 0.45f, 0.15f, "7,1", "4,2", { 52, 64 }, { 200, 240 }, 0.65f, 0.8f, 1, 0.3f, 0.45f, 0, 0, 0.1f, 0, "shaker,rim,cowbell,tambourine", "shaker16,offbeat,sparse",
      { "K=X.........x.....X..o......x.....|S=....X..o....X..o....X..o....X.o.|H=xoxoxoxoxoxoxoxo|O=..x...x...x...x.", "K=X......o..x.....|S=....X..o....X...|H=x.x.x.x.x.x.x.x.|O=..x...x...x...x.|R=...o......o....." } },
    // ---- Neurofunk
    { 18, "Rolling neuro", "Tight and mechanical: ghosted snares, 16th tops and metal ticking round the backbeat", 172, 175, 0.02f, 0.08f, 0, 0, 0.12f, 0.8f, 0.2f, "10,7,12", "10,13,12", { 50, 62 }, { 210, 260 }, 0.55f, 0.7f, 1, 0.3f, 0.6f, 0.1f, 0, 0.08f, 0, "woodblock,rim,bell,shaker", "euclid,shaker16,sparse",
      { "K=X.........x.....X......x..x..o..|S=....X..o.o..X..o....X..o.o..X.o.|H=xoxxxoxxxoxxxoxx|R=..o...o.....o...|P=.o..o..o.o..o..o|T=.......o.......o", "K=X......o..x.....|S=....X..o.o..X..o|H=xxoxxxoxxxoxxxox|P=..o....o..o....." } },
    { 18, "Techstep", "Stark and heavy: a stamping kick, a snare like a door, noise in the gaps", 170, 174, 0, 0.04f, 0, 0, 0.08f, 0.4f, 0.1f, "14,7,11", "14,10,4", { 48, 60 }, { 195, 240 }, 0.65f, 0.9f, 1, 0.15f, 0.8f, 0.2f, 2, 0.12f, 0, "bell,woodblock,guiro,cowbell", "euclid,sparse,offbeat",
      { "K=X.x.......x.....X.........x.....|S=....X.......X.......X....o..X...|H=x.x.x.x.x.x.x.x.|O=......x.......x.|P=.......o......o.", "K=X.........x..o..|S=....X....o..X...|H=xoxoxoxoxoxoxoxo|T=..............o.|R=...o....o......." } },
    { 18, "Machine funk", "The kick keeps slipping off the grid while the snare holds the line", 172, 176, 0.02f, 0.08f, 0, 0, 0.12f, 0.7f, 0.25f, "10,12,14", "15,13,10", { 50, 62 }, { 205, 255 }, 0.55f, 0.7f, 1, 0.28f, 0.65f, 0.15f, 1, 0.1f, 0, "rim,woodblock,bell,guiro", "euclid,shaker16,offbeat",
      { "K=X..x......x.....X.....x...x..x..|S=....X..o.o..X.......X..o.o..X..o|H=x.xxx.xxx.xxx.xx|O=......x.......x.|P=..o....o..o....o", "K=X..o...x..x.....|S=....X..o.o..X.o.|H=xxoxxxoxxxoxxxox|T=.............o..|R=..o......o......" } },
    // ---- Dubstep
    { 19, "Deep 140", "Croydon-style: a big snare on 3, sub-led kicks, swung hats, rims and lots of empty room", 138, 142, 0.06f, 0.2f, 4, 2, 0.45f, 0.35f, 0.1f, "1,5", "3,8", { 42, 52 }, { 165, 200 }, 1.1f, 1, 3, -0.35f, 0.25f, 0.25f, 3, 0.28f, 0.25f, "woodblock,shaker,conga,udu", "sparse,shaker16,tresillo",
      { "K=X.........x.....X.....x.......4.|S=........X...............X.......|H=..x...x...x...x...x...x...x..x..|R=...x..x......x.....x..x.....x...|O=......................x.........|P=......3.....3.........3......4..", "K=X.....x.........X.........x.....|S=........X...............X......o|H=x..x..x.x..x..x.x..x..x.x..x..x.|R=.....x......x........x.....x....|P=..3........3......3........3....", "K=X..............xX.......x.......|S=........X...............X.......|H=....x.......x.......x.......x.x.|R=..x..x....x..x....x..x....x..x..|T=..............................33" } },
    { 19, "Classic drop", "Half-time and huge: kick on 1, snare on 3, hats that open the gaps for the bass", 139, 141, 0, 0.04f, 0, 0, 0.08f, 0.1f, 0.35f, "0,3", "0,4", { 48, 58 }, { 185, 225 }, 0.9f, 1.2f, 1, 0.2f, 0.55f, 0.2f, 2, 0.16f, 0, "clave,cowbell,tambourine", "offbeat,sparse,trapperc",
      { "K=X.............x.X..x..........x.|S=........X...............X.......|C=........x...............x.......|H=x.x.x.x.x.x.x.xrx.x.x.x.x.x.x.x.|O=......x.......x.......x.......x.", "K=X..x......x.....X.....x...x.....|S=........X...............X.......|C=........x...............x.......|H=x...x...x...x.x.x...x...x...x.tt|O=..x...x...x.......x...x...x.....|T=............................3.33" } },
    { 19, "Riddim", "Bare and hypnotic: the same punch every bar, triplet hats and room for a chopped bass", 140, 150, 0, 0.02f, 0, 0, 0.03f, 0.02f, 0.3f, "3,4", "4,0", { 52, 64 }, { 200, 240 }, 0.6f, 0.9f, 1, 0.3f, 0.65f, 0.3f, 0, 0.1f, 0, "cowbell,snap,clave", "tresillo,offbeat,sparse",
      { "K=X.......|S=........X.......|C=........x.......|H=..x...x...x...x.|R=...........4..4.", "K=X.....x.X.......X.....x.........|S=........X...............X.......|H=x..x..x..x..x..x|O=..............x...............x.", "K=X...x.......x...|S=........X.......|C=........x.......|H=t...t...t...t...|P=......x.......x." } },
    { 19, "Tearout", "Distorted, fast-moving drums: double kicks, snare fills and metal on top", 140, 150, 0, 0.02f, 0, -1, 0.06f, 0.15f, 0.6f, "4,3", "4,7", { 55, 70 }, { 205, 260 }, 0.55f, 1.1f, 1, 0.4f, 0.9f, 0.4f, 2, 0.14f, 0, "cowbell,clave,woodblock", "trapperc,offbeat,tresillo",
      { "K=X.x.......x..x..X.x.......x.xx..|S=........X......oo.......X...x.rr|C=........x...............x.......|H=x.x.x.x.x.x.xrx.x.x.x.x.x.x.x.tt|O=......x.......x.......x.........", "K=X..x..x.....x.x.X..x..x.........|S=........X..o............X.....rt|H=xxxrxxxtxxxrxxxq|T=............................xxxx|P=..x..x....x..x..", "K=X..x..x...x.....X..x..x...x...xx|S=........X...............X.......|C=........x...............x.......|H=..x...x...x...xr..x...x...x...xt" } },
    { 19, "Halftime melodic", "Wide and emotional: soft hats, big plate snare and toms that lift into the next bar", 140, 150, 0, 0.05f, 2, 2, 0.2f, 0.2f, 0.3f, "1,2", "2,6", { 45, 54 }, { 175, 210 }, 1.2f, 1.5f, 2, 0.05f, 0.3f, 0.05f, 1, 0.35f, 0, "shaker,triangle,snap,tambourine", "shaker8,sparse,offbeat",
      { "K=X..........x....X.......x.x.....|S=........X...............X.......|C=........x...............x.......|H=x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.xr|O=..............x...............x.|P=..o...o...o...o...o...o...o...o.", "K=X.........x.....X..x......x.....|S=........X...............X.......|H=x...x.x.x...x.x.x...x.x.x...x.x.|T=........................3..x..x.|R=......2.......2.......2........." } },
    };
    return v;
}
inline std::vector<int> stylesOf (int genre) { std::vector<int> r; for (int i = 0; i < (int) styles().size(); ++i) if (styles()[(size_t) i].genre == genre) r.push_back (i); return r; }
inline std::vector<std::string> splitText (const std::string& s, char c) { std::vector<std::string> r (1); for (char x : s) if (x == c) r.emplace_back(); else r.back() += x; return r; }

// ---- making a beat --------------------------------------------------------------------------------------
struct Beat
{
    float v[4][8][16] {};
    int rep[4][8][16] {};          // 0 or 1 plain, 2-4 a roll
    float nudge[8] {};             // ms
    float swing = 0, bpm = 120, human = 0;
    int bars = 1;
};
inline Beat makeBeat (const Style& st, pk::Rng& r)
{
    Beat b;
    b.swing = r.in ({ st.swLo, st.swHi }); b.bpm = std::round (r.in ({ st.bpmLo, st.bpmHi })); b.human = st.human;
    b.nudge[pk::Snare] = b.nudge[pk::Clap] = b.nudge[pk::Rim] = st.snareMs; b.nudge[pk::ClosedHat] = b.nudge[pk::OpenHat] = st.hatMs; b.nudge[pk::Cowbell] = st.hatMs * 0.5f;
    int n = 0; while (n < 3 && st.grooves[n] != nullptr) ++n;
    const std::string g = st.grooves[r.below (n)];
    const char* order = "KSCHOTRP";
    size_t longest = 16;
    std::string line[8];
    for (auto& part : splitText (g, '|')) if (part.size() > 2) { const char* p = std::strchr (order, part[0]); if (p != nullptr) { line[p - order] = part.substr (2); longest = std::max (longest, part.size() - 2); } }
    // now and then borrow the percussion lines of the style's other groove
    if (n > 1 && r.next01() < 0.35f)
        for (auto& part : splitText (st.grooves[r.below (n)], '|')) if (part.size() > 2 && std::strchr ("TRPO", part[0])) { const int d = (int) (std::strchr (order, part[0]) - order); if (line[d].empty()) line[d] = part.substr (2); }
    b.bars = longest > 16 ? 2 : 1;
    // lines shorter than the groove repeat, so a 12-step line turns over against the bar
    for (int bar = 0; bar < 4; ++bar)
        for (int v = 0; v < 8; ++v)
            for (int s = 0; s < 16 && ! line[v].empty(); ++s)
            {
                const char c = line[v][(size_t) ((bar * 16 + s) % (int) line[v].size())];
                float x = 0; int rep = 0;
                if (c == 'X') x = 1; else if (c == 'x') x = 0.78f; else if (c == 'o') x = 0.32f;
                else if (c == 'r') { x = 0.72f; rep = 2; } else if (c == 't') { x = 0.7f; rep = 3; } else if (c == 'q') { x = 0.66f; rep = 4; }
                else if (c >= '1' && c <= '9' && r.next01() < (float) (c - '0') * 0.1f) x = 0.72f;
                if (rep > 0 && r.next01() > 0.35f + st.rolls) rep = 0;
                b.v[bar][v][s] = x; b.rep[bar][v][s] = rep;
            }
    // the player: hands never hit twice the same, ghosts fill the gaps, later bars answer earlier ones
    for (int bar = 0; bar < 4; ++bar)
    {
        for (int s = 0; s < 16; ++s)
        {
            auto& sn = b.v[bar][pk::Snare][s];
            const bool nearSnare = b.v[bar][pk::Snare][(s + 1) % 16] > 0.6f || b.v[bar][pk::Snare][(s + 15) % 16] > 0.6f;
            if (sn <= 0 && (s & 1) && b.v[bar][pk::Kick][s] <= 0 && r.next01() < st.ghosts * (nearSnare ? 0.3f : 0.14f)) sn = 0.2f + 0.14f * r.next01();
            auto& h = b.v[bar][pk::ClosedHat][s];
            if (h > 0.5f && ! (s & 3)) h = std::min (1.0f, h + 0.08f); else if (h > 0.5f && (s & 1)) h *= 0.82f;
            if (h > 0 && b.rep[bar][pk::ClosedHat][s] == 0 && s % 4 >= 2 && r.next01() < st.rolls * 0.07f) b.rep[bar][pk::ClosedHat][s] = 2 + r.below (3);
        }
        for (auto& row : b.v[bar]) for (auto& x : row) if (x > 0) x = std::max (0.12f, std::min (1.0f, x * (1.0f + (r.next01() - 0.5f) * 0.32f * st.human)));
        if (bar >= b.bars)
        {
            if (r.next01() < 0.6f) { const int s = 8 + r.below (8); auto& k = b.v[bar][pk::Kick][s]; if (k <= 0 && b.v[bar][pk::Snare][s] <= 0 && (s & 1) == 0) k = 0.7f; }
            if (r.next01() < 0.4f) b.v[bar][pk::ClosedHat][2 * r.below (8)] = 0;
        }
        if (bar == 3 && r.next01() < 0.55f) { if (b.v[bar][pk::OpenHat][14] <= 0) { b.v[bar][pk::OpenHat][14] = 0.7f; b.v[bar][pk::ClosedHat][14] = 0; } }
    }
    return b;
}
} // namespace pkit
