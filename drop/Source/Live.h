// Crate Drop - Ableton Live Sets: a MIDI track for every voice with its instrument on it, and every one-shot in a Simpler.
// Live's own Simpler is copied from the Live on this computer, so it always matches the version that opens it.
#pragma once
#include "Sound.h"

namespace drp
{
struct LiveTrack { String name; int colour = 8; float gain = 0.7f, pan = 0; struct N { double t, d; int p, v; }; std::vector<N> notes; enum What { nothing, vst3, au, simpler } what = nothing; String plugin, maker; juce::int32 uid[4] = {}; juce::uint32 type = 0, sub = 0, manu = 0; juce::MemoryBlock state, control; juce::File sample; int frames = 0, rate = 44100, root = 60; bool oneShot = true; float start = 0, fade = 0.02f, tune = 0; };
inline juce::uint32 four (const String& s) { juce::uint32 v = 0; for (int i = 0; i < 4; ++i) v = (v << 8) | (juce::uint32) (juce::uint8) (i < s.length() ? s[i] : ' '); return v; }

struct LiveSet
{
    var T; LiveSet() { juce::GZIPDecompressorInputStream z (new juce::MemoryInputStream (BinaryData::live_json_gz, (size_t) BinaryData::live_json_gzSize, false), true, juce::GZIPDecompressorInputStream::gzipFormat); T = juce::JSON::parse (z.readEntireStreamAsString()); }
    static String num (double v) { String s (v, 9); while (s.endsWithChar ('0')) s = s.dropLastCharacters (1); return s.endsWithChar ('.') ? s.dropLastCharacters (1) : s; }
    static String esc (const String& s) { return s.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;"); }
    static String hex (const juce::MemoryBlock& m) { static const char* H = "0123456789ABCDEF"; std::string o; o.reserve (m.getSize() * 2 + m.getSize() / 20 + 8); for (size_t i = 0; i < m.getSize(); ++i) { if (i % 40 == 0) o += '\n'; const auto b = (juce::uint8) m[i]; o += H[b >> 4]; o += H[b & 15]; } o += '\n'; return String (o); }
    static String ids (const String& s, int base) { std::string o; const std::string a = s.toStdString(); o.reserve (a.size() + 4096); size_t i = 0; for (;;) { const size_t k = a.find ("{+", i); if (k == std::string::npos) { o.append (a, i, std::string::npos); break; } const size_t e = a.find ('}', k); o.append (a, i, k - i); o += std::to_string (base + std::stoi (a.substr (k + 2, e - k - 2))); i = e + 1; } return String::fromUTF8 (o.data(), (int) o.size()); }
    String clip (const LiveTrack& t, double len) const
    {
        std::map<int, std::vector<LiveTrack::N>, std::greater<int>> K; for (auto& n : t.notes) if (n.t < len - 1e-6) K[juce::jlimit (0, 127, n.p)].push_back (n); String keys; int k = 0, note = 1;
        for (auto& q : K) { auto& L = q.second; std::stable_sort (L.begin(), L.end(), [] (auto& a, auto& b) { return a.t < b.t; }); keys << "<KeyTrack Id=\"" << k++ << "\">\n<Notes>\n"; for (size_t i = 0; i < L.size(); ++i) { if (i + 1 < L.size() && L[i + 1].t - L[i].t < 0.001) continue; double d = std::min (L[i].d, len - L[i].t); if (i + 1 < L.size()) d = std::min (d, L[i + 1].t - L[i].t); keys << "<MidiNoteEvent Time=\"" << num (L[i].t) << "\" Duration=\"" << num (std::max (0.01, d)) << "\" Velocity=\"" << juce::jlimit (1, 127, L[i].v) << "\" OffVelocity=\"64\" NoteId=\"" << note++ << "\" />\n"; } keys << "</Notes>\n<MidiKey Value=\"" << q.first << "\" />\n</KeyTrack>\n"; }
        return T["clip"].toString().replace ("{keys}", "\n" + keys).replace ("{nextnote}", String (note)).replace ("{len}", num (len)).replace ("{loop}", "true").replace ("{name}", esc (t.name)).replace ("{color}", String (t.colour)).replace ("{cid}", "0");
    }

    // ---- Simpler
    static std::unique_ptr<juce::XmlElement> load (const juce::File& f) { auto in = std::make_unique<juce::FileInputStream> (f); if (! in->openedOk()) return {}; juce::GZIPDecompressorInputStream z (in.release(), true, juce::GZIPDecompressorInputStream::gzipFormat); return juce::parseXML (z.readEntireStreamAsString()); }
    static juce::XmlElement* find (juce::XmlElement* e, const char* tag) { if (e == nullptr) return nullptr; if (e->hasTagName (tag)) return e; for (auto* c : e->getChildIterator()) if (auto* r = find (c, tag)) return r; return nullptr; }
    static int count (const juce::XmlElement* e, const char* tag) { int n = e->hasTagName (tag); for (auto* c : e->getChildIterator()) n += count (c, tag); return n; }
    static void setV (juce::XmlElement* p, const char* child, const String& v) { if (p != nullptr) if (auto* c = p->getChildByName (child)) c->setAttribute ("Value", v); }
    static std::vector<juce::File>& libraries()      // Live's own library, newest Live first. Tests put their own here
    {
        static std::vector<juce::File> v = [] { std::vector<juce::File> o; juce::Array<juce::File> apps; for (auto& d : { juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Applications"), juce::File ("C:\\ProgramData\\Ableton") }) for (auto& a : d.findChildFiles (juce::File::findDirectories, false, "*Live*")) apps.add (a); apps.sort(); for (int i = apps.size(); --i >= 0;) for (auto* p : { "Contents/App-Resources/Core Library", "Resources/Core Library" }) if (apps[i].getChildFile (p).isDirectory()) o.push_back (apps[i].getChildFile (p)); return o; }(); return v;
    }
    struct Simpler { std::unique_ptr<juce::XmlElement> device, part; bool ok() const { return device != nullptr && part != nullptr; } };
    static Simpler findSimpler()
    {
        for (auto& lib : libraries())
        {
            Simpler s; auto x = load (lib.getChildFile ("Defaults/Instruments/Simpler.adv")); auto* d = find (x.get(), "OriginalSimpler"); if (d == nullptr) continue; s.device = std::make_unique<juce::XmlElement> (*d);
            auto fs = lib.getChildFile ("Devices/Instruments/Simpler").findChildFiles (juce::File::findFiles, true, "*.adv"); fs.sort(); int tried = 0; for (auto& f : fs) { if (++tried > 12) break; auto y = load (f); if (y != nullptr && count (y.get(), "MultiSamplePart") == 1) { s.part = std::make_unique<juce::XmlElement> (*find (y.get(), "MultiSamplePart")); break; } } if (s.ok()) return s;
        }
        return {};
    }
    static void renumber (juce::XmlElement* e, int& next) { if (e->hasAttribute ("Id") && (e->getTagName().endsWith ("Target") || e->getTagName().endsWith ("Pointee"))) e->setAttribute ("Id", next++); for (auto* c : e->getChildIterator()) renumber (c, next); }
    static String simplerXml (const Simpler& S, const LiveTrack& t, const juce::File& dir, int& next)
    {
        juce::XmlElement d (*S.device); d.setAttribute ("Id", 0); auto man = [] (juce::XmlElement* p, const char* a, const char* c, const String& v) { if (p != nullptr) if (auto* x = p->getChildByName (a)) setV (x->getChildByName (c), "Manual", v); };
        // every device gained this in Live 12.4, after the set it goes into was made; Live adds it back as it opens the set
        if (auto* v = d.getChildByName ("ViewData")) d.removeChildElement (v, true); if (auto* l = d.getChildByName ("LastPresetRef")) if (auto* v = l->getChildByName ("Value")) v->deleteAllChildElements(); setV (&d, "UserName", t.name);
        auto* parts = find (&d, "SampleParts"); if (parts == nullptr) return {}; parts->deleteAllChildElements(); auto* p = new juce::XmlElement (*S.part); parts->addChildElement (p); p->setAttribute ("Id", 0); p->setAttribute ("HasImportedSlicePoints", "false"); const int last = std::max (1, t.frames - 1), from = juce::jlimit (0, last - 1, (int) (t.start * (float) t.frames));
        setV (p, "Name", t.name); setV (p, "RootKey", String (t.root)); setV (p, "Detune", "0"); setV (p, "TuneScale", "100"); setV (p, "Panorama", "0"); setV (p, "Volume", "1"); setV (p, "SampleStart", String (from)); setV (p, "SampleEnd", String (last)); for (auto* n : { "SustainLoop", "ReleaseLoop" }) if (auto* l = p->getChildByName (n)) { setV (l, "Start", "0"); setV (l, "End", String (last)); } if (auto* l = p->getChildByName ("SustainLoop")) setV (l, "Mode", "0");
        if (auto* k = p->getChildByName ("KeyRange")) { setV (k, "Min", "0"); setV (k, "Max", "127"); setV (k, "CrossfadeMin", "0"); setV (k, "CrossfadeMax", "127"); }
        auto* r = p->getChildByName ("SampleRef"); if (r == nullptr) return {}; if (auto* c = r->getChildByName ("SourceContext")) c->deleteAllChildElements(); if (auto* f = r->getChildByName ("FileRef")) { setV (f, "RelativePathType", "1"); setV (f, "RelativePath", t.sample.getRelativePathFrom (dir).replaceCharacter ('\\', '/')); setV (f, "Path", t.sample.getFullPathName()); setV (f, "Type", "2"); setV (f, "LivePackName", ""); setV (f, "LivePackId", ""); setV (f, "OriginalFileSize", String (t.sample.getSize())); setV (f, "OriginalCrc", "0"); }
        setV (r, "LastModDate", String (t.sample.getLastModificationTime().toMilliseconds() / 1000)); setV (r, "DefaultDuration", String (t.frames)); setV (r, "DefaultSampleRate", String (t.rate));
        if (auto* w = p->getChildByName ("SampleWarpProperties")) { setV (w, "IsWarped", "false"); if (auto* m = w->getChildByName ("WarpMarkers")) { m->deleteAllChildElements(); for (int i = 0; i < 2; ++i) { auto* q = m->createNewChildElement ("WarpMarker"); q->setAttribute ("Id", i); q->setAttribute ("SecTime", i == 0 ? String ("0") : num ((double) t.frames / t.rate)); q->setAttribute ("BeatTime", i == 0 ? String ("0") : num (2.0 * t.frames / t.rate)); } } if (auto* o = w->getChildByName ("Onsets")) for (auto* c : o->getChildIterator()) if (c->hasTagName ("UserOnsets")) c->deleteAllChildElements(); }
        for (auto* n : { "Filter", "Shaper", "Lfo" }) man (&d, n, "IsOn", "false"); man (&d, "VolumeAndPan", "Volume", "0"); man (&d, "VolumeAndPan", "VolumeVelScale", "1"); man (&d, "VolumeAndPan", "Panorama", "0"); man (&d, "Pitch", "TransposeKey", String ((int) std::floor (t.tune + 0.5f))); man (&d, "Pitch", "TransposeFine", num (juce::roundToInt ((t.tune - std::floor (t.tune + 0.5f)) * 100))); man (d.getChildByName ("Player"), "Reverse", "Manual", "false");
        if (auto* v = d.getChildByName ("VolumeAndPan")) { if (auto* o = v->getChildByName ("OneShotEnvelope")) { setV (o->getChildByName ("FadeInTime"), "Manual", "0"); setV (o->getChildByName ("SustainMode"), "Manual", "0"); setV (o->getChildByName ("FadeOutTime"), "Manual", "0.1000000089"); } if (auto* e = v->getChildByName ("Envelope")) { setV (e->getChildByName ("AttackTime"), "Manual", "0.1000000015"); setV (e->getChildByName ("SustainLevel"), "Manual", "1"); setV (e->getChildByName ("ReleaseTime"), "Manual", num (juce::jlimit (1.0, 20000.0, t.fade * 1000.0))); } }
        if (auto* g = d.getChildByName ("Globals")) { setV (g, "PlaybackMode", t.oneShot ? "1" : "0"); setV (g, "NumVoices", "0"); } renumber (&d, next); return d.toString (juce::XmlElement::TextFormat().withoutHeader());
    }

    String make (const std::vector<LiveTrack>& L, double bpm, double beats, const juce::File& dir, const Simpler& S) const
    {
        const int first = T["first"], step = T["step"]; StringArray tracks; int base = first;
        for (auto& t : L)
        {
            String dev; int next = base + step;
            if (t.what == LiveTrack::simpler && S.ok()) dev = simplerXml (S, t, dir, next);
            else if (t.what == LiveTrack::vst3 || t.what == LiveTrack::au)
            {
                const bool au = t.what == LiveTrack::au; auto info = T[au ? "au" : "vst3"].toString().replace ("Crate Instrument", esc (t.plugin)).replace ("{state}", hex (t.state));
                if (au) info = info.replace ("<ComponentType Value=\"1635085685\" />", "<ComponentType Value=\"" + String ((juce::int64) t.type) + "\" />").replace ("<ComponentSubType Value=\"1130983027\" />", "<ComponentSubType Value=\"" + String ((juce::int64) t.sub) + "\" />").replace ("<ComponentManufacturer Value=\"1131574373\" />", "<ComponentManufacturer Value=\"" + String ((juce::int64) t.manu) + "\" />").replace ("<Manufacturer Value=\"Crate\" />", "<Manufacturer Value=\"" + esc (t.maker) + "\" />");
                else { static const char* was[4] = { "-1412567295", "-1853687061", "1131574373", "1130983027" }; for (int i = 0; i < 4; ++i) info = info.replace ("<Fields." + String (i) + " Value=\"" + was[i] + "\" />", "<Fields." + String (i) + " Value=\"" + String (t.uid[i]) + "\" />"); if (t.control.getSize() > 0) info = info.replace ("<ControllerState />", "<ControllerState>" + hex (t.control) + "</ControllerState>"); }
                dev = T["device"].toString().replace ("{info}", info); if (au) dev = dev.replace ("<PluginDevice ", "<AuPluginDevice ").replace ("</PluginDevice>", "</AuPluginDevice>");
            }
            const auto c = clip (t, beats); tracks.add (ids (T["track"].toString().replace ("{device}", dev).replace ("{sclip}", c).replace ("{aclip}", c).replace ("{name}", esc (t.name)).replace ("{color}", String (t.colour)).replace ("{vol}", num (juce::jlimit (0.0003162277571, 1.99526238, (double) t.gain))).replace ("{pan}", num (t.pan)), base)); base = next;
        }
        return T["set"].toString().replace ("Creator=\"Crate Score\"", "Creator=\"Crate Drop\"").replace ("{tracks}", tracks.joinIntoString ("\n")).replace ("{bpm}", num (bpm)).replace ("{next}", String (base + 1)).replace ("{len}", num (beats)).replace ("{loop}", "true");
    }
    static bool write (const juce::File& f, const String& xml) { f.deleteFile(); juce::FileOutputStream os (f); if (! os.openedOk()) return false; { juce::GZIPCompressorOutputStream z (os, 6, juce::GZIPCompressorOutputStream::windowBitsGZIP); z.write (xml.toRawUTF8(), xml.getNumBytesAsUTF8()); z.flush(); } os.flush(); return f.getSize() > 1000; }
};
// how a JUCE plug-in's Audio Unit keeps its state; also what Logic reads as a preset
inline juce::MemoryBlock auState (const juce::MemoryBlock& st, const String& sub, const String& name)
{
    String x ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n<dict>\n\t<key>jucePluginState</key>\n\t<data>\n\t" + juce::Base64::toBase64 (st.getData(), st.getSize()) + "\n\t</data>\n");
    auto k = [&] (const char* n, juce::uint32 v) { x << "\t<key>" << n << "</key>\n\t<integer>" << String ((juce::int64) v) << "</integer>\n"; }; k ("manufacturer", four ("Crte")); x << "\t<key>name</key>\n\t<string>" << LiveSet::esc (name) << "</string>\n"; k ("subtype", four (sub)); k ("type", four ("aumu")); k ("version", 0); x << "</dict>\n</plist>\n"; return { x.toRawUTF8(), x.getNumBytesAsUTF8() };
}
} // namespace drp
