// PocketKit - the kinds of drum sound the map knows, and which of them suit each pad.
#pragma once
#include <cctype>
#include <string>
#include <vector>

namespace pkit
{
enum SoundType { tKick, tSnare, tClap, tHat, tOpenHat, tCymbal, tTom, tRim, tPerc, tShaker, tOther, kNumTypes };

inline const char* typeName (int t)
{
    static const char* n[kNumTypes] = { "Kick", "Snare", "Clap", "Hat", "Open hat", "Cymbal", "Tom", "Rim", "Perc", "Shaker", "Other" };
    return n[t < 0 || t >= kNumTypes ? (int) tOther : t];
}
inline unsigned typeColour (int t)
{
    static const unsigned c[kNumTypes] = { 0xffff5a4e, 0xffffa03a, 0xfff5c842, 0xff7ddc6a, 0xff3ed6b5, 0xff62d3f5, 0xff4a94ff, 0xff9b7bff, 0xffea6fcf, 0xffb9d95a, 0xff8f98ad };
    return c[t < 0 || t >= kNumTypes ? (int) tOther : t];
}
// the eight pads in order: kick, snare, clap, closed hat, open hat, tom, rim, cowbell
inline bool typeSuitsPad (int type, int pad)
{
    switch (pad)
    {
        case 0: return type == tKick;
        case 1: return type == tSnare;
        case 2: return type == tClap;
        case 3: return type == tHat;
        case 4: return type == tOpenHat || type == tCymbal;
        case 5: return type == tTom;
        case 6: return type == tRim;
        default: return type == tPerc || type == tShaker;
    }
}

// lower-case words: split at anything that isn't a letter or digit, at camelCase, and between letters and digits
inline std::vector<std::string> words (const std::string& s)
{
    std::vector<std::string> out;
    std::string w;
    auto flush = [&] { if (! w.empty()) out.push_back (w); w.clear(); };
    unsigned char prev = 0;
    for (unsigned char c : s)
    {
        if (! std::isalnum (c)) { flush(); prev = 0; continue; }
        if (prev != 0 && ((std::isupper (c) && std::islower (prev)) || (std::isdigit (c) != 0) != (std::isdigit (prev) != 0))) flush();
        w += (char) std::tolower (c);
        prev = c;
    }
    flush();
    return out;
}

// what a file or folder name says it is, or -1. 'len' (seconds) decides between open and closed when it only says "hat".
inline int typeFromName (const std::string& name, float len)
{
    const auto ws = words (name);
    auto has = [&] (std::initializer_list<const char*> exact, std::initializer_list<const char*> part) {
        for (auto& w : ws)
        {
            for (auto* e : exact) if (w == e) return true;
            for (auto* p : part) if (w.find (p) != std::string::npos) return true;
        }
        return false;
    };
    bool bassDrum = false;       // "bass drum", but not "drum & bass"
    for (size_t i = 0; i + 1 < ws.size(); ++i) bassDrum = bassDrum || (ws[i] == "bass" && ws[i + 1] == "drum");
    if (has ({ "bd", "kik", "kck", "kd" }, { "kick" }) || bassDrum) return tKick;
    if (has ({ "ks", "stick", "woodblock", "block" }, { "rimshot", "sidestick", "clave" }) || has ({ "rim", "rims" }, {})) return tRim;
    if (has ({ "sd", "sn", "snr" }, { "snare" })) return tSnare;
    if (has ({ "clp", "cp", "snap", "snaps" }, { "clap" })) return tClap;
    if (has ({ "crash", "ride", "china", "splash", "cym", "cy" }, { "cymbal" })) return tCymbal;
    const bool hat = has ({ "hat", "hats", "hh", "hi" }, { "hihat" });
    if (has ({ "oh", "ohh", "hho" }, { "openhat", "openhh" }) || (hat && has ({ "open", "op" }, {}))) return tOpenHat;
    if (has ({ "ch", "chh", "hhc" }, { "closedhat", "closedhh" }) || (hat && has ({ "closed", "cl", "pedal" }, {}))) return tHat;
    if (hat) return len > 0.35f ? tOpenHat : tHat;
    if (has ({ "tom", "toms" }, { "floortom" })) return tTom;
    if (has ({ "shk", "tamb" }, { "shaker", "tambour", "maraca", "cabasa", "shekere" })) return tShaker;
    if (has ({ "perc", "percs", "bell", "cb" }, { "percussion", "cowbell", "conga", "bongo", "timbale", "djembe", "tabla", "triangle", "guiro", "agogo", "cajon", "udu" })) return tPerc;
    if (has ({ "808" }, {})) return tKick;
    if (has ({ "fx", "sfx", "vox", "synth", "chord", "stab", "riser", "keys", "piano", "guitar", "pad", "lead", "pluck" }, { "vocal", "foley", "impact", "texture" })) return tOther;
    if (has ({ "bass" }, {}) && ! has ({ "drum", "dnb" }, {})) return tOther;
    return -1;
}
} // namespace pkit
