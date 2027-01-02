// Crate Drop - what makes the sound: Lowlife's, Highlife's, Longlight's and Solstice's own engines and presets, a sampler, other plug-ins, studio drums, and the effects.
// Lowlife, Highlife, Longlight and Solstice are read straight from their folders, so a preset added there is here too the next time this is built.
#pragma once
#include "Model.h"
#include "Produced.h"
#include "../../lowlife/Source/Engine.h"
#include "../../lowlife/Source/gun/Engine.h"
#include "../../lowlife/Source/gun/Macros.h"
#include "../../lowlife/Source/Macros.h"
#include "../../solstice/Source/Engine.h"
#include "../../solstice/Source/Presets.h"
#include "../../solstice/Source/Macros.h"
#include "../../longlight/Source/Engine.h"
#include "../../longlight/Source/Presets.h"
#include "../../highlife/Source/Engine.h"
#include "../../highlife/Source/Presets.h"
#include <thread>

namespace drp
{
using Buffer = juce::AudioBuffer<float>;
struct Synth { String name, hint, group; int shift = 0; StringArray macros; };
inline const std::vector<Synth>& presetsOf (int kind)
{
    // Lowlife has two kinds of sound: its Reese basses, and the stabs that came from Gunfinger. A name both use says which one it is
    static const std::vector<Synth> g = [] { std::vector<Synth> o; std::map<String, int> seen; for (int i = low::NumPresets; i < low::NumSounds; ++i) ++seen[u8 (low::soundNameOf (i))]; for (int i = 0; i < low::NumSounds; ++i) { const int q = low::soundGroupOf (i); String n = u8 (low::soundNameOf (i)); if (i < low::NumPresets && seen.count (n)) n << " Bass"; Synth s { n, u8 (low::soundHintOf (i)), u8 (low::groupName (q)), low::groupShift (q), {} }; for (int m = 0; m < 8; ++m) { auto* t = low::macroNameOf (i, m); s.macros.add (t == nullptr ? String() : u8 (t)); } o.push_back (s); } return o; }();
    static const std::vector<Synth> v = [] { std::vector<Synth> o; for (int i = 0; i < sol::NumPresets; ++i) { auto& p = sol::kPresets[i]; auto& q = sol::kPresetGroups[p.group]; Synth s { u8 (p.name), u8 (p.hint), u8 (q.name), q.demoShift, {} }; for (auto& m : p.macro) s.macros.add (m.name == nullptr ? String() : u8 (m.name)); o.push_back (s); } return o; }();
    // Longlight's sounds are wide and slow, so they play well above the basses
    static const std::vector<Synth> h = [] { std::vector<Synth> o; for (int i = 0; i < high::NumPresets; ++i) { auto& p = high::kPresets[i]; auto& q = high::kGroups[p.group]; Synth s { u8 (p.name), u8 (p.hint), u8 (q.name), 24 + q.shift, {} }; for (int m = 0; m < high::NumMacros; ++m) s.macros.add (p.macro[m].name == nullptr ? String() : u8 (p.macro[m].name)); o.push_back (s); } return o; }();
    static const std::vector<Synth> t = [] { std::vector<Synth> o; for (int i = 0; i < hil::NumPresets; ++i) { auto& p = hil::kPresets[i]; auto& q = hil::kGroups[p.group]; Synth s { u8 (p.name), u8 (p.hint), u8 (q.name), 24 + q.shift, {} }; for (int m = 0; m < hil::NumMacros; ++m) s.macros.add (p.macro[m].name == nullptr ? String() : u8 (p.macro[m].name)); o.push_back (s); } return o; }();
    return kind == kSol ? v : kind == kHigh ? h : kind == kHil ? t : g;
}
inline const char* synthName (int kind) { return kind == kSol ? "Solstice" : kind == kHigh ? "Longlight" : kind == kHil ? "Highlife" : "Lowlife"; }
inline const char* synthCode (int kind) { return kind == kSol ? "Slst" : kind == kHigh ? "Hilf" : kind == kHil ? "Hlf2" : "Lowl"; }
// where each synth keeps the sounds you saved in it
inline juce::File soundFolder (int kind)
{
   #if JUCE_MAC
    const char* app = "Application Support/Crate";
   #else
    const char* app = "Crate";
   #endif
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile (app).getChildFile (kind == kHigh ? String ("Highlife sounds") : kind == kHil ? String ("Highlife 2 sounds") : String (synthName (kind)) + " sounds");      // Longlight was called Highlife once
}
inline juce::Array<juce::File> savedSounds (int kind) { auto f = soundFolder (kind).findChildFiles (juce::File::findFiles, false, "*." + (kind == kHigh ? String ("highlife") : kind == kHil ? String ("hlsound") : String (synthName (kind)).toLowerCase())); f.sort(); return f; }
inline int presetIndex (int kind, const String& name) { auto& P = presetsOf (kind); for (size_t i = 0; i < P.size(); ++i) if (P[i].name == name) return (int) i; return -1; }

// Longlight sounds that speak soon enough to answer somebody
inline bool quick (int i) { float v[high::NumParams]; high::loadPreset (i, v); return v[high::P_Atk] < 450; }
// what a synth voice is set to: every control, with the macros added in. Also what the real plug-in gets when a voice is dragged out
struct Settings { std::vector<float> v, eff; std::vector<std::pair<int, float>> macro[8]; StringArray names; float amount[8] = {}; std::vector<sol::Engine::Mod> mods; juce::ValueTree saved; juce::MemoryBlock drawn; int index = 0; };
template <class NS> struct Of;
struct LowNS { static constexpr int N = low::NumParams; static const String& id (int p) { static const std::vector<String> v = [] { std::vector<String> o; for (int i = 0; i < N; ++i) o.push_back ((i >= low::P_Gun ? "g_" : "") + String (low::kParams[i].id)); return o; }(); return v[(size_t) p]; } static float norm (int p, float v) { return low::toNorm (p, v); } static float value (int p, float n) { return low::fromNorm (p, juce::jlimit (0.0f, 1.0f, n)); } static const char* type() { return "Lowlife"; } static void load (int i, float* v) { low::loadPreset (i, v); } static float def (int p) { return low::kParams[p].def; } };
struct SolNS { static constexpr int N = sol::NumParams; static const char* id (int p) { return sol::kParams[p].id; } static float norm (int p, float v) { return sol::toNorm (p, v); } static float value (int p, float n) { return sol::fromNorm (p, n); } static const char* type() { return "Solstice"; } static void load (int i, float* v) { sol::loadPreset (i, v); } static float def (int p) { return sol::kParams[p].def; } };
struct HighNS { static constexpr int N = high::NumParams; static const char* id (int p) { return high::kParams[p].id; } static float norm (int p, float v) { return high::toNorm (p, v); } static float value (int p, float n) { return high::fromNorm (p, juce::jlimit (0.0f, 1.0f, n)); } static const char* type() { return "Highlife"; } static void load (int i, float* v) { high::loadPreset (i, v); } static float def (int p) { return high::kParams[p].def; } };
struct HilNS { static constexpr int N = hil::NumParams; static const char* id (int p) { return hil::kParams[p].id; } static float norm (int p, float v) { return hil::toNorm (p, v); } static float value (int p, float n) { return hil::fromNorm (p, juce::jlimit (0.0f, 1.0f, n)); } static const char* type() { return "Highlife2"; } static void load (int i, float* v) { hil::loadPreset (i, v); } static float def (int p) { return hil::kParams[p].def; } };
template <class NS> constexpr int kindOf = std::is_same<NS, SolNS>::value ? kSol : std::is_same<NS, HighNS>::value ? kHigh : std::is_same<NS, HilNS>::value ? kHil : kLow;
template <class NS> int paramNamed (const String& id) { for (int p = 0; p < NS::N; ++p) if (id == NS::id (p)) return p; return -1; }
template <class NS> Settings settingsOf (const Source& s)
{
    Settings o; o.v.resize ((size_t) NS::N); const int kind = kindOf<NS>; o.index = juce::jmax (0, presetIndex (kind, s.name)); NS::load (o.index, o.v.data());
    auto map = [] (const String& t, auto add) { for (auto& item : StringArray::fromTokens (t, ",", "")) { const int p = paramNamed<NS> (item.upToFirstOccurrenceOf (":", false, false)); if (p >= 0) add (p, item.fromFirstOccurrenceOf (":", false, false).getFloatValue()); } };
    std::unique_ptr<juce::XmlElement> x; if (s.mine.isNotEmpty()) x = juce::parseXML (s.mine);
    if constexpr (! std::is_same<NS, SolNS>::value)
    {
        if (x != nullptr && x->hasTagName (NS::type()))
        {
            if (auto* c = x->getChildByName ("controls")) for (int p = 0; p < NS::N; ++p) o.v[(size_t) p] = (float) c->getDoubleAttribute (NS::id (p), NS::def (p));
            int m = 0; for (auto* q : x->getChildWithTagNameIterator ("macro")) { if (m >= 8) break; o.names.add (q->getStringAttribute ("name")); for (auto* t : q->getChildWithTagNameIterator ("moves")) { const int p = paramNamed<NS> (t->getStringAttribute ("control")); if (p >= 0) o.macro[m].push_back ({ p, (float) t->getDoubleAttribute ("by") }); } ++m; } while (o.names.size() < 8) o.names.add ({});
            if (auto* t = x->getChildByName ("drawn")) o.drawn.fromBase64Encoding (t->getAllSubText().trim());
        }
        else { o.names = presetsOf (kind)[(size_t) o.index].macros; for (int m = 0; m < 8; ++m) { int to[6]; float by[6]; const int n = [&] { if constexpr (std::is_same<NS, LowNS>::value) return low::macroOf (o.index, m, to, by); else if constexpr (std::is_same<NS, HilNS>::value) return hil::macroOf (o.index, m, to, by); else return high::macroOf (o.index, m, to, by); }(); for (int k = 0; k < n; ++k) o.macro[m].push_back ({ to[k], by[k] }); } }
    }
    else if (x != nullptr && x->hasTagName (NS::type()))
    {
        o.saved = juce::ValueTree::fromXml (*x); for (int p = 0; p < NS::N; ++p) { const auto t = o.saved.getChildWithProperty ("id", String (NS::id (p))); o.v[(size_t) p] = t.isValid() ? (float) t.getProperty ("value", NS::def (p)) : NS::def (p); }
        const auto M = o.saved.getChildWithName ("MACROS"), R = o.saved.getChildWithName ("MOVERS"); for (int m = 0; m < 8; ++m) { const auto t = M.getChild (m); o.names.add (t.getProperty ("name").toString()); map (t.getProperty ("map").toString(), [&] (int p, float v) { o.macro[m].push_back ({ p, v }); }); } for (int r = 0; r < R.getNumChildren(); ++r) map (R.getChild (r).getProperty ("map").toString(), [&] (int p, float v) { o.mods.push_back ({ r, p, v }); });
    }
    else { o.names = presetsOf (kSol)[(size_t) o.index].macros; for (int m = 0; m < 8; ++m) for (auto* t = sol::kPresets[o.index].macro[m].to; t->p >= 0; ++t) o.macro[m].push_back ({ t->p, t->v }); }
    std::vector<float> add ((size_t) NS::N, 0.0f); for (int m = 0; m < 8; ++m) { o.amount[m] = s.macro[m]; for (auto& t : o.macro[m]) add[(size_t) t.first] += t.second * s.macro[m]; } o.eff = o.v; for (int p = 0; p < NS::N; ++p) if (std::abs (add[(size_t) p]) > 1e-6f) o.eff[(size_t) p] = NS::value (p, NS::norm (p, o.v[(size_t) p]) + add[(size_t) p]); return o;
}
inline StringArray macroNames (const Source& s) { if (s.kind == kLow) return settingsOf<LowNS> (s).names; if (s.kind == kSol) return settingsOf<SolNS> (s).names; if (s.kind == kHigh) return settingsOf<HighNS> (s).names; if (s.kind == kHil) return settingsOf<HilNS> (s).names; return {}; }
// the real plug-in's own project format
template <class NS> juce::MemoryBlock synthState (const Source& s)
{
    const auto q = settingsOf<NS> (s);
    if constexpr (! std::is_same<NS, SolNS>::value)
    {
        juce::XmlElement x (NS::type()); x.setAttribute ("version", 1); x.setAttribute ("zoom", 1); x.setAttribute ("sound", s.mine.isEmpty() ? (kindOf<NS> == kLow ? u8 (low::soundNameOf (q.index)) : s.name) : s.name); x.setAttribute ("mine", s.mine.isNotEmpty());
        auto* c = x.createNewChildElement ("controls"); for (int p = 0; p < NS::N; ++p) c->setAttribute (NS::id (p), q.v[(size_t) p]);
        for (int m = 0; m < 8; ++m) { auto* k = x.createNewChildElement ("macro"); k->setAttribute ("name", q.names[m]); k->setAttribute ("value", q.amount[m]); int n = 0; for (auto& z : q.macro[m]) if (n++ < 6) { auto* t = k->createNewChildElement ("moves"); t->setAttribute ("control", NS::id (z.first)); t->setAttribute ("by", z.second); } }
        if (q.drawn.getSize() > 0) x.createNewChildElement ("drawn")->addTextElement (q.drawn.toBase64Encoding()); juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (x, m); return m;
    }
    juce::ValueTree t (NS::type()); t.setProperty ("program", q.index, nullptr); if (std::is_same<NS, SolNS>::value) { t.setProperty ("sound", s.name, nullptr); t.setProperty ("factory", s.mine.isEmpty(), nullptr); }
    auto par = [&t] (const String& id, float v) { juce::ValueTree p ("PARAM"); p.setProperty ("id", id, nullptr); p.setProperty ("value", v, nullptr); t.appendChild (p, nullptr); }; for (int p = 0; p < NS::N; ++p) par (NS::id (p), q.v[(size_t) p]); for (int m = 0; m < 8; ++m) par ("macro" + String (m + 1), q.amount[m]);
    juce::ValueTree all ("MACROS"); for (int m = 0; m < 8; ++m) { juce::ValueTree k ("MACRO"); StringArray map; for (auto& z : q.macro[m]) map.add (String (NS::id (z.first)) + ":" + String (z.second, 4)); k.setProperty ("name", q.names[m], nullptr); k.setProperty ("cc", -1, nullptr); k.setProperty ("map", map.joinIntoString (","), nullptr); all.appendChild (k, nullptr); } t.appendChild (all, nullptr);
    if (std::is_same<NS, SolNS>::value) { auto r = q.saved.isValid() ? q.saved.getChildWithName ("MOVERS").createCopy() : juce::ValueTree(); t.appendChild (r.isValid() ? r : juce::ValueTree ("MOVERS"), nullptr); }
    juce::MemoryBlock m; if (auto x = t.createXml()) juce::AudioProcessor::copyXmlToBinary (*x, m); return m;
}

// ---- one voice. It gets the notes of a block and fills the block ---------------------------------------------------
struct Player
{
    virtual ~Player() = default; virtual void prepare (double sr, int block) = 0; virtual void render (Buffer& out, juce::MidiBuffer& midi, int n, double bpm) = 0; virtual int latency() const { return 0; } virtual juce::AudioPluginInstance* plugin() { return nullptr; } virtual void quiet() = 0;
    virtual bool idle() const { return false; } std::atomic<juce::uint32> gone { 0 };
};
// a bend from 0 to 1 is two octaves up on the built-in sounds
inline float wheelSemis (const juce::MidiMessage& m) { return (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 24.0f; }
template <class Engine, bool solstice> struct SynthPlayer : Player
{
    std::unique_ptr<Engine> e = std::make_unique<Engine>(); std::vector<std::atomic<float>> to; std::vector<sol::Engine::Mod> mods; std::vector<float> none; bool first = true, sleeping = true; int held = 0, calm = 0; double rate = 44100;
    explicit SynthPlayer (const Settings& s) : to (s.eff.size()), mods (s.mods) { set (s); } void set (const Settings& s) { for (size_t i = 0; i < to.size(); ++i) to[i].store (s.eff[i], std::memory_order_relaxed); }
    void prepare (double sr, int block) override { rate = sr; e->prepare ((float) sr); none.assign ((size_t) block + 16, 0.0f); if constexpr (solstice) e->setMods (mods.data(), (int) mods.size()); first = true; sleeping = true; }
    int latency() const override { return Engine::LatencySamples; } void quiet() override { e->allOff(); held = 0; } bool idle() const override { return sleeping; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double bpm) override
    {
        for (size_t p = 0; p < to.size(); ++p) e->setParam ((int) p, to[p].load (std::memory_order_relaxed)); if (first) { e->snapParams(); first = false; } e->setTempo ((float) bpm); if (sleeping && midi.isEmpty()) { o.clear (0, n); return; } sleeping = false; float *l = o.getWritePointer (0), *r = o.getWritePointer (1); int at = 0;
        auto run = [&] (int to2) { to2 = juce::jlimit (at, n, to2); if (to2 > at) { if constexpr (solstice) e->process (none.data(), l + at, r + at, to2 - at); else e->process (l + at, r + at, to2 - at); at = to2; } };
        for (const auto q : midi) { run (q.samplePosition); const auto m = q.getMessage(); if (m.isNoteOn()) { e->noteOn (m.getNoteNumber(), m.getFloatVelocity()); ++held; } else if (m.isNoteOff()) { e->noteOff (m.getNoteNumber()); held = std::max (0, held - 1); } else if (m.isPitchWheel()) e->setBend (wheelSemis (m)); else if (m.isAllNotesOff() || m.isAllSoundOff()) quiet(); } run (n);
        if (held == 0 && o.getMagnitude (0, n) < 1e-4f) { calm += n; if (calm > rate * 0.7) { sleeping = true; calm = 0; } } else calm = 0;
    }
};
// Lowlife: the Reese engine, the Stab engine, or both, the way the plug-in itself runs them
struct LowPlayer : Player
{
    std::unique_ptr<low::Engine> e = std::make_unique<low::Engine>(); std::unique_ptr<gun::Engine> g = std::make_unique<gun::Engine>(); std::vector<std::atomic<float>> to; juce::MemoryBlock drawn; std::vector<float> tl, tr, ll, lr; bool first = true, sleeping = true; int held = 0, calm = 0, layer = 0, w = 0; double rate = 44100;
    explicit LowPlayer (const Settings& s) : to (s.eff.size()), drawn (s.drawn) { set (s); } void set (const Settings& s) { for (size_t i = 0; i < to.size(); ++i) to[i].store (s.eff[i], std::memory_order_relaxed); }
    void prepare (double sr, int block) override { rate = sr; e->prepare ((float) sr); g->prepare ((float) sr); tl.assign ((size_t) block + 16, 0.0f); tr = tl; ll.assign ((size_t) std::max (1, gun::Engine::LatencySamples), 0.0f); lr = ll; w = 0; if (drawn.getSize() >= (size_t) (low::Lanes * low::LanePts)) { for (int i = 0; i < low::Lanes * low::LanePts; ++i) e->drawnPoints()[i] = (float) (juce::uint8) drawn[i] / 255.0f; e->drawnChanged(); } first = true; sleeping = true; }
    int latency() const override { return gun::Engine::LatencySamples; } void quiet() override { e->allOff(); g->allOff(); held = 0; } bool idle() const override { return sleeping; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double bpm) override
    {
        auto v = [this] (int p) { return to[(size_t) p].load (std::memory_order_relaxed); }; for (int p = 0; p < low::NumLow; ++p) e->setParam (p, v (p)); for (int p = low::P_Gun; p < low::NumParams; ++p) g->setParam (p - low::P_Gun, v (p)); if (first) { e->snap(); g->snapParams(); first = false; } e->setTempo ((float) bpm); g->setTempo ((float) bpm);
        layer = juce::jlimit (0, 2, (int) v (low::P_Layer)); if (sleeping && midi.isEmpty()) { o.clear (0, n); return; } sleeping = false; const float mix = juce::jlimit (0.0f, 1.0f, v (low::P_Blend)), gl = layer == 1 ? 0.0f : layer == 0 ? 1.0f : std::min (1.0f, 2 * (1 - mix)), gs = layer == 0 ? 0.0f : layer == 1 ? 1.0f : std::min (1.0f, 2 * mix); float *l = o.getWritePointer (0), *r = o.getWritePointer (1); int at = 0;
        auto run = [&] (int end) { end = juce::jlimit (at, n, end); const int m = end - at; if (m <= 0) return; if (layer != 0) g->process (l + at, r + at, m); else { std::fill (l + at, l + end, 0.0f); std::fill (r + at, r + end, 0.0f); } if (layer != 1) e->process (tl.data(), tr.data(), m); const int L = (int) ll.size(); for (int i = 0; i < m; ++i) { float a = 0, b = 0; if (layer != 1) { a = ll[(size_t) w]; b = lr[(size_t) w]; ll[(size_t) w] = tl[(size_t) i]; lr[(size_t) w] = tr[(size_t) i]; w = (w + 1) % L; } l[at + i] = l[at + i] * gs + a * gl; r[at + i] = r[at + i] * gs + b * gl; } at = end; };
        for (const auto q : midi) { run (q.samplePosition); const auto m = q.getMessage(); if (m.isNoteOn()) { if (layer != 1) e->noteOn (m.getNoteNumber(), m.getFloatVelocity()); if (layer != 0) g->noteOn (m.getNoteNumber(), m.getFloatVelocity()); ++held; } else if (m.isNoteOff()) { e->noteOff (m.getNoteNumber()); g->noteOff (m.getNoteNumber()); held = std::max (0, held - 1); } else if (m.isPitchWheel()) { e->setBend (wheelSemis (m) / std::max (1.0f, v (low::P_Bend))); g->setBend (wheelSemis (m)); } else if (m.isAllNotesOff() || m.isAllSoundOff()) quiet(); } run (n);
        if (held == 0 && o.getMagnitude (0, n) < 1e-4f) { calm += n; if (calm > rate * 0.7) { sleeping = true; calm = 0; } } else calm = 0;
    }
};
using SolPlayer = SynthPlayer<sol::Engine, true>;
struct HilPlayer : Player
{
    std::unique_ptr<hil::Engine> e = std::make_unique<hil::Engine>(); std::vector<std::atomic<float>> to; bool first = true, sleeping = true; int held = 0, calm = 0; double rate = 44100;
    explicit HilPlayer (const Settings& s) : to (s.eff.size()) { set (s); } void set (const Settings& s) { for (size_t i = 0; i < to.size(); ++i) to[i].store (s.eff[i], std::memory_order_relaxed); }
    void prepare (double sr, int) override { rate = sr; e->warm(); e->prepare ((float) sr); first = true; sleeping = true; } void quiet() override { e->allOff(); held = 0; } bool idle() const override { return sleeping; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double bpm) override
    {
        for (size_t p = 0; p < to.size(); ++p) e->setParam ((int) p, to[p].load (std::memory_order_relaxed)); if (first) { e->snap(); first = false; } e->setTempo ((float) bpm); if (sleeping && midi.isEmpty()) { o.clear (0, n); return; } sleeping = false; float *l = o.getWritePointer (0), *r = o.getWritePointer (1); int at = 0;
        auto run = [&] (int end) { end = juce::jlimit (at, n, end); if (end > at) { e->process (l + at, r + at, end - at); at = end; } };
        for (const auto q : midi) { run (q.samplePosition); const auto m = q.getMessage(); if (m.isNoteOn()) { e->noteOn (m.getNoteNumber(), m.getFloatVelocity()); ++held; } else if (m.isNoteOff()) { e->noteOff (m.getNoteNumber()); held = std::max (0, held - 1); } else if (m.isPitchWheel()) e->setBend (wheelSemis (m) / std::max (1.0f, e->val[hil::P_Bend])); else if (m.isAllNotesOff() || m.isAllSoundOff()) quiet(); } run (n);
        if (held == 0 && o.getMagnitude (0, n) < 1e-4f) { calm += n; if (calm > rate * 1.2) { sleeping = true; calm = 0; } } else calm = 0;
    }
};
// Longlight. The tables behind a sound take a fifth of a second to work out, so a thread of its own makes them, unless it's for a file, when it waits
struct HighPlayer : Player
{
    std::unique_ptr<high::Engine> e = std::make_unique<high::Engine>(); std::vector<std::atomic<float>> to; std::vector<std::unique_ptr<high::Bank>> banks; std::thread maker; std::atomic<bool> done { false }; bool making = false, sleeping = true, wait; high::Recipe made; int held = 0, calm = 0; double rate = 0;
    HighPlayer (const Settings& s, bool waits) : to (s.eff.size()), wait (waits) { put (s); } ~HighPlayer() override { if (maker.joinable()) maker.join(); }
    void put (const Settings& s) { for (size_t i = 0; i < to.size(); ++i) to[i].store (s.eff[i], std::memory_order_relaxed); } void set (const Settings& s) { put (s); if (rate > 0) tick(); }
    high::Recipe recipe() const { high::Recipe r; auto v = [this] (int p) { return to[(size_t) p].load(); }; r.a = (int) v (high::P_MatA); r.b = (int) v (high::P_MatB); r.blur = (float) (int) (v (high::P_Blur) * 50 + 0.5f) / 50; r.stretch = (float) (int) ((v (high::P_Strch) + 1) * 50 + 0.5f) / 50 - 1; return r; }
    void make (const high::Recipe& r) { banks.push_back (std::make_unique<high::Bank>()); auto* b = banks.back().get(); b->start (r, (float) rate); made = r; done = false; making = true; if (wait) { b->makeAll(); done = true; } else { if (maker.joinable()) maker.join(); maker = std::thread ([this, b] { b->makeAll(); done = true; }); } }
    // on the window's thread, now and then: hand over finished tables, and start on the next ones if the sound has moved on
    void tick() { if (making) { if (! done.load()) return; making = false; e->offer (banks.back().get()); } else if (banks.size() > 2 && e->settled()) banks.erase (banks.begin()); if (! (recipe() == made)) make (recipe()); }
    void prepare (double sr, int) override { if (maker.joinable()) maker.join(); making = false; const bool again = rate == sr && ! banks.empty() && recipe() == made; rate = sr; e = std::make_unique<high::Engine>(); e->prepare ((float) sr); params(); if (! again) { banks.clear(); make (recipe()); } if (! making || wait) { making = false; e->bank = banks.back().get(); } e->snap(); sleeping = true; held = 0; }
    void params() { for (size_t p = 0; p < to.size(); ++p) e->setParam ((int) p, to[p].load (std::memory_order_relaxed)); }
    void quiet() override { e->allOff(); held = 0; } bool idle() const override { return sleeping; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double bpm) override
    {
        params(); e->setTempo ((float) bpm); if (sleeping && midi.isEmpty()) { o.clear (0, n); return; } sleeping = false; float *l = o.getWritePointer (0), *r = o.getWritePointer (1); int at = 0; auto run = [&] (int end) { end = juce::jlimit (at, n, end); if (end > at) e->process (l + at, r + at, end - at); at = end; };
        for (const auto q : midi) { run (q.samplePosition); const auto m = q.getMessage(); if (m.isNoteOn()) { e->noteOn (m.getNoteNumber(), m.getFloatVelocity()); ++held; } else if (m.isNoteOff()) { e->noteOff (m.getNoteNumber()); held = std::max (0, held - 1); } else if (m.isPitchWheel()) e->setBend (wheelSemis (m) / std::max (1.0f, e->val[high::P_Bend])); else if (m.isAllNotesOff() || m.isAllSoundOff()) quiet(); } run (n);
        if (held == 0 && o.getMagnitude (0, n) < 1e-4f) { calm += n; if (calm > rate * 1.5) { sleeping = true; calm = 0; } } else calm = 0;
    }
};

struct Sample { Buffer audio; double rate = 44100; String name; juce::File file; };
using SamplePtr = std::shared_ptr<const Sample>;
struct SamplePlayer : Player
{
    SamplePtr s; std::atomic<float> tune { 0 }, fade { 0.02f }, start { 0 }; std::atomic<int> root { 36 }; std::atomic<bool> hold { true }; double sr = 44100, pos = -1, oldPos = -1, oldStep = 0; float gain = 0, oldGain = 0, env = 0, oldEnv = 0, semis = 0; int note = -1; bool gate = false;
    SamplePlayer (SamplePtr x, const Source& q) : s (std::move (x)) { set (q); } void set (const Source& q) { tune = q.tune; fade = q.fade; start = q.start; root = q.rootNote; hold = q.hold; }
    void prepare (double r, int) override { sr = r; pos = oldPos = -1; } void quiet() override { gate = false; }
    float at (int c, double p) const { const auto& b = s->audio; const int n = b.getNumSamples(), i = (int) p; const float f = (float) (p - i); const float* d = b.getReadPointer (std::min (c, b.getNumChannels() - 1)); auto g = [&] (int k) { return k < 0 || k >= n ? 0.0f : d[k]; }; const float a = g (i - 1), x = g (i), y = g (i + 1), z = g (i + 2); const float c1 = 0.5f * (y - a), c2 = a - 2.5f * x + 2 * y - 0.5f * z, c3 = 0.5f * (z - a) + 1.5f * (x - y); return ((c3 * f + c2) * f + c1) * f + x; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double) override
    {
        o.clear (0, n); if (s == nullptr || s->audio.getNumSamples() < 2) return; const int N = s->audio.getNumSamples(); auto it = midi.cbegin(); const float quick = (float) (1 / (0.004 * sr)), rel = (float) (1 / (std::max (0.003f, fade.load()) * sr));
        for (int i = 0; i < n; ++i)
        {
            while (it != midi.cend() && (*it).samplePosition <= i) { const auto m = (*it).getMessage(); if (m.isNoteOn()) { if (pos >= 0) { oldPos = pos; oldGain = gain; oldEnv = env; oldStep = step(); } note = m.getNoteNumber(); pos = start.load() * N; gain = m.getFloatVelocity(); env = 1; gate = true; } else if (m.isNoteOff() && m.getNoteNumber() == note) gate = false; else if (m.isPitchWheel()) semis = wheelSemis (m); else if (m.isAllNotesOff() || m.isAllSoundOff()) gate = false; ++it; }
            if (oldPos >= 0) { for (int c = 0; c < 2; ++c) o.addSample (c, i, at (c, oldPos) * oldGain * oldEnv); oldPos += oldStep; oldEnv -= quick; if (oldEnv <= 0 || oldPos >= N) oldPos = -1; }
            if (pos >= 0) { for (int c = 0; c < 2; ++c) o.addSample (c, i, at (c, pos) * gain * env); pos += step(); if (! gate && ! hold.load()) env -= rel; if (env <= 0 || pos >= N) pos = -1; }
        }
    }
    double step() const { return s->rate / sr * std::exp2 ((note - root.load() + tune.load() + semis) / 12.0); } bool idle() const override { return pos < 0 && oldPos < 0; }
};

// another plug-in, playing one of the voices
struct HostPlayer : Player, juce::AudioPlayHead
{
    std::unique_ptr<juce::AudioPluginInstance> p; Buffer buf; PositionInfo where; std::atomic<bool> ok { false }; juce::CriticalSection lock; double ppq = 0, rate = 44100;
    explicit HostPlayer (std::unique_ptr<juce::AudioPluginInstance> x) : p (std::move (x)) { p->enableAllBuses(); p->setPlayHead (this); }
    ~HostPlayer() override { p->setPlayHead (nullptr); p->releaseResources(); }
    void prepare (double sr, int block) override { const juce::ScopedLock l (lock); ok = false; rate = sr; p->releaseResources(); p->setRateAndBufferSizeDetails (sr, block); p->prepareToPlay (sr, block); buf.setSize (std::max (2, std::max (p->getTotalNumInputChannels(), p->getTotalNumOutputChannels())), block); ok = true; }
    int latency() const override { return p->getLatencySamples(); } juce::AudioPluginInstance* plugin() override { return p.get(); } void quiet() override { silence = true; } juce::Optional<PositionInfo> getPosition() const override { return where; }
    void render (Buffer& o, juce::MidiBuffer& midi, int n, double bpm) override
    {
        o.clear (0, n); const juce::ScopedTryLock l (lock); if (! l.isLocked() || ! ok.load()) return; if (silence.exchange (false)) for (int c = 1; c <= 16; ++c) midi.addEvent (juce::MidiMessage::allNotesOff (c), 0); where.setBpm (bpm); where.setIsPlaying (true); where.setPpqPosition (ppq); where.setTimeSignature (TimeSignature {}); ppq += n * bpm / 60 / rate;
        Buffer b (buf.getArrayOfWritePointers(), buf.getNumChannels(), n); b.clear(); p->processBlock (b, midi); const int outs = p->getTotalNumOutputChannels(); if (outs > 0) for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, std::min (c, outs - 1), 0, n);
        for (int c = 0; c < 2; ++c) { float* x = o.getWritePointer (c); for (int i = 0; i < n; ++i) if (! std::isfinite (x[i])) { o.clear (0, n); return; } }
    }
    std::atomic<bool> silence { false };
};

struct Kit { SamplePtr hit[8]; };
struct DrumPlayer
{
    struct Hit { double pos = -1, step = 1; float g = 0, env = 1; bool stop = false; } h[8][2]; int turn[8] = {}; double sr = 44100;
    void prepare (double r) { sr = r; for (auto& a : h) for (auto& x : a) x.pos = -1; }
    void play (const Kit& k, const float* level, int v, float vel) { if (v == 3 || v == 4) for (int q = 3; q <= 4; ++q) for (auto& x : h[q]) x.stop = true; for (auto& x : h[v]) x.stop = true; auto& x = h[v][turn[v] ^= 1]; if (k.hit[v] == nullptr) { x.pos = -1; return; } x.pos = 0; x.step = k.hit[v]->rate / sr; x.g = level[v] * vel * vel; x.env = 1; x.stop = false; }
    void render (const Kit& k, Buffer& o, int from, int n)
    {
        const float cut = (float) (1 / (0.006 * sr)); for (int v = 0; v < 8; ++v) { const auto* s = k.hit[v].get(); if (s == nullptr) continue; const int N = s->audio.getNumSamples(), C = s->audio.getNumChannels(); const float *a = s->audio.getReadPointer (0), *b = s->audio.getReadPointer (C - 1); float *l = o.getWritePointer (0, from), *r = o.getWritePointer (1, from);
            for (auto& x : h[v]) for (int i = 0; i < n && x.pos >= 0; ++i) { const int p = (int) x.pos; if (p + 1 >= N) { x.pos = -1; break; } const float f = (float) (x.pos - p), g = x.g * x.env; l[i] += g * (a[p] + f * (a[p + 1] - a[p])); r[i] += g * (b[p] + f * (b[p + 1] - b[p])); x.pos += x.step; if (x.stop && (x.env -= cut) <= 0) x.pos = -1; } }
    }
    static int rowOf (int note) { for (int i = 0; i < 8; ++i) if (kDrumNote[i] == note) return i; return -1; }
};
// studio drums are worked out the first time each is heard, then kept
inline SamplePtr studioHit (const String& id)
{
    static juce::CriticalSection lock; static std::map<String, SamplePtr> kept; { const juce::ScopedLock l (lock); auto f = kept.find (id); if (f != kept.end()) return f->second; } const auto t = StringArray::fromTokens (id, "/", ""); if (t.size() != 3) return {};
    const int fl = juce::jlimit (1, 6, t[0].getIntValue()), pad = juce::jlimit (0, 7, t[1].getIntValue()); auto s = std::make_shared<Sample>(); s->audio = pkit::producedHit (fl, pad, (juce::uint64) t[2].getLargeIntValue(), 0); s->rate = pkit::studio::kSr; s->name = String (kKitName[fl - 1]) + " " + String (kDrum[pad]).toLowerCase() + " " + t[2]; const juce::ScopedLock l (lock); return kept[id] = s;
}

// ---- effects ---------------------------------------------------------------------------------------------------------
struct Low2 { double g = 0, k = 1.414, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0; void set (double hz, double sr, double q = 0.7071) { g = std::tan (juce::MathConstants<double>::pi * juce::jlimit (10.0, sr * 0.47, hz) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; } void run (double x, double& lo, double& hi) { const double v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; lo = v2; hi = x - k * v1 - v2; } void clear() { s1 = s2 = 0; } };
class Effects
{
public:
    void prepare (double r) { sr = r; N = (int) (r * 6) + 8; for (auto& x : ring) x.assign ((size_t) N, 0.0f); for (auto& x : echo) x.assign ((size_t) N, 0.0f); for (auto& x : cho) x.assign ((size_t) (r * 0.05) + 8, 0.0f); rev.setSampleRate (r); juce::Reverb::Parameters p; p.roomSize = 0.72f; p.damping = 0.45f; p.width = 1; p.wetLevel = 0.33f; p.dryLevel = 0; rev.setParameters (p); for (auto& x : split) x.set (150, r); send.setSize (2, 4096); reset(); }
    void reset() { for (auto& x : ring) std::fill (x.begin(), x.end(), 0.0f); for (auto& x : echo) std::fill (x.begin(), x.end(), 0.0f); for (auto& x : cho) std::fill (x.begin(), x.end(), 0.0f); rev.reset(); for (auto* a : { lp, hp, split, revHp }) for (int i = 0; i < 2; ++i) a[i].clear(); w = ew = cw = 0; for (int i = 0; i < kParams; ++i) now[i] = kRest[i]; win = -1; lag = 0; back = 1; for (auto& x : ap) for (auto& y : x) y = 0; env = 0; tail = 0; last[0] = last[1] = 0; revHp[0].set (220, sr); revHp[1].set (220, sr); }
    bool wants (const Lane& L) const { for (float c : L.col) if (c > 0) return true; if (! L.wins.empty()) return true; for (auto& a : L.au) if (! a.empty()) return true; return tail > 0; }
    // b: where the block starts, in beats, or below 0 when nothing is playing
    void process (const Lane& L, float* l, float* r, int n, double b, double perSample, double bpm)
    {
        if (! wants (L)) { for (int i = 0; i < n; ++i) push (l[i], r[i]); return; } const float grit = L.col[0], wide = L.col[1], squash = L.col[2], crunch = L.col[3], swirl = L.col[4], ec = L.col[5], room = L.col[6]; const double beat = 60 / bpm * sr;
        for (int at = 0; at < n;)
        {
            const int m = std::min (16, n - at); const double p = b < 0 ? -1 : b + at * perSample; float to[kParams]; for (int k = 0; k < kParams; ++k) to[k] = p < 0 ? kRest[k] : read (L.au[k], p, kRest[k]);
            for (int k = 0; k < kParams; ++k) { const float d = to[k] - now[k]; now[k] += juce::jlimit (-0.35f, 0.35f, d) * (std::abs (d) > 0.35f ? 1.0f : 0.6f); }
            const bool cut = now[pCut] < 0.985f, low = now[pHp] > 0.01f; if (cut) for (auto& x : lp) x.set (40 * std::pow (500.0, (double) now[pCut]), sr, 0.9); if (low) for (auto& x : hp) x.set (20 * std::pow (500.0, (double) now[pHp]), sr);
            int wi = -1; if (p >= 0) for (size_t i = 0; i < L.wins.size(); ++i) if (p >= L.wins[i].a && p < L.wins[i].b) { const auto t = L.wins[i].t; if (t == wRepeat || t == wTape || t == wReverse || (t == wBend && L.wins[i].y < 0)) wi = (int) i; }
            if (wi != win) { if (win >= 0) back = 0; if (wi >= 0) { lag = 0; mark = w; t0 = 0; } win = wi; }
            const float g = std::sqrt (now[pVol] / 0.8f > 0 ? now[pVol] / 0.8f : 0.0f), vol = g * g, a = now[pPan] * juce::MathConstants<float>::halfPi, pl = std::cos (a) * 1.41421356f, pr = std::sin (a) * 1.41421356f, drv = now[pDrv], dl = now[pDly], vb = now[pVerb];
            send.clear (0, m); float *sl = send.getWritePointer (0), *sq = send.getWritePointer (1); const float k0 = (float) (1 / (0.004 * sr));
            for (int i = 0; i < m; ++i)
            {
                float x[2] = { l[at + i], r[at + i] }; push (x[0], x[1]); const double pp = p < 0 ? -1 : p + i * perSample;
                // the ones that take hold of time
                if (win >= 0) { held (L.wins[(size_t) win], x, beat); ++t0; last[0] = x[0]; last[1] = x[1]; } else if (back < 1) { back = std::min (1.0f, back + k0); for (int c = 0; c < 2; ++c) x[c] = x[c] * back + last[c] * (1 - back); }
                if (grit > 0 || drv > 0.004f || crunch > 0 || wide > 0 || swirl > 0 || squash > 0 || any (L, pp)) { double lo[2], hi[2]; for (int c = 0; c < 2; ++c) { split[c].run (x[c], lo[c], hi[c]); hi[c] = x[c] - lo[c]; } float h[2] = { (float) hi[0], (float) hi[1] };
                    if (grit > 0) for (auto& v : h) v = dirty (v, 0.15f + 0.6f * grit, 0.35f + 0.65f * grit); if (drv > 0.004f) for (auto& v : h) v = dirty (v, drv, std::min (1.0f, drv * 2.5f));
                    if (squash > 0) { const float e = std::max (std::abs (h[0]), std::abs (h[1])); env += (e - env) * (e > env ? ca : cr); const float want = juce::jlimit (0.3f, 4.0f, std::pow (0.3f / std::max (env, 0.004f), 0.35f + 0.4f * squash)); for (auto& v : h) v = std::tanh (v * (1 + (want - 1) * squash)); }
                    if (crunch > 0) crush (h, std::round (12 - 7 * crunch), std::round (1 + 6 * crunch), 0.4f + 0.6f * crunch); if (pp >= 0) for (auto& q : L.wins) if (pp >= q.a && pp < q.b) { if (q.t == wCrush) crush (h, q.x, q.y, q.z); else if (q.t == wRing) { const float s = std::sin (juce::MathConstants<float>::twoPi * (float) std::fmod ((pp - q.a) / bpm * 60 * q.x, 1.0)); for (auto& v : h) v = v * (1 - q.y) + v * s * 1.6f * q.y; } else if (q.t == wPhase) phase (h, q.x, q.y); }
                    if (swirl > 0) phase (h, 0.15f + 0.3f * swirl, 0.3f + 0.6f * swirl); if (wide > 0) { const int M = (int) cho[0].size(); lfo += 0.6 / sr; if (lfo >= 1) lfo -= 1; cho[0][(size_t) cw] = h[0]; cho[1][(size_t) cw] = h[1]; for (int c = 0; c < 2; ++c) { const double d = sr * (0.011 + 0.0045 * std::sin (juce::MathConstants<double>::twoPi * (lfo + c * 0.5))), q = cw - d + M; const int j = (int) q; const float f = (float) (q - j), y = cho[1 - c][(size_t) (j % M)] * (1 - f) + cho[1 - c][(size_t) ((j + 1) % M)] * f; h[c] += y * (0.25f + 0.5f * wide); } cw = (cw + 1) % M; }
                    for (int c = 0; c < 2; ++c) x[c] = (float) lo[c] + h[c]; }
                float gt = 1; if (pp >= 0) for (auto& q : L.wins) if (q.t == wGate && pp >= q.a && pp < q.b) { static const char* P[4] = { "x.x.x.x.x.x.x.x.", "xxx.xx.xxx.xx.x.", "x..x..x.x..x..x.", "x.xxx.x.x.xxx.xx" }; const double s = (pp - q.a) * 4; const int j = (int) s % 16; if (P[(int) q.x & 3][j] != 'x') gt = 1 - q.y; } gate += (gt - gate) * k0; 
                for (int c = 0; c < 2; ++c) { double y = x[c], u, v; if (low) { hp[c].run (y, u, v); y = v; } if (cut) { lp[c].run (y, u, v); y = u; } x[c] = (float) y * vol * gate; } x[0] *= pl; x[1] *= pr;
                sl[i] = x[0] * (vb + 0.55f * room); sq[i] = x[1] * (vb + 0.55f * room); const float es = std::max (dl, 0.5f * ec); const int dly = juce::jlimit (1, N - 1, (int) (beat * 0.75)), j = (ew - dly + N) % N; const float e0 = echo[0][(size_t) j], e1 = echo[1][(size_t) j]; fl += (e0 - fl) * 0.45f; fr += (e1 - fr) * 0.45f; echo[0][(size_t) ew] = x[0] * es + fr * 0.46f + 1e-20f; echo[1][(size_t) ew] = x[1] * es * 0.7f + fl * 0.46f; ew = (ew + 1) % N; x[0] += e0 * 0.7f; x[1] += e1 * 0.7f;
                if (es > 0.001f || vb > 0.001f || room > 0) tail = (int) (sr * 5); else if (tail > 0) --tail; l[at + i] = x[0]; r[at + i] = x[1];
            }
            if (tail > 0) { for (int i = 0; i < m; ++i) { double u, v; revHp[0].run (sl[i], u, v); sl[i] = (float) v; revHp[1].run (sq[i], u, v); sq[i] = (float) v; } rev.processStereo (sl, sq, m); for (int i = 0; i < m; ++i) { l[at + i] += sl[i]; r[at + i] += sq[i]; } } at += m;
        }
    }
    static float read (const std::vector<std::pair<double, float>>& P, double t, float rest) { if (P.empty()) return rest; if (t <= P.front().first) return rest; if (t >= P.back().first) return rest; auto i = std::upper_bound (P.begin(), P.end(), t, [] (double a, const std::pair<double, float>& q) { return a < q.first; }); const auto& a = *(i - 1); const auto& b = *i; const double d = b.first - a.first; return d < 1e-9 ? b.second : (float) (a.second + (b.second - a.second) * (t - a.first) / d); }
private:
    void push (float a, float b) { ring[0][(size_t) w] = a; ring[1][(size_t) w] = b; w = (w + 1) % N; }
    float tap (int c, double lg) const { double q = w - 1 - lg; while (q < 0) q += N; const int i = (int) q; const float f = (float) (q - i); return ring[c][(size_t) (i % N)] * (1 - f) + ring[c][(size_t) ((i + 1) % N)] * f; }
    static bool any (const Lane& L, double p) { if (p >= 0) for (auto& q : L.wins) if ((q.t == wCrush || q.t == wRing || q.t == wPhase) && p >= q.a && p < q.b) return true; return false; }
    static float dirty (float x, float amount, float mix) { const float g = 1 + amount * amount * 22, y = std::tanh (x * g + 0.12f * amount) - std::tanh (0.12f * amount); return x * (1 - mix) + y * mix / std::pow (g, 0.42f); }
    void crush (float* h, float bits, float every, float mix) { if (++cc >= every) { cc = 0; const float q = std::exp2 (bits - 1); ch[0] = std::round (h[0] * q) / q; ch[1] = std::round (h[1] * q) / q; } for (int c = 0; c < 2; ++c) h[c] += (ch[c] - h[c]) * mix; }
    void phase (float* h, float hz, float mix) { pl += hz / sr; if (pl >= 1) pl -= 1; for (int c = 0; c < 2; ++c) { const float f = 300 * std::pow (12.0f, 0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * (float) (pl + c * 0.2))), t = std::tan (juce::MathConstants<float>::pi * std::min (f, (float) sr * 0.4f) / (float) sr), a = (t - 1) / (t + 1); float y = h[c]; for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; } h[c] = h[c] * (1 - mix * 0.5f) + y * mix * 0.7f; } }
    void held (const Win& q, float* x, double beat)
    {
        const double T = std::max (1.0, (double) q.x * 4 * beat);
        if (q.t == wRepeat) { const int kind = (int) q.x; static const double D[3] = { 0.5, 0.25, 0.125 }; double len = (kind < 3 ? D[kind] : 0.5) * beat, t = (double) t0; if (kind == 3) { double s = 0; while (t - s >= len && len > beat * 0.07) { s += len; len *= 0.75; } t -= s; if (s <= 0) return; } else { if (t < len) return; t = std::fmod (t, len); } const float f = (float) std::min (1.0, std::min (t, len - t) / (0.0015 * sr)); double at = (double) w - 1 - (mark + t); while (at < 0) at += N; for (int c = 0; c < 2; ++c) x[c] = tap (c, std::fmod (at, (double) N)) * f; }
        else if (q.t == wReverse) { const double lg = std::min ((double) N - 2, (double) t0 * 2 + 1); const float f = (float) std::min (1.0, (double) t0 / (0.004 * sr)); for (int c = 0; c < 2; ++c) x[c] = tap (c, lg) * f; }
        else { double rate; float amp = 1; if (q.t == wTape) { const double u = (double) t0 / T; rate = std::max (0.0, 1 - u); amp = u >= 1 ? 0.0f : (float) std::min (1.0, (1 - u) * 6); } else rate = std::exp2 (q.y * std::min (1.0, (double) t0 / T) / 12.0); lag = std::min ((double) N - 4, lag + 1 - rate); for (int c = 0; c < 2; ++c) x[c] = tap (c, lag) * amp; }
    }
    double sr = 44100, lag = 0, lfo = 0, pl = 0; int N = 1, w = 0, ew = 0, cw = 0, win = -1, mark = 0, tail = 0; juce::int64 t0 = 0; std::vector<float> ring[2], echo[2], cho[2]; juce::Reverb rev; Low2 lp[2], hp[2], split[2], revHp[2]; Buffer send; float now[kParams] = {}, back = 1, last[2] = {}, env = 0, gate = 1, fl = 0, fr = 0, cc = 0, ch[2] = {}, ap[2][4] = {}; float ca = 0.02f, cr = 0.0006f;
};
} // namespace drp
