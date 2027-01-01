// Crate Kick and Crate Snare - the factory sounds: PocketKit's own designs, toms, and stacks that use the built-in layers.
#pragma once
#include "Patch.h"

namespace drum
{
struct Preset { juce::String group, name; std::function<Patch()> make; };      // made when you pick it, so the window opens at once
struct Put { const char* name; float level, low, high, pitch, delay; };

inline Patch stack (bool snare, const char* name, const Design& d, std::vector<Put> ls, std::initializer_list<std::pair<int, float>> fin = {}, std::initializer_list<std::pair<int, float>> feel = {})
{
    Patch p (snare); p.design = d; p.name = p.design.name = name; int k = 0;
    for (auto& q : ls) { auto& l = p.layer[k++]; l.setAudio (makeExtra (q.name), kRate, q.name, juce::String ("builtin:") + q.name, false); l.p[lLevel] = q.level + 5.0f; l.p[lLow] = q.low; l.p[lHigh] = q.high; l.p[lPitch] = q.pitch; l.p[lDelay] = q.delay; }
    for (auto& q : fin) p.fin[q.first] = q.second; for (auto& q : feel) p.feel[q.first] = q.second;
    return p;
}
inline const Design& named (bool snare, const char* n) { const auto& v = snare ? pkit::snarePresets() : pkit::kickPresets(); for (auto& d : v) if (d.name == n) return d; return v[0]; }

inline Design under (int db, Design d) { d.p[SNARE_PLUGIN ? (int) pkit::sLevel : (int) pkit::kLevel] += (float) db; return d; }      // turned down, beneath a studio drum

inline const std::vector<Design>& tomDesigns()
{
    using namespace pkit;
    static const std::vector<Design> v = {
        makeKick ("Floor tom", { { 0, 210, 0.7f }, { 25, 104, 0.5f }, { 120, 84, 0.3f }, { 620, 77.78f, 0 } }, { { 0, 0.9f, 0 }, { 8, 1, 0.5f }, { 160, 0.45f, 0.4f }, { 620, 0, 0 } }, { { kClickLev, 0.4f }, { kClickType, 1 }, { kClickDec, 14 }, { kClickHP, 300 }, { kH2, 0.3f }, { kH3, 0.14f }, { kHDec, 0.25f }, { kDrive, 0.15f } }),
        makeKick ("Rack tom", { { 0, 340, 0.7f }, { 18, 176, 0.5f }, { 90, 146, 0.3f }, { 420, 138.59f, 0 } }, { { 0, 0.9f, 0 }, { 5, 1, 0.5f }, { 110, 0.42f, 0.4f }, { 420, 0, 0 } }, { { kClickLev, 0.42f }, { kClickType, 1 }, { kClickDec, 11 }, { kH2, 0.34f }, { kH3, 0.18f }, { kHDec, 0.22f }, { kDrive, 0.12f } }),
        makeKick ("Roto tom", { { 0, 420, 0.5f }, { 14, 262, 0.4f }, { 120, 232, 0 }, { 360, 220, 0 } }, { { 0, 1, 0.4f }, { 90, 0.5f, 0.4f }, { 360, 0, 0 } }, { { kClickLev, 0.3f }, { kClickType, 2 }, { kClickDec, 8 }, { kH2, 0.2f }, { kH3, 0.25f }, { kHDec, 0.3f } }),
        makeKick ("Machine tom low", { { 0, 190, 0.6f }, { 40, 112, 0.5f }, { 200, 87.31f, 0 }, { 560, 82.41f, 0 } }, { { 0, 1, 0.3f }, { 200, 0.5f, 0.3f }, { 560, 0, 0 } }, { { kClickLev, 0.14f }, { kClickType, 3 }, { kDrive, 0.1f } }),
        makeKick ("Machine tom high", { { 0, 400, 0.6f }, { 28, 228, 0.5f }, { 140, 185, 0 }, { 380, 174.61f, 0 } }, { { 0, 1, 0.3f }, { 130, 0.5f, 0.3f }, { 380, 0, 0 } }, { { kClickLev, 0.14f }, { kClickType, 3 }, { kDrive, 0.1f } }),
        makeKick ("Disco drop tom", { { 0, 620, 0.2f }, { 120, 300, 0.1f }, { 420, 98, 0 }, { 520, 92.5f, 0 } }, { { 0, 1, 0 }, { 260, 0.7f, 0.2f }, { 520, 0, 0 } }, { { kClickLev, 0.2f }, { kClickType, 0 }, { kH2, 0.12f }, { kHDec, 0.7f }, { kDrive, 0.2f } }),
        makeKick ("Jungle tom", { { 0, 520, 0.8f }, { 12, 190, 0.6f }, { 70, 128, 0.3f }, { 260, 116.54f, 0 } }, { { 0, 1, 0 }, { 60, 0.7f, 0.4f }, { 260, 0, 0 } }, { { kClickLev, 0.5f }, { kClickType, 1 }, { kClickDec, 10 }, { kTone, 7500 }, { kDriveType, 1 }, { kDrive, 0.42f }, { kH2, 0.25f }, { kHDec, 0.3f } }),
        makeKick ("Neuro tom", { { 0, 1400, 0.9f }, { 8, 300, 0.7f }, { 40, 150, 0.4f }, { 210, 123.47f, 0 } }, { { 0, 1, 0 }, { 80, 0.95f, -0.2f }, { 125, 0.4f, 0.3f }, { 210, 0, 0 } }, { { kClickLev, 0.5f }, { kClickType, 2 }, { kClickDec, 7 }, { kDriveType, 2 }, { kDrive, 0.45f }, { kH2, 0.2f }, { kHDec, 0.3f } }),
        makeKick ("Taiko", { { 0, 180, 0.7f }, { 35, 82, 0.5f }, { 180, 64, 0.2f }, { 1100, 58.27f, 0 } }, { { 0, 0.8f, 0 }, { 12, 1, 0.6f }, { 260, 0.35f, 0.4f }, { 1100, 0, 0 } }, { { kClickLev, 0.5f }, { kClickType, 1 }, { kClickDec, 26 }, { kClickHP, 200 }, { kH2, 0.35f }, { kH3, 0.2f }, { kHDec, 0.2f }, { kLow, 2 }, { kDrive, 0.2f } }),
        makeKick ("Bongo", { { 0, 620, 0.5f }, { 8, 408, 0.3f }, { 60, 380, 0 }, { 170, 369.99f, 0 } }, { { 0, 1, 0.6f }, { 40, 0.4f, 0.5f }, { 170, 0, 0 } }, { { kClickLev, 0.36f }, { kClickType, 2 }, { kClickDec, 6 }, { kH2, 0.16f }, { kH3, 0.12f }, { kHDec, 0.2f } }),
    };
    return v;
}

inline const std::vector<Preset>& presets (bool snare)
{
    auto build = [] (bool s) {
        std::vector<Preset> v; using namespace pkit;
        for (auto& e : extras()) if (e.flavour > 0 && e.seed <= 5 && (s ? e.snare : e.kick)) v.push_back ({ "Studio", e.name, [s, &e] { Patch p (s); p.name = e.name; p.designOn = false; auto& l = p.layer[0]; l.setAudio (makeExtra (e.name), kRate, e.name, "builtin:" + e.name, false); l.p[lLevel] = 0; p.fin[fMono] = 0; return p; } });
        if (! s)
        {
            v.push_back ({ "Stacks", "Front line", [] { return stack (false, "Front line", under (-7, named (false, "Neuro punch")), { { "Neuro kick 1", -5, 20, 20000, 0, 0 }, { "Plastic beater", -8, 1800, 20000, 2, 0 }, { "Steel plate", -19, 2400, 14000, 0, 0 } }, { { fClip, 0.35f }, { fPunch, 0.2f } }); } });
            v.push_back ({ "Stacks", "Skull cracker", [] { return stack (false, "Skull cracker", under (-7, named (false, "Ram")), { { "Neuro kick 2", -5, 20, 20000, 0, 0 }, { "Tape crunch", -11, 700, 9000, 0, 0 }, { "Wood knock", -13, 600, 20000, -2, 0 } }, { { fClip, 0.5f }, { fMid, -2 }, { fMidHz, 320 } }); } });
            v.push_back ({ "Stacks", "Warehouse", [] { return stack (false, "Warehouse", under (-4, named (false, "Techno thump")), { { "EDM kick 1", -5, 20, 20000, 0, 0 }, { "Felt beater", -9, 300, 20000, 0, 0 }, { "Rumble tail", -8, 20, 400, 0, 20 } }, { { fGlue, 0.35f }, { fClip, 0.25f } }); } });
            v.push_back ({ "Stacks", "Late garage", [] { return stack (false, "Late garage", under (-4, named (false, "Punchy house")), { { "EDM kick 2", -5, 20, 20000, 0, 0 }, { "Wood knock", -12, 500, 20000, -4, 0 }, { "Air burst", -22, 7000, 20000, 0, 0 } }, { { fPunch, 0.25f } }); } });
            v.push_back ({ "Stacks", "Live room", [] { return stack (false, "Live room", under (-14, named (false, "Acoustic")), { { "Acoustic kick 1", -5, 20, 20000, 0, 0 }, { "Plastic beater", -10, 1200, 16000, 0, 0 }, { "Room thud", -12, 60, 9000, 0, 2 }, { "Skin slap", -16, 400, 20000, -3, 0 } }, { { fGlue, 0.3f } }); } });
            v.push_back ({ "Stacks", "Box of dirt", [] { return stack (false, "Box of dirt", under (-10, named (false, "Dusty boom bap")), { { "Rock kick 1", -5, 20, 20000, 0, 0 }, { "Box thump", -9, 90, 4000, -2, 0 }, { "Tape crunch", -14, 900, 7000, 0, 0 } }, { { fGlue, 0.4f }, { fHigh, -2 } }); } });
            v.push_back ({ "Stacks", "Floor drop", [] { return stack (false, "Floor drop", under (-5, named (false, "Trap knock")), { { "Dubstep kick 1", -5, 20, 20000, 0, 0 }, { "Sub drop", -6, 20, 200, 0, 15 }, { "Plastic beater", -12, 2000, 20000, 0, 0 } }, { { fClip, 0.3f } }); } });
            v.push_back ({ "Stacks", "Halftime weight", [] { return stack (false, "Halftime weight", under (-6, named (false, "Iron lung")), { { "Dubstep kick 2", -5, 20, 20000, 0, 0 }, { "Steel plate", -15, 1500, 20000, -5, 0 }, { "Sub drop", -9, 20, 160, 2, 20 } }, { { fClip, 0.4f }, { fLow, 1.5f } }); } });
            for (auto& d : kickPresets()) v.push_back ({ "Designed kicks", d.name, [&d] { Patch p (false); p.design = d; p.name = d.name; return p; } });
            for (auto& d : tomDesigns()) v.push_back ({ "Toms (follow the keys)", d.name, [&d] { Patch p (false); p.design = d; p.name = d.name; p.follow = true; p.fin[fMidHz] = 600; return p; } });
            v.push_back ({ "Toms (follow the keys)", "Studio toms", [] { Patch p = stack (false, "Studio toms", tomDesigns()[1], { { "Skin slap", -10, 300, 20000, -3, 0 }, { "Room thud", -14, 100, 9000, 3, 2 } }, { { fGlue, 0.2f } }); p.follow = true; return p; } });
        }
        else
        {
            v.push_back ({ "Stacks", "Plated", [] { return stack (true, "Plated", under (-11, named (true, "Steel door")), { { "Neuro snare 1", -5, 20, 20000, 0, 0 }, { "Stick crack", -8, 1500, 20000, 0, 0 }, { "Steel plate", -21, 900, 16000, -1, 0 } }, { { fClip, 0.45f } }); } });
            v.push_back ({ "Stacks", "Shut that door", [] { return stack (true, "Shut that door", under (-11, named (true, "Piston")), { { "Neuro snare 2", -5, 20, 20000, 0, 0 }, { "Rimshot", -9, 400, 20000, 0, 0 }, { "Gated room", -10, 500, 12000, 0, 3 } }, { { fClip, 0.5f }, { fGlue, 0.2f } }); } });
            v.push_back ({ "Stacks", "Broken glass", [] { return stack (true, "Broken glass", under (-12, named (true, "Alloy snap")), { { "Drum & bass snare 1", -5, 20, 20000, 0, 0 }, { "Glass tick", -14, 3000, 20000, 0, 0 }, { "Paper tear", -12, 2000, 20000, 0, 0 } }, { { fClip, 0.35f }, { fPunch, 0.2f } }); } });
            v.push_back ({ "Stacks", "Compressor", [] { return stack (true, "Compressor", under (-11, named (true, "Hydraulic")), { { "Neuro snare 3", -5, 20, 20000, 0, 0 }, { "Pressure hiss", -11, 3500, 20000, 0, 4 }, { "Stick crack", -11, 2000, 20000, -3, 0 } }, { { fClip, 0.5f } }); } });
            v.push_back ({ "Stacks", "Wide slab", [] { return stack (true, "Wide slab", under (-10, named (true, "Halftime slab")), { { "Dubstep snare 1", -5, 20, 20000, 0, 0 }, { "Gated room", -9, 400, 14000, -2, 2 }, { "Hand claps", -15, 1200, 20000, 0, 0 }, { "Rimshot", -13, 600, 20000, -2, 0 } }, { { fClip, 0.35f }, { fGlue, 0.3f } }); } });
            v.push_back ({ "Stacks", "Two-step crack", [] { return stack (true, "Two-step crack", under (-12, named (true, "DnB smack")), { { "Drum & bass snare 2", -5, 20, 20000, 0, 0 }, { "Skin slap", -9, 500, 20000, 2, 0 }, { "Air burst", -15, 6000, 20000, 0, 0 } }, { { fPunch, 0.3f }, { fClip, 0.25f } }); } });
            v.push_back ({ "Stacks", "Live kit", [] { return stack (true, "Live kit", under (-16, named (true, "Acoustic wires")), { { "Acoustic snare 1", -5, 20, 20000, 0, 0 }, { "Wire buzz", -11, 2500, 20000, 0, 1 }, { "Shell ring", -20, 300, 20000, -1, 0 }, { "Stick crack", -12, 1500, 20000, 0, 0 } }, { { fGlue, 0.25f } }); } });
            v.push_back ({ "Stacks", "Club clap", [] { return stack (true, "Club clap", under (-12, named (true, "House clap-snare")), { { "EDM snare 1", -5, 20, 20000, 0, 0 }, { "Hand claps", -5, 800, 20000, 0, 0 }, { "Wood knock", -17, 500, 20000, 0, 0 } }, { { fGlue, 0.2f } }); } });
            v.push_back ({ "Stacks", "Basement tape", [] { return stack (true, "Basement tape", under (-12, named (true, "Fat boom bap")), { { "Rock snare 1", -5, 20, 20000, 0, 0 }, { "Tape crunch", -10, 800, 8000, 3, 0 }, { "Wire buzz", -15, 2000, 9000, -3, 2 } }, { { fGlue, 0.4f }, { fHigh, -1.5f } }); } });
            for (auto& d : snarePresets()) v.push_back ({ "Designed snares", d.name, [&d] { Patch p (true); p.design = d; p.name = d.name; return p; } });
        }
        return v;
    };
    static const std::vector<Preset> k = build (SNARE_PLUGIN != 0);
    juce::ignoreUnused (snare); return k;
}

inline Patch makePreset (bool snare, int i)
{
    Patch p = presets (snare)[(size_t) i].make();
    for (int k = 0; k < kLayers; ++k) if (p.layer[k].used() && p.layer[k].p[lLow] < 300 && p.layer[k].p[lDelay] < 10) lineUp (p, k);
    return p;
}

// a relative of this sound: everything moves a little, the tuning stays
inline void vary (Patch& p, juce::Random& r)
{
    auto j = [&] (float a) { return 1.0f + (r.nextFloat() * 2 - 1) * a; }; const bool s = p.snare; const float hz = p.design.tailHz(), st = j (0.15f);
    for (int e = 0; e < Design::numEnvs (s); ++e) for (size_t i = 0; i < p.design.env[e].p.size(); ++i) { auto& q = p.design.env[e].p[i]; q.ms *= st; if (e == 0) q.v *= i + 1 < p.design.env[e].p.size() ? j (0.18f) : 1.0f; else if (q.v > 0 && q.v < 1) q.v = juce::jlimit (0.0f, 1.0f, q.v * j (0.15f)); q.curve = juce::jlimit (-1.0f, 1.0f, q.curve + (r.nextFloat() - 0.5f) * 0.25f); }
    p.design.p[0] = juce::jlimit (pkit::designParams (s)[0].lo, pkit::designParams (s)[0].hi, p.design.p[0] * st); p.design.setTail (hz);
    for (int i = 1; i < pkit::numDesignParams (s); ++i) { const auto& q = pkit::designParams (s)[i]; const juce::String u (q.unit); if (u == "click" || u == "drive" || u == "dB" || u == "deg") continue; p.design.p[i] = juce::jlimit (q.lo, q.hi, u == "st" ? p.design.p[i] + (r.nextFloat() * 2 - 1) * 3 : p.design.p[i] * j (0.22f)); }
    for (auto& l : p.layer) if (l.used()) { l.p[lLevel] = juce::jlimit (-36.0f, 12.0f, l.p[lLevel] + (r.nextFloat() * 2 - 1) * 2.5f); if (l.p[lLow] > 300) l.p[lPitch] = juce::jlimit (-24.0f, 24.0f, l.p[lPitch] + (r.nextFloat() * 2 - 1) * 2.0f); }
}
// something new: a fresh design, sometimes with built-in layers on it. Your own samples stay where they are
inline void fresh (Patch& p, juce::Random& r)
{
    const bool tom = ! p.snare && p.follow; for (auto& l : p.layer) if (l.path.startsWith ("builtin:")) l.clear();
    if (tom) { p.design = tomDesigns()[(size_t) r.nextInt ((int) tomDesigns().size())]; Patch q (p); vary (q, r); vary (q, r); p.design = q.design; }
    else
    {
        p.design = pkit::randomDesign (p.snare, r);
        for (auto& l : p.layer) if (! l.used()) { std::vector<juce::String> w; for (auto& e : extras()) if (e.flavour > 0 && (p.snare ? e.snare : e.kick)) w.push_back (e.name); const auto n = w[(size_t) r.nextInt ((int) w.size())]; l.setAudio (makeExtra (n), kRate, n, "builtin:" + n, false); l.p[lLevel] = 0; l.p[lPitch] = (float) (r.nextInt (7) - 3); p.design.p[p.snare ? (int) pkit::sLevel : (int) pkit::kLevel] = p.snare ? -12.0f : -6.0f; break; }
    }
    std::vector<juce::String> tops; for (auto& e : extras()) if (e.flavour == 0 && (p.snare ? e.snare : e.kick) && juce::String (e.name) != "Sub drop" && juce::String (e.name) != "Rumble tail") tops.push_back (e.name);
    for (int n = r.nextInt (3); n > 0; --n) for (auto& l : p.layer) if (! l.used()) { const auto e = tops[(size_t) r.nextInt ((int) tops.size())]; l.setAudio (makeExtra (e), kRate, e, "builtin:" + e, false); l.p[lLow] = p.snare ? 900.0f : 700.0f; l.p[lLevel] = -8.0f - r.nextFloat() * 8; l.p[lPitch] = (float) (r.nextInt (9) - 4); break; }
    p.name = p.design.name = "New"; for (auto& f : p.feel) f = 0;
}
} // namespace drum
