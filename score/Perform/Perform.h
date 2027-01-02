// Crate Score's Perform page: what it is and how it plays. The plug-in and Crate's own page both run exactly this, so they always play the same notes.
// It stands alone: no JUCE and no standard library, so it also builds for the browser.
#pragma once
namespace perf
{
constexpr int MaxP = 8, Slots = 13, Steps = 32, Ending = 12, MaxBeats = 128, Packs = 10; constexpr int KeyLow = 24;      // the twelve phrases sit on C0 to B0. Chords start above them
inline float clampf (float v, float a, float b) { return v < a ? a : v > b ? b : v; } inline int clampi (int v, int a, int b) { return v < a ? a : v > b ? b : v; } inline float absf (float v) { return v < 0 ? -v : v; }
inline int mod (int a, int n) { a %= n; return a < 0 ? a + n : a; } inline double floord (double x) { const long long i = (long long) x; return (double) (x < (double) i ? i - 1 : i); }
inline int len (const char* s) { int n = 0; while (s[n]) ++n; return n; } inline void copy (char* d, const char* s, int n) { int i = 0; for (; i < n - 1 && s[i]; ++i) d[i] = s[i]; for (; i < n; ++i) d[i] = 0; } inline bool same (const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
template <class T> using A = T[];
struct Rand { unsigned s = 1; unsigned next() { s += 0x6D2B79F5u; unsigned t = (s ^ (s >> 15)) * (1u | s); t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t; return t ^ (t >> 14); } float f() { return (float) (next() >> 8) / 16777216.0f; } int n (int k) { return k < 2 ? 0 : (int) (next() % (unsigned) k); } };

enum Role { Bass, Low, Mid, High, Perc }; enum Art { Auto, Short, Long, Special }; constexpr int Whole = 9;
// one box in a phrase. tone: which note of the chord, counted from the one this player already has, or the whole chord. off: steps of the scale away from it
struct Cell { unsigned char on = 0; signed char tone = 0, off = 0; unsigned char acc = 4, art = Auto; };          // on: 0 silent, 1 a note, 2 the last note carries on
struct Phrase { char name[20] = {}; unsigned char cat = 0, n = 16, triplet = 0, mine = 0; signed char ramp = 0; Cell c[MaxP][Steps]; };      // ramp: gets louder or quieter as it goes, -4 to 4
struct Player { char name[20] = {}, id[72] = {}, brief[72] = {}, odd[72] = {}; int mid = 60, seat = 0, role = Mid, perc = 0, oct = 0; float level = 0.8f, pan = 0; bool mute = false, solo = false; };      // brief: for short notes. odd: the special one. mid: the middle of its range
enum Voicing { Smart, Close, Wide, Unison, Octaves, NumVoicings };
struct State
{
    int pack = 0, slot = 0, players = 0, voicing = Smart, speed = 1, key = 9; bool major = false, latch = false, again = true, ending = true, split = false;      // again: a new chord starts the phrase over. split: one track for each player when it leaves here
    float dyn = 0.7f, tight = 0.5f, weight = 0.5f, height = 0.5f, accent = 0.6f, human = 0.25f, swing = 0; Player p[MaxP]; Phrase ph[Slots]; char title[24] = {};
};
struct Chord { int root = 0, n = 0; int iv[7] = {}; bool operator== (const Chord& o) const { if (root != o.root || n != o.n) return false; for (int i = 0; i < n; ++i) if (iv[i] != o.iv[i]) return false; return true; } };
struct Beat { Chord c; signed char slot = -1; unsigned char dyn = 180; };      // one beat of the strip. slot -1: silence. 12: the ending

// ---- phrases, as text. One line for each kind of player: bass, low, middle, high, drums
// 0-7 a note of the chord, A-H the same but hard, a-h soft. X the whole chord, Y hard. - holds. . rests. n o p q r s t u v w: -3 -2 -1 +1 +2 +3 +4 +5 +6 +7 steps of the scale
struct Lib { const char* name; int cat; int n; bool trip; int art; int ramp; const char* l[5]; };
static const char* const kCat[] = { "Drive", "Pulse", "Groove", "Stabs", "Runs", "Swells", "Long", "Endings" }; constexpr int Cats = 8;
static const Lib kLib[] = {
    { "Engine room", 0, 16, false, Short, 0, { "A.a.0.a.A.a.0.a.", "AaaaAaaaAaaaAaaa", "a0a0Aaa0a0a0Aaa0", "A...a...A...a.a.", "0...1...0...1.1." } },
    { "Three three two", 0, 16, false, Short, 0, { "A..A..A.A..A..A.", "AaaAaaAaAaaAaaAa", "AaaAaaAaAaaAaaAa", "A..A..A.A..A..A.", "0..0..1.0..0..1." } },
    { "Gallop", 0, 16, false, Short, 0, { "A.aaA.aaA.aaA.aa", "A.aaA.aaA.aaA.aa", "A.aaA.aaA.aaA.aa", "A...A...A...A.aa", "0.110.110.110.11" } },
    { "Climb", 0, 16, false, Short, 0, { "A...a...A...a...", "0a0a1a1a2a2a1a1a", "0a1a2a1a0a1a2a1a", "A...B...C...B...", "0.......1......." } },
    { "Ostinato", 0, 16, false, Short, 0, { "A-------A-------", "A.0.a.0.A.0.a.0.", "a0b0c0b0a0b0c0b0", "0010201000102010", "................" } },
    { "Minor turn", 0, 16, false, Short, 0, { "A-------A---A---", "AaqaAaqaAaraAaqa", "AaqaAaqaAaraAaqa", "A..qA..qA..rA..q", "0.......0...1..." } },
    { "Triplet march", 0, 12, true, Short, 0, { "A..a..A..a..", "AaaAaaAaaAaa", "AaaAaaAaaAaa", "A..A..A..A.a", "0..1..0..111" } },
    { "Chase", 0, 32, false, Short, 0, { "A.a.A.a.A.a.A.a.A.a.A.a.A.a.AAAA", "AaaaAaaaAaaaAaaaAaaaAaaaAaaaAAAA", "a1a1a1a1b1b1b1b1c1c1c1c1b1b1BBBB", "A-------B-------C-------B---A.A.", "0...1...0...1...0...1...0.1.1111" } },
    { "Undertow", 0, 16, false, Short, 0, { "A--A--A---A--A--", "A..aA..aA.a.A..a", "..a...a...a...a.", "................", "0..0..0...0..1.." } },
    { "Machine", 0, 16, false, Short, 0, { "AAAAAAAAAAAAAAAA", "AaAaAaAaAaAaAaAa", "aAaAaAaAaAaAaAaA", "A.......A.......", "0.0.0.0.0.0.0.0." } },

    { "Eighths", 1, 16, false, Short, 0, { "0.0.0.0.0.0.0.0.", "0.0.0.0.0.0.0.0.", "0.0.0.0.0.0.0.0.", "0.0.0.0.0.0.0.0.", "................" } },
    { "Off beats", 1, 16, false, Short, 0, { "A...A...A...A...", "..0...0...0...0.", "..0...0...0...0.", "..0...0...0...0.", "0...0...0...0..." } },
    { "Heartbeat", 1, 16, false, Short, 0, { "A..a............", "A..a............", "................", "................", "0..1............" } },
    { "Sixteenths, soft", 1, 16, false, Short, 0, { "a...a...a...a...", "aaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaa", "................", "................" } },
    { "Waltz", 1, 12, false, Short, 0, { "A...........", "....0...0...", "....0...0...", "....0...0...", "0..........." } },
    { "Breathing", 1, 16, false, Long, 0, { "a-------a-------", "0---a---0---a---", "0---a---0---a---", "................", "................" } },

    { "Two and four", 2, 16, false, Short, 0, { "A..a..A...a.A...", "....A.......A...", "....A.......A...", "....A.......A...", "0..1..0...1.0..." } },
    { "Shuffle", 2, 12, true, Short, 0, { "A..a.aA..a.a", "..a..A..a..A", "..a..A..a..A", "..a..A..a..A", "0..1.10..1.1" } },
    { "Uptown", 2, 16, false, Short, 0, { "A..A..a.A.a...A.", "A..A......A.A...", "A..A......A.A...", "A..A......A.B.A.", "0...1..0..0.1..." } },
    { "Conversation", 2, 32, false, Short, 0, { "A..a..A.........A..a..A.........", "........A.a.A...........A-----..", "........A.a.A...........A-----..", "........B.b.C.......C.B.A-----..", "0..1..0...1.0...0..1..0...1.1.1." } },
    { "Strut", 2, 16, false, Short, 0, { "A.a...A.a.a...a.", "..A.a....A.a....", "..A.a....A.a....", "..A.a....A.a....", "0...1...0..01..." } },
    { "Latin", 2, 16, false, Short, 0, { "A..A..A.A..A..A.", "A..a.a..A.a..a..", "A..a.a..A.a..a..", "B..b.b..C.c..b..", "0.110.110.110.11" } },
    { "Half time", 2, 16, false, Short, 0, { "A.......a..a....", "........A.......", "........A.......", "........A.......", "0.......1..0...." } },

    { "Hits", 3, 16, false, Short, 0, { "A.......A.......", "A.......A.......", "A.......A.......", "A.......A.......", "0.......1......." } },
    { "Double hit", 3, 16, false, Short, 0, { "A.A.............", "A.A.............", "A.A.............", "A.A.............", "0.1............." } },
    { "Pushes", 3, 16, false, Short, 0, { "A-----A-------A-", "A-----A-------A-", "A-----A-------A-", "A-----A-------A-", "0.....0.......1." } },
    { "Stab and hold", 3, 16, false, Auto, 0, { "A.A---------....", "A.A---------....", "A.A---------....", "A.A---------....", "0.1............." } },
    { "Jab", 3, 16, false, Short, 0, { "A..A....A...A...", "A..A........A...", "A..A........A...", "B..B........C...", "0..0....1...0..." } },
    { "Falling answers", 3, 16, false, Short, 0, { "A.......A.......", "....A.......A...", "..A.......A.....", "A.......A.......", "0...1...0...1..." } },
    { "Braam", 3, 32, false, Long, 0, { "A-----------------------........", "A-----------------------........", "A-----------------------........", "................................", "0..............................." } },

    { "Run up", 4, 16, false, Short, 3, { "A-------........", "A.......0.0.0.0.", "0qrstuvw0qrstuvw", "0qrstuvw1qrstuvw", "................" } },
    { "Run down", 4, 16, false, Short, -2, { "A...............", "A...............", "wvutsrq0wvutsrq0", "wvutsrq0wvutsrq0", "0..............." } },
    { "Into the next bar", 4, 16, false, Short, 3, { "A-----------....", "A...a...a...a...", "A...a...0qrstuvw", "A...a...0qrstuvw", "0.......1.1.1111" } },
    { "Spiral", 4, 16, false, Short, 0, { "A-------A-------", "A...a...A...a...", "0qr0qr0q0qr0qr0q", "2rq2rq2r2rq2rq2r", "................" } },
    { "Arpeggio", 4, 16, false, Short, 0, { "A-------a-------", "A-------a-------", "0123432101234321", "0123432101234321", "................" } },
    { "Wide arpeggio", 4, 16, false, Short, 0, { "A-------a-------", "0...2...1...2...", "0.1.2.3.4.3.2.1.", "..2.3.4.5.4.3.2.", "................" } },
    { "Flourish", 4, 16, false, Short, 2, { "A---------------", "A---------------", "..........0qrstu", "..........0qrstu", "............1.11" } },

    { "Slow swell", 5, 32, false, Special, 4, { "0-------------------------------", "0-------0-------0-------0-------", "0-------0-------0-------0-------", "0-------0-------0-------0-------", "................................" } },
    { "Build", 5, 32, false, Short, 4, { "0...0...0...0...0.0.0.0.0.0.0.0.", "0.0.0.0.0.0.0.0.0000000000000000", "0.0.0.0.0.0.0.0.0000000000000000", "0...0...0...0...0.0.0.0.00000000", "0.......0...0...0.0.0.0.11111111" } },
    { "Away", 5, 32, false, Auto, -4, { "A-------0-------0-------0-------", "A-------0-------0-------0-------", "A---0---0---0---0---0---0---0---", "A---0---0---0---0---0---0---0---", "0..............................." } },
    { "Tremble", 5, 16, false, Special, 2, { "0---------------", "0---------------", "0---------------", "0---------------", "................" } },
    { "Rolling in", 5, 16, false, Short, 4, { "0...............", "0000000000000000", "0000000000000000", "................", "1111111111111111" } },

    { "Chords", 6, 16, false, Long, 0, { "0---------------", "0---------------", "0---------------", "0---------------", "................" } },
    { "Half bars", 6, 16, false, Long, 0, { "0-------0-------", "0-------0-------", "0-------0-------", "0-------0-------", "................" } },
    { "Chorale", 6, 16, false, Long, 0, { "0---0---0---0---", "0---1---0---1---", "0---0---1---0---", "0---1---2---1---", "................" } },
    { "Moving middle", 6, 16, false, Long, 0, { "0---------------", "0---------------", "0---q---r---q---", "0---------------", "................" } },
    { "Sighs", 6, 16, false, Long, 0, { "0---------------", "0---------------", "q---0---q---0---", "r---q---r---q---", "................" } },
    { "Anthem", 6, 16, false, Auto, 0, { "A-------A-------", "A---A---A---A---", "A-----A-A-------", "A-----B-C---B---", "0.......1......." } },

    { "Short stop", 7, 16, false, Short, 0, { "D...............", "A...............", "A...............", "A...............", "0..............." } },
    { "Held and gone", 7, 16, false, Long, -3, { "A-------........", "A-------........", "A-------........", "A-------........", "0..............." } },
    { "Fall off", 7, 16, false, Short, -4, { "A...............", "Aponoponop......", "0pon............", "0pon............", "0..............." } },
    { "Three steps", 7, 16, false, Short, 0, { "A..A..A---......", "A..A..A---......", "A..B..C---......", "A..B..C---......", "0..0..1........." } },
    { "Let it ring", 7, 16, false, Auto, -1, { "A---------------", "A---------------", "A---------------", "B---------------", "0..............." } } };
constexpr int LibN = (int) (sizeof (kLib) / sizeof (kLib[0]));

struct Def { const char *name, *id, *brief, *odd; int mid, seat, role, perc; float level, pan; };
struct Pack { const char* name; const char* about; int n; Def p[MaxP]; const char* ph[Slots]; };
static const Pack kPacks[Packs] = {
    { "Driving Strings", "Five string sections that dig in", 5, { { "Violins 1", "str", "strs", "str~Tremolo", 74, 2, High, 0, 0.8f, -0.45f }, { "Violins 2", "str", "strs", "str~Tremolo", 68, 1, Mid, 0, 0.75f, -0.2f }, { "Violas", "str", "strs", "str~Tremolo", 60, 0, Mid, 0, 0.75f, 0.1f }, { "Cellos", "str", "strs", "str~Tremolo", 48, 0, Low, 0, 0.85f, 0.3f }, { "Basses", "str", "strs~Dark cellos", "str~Tremolo", 36, 0, Bass, 0, 0.8f, 0.45f } },
      { "Engine room", "Three three two", "Gallop", "Climb", "Ostinato", "Chase", "Off beats", "Run up", "Hits", "Build", "Slow swell", "Chords", "Short stop" } },
    { "Brass Section", "Trumpets to tuba, for fanfares and weight", 5, { { "Trumpets", "brass", "", "brass~Muted stabs", 70, 2, High, 0, 0.75f, 0.2f }, { "Horns 1", "horn", "", "horn~Muted", 62, 1, Mid, 0, 0.75f, -0.35f }, { "Horns 2", "horn", "", "horn~Muted", 56, 0, Mid, 0, 0.7f, -0.2f }, { "Trombones", "brass", "", "brass~Braams", 48, 2, Low, 0, 0.75f, 0.35f }, { "Tuba", "brass", "", "brass~Braams", 36, 0, Bass, 0, 0.8f, 0.1f } },
      { "Anthem", "Hits", "Three three two", "Pushes", "Stab and hold", "Braam", "Triplet march", "Run up", "Double hit", "Half bars", "Slow swell", "Chords", "Three steps" } },
    { "Session Band", "A tight horn section with a rhythm section", 6, { { "Trumpet 1", "brass", "", "brass~Muted stabs", 72, 2, High, 0, 0.7f, -0.25f }, { "Trumpet 2", "brass", "", "brass~Muted stabs", 66, 1, Mid, 0, 0.65f, 0.2f }, { "Tenor", "horn~Close", "", "horn~Muted", 60, 0, Mid, 0, 0.7f, 0.05f }, { "Low horn", "bsn~Warm", "", "bsn~Clockwork toy", 48, 0, Low, 0, 0.7f, 0.3f }, { "Bass", "bass~Upright-ish", "", "bass~Pluck bass", 36, 0, Bass, 0, 0.75f, 0 }, { "Drums", "kit~Tight", "", "kit~Dusty", 60, 0, Perc, 2, 0.5f, 0 } },
      { "Uptown", "Two and four", "Strut", "Conversation", "Latin", "Shuffle", "Jab", "Pushes", "Double hit", "Flourish", "Half time", "Half bars", "Fall off" } },
    { "Woodwinds", "Quick, light and a little nosy", 4, { { "Flute", "flute", "flute~Plain", "flute~Breathy", 79, 2, High, 0, 0.75f, -0.3f }, { "Oboe", "oboe", "", "oboe~Snake charmer", 72, 1, Mid, 0, 1.1f, 0.2f }, { "Clarinet", "clar", "", "clar~Velvet", 62, 0, Mid, 0, 0.7f, -0.1f }, { "Bassoon", "bsn", "", "bsn~Clockwork toy", 46, 0, Low, 0, 0.75f, 0.35f } },
      { "Arpeggio", "Spiral", "Ostinato", "Eighths", "Off beats", "Falling answers", "Waltz", "Run up", "Run down", "Moving middle", "Sighs", "Chords", "Short stop" } },
    { "Full Orchestra", "Everybody, for the big moment", 8, { { "Violins", "str", "strs", "str~Tremolo", 76, 2, High, 0, 0.75f, -0.4f }, { "Violas", "str", "strs", "str~Tremolo", 62, 1, Mid, 0, 0.7f, 0.05f }, { "Horns", "horn", "", "horn~Muted", 58, 0, Mid, 0, 0.65f, -0.25f }, { "Trumpets", "brass", "", "brass~Muted stabs", 69, 1, High, 0, 0.6f, 0.25f }, { "Cellos", "str", "strs", "str~Tremolo", 48, 0, Low, 0, 0.75f, 0.3f }, { "Basses", "str", "strs~Dark cellos", "str~Tremolo", 36, 0, Bass, 0, 0.75f, 0.45f }, { "Timpani", "timp", "", "timp~Rolling storm", 43, 0, Bass, 0, 0.6f, -0.1f }, { "Drums", "taiko", "", "taiko~Trailer hits", 60, 0, Perc, 1, 0.3f, 0 } },
      { "Engine room", "Gallop", "Triplet march", "Anthem", "Climb", "Hits", "Three three two", "Into the next bar", "Build", "Rolling in", "Half bars", "Chords", "Three steps" } },
    { "Choir and Organ", "For cathedrals, and for villains", 5, { { "Sopranos", "choir", "choir~Epic", "choir~Whispered", 74, 2, High, 0, 0.75f, -0.3f }, { "Altos", "choir~Oh", "choir~Epic", "choir~Whispered", 66, 1, Mid, 0, 0.7f, 0.2f }, { "Tenors", "choir~Oh", "choir~Epic", "choir~Whispered", 58, 0, Mid, 0, 0.7f, -0.1f }, { "Basses", "choir~Ooh", "choir~Epic", "choir~Hum", 46, 0, Low, 0, 0.75f, 0.35f }, { "Organ", "organ~Principal", "", "organ~Full organ", 38, 0, Bass, 0, 0.6f, 0 } },
      { "Chorale", "Chords", "Half bars", "Sighs", "Moving middle", "Eighths", "Three three two", "Hits", "Breathing", "Slow swell", "Away", "Anthem", "Held and gone" } },
    { "War Drums", "Drums first, notes second", 5, { { "Big drums", "taiko~Trailer hits", "", "taiko~War room", 60, 0, Perc, 1, 0.2f, 0 }, { "Hand drums", "taiko~Hand drum", "", "taiko~Tight", 60, 0, Perc, 1, 0.34f, -0.4f }, { "Timpani", "timp~Hard sticks", "", "timp~Rolling storm", 43, 0, Bass, 0, 0.7f, 0.2f }, { "Low brass", "brass~Braams", "", "brass~Braams", 40, 0, Low, 0, 0.22f, 0.1f }, { "Low strings", "str", "strs~Dark cellos", "str~Tremolo", 48, 0, Low, 0, 0.6f, -0.2f } },
      { "Gallop", "Three three two", "Engine room", "Undertow", "Triplet march", "Machine", "Heartbeat", "Latin", "Braam", "Build", "Rolling in", "Half time", "Three steps" } },
    { "Plucked", "Harp, pizzicato, mallets and keys", 5, { { "Music box", "bell~Music box", "", "bell~Ice", 84, 2, High, 0, 0.5f, 0.35f }, { "Harp", "harp", "", "harp~Underwater", 67, 0, Mid, 0, 0.75f, -0.3f }, { "Marimba", "bell~Marimba", "", "bell~Still vibes", 60, 1, Mid, 0, 0.6f, 0.15f }, { "Pizzicato", "pizz", "", "pizz~Snappy", 55, 0, Low, 0, 0.75f, 0.1f }, { "Pizz basses", "pizz~Double basses", "", "pizz~Snappy", 40, 0, Bass, 0, 0.8f, 0.3f } },
      { "Arpeggio", "Wide arpeggio", "Ostinato", "Spiral", "Off beats", "Falling answers", "Waltz", "Latin", "Eighths", "Run up", "Run down", "Half bars", "Short stop" } },
    { "Hybrid Score", "Strings and brass wired to synths", 7, { { "Spiccato", "strs", "strs", "str~Tremolo", 66, 0, Mid, 0, 0.75f, -0.3f }, { "Pulse", "pluck~Rubber", "", "pluck~8-bit", 60, 1, Mid, 0, 0.5f, 0.3f }, { "Supersaw", "saw~Supersaw", "", "saw~Hoover", 70, 2, High, 0, 0.35f, 0 }, { "Braams", "brass~Braams", "", "brass~Muted stabs", 43, 0, Low, 0, 0.2f, 0.1f }, { "Sub", "sub~Warm sub", "", "sub~Pulsing", 33, 0, Bass, 0, 0.35f, 0 }, { "Piano", "piano~Film underscore", "", "piano~Ghost piano", 72, 2, High, 0, 0.5f, 0.2f }, { "Drums", "taiko~Trailer hits", "", "taiko~War room", 60, 0, Perc, 1, 0.28f, 0 } },
      { "Engine room", "Machine", "Undertow", "Three three two", "Minor turn", "Half time", "Braam", "Hits", "Chase", "Build", "Slow swell", "Chords", "Three steps" } },
    { "Night Strings", "Small, close and quiet", 5, { { "Solo violin", "str~Solo violin", "", "str~Near the bridge", 76, 2, High, 0, 0.6f, -0.2f }, { "Strings", "str~Silk", "str~Silk", "str~Slow swell", 64, 1, Mid, 0, 0.7f, 0.15f }, { "Felt piano", "piano~Soft felt", "", "piano~Ghost piano", 60, 0, Mid, 0, 0.65f, 0 }, { "Cellos", "str~Silk", "str~Silk", "str~Horror tremolo", 48, 0, Low, 0, 0.7f, 0.3f }, { "Pad", "pad~Night sky", "", "pad~Dark drone", 41, 0, Bass, 0, 0.45f, 0 } },
      { "Breathing", "Arpeggio", "Sighs", "Moving middle", "Chorale", "Wide arpeggio", "Ostinato", "Heartbeat", "Half bars", "Tremble", "Away", "Chords", "Let it ring" } } };
inline int libNamed (const char* n) { for (int i = 0; i < LibN; ++i) if (same (kLib[i].name, n)) return i; return 0; }

// turns a line of the library into boxes for whoever is playing
inline void fillPhrase (Phrase& o, const Lib& l, const Player* p, int players)
{
    o = Phrase(); copy (o.name, l.name, sizeof (o.name)); o.cat = (unsigned char) l.cat; o.n = (unsigned char) l.n; o.triplet = l.trip; o.ramp = (signed char) l.ramp;
    for (int i = 0; i < players; ++i)
    {
        const char* s = l.l[clampi (p[i].role, 0, 4)]; const int n = len (s); bool held = false;
        for (int k = 0; k < l.n && k < Steps; ++k)
        {
            const char c = s[k % n]; auto& x = o.c[i][k]; x = Cell(); x.art = (unsigned char) l.art; if (c == '.') { held = false; continue; } if (c == '-') { x.on = held ? 2 : 0; continue; } held = true; x.on = 1;
            if (c >= '0' && c <= '9') x.tone = (signed char) (c - '0'); else if (c >= 'A' && c <= 'H') { x.tone = (signed char) (c - 'A'); x.acc = 7; } else if (c >= 'a' && c <= 'h') { x.tone = (signed char) (c - 'a'); x.acc = 2; } else if (c == 'X' || c == 'Y') { x.tone = Whole; x.acc = c == 'Y' ? 7 : 4; } else if (c >= 'n' && c <= 'w') { static const signed char o2[10] = { -3, -2, -1, 1, 2, 3, 4, 5, 6, 7 }; x.off = o2[c - 'n']; }
            if (p[i].role == Perc) x.tone = (signed char) (x.tone & 7);
        }
    }
}
inline void usePack (State& s, int k, bool sounds = true)
{
    k = clampi (k, 0, Packs - 1); const auto& P = kPacks[k]; if (sounds) { s.pack = k; s.players = P.n; copy (s.title, P.name, sizeof (s.title)); for (int i = 0; i < MaxP; ++i) { auto& q = s.p[i]; q = Player(); if (i >= P.n) continue; const auto& d = P.p[i]; copy (q.name, d.name, sizeof (q.name)); copy (q.id, d.id, sizeof (q.id)); copy (q.brief, d.brief, sizeof (q.brief)); copy (q.odd, d.odd, sizeof (q.odd)); q.mid = d.mid; q.seat = d.seat; q.role = d.role; q.perc = d.perc; q.level = d.level; q.pan = d.pan; } }
    for (int i = 0; i < Slots; ++i) fillPhrase (s.ph[i], kLib[libNamed (P.ph[i])], s.p, s.players); if (s.slot >= Ending) s.slot = 0;
}

// ---- harmony ---------------------------------------------------------------------------------------------------------
inline bool inScale (const State& s, int note) { static const int M[7] = { 0, 2, 4, 5, 7, 9, 11 }, m[7] = { 0, 2, 3, 5, 7, 8, 10 }; const int k = mod (note - s.key, 12); for (int i = 0; i < 7; ++i) if ((s.major ? M : m)[i] == k) return true; return false; }
inline Chord triad (const State& s, int root)
{
    Chord c; c.root = mod (root, 12); c.n = 3; const bool t3 = inScale (s, root + 3), t4 = inScale (s, root + 4), t7 = inScale (s, root + 7), t6 = inScale (s, root + 6); c.iv[0] = 0; c.iv[1] = ! inScale (s, root) ? 4 : t3 && ! t4 ? 3 : 4; c.iv[2] = inScale (s, root) && ! t7 && t6 ? 6 : 7; return c;
}
// what you're holding, as a chord. One key gives the chord that fits the key. Three or more are taken as they are, and turned the right way up
inline bool chordOf (const State& s, const bool* held, Chord& c)
{
    int lo = -1, n = 0; bool pc[12] = {}; for (int i = KeyLow + 12; i < 128; ++i) if (held[i]) { if (lo < 0) lo = i; ++n; pc[i % 12] = true; } if (lo < 0) return false; int k = 0; for (bool b : pc) k += b; if (k < 3) { if (k == 2) { for (int i = 0; i < 12; ++i) if (pc[i] && i != lo % 12) { const int d = mod (i - lo, 12); if (d == 3 || d == 4) { c = triad (s, lo); c.iv[1] = d; if (c.iv[2] == 6 && d == 4) c.iv[2] = 7; return true; } if (d == 8 || d == 9) { c = triad (s, i); c.iv[1] = d == 9 ? 3 : 4; c.iv[2] = 7; return true; } } } c = triad (s, lo); return true; }
    int best = -99, r = lo % 12; for (int q = 0; q < 12; ++q) { if (! pc[q]) continue; auto h = [&] (int d) { return pc[mod (q + d, 12)]; }; const int v = (h (7) ? 6 : h (6) ? 2 : h (8) ? 1 : 0) + (h (4) || h (3) ? 5 : 0) + (h (10) || h (11) ? 1 : 0) + (q == lo % 12 ? 3 : 0) - (h (4) && h (3) ? 2 : 0) - (h (1) ? 2 : 0) - (h (5) ? 1 : 0); if (v > best) { best = v; r = q; } }
    c = Chord(); c.root = r; for (int d = 0; d < 12 && c.n < 7; ++d) if (pc[(r + d) % 12]) c.iv[c.n++] = d; return true;
}
inline int nearest (int pc, int to) { const int d = mod (pc - to + 6, 12) - 6; return to + d; }
inline int stepsAway (const State& s, int note, int by) { int n = note; const int d = by > 0 ? 1 : -1; for (int k = by * d; k > 0; --k) { int g = 0; do { n += d; } while (! inScale (s, n) && ++g < 4); } return n; }
// who takes which note of the chord: of all the ways to hand them round, the one that keeps every player closest to the middle of their range, so nobody leaps when the chord changes
inline int turnOf (const State& s, const Chord& c)
{
    int best = 1 << 20, t = 0; for (int k = 0; k < c.n; ++k) { int cost = 0; for (int i = 0; i < s.players; ++i) { const auto& p = s.p[i]; if (p.role == Bass || p.role == Perc || p.role == Low) continue; const int d = nearest (c.root + c.iv[(p.seat + k) % c.n], p.mid) - p.mid; cost += d * d; } if (cost < best) { best = cost; t = k; } } return t;
}
// the note one player plays. Everyone keeps to their own part of the keyboard and takes the nearest note there, so the parts move as little as they can
inline int noteFor (const State& s, const Player& p, const Chord& c, int tone, int off)
{
    int mid = p.mid, seat = p.seat; if (s.voicing == Close && p.role != Bass) mid = 62 + (p.mid - 62) / 4; else if (s.voicing == Wide) mid = p.mid + (p.mid > 60 ? 7 : p.mid < 50 && p.mid > 40 ? -5 : 0); else if (s.voicing == Unison) { mid = p.role == Bass ? 36 : 60; seat = 0; } else if (s.voicing == Octaves) seat = 0;
    if (p.role == Bass || (p.role == Low && s.voicing != Smart && s.voicing != Wide)) seat = 0; else if (p.role != Low && p.role != Bass && tone != Whole && s.voicing < Unison) seat += turnOf (s, c); const int k = seat + tone, n = c.n > 0 ? c.n : 1; int first = nearest (c.root + c.iv[seat % n], mid), v = first; for (int i = seat + 1; i <= k; ++i) { const int pc = c.root + c.iv[i % n]; int x = nearest (pc, v + 6); while (x <= v) x += 12; while (x - 12 > v) x -= 12; v = x; } if (off != 0) v = stepsAway (s, v, off); v += 12 * p.oct; while (v > 103) v -= 12; while (v < 24) v += 12; return v;
}
inline int drumNote (const Player& p, int d) { static const int kit[] = { 36, 38, 42, 46, 39, 37, 45, 56, 49, 70 }; return p.perc == 2 ? kit[clampi (d, 0, 9)] : 36 + clampi (d, 0, 9) * 6; }
// how loud each player is: its fader, who's muted, and the Weight and Height dials
inline float gainOf (const State& s, int i) { bool any = false; for (int k = 0; k < s.players; ++k) any = any || s.p[k].solo; const auto& p = s.p[i]; if (i >= s.players || p.mute || (any && ! p.solo)) return 0; const float x = p.role == Bass || p.role == Perc ? s.weight : p.role == High ? s.height : p.role == Low ? 0.25f + s.weight * 0.5f : 0.5f; return p.level * (x < 0.5f ? 0.15f + 1.7f * x : 1 + (x - 0.5f) * 1.1f) * (0.45f + 0.55f * s.dyn) * 1.2f; }

struct Sink { virtual void note (int player, const char* id, int pitch, double at, float beats, float vel) = 0; virtual void cut (int player, double at) = 0; };      // at: in beats, from the start of the piece of time asked for

class Engine
{
public:
    State s; Chord chord; bool have = false, playing = false; int slotNow = 0, ending = 0; double origin = 0, pos = 0; Beat strip[MaxBeats]; int stripN = 0; bool recording = false, waiting = false; int recAt = 0; float lit[MaxP] = {}; double litAt[MaxP] = {}; unsigned seed = 7;
    void allOff (Sink& o, double at = 0) { for (int i = 0; i < MaxP; ++i) { o.cut (i, at); ring[i].on = false; } }
    // true when the note was one of the twelve keys that choose a phrase
    bool chooses (int note) const { return note >= KeyLow && note < KeyLow + 12; }
    void choose (int k) { s.slot = clampi (k, 0, Slots - 1); if (s.slot != Ending) slotNow = s.slot; else slotNow = Ending; }
    void play (const Chord& c, double at, Sink& o)
    {
        const bool fresh = ! have || ending > 0, moved = ! (c == chord); chord = c; have = true; ending = 0; if (fresh) { for (int i = 0; i < MaxP; ++i) if (ring[i].on) { o.cut (i, at - pos); ring[i].on = false; } } if (fresh || s.again) { if (! clock) origin = at; else origin = floord (at * 4 + 0.35) / 4; if (! fresh) for (int i = 0; i < MaxP; ++i) if (ring[i].on && ring[i].end - at > 0.1) { o.cut (i, at - pos); ring[i].on = false; } lastK = -1; playing = true; return; }
        playing = true; if (! moved) return;
        // notes that are ringing move to the new chord
        for (int i = 0; i < s.players; ++i) { auto& r = ring[i]; if (! r.on || r.end - at < 0.2 || s.p[i].role == Perc) continue; o.cut (i, at - pos); sound (i, r.c, at, r.end - at, r.vel, o); }
    }
    void release (double at, Sink& o) { if (! have || s.latch) return; have = false; for (int i = 0; i < MaxP; ++i) if (ring[i].on) { o.cut (i, at - pos); ring[i].on = false; } if (s.ending && playing) { ending = 1; origin = floord (at * 4 + 0.999) / 4; lastK = -1; } else playing = false; }
    void stop (Sink& o) { have = false; playing = false; ending = 0; allOff (o); }
    void jump (double to) { pos = to; lastK = -1; if (clock) origin = floord (to / 4) * 4; for (auto& r : ring) r.on = false; }      // the song moved
    bool clock = false;                    // the DAW is counting, so phrases start on its beats
    void tick (double a, double b, Sink& o)
    {
        pos = a; if (recording && have) { const int i = (int) floord (a - recFrom + 1e-6); if (i >= 0 && i < MaxBeats) { if (i >= stripN) { for (int k = stripN; k < i; ++k) strip[k] = k > 0 ? strip[k - 1] : Beat(); stripN = i + 1; } strip[i].c = chord; strip[i].slot = (signed char) slotNow; strip[i].dyn = (unsigned char) (s.dyn * 255); recAt = i; } }
        if (! playing) { pos = b; return; } const auto& q = s.ph[ending ? Ending : slotNow]; const double L = cell (q); int k = (int) floord ((a - origin) / L - 1e-6) + 1; if (k < 0) k = 0;
        for (; origin + k * L < b - 1e-9; ++k) { if (k <= lastK) continue; lastK = k; if (ending && k >= q.n) { playing = false; ending = 0; break; } step (q, k, origin + k * L, o); } pos = b;
    }
    void startRecording (double at) { recording = true; recFrom = floord (at + 0.5); stripN = 0; recAt = 0; }
    // writes the strip, or the chords given, out as notes. The same rules as live playing
    void write (const Beat* B, int beats, Sink& o)
    {
        Engine e; e.s = s; e.clock = true; e.seed = 11; e.s.latch = false; struct Shift : Sink { Sink* o; Engine* e; void note (int p, const char* id, int n, double at, float l, float v) override { o->note (p, id, n, at + e->pos, l, v); } void cut (int p, double at) override { o->cut (p, at + e->pos); } } h; h.o = &o; h.e = &e; int was = -1;
        for (int i = 0; i < beats; ++i) { const auto& b = B[i]; e.s.dyn = (float) b.dyn / 255; if (b.slot < 0 || b.c.n == 0) { if (e.have) { const bool end = e.s.ending; e.s.ending = end && was >= 0; e.pos = i; e.release (i, h); e.s.ending = end; } } else { if (b.slot == Ending) e.slotNow = Ending; else e.slotNow = b.slot; e.pos = i; if (! e.have || ! (b.c == e.chord)) e.play (b.c, i, h); } was = b.slot; for (int k = 0; k < 4; ++k) e.tick (i + k * 0.25, i + (k + 1) * 0.25, h); }
    }
    double recFrom = 0; double phraseAt() const { if (! playing) return -1; const auto& q = s.ph[ending ? Ending : slotNow]; const double x = (pos - origin) / cell (q); return x < 0 ? 0 : x - floord (x / q.n) * q.n; }
private:
    double cell (const Phrase& q) const { return (q.triplet ? 1.0 / 3 : 0.25) * (s.speed == 0 ? 2 : s.speed == 2 ? 0.5 : 1); }
    struct Ring { bool on = false; double end = 0; Cell c; float vel = 0; } ring[MaxP]; int lastK = -1;
    void step (const Phrase& q, int k, double at, Sink& o)
    {
        const double L = cell (q); const int i = k % q.n; if (! q.triplet && (k & 1)) at += s.swing * L * 0.66; Rand r; r.s = seed * 7919u + (unsigned) k * 104729u;
        for (int p = 0; p < s.players; ++p)
        {
            const auto& c = q.c[p][i]; if (c.on != 1) continue; int l = 1; while (i + l < q.n && q.c[p][i + l].on == 2) ++l; if (i + l == q.n && ! ending) for (int w = 0; w < i && q.c[p][w].on == 2; ++w) ++l; const float ac = (float) c.acc / 7, flat = 0.72f; float v = flat + ((0.38f + 0.62f * ac) - flat) * (0.25f + 1.25f * s.accent); v *= 1 + (float) q.ramp * 0.2f * ((float) i / (float) q.n - (q.ramp > 0 ? 1.0f : 0.0f)); v *= 0.42f + 0.58f * s.dyn; v *= 1 - s.human * 0.3f * r.f(); const double late = s.human * 0.03 * r.f() * (p == 0 ? 0.5 : 1);
            const double whole = l * L, beats = l == 1 ? whole * (0.35 + 0.9 * (1 - s.tight)) : whole * (c.art == Short ? 0.45 + 0.5 * (1 - s.tight) : 0.99 - 0.25 * (s.tight > 0.5f ? s.tight - 0.5f : 0)); sound (p, c, at + late, beats, clampf (v, 0.05f, 1), o);
        }
    }
    void sound (int p, const Cell& c, double at, double beats, float v, Sink& o)
    {
        const auto& q = s.p[p]; const char* id = q.id; const bool brief = c.art == Short || (c.art == Auto && beats < 0.4); if (c.art == Special && q.odd[0]) id = q.odd; else if (brief && q.brief[0]) id = q.brief; ring[p] = { true, at + beats, c, v }; lit[p] = v; litAt[p] = at;
        if (q.role == Perc) { o.note (p, id, drumNote (q, c.tone), at - pos, (float) beats, v); return; } if (c.tone == Whole) { for (int k = 0; k < chord.n && k < 5; ++k) { Player w = q; w.seat = 0; o.note (p, id, noteFor (s, w, chord, k, 0), at - pos, (float) beats, v); } return; } o.note (p, id, noteFor (s, q, chord, c.tone, c.off), at - pos, (float) beats, v);
    }
};

// ---- saving, as plain text. Only what you changed is kept for the phrases --------------------------------------------------
struct Text { char* b; int n = 0, cap; void put (char c) { if (n < cap - 1) b[n++] = c; } void str (const char* s) { while (*s) { if (*s != ';' && *s != '\n') put (*s); ++s; } put (';'); } void num (int v) { char t[12]; int k = 0; if (v < 0) { put ('-'); v = -v; } do { t[k++] = (char) ('0' + v % 10); v /= 10; } while (v); while (k) put (t[--k]); put (';'); } void real (float f) { num ((int) (f * 1000 + (f < 0 ? -0.5f : 0.5f))); } };
inline int save (const Engine& e, char* to, int cap)
{
    Text t { to, 0, cap }; const auto& s = e.s; t.str ("P1"); for (int v : A<int const> { s.pack, s.slot, s.players, s.voicing, s.speed, (int) s.latch, (int) s.again, (int) s.ending, (int) s.split }) t.num (v); for (float f : A<float const> { s.dyn, s.tight, s.weight, s.height, s.accent, s.human, s.swing }) t.real (f); t.str (s.title);
    for (int i = 0; i < s.players; ++i) { const auto& p = s.p[i]; t.str (p.name); t.str (p.id); t.str (p.brief); t.str (p.odd); for (int v : A<int const> { p.mid, p.seat, p.role, p.perc, p.oct, (int) p.mute, (int) p.solo }) t.num (v); t.real (p.level); t.real (p.pan); }
    for (int k = 0; k < Slots; ++k) { const auto& q = s.ph[k]; t.num (q.mine); t.str (q.name); if (! q.mine) continue; for (int v : A<int const> { (int) q.cat, (int) q.n, (int) q.triplet, (int) q.ramp }) t.num (v); for (int p = 0; p < s.players; ++p) { for (int i = 0; i < q.n; ++i) { const auto& c = q.c[p][i]; t.put ((char) ('0' + c.on)); if (c.on == 1) { t.put ((char) ('a' + c.tone)); t.put ((char) ('k' + c.off)); t.put ((char) ('0' + c.acc)); t.put ((char) ('0' + c.art)); } } t.put (';'); } }
    t.num (e.stripN); for (int i = 0; i < e.stripN; ++i) { const auto& b = e.strip[i]; t.num (b.slot); t.num (b.dyn); t.num (b.c.root); int m = 0; for (int k = 0; k < b.c.n; ++k) m |= 1 << b.c.iv[k]; t.num (m); } t.b[t.n] = 0; return t.n;
}
inline bool load (Engine& e, const char* b)
{
    const char* p = b; auto str = [&] (char* d, int n) { int k = 0; while (*p && *p != ';') { if (k < n - 1) d[k++] = *p; ++p; } for (; k < n; ++k) d[k] = 0; if (*p) ++p; }; auto num = [&] { int v = 0; bool neg = false; while (*p && *p != ';') { if (*p == '-') neg = true; else if (*p >= '0' && *p <= '9' && v < 100000000) v = v * 10 + *p - '0'; ++p; } if (*p) ++p; return neg ? -v : v; }; auto real = [&] { return (float) num() / 1000; }; char t[8]; str (t, 8); if (! same (t, "P1")) return false;
    State s; s.key = e.s.key; s.major = e.s.major; const int pack = clampi (num(), 0, Packs - 1); usePack (s, pack); s.slot = clampi (num(), 0, Slots - 1); s.players = clampi (num(), 1, MaxP); s.voicing = clampi (num(), 0, NumVoicings - 1); s.speed = clampi (num(), 0, 2); s.latch = num() != 0; s.again = num() != 0; s.ending = num() != 0; s.split = num() != 0; for (float* f : A<float* const> { &s.dyn, &s.tight, &s.weight, &s.height, &s.accent, &s.human, &s.swing }) *f = clampf (real(), 0, 1); str (s.title, sizeof (s.title));
    for (int i = 0; i < s.players; ++i) { auto& q = s.p[i]; str (q.name, sizeof (q.name)); str (q.id, sizeof (q.id)); str (q.brief, sizeof (q.brief)); str (q.odd, sizeof (q.odd)); q.mid = clampi (num(), 24, 96); q.seat = clampi (num(), 0, 4); q.role = clampi (num(), 0, 4); q.perc = clampi (num(), 0, 2); q.oct = clampi (num(), -3, 3); q.mute = num() != 0; q.solo = num() != 0; q.level = clampf (real(), 0, 1.5f); q.pan = clampf (real(), -1, 1); }
    for (int k = 0; k < Slots; ++k) { auto& q = s.ph[k]; const int mine = num(); char nm[20]; str (nm, sizeof (nm)); if (! mine) { fillPhrase (q, kLib[libNamed (nm)], s.p, s.players); continue; } q = Phrase(); q.mine = 1; copy (q.name, nm, sizeof (q.name)); q.cat = (unsigned char) clampi (num(), 0, Cats - 1); q.n = (unsigned char) clampi (num(), 1, Steps); q.triplet = num() != 0; q.ramp = (signed char) clampi (num(), -4, 4); for (int w = 0; w < s.players; ++w) { for (int i = 0; i < q.n && *p && *p != ';'; ++i) { auto& c = q.c[w][i]; c.on = (unsigned char) clampi (*p++ - '0', 0, 2); if (c.on == 1) { if (! p[0] || ! p[1] || ! p[2] || ! p[3]) return false; c.tone = (signed char) clampi (p[0] - 'a', 0, 9); c.off = (signed char) clampi (p[1] - 'k', -9, 9); c.acc = (unsigned char) clampi (p[2] - '0', 0, 7); c.art = (unsigned char) clampi (p[3] - '0', 0, 3); p += 4; } } while (*p && *p != ';') ++p; if (*p) ++p; } }
    e.stripN = clampi (num(), 0, MaxBeats); for (int i = 0; i < e.stripN; ++i) { auto& q = e.strip[i]; q.slot = (signed char) clampi (num(), -1, Slots - 1); q.dyn = (unsigned char) clampi (num(), 0, 255); q.c = Chord(); q.c.root = clampi (num(), 0, 11); const int m = num(); for (int k = 0; k < 12 && q.c.n < 7; ++k) if (m >> k & 1) q.c.iv[q.c.n++] = k; } e.s = s; e.slotNow = s.slot; return true;
}
} // namespace perf
