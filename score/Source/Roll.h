// A part written out in notes, as text: "@4;0m8M3M10M;0,4,0,96 4,2,3,80". How many bars, the chord each bar was written over, then for
// every note its start and length in sixteenths, how far above the key's own note it is, and how hard it's played.
// The notes are played exactly as written over the chords they were written for. Over any other chord, chord notes move to the nearest
// note of the new one and the rest stay in the key, so a part follows whatever you play. No allocation: safe on the audio thread.
#pragma once
namespace roll
{
constexpr int MaxBars = 8;
struct Note { float s, l; int p, v; };
struct Head { int bars = 0, n = 0; int d[MaxBars] = {}; char q[MaxBars] = {}; const char* at = nullptr; };
inline int wrap (int x, int m) { x %= m; return x < 0 ? x + m : x; }
inline int intOf (const char*& c) { bool neg = false; if (*c == '-') { neg = true; ++c; } int v = 0; while (*c >= '0' && *c <= '9') v = v * 10 + (*c++ - '0'); return neg ? -v : v; }
inline float numOf (const char*& c) { float v = (float) intOf (c), k = 0.1f; if (*c == '.') { ++c; while (*c >= '0' && *c <= '9') { v += k * (float) (*c++ - '0'); k *= 0.1f; } } return v; }
inline bool is (const char* c) { return c != nullptr && c[0] == '@'; }
inline bool head (const char* c, Head& h)
{
    if (! is (c)) return false; ++c; h.bars = intOf (c); if (h.bars < 1 || h.bars > MaxBars || *c != ';') return false; ++c; h.n = 0;
    while (*c && *c != ';') { if (*c < '0' || *c > '9') return false; const int d = intOf (c); if (! *c || *c == ';') return false; if (h.n < MaxBars) { h.d[h.n] = d; h.q[h.n++] = *c; } ++c; } if (*c == ';') ++c; h.at = c; return h.n > 0;
}
inline bool next (const char*& c, Note& n) { while (*c == ' ') ++c; if (*c < '0' || *c > '9') return false; n.s = numOf (c); if (*c++ != ',') return false; n.l = numOf (c); if (*c++ != ',') return false; n.p = intOf (c); if (*c++ != ',') return false; n.v = intOf (c); return true; }

// the key's own note nearest a part's lowest one
inline int base (int lo, int key) { return lo - 5 + wrap (key - (lo - 5), 12); }
inline bool inKey (int pc, bool maj) { return ((maj ? 0xab5 : 0x5ad) >> wrap (pc, 12)) & 1; }      // counted from the key's note
inline int triad (char q) { return q == 'm' ? 0x89 : q == 'd' ? 0x49 : 0x91; }                       // bits above the chord's root
inline int chordMask (int d, int bits) { int m = 0; for (int i = 0; i < 12; ++i) if ((bits >> i) & 1) m |= 1 << wrap (d + i, 12); return m; }
// where a note written over one chord goes over another. Everything here is counted from the key's note; now: the new chord's notes, as bits
inline int follow (int p, int wd, char wq, int nd, int now, bool low, bool maj)
{
    const int was = chordMask (wd, triad (wq)); if (wd == nd && (now & was) == was) return p; auto has = [] (int m, int x) { return (m >> wrap (x, 12)) & 1; };
    if (has (was, p)) { const int want = low && wrap (p, 12) == wrap (wd, 12) ? 1 << wrap (nd, 12) : now; for (int k = 0; k < 12; ++k) { if (has (want, p - k)) return p - k; if (has (want, p + k)) return p + k; } return p; }
    if (has (now, p)) return p; if (! inKey (p, maj)) p += maj ? 1 : -1; if (has (now, p)) return p; for (int s = -1; s <= 1; s += 2) if (has (now, p + s) && ! inKey (p + s, maj)) return p + s; return p;
}
} // namespace roll
