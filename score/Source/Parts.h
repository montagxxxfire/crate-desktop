// Crate Score and Crate Instrument - how a part tells the instrument on its track what to be
#pragma once
#include "Ensemble.h"

namespace cs
{
struct PartInfo { juce::String nm, id; float g = 0.7f, pan = 0; double len = 0.5; std::vector<std::pair<double, int>> n; };   // len: how long its notes usually are, in seconds. n: when and which
struct PartList { juce::String name; double beats = 0; int room = 2; bool loop = true; juce::int64 at = 0; std::vector<PartInfo> parts; };

inline juce::File partsFile() { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate/Crate Score/parts.json"); }
inline std::vector<PartList> readParts()
{
    std::vector<PartList> o; const auto v = juce::JSON::parse (partsFile()); if (auto* A = v["sets"].getArray()) for (auto& x : *A)
    {
        PartList l; l.name = x["name"].toString(); l.beats = x["beats"]; l.room = x["room"]; l.loop = x["loop"]; l.at = (juce::int64) x["at"]; if (auto* P = x["parts"].getArray()) for (auto& p : *P)
        { PartInfo q; q.nm = p["nm"].toString(); q.id = p["id"].toString(); q.g = p["g"]; q.pan = p["pan"]; q.len = p["len"]; if (auto* N = p["n"].getArray()) for (int i = 0; i + 1 < N->size(); i += 2) q.n.push_back ({ (double) (*N)[i], (int) (*N)[i + 1] }); l.parts.push_back (std::move (q)); }
        o.push_back (std::move (l));
    }
    return o;
}
// the newest first, and only the last twelve
inline void keepParts (const PartList& l)
{
    juce::Array<juce::var> sets; auto put = [&] (const PartList& x) { auto* o = new juce::DynamicObject(); o->setProperty ("name", x.name); o->setProperty ("beats", x.beats); o->setProperty ("room", x.room); o->setProperty ("loop", x.loop); o->setProperty ("at", x.at); juce::Array<juce::var> P; for (auto& p : x.parts) { auto* q = new juce::DynamicObject(); q->setProperty ("nm", p.nm); q->setProperty ("id", p.id); q->setProperty ("g", p.g); q->setProperty ("pan", p.pan); q->setProperty ("len", p.len); juce::Array<juce::var> N; for (size_t i = 0; i < p.n.size() && i < 160; ++i) { N.add (std::round (p.n[i].first * 1000) / 1000); N.add (p.n[i].second); } q->setProperty ("n", N); P.add (juce::var (q)); } o->setProperty ("parts", P); sets.add (juce::var (o)); };
    put (l); int k = 1; for (auto& x : readParts()) if (x.name != l.name && k < 12) { put (x); ++k; }
    auto* r = new juce::DynamicObject(); const juce::var keep (r); r->setProperty ("sets", sets); partsFile().getParentDirectory().createDirectory(); partsFile().replaceWithText (juce::JSON::toString (keep, true));
}

/* transitions as notes: the octave says which, from C2 up, and the note in it how many bars it lasts */
inline int fxNote (int ins, int bars) { return 36 + (ins - FxImpact) * 12 + juce::jlimit (0, 11, bars - 1); }
inline bool fxOf (int note, int& ins, int& bars) { const int k = (note - 36) / 12; if (note < 36 || k > 4) return false; ins = FxImpact + k; bars = 1 + (note - 36) % 12; return true; }

/* what Crate Instrument saves: the same words its own project files hold */
inline juce::MemoryBlock instrumentState (const PartInfo& p, int room)
{
    juce::XmlElement x ("CrateInstrument"); x.setAttribute ("sound", p.id); x.setAttribute ("auto", 0); x.setAttribute ("part", p.nm);
    auto par = [&] (const char* id, double v) { auto* e = x.createNewChildElement ("PARAM"); e->setAttribute ("id", id); e->setAttribute ("value", v); }; par ("room", room + 1); par ("len", p.id == "fx" ? 0 : p.len < 0.26 ? 1 : p.id.startsWith ("cym") && p.len > 1 ? 2 : 0);
    juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (x, m); return m;
}
} // namespace cs
