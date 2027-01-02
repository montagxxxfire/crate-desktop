// Crate Score - an Ableton Live Set: a track for each part, with Crate Instrument on it already playing the right sound
#pragma once
#include "Parts.h"
#include "Engine.h"

namespace cs
{
struct LiveSet12
{
    juce::var T; LiveSet12()
    {
        juce::GZIPDecompressorInputStream z (new juce::MemoryInputStream (BinaryData::live_json_gz, (size_t) BinaryData::live_json_gzSize, false), true, juce::GZIPDecompressorInputStream::gzipFormat); T = juce::JSON::parse (z.readEntireStreamAsString());
    }
    static juce::String num (double v) { juce::String s (v, 9); while (s.endsWithChar ('0')) s = s.dropLastCharacters (1); return s.endsWithChar ('.') ? s.dropLastCharacters (1) : s; }
    static juce::String esc (const juce::String& s) { return s.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;"); }
    static juce::String hex (const juce::MemoryBlock& m) { static const char* H = "0123456789ABCDEF"; juce::String s; s.preallocateBytes (m.getSize() * 2 + m.getSize() / 20); std::string o; for (size_t i = 0; i < m.getSize(); ++i) { if (i % 40 == 0) o += '\n'; const auto b = (juce::uint8) m[i]; o += H[b >> 4]; o += H[b & 15]; } o += '\n'; return juce::String (o); }
    // an Audio Unit keeps its state in a property list
    static juce::MemoryBlock plist (const juce::MemoryBlock& st)
    {
        juce::String x ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n<dict>\n\t<key>jucePluginState</key>\n\t<data>\n\t" + juce::Base64::toBase64 (st.getData(), st.getSize()) + "\n\t</data>\n");
        auto k = [&] (const char* n, juce::uint32 v) { x << "\t<key>" << n << "</key>\n\t<integer>" << juce::String ((juce::int64) v) << "</integer>\n"; }; auto cc = [] (const char* c) { return ((juce::uint32) c[0] << 24) | ((juce::uint32) c[1] << 16) | ((juce::uint32) c[2] << 8) | (juce::uint32) c[3]; };
        k ("manufacturer", cc ("Crte")); x << "\t<key>name</key>\n\t<string>Untitled</string>\n"; k ("subtype", cc ("Cins")); k ("type", cc ("aumu")); k ("version", 0); x << "</dict>\n</plist>\n"; return { x.toRawUTF8(), x.getNumBytesAsUTF8() };
    }
    // {+12} in a template is an id that has to be different on every track
    static juce::String ids (const juce::String& s, int base)
    {
        std::string o; const std::string a = s.toStdString(); o.reserve (a.size() + 4096); size_t i = 0; for (;;) { const size_t k = a.find ("{+", i); if (k == std::string::npos) { o.append (a, i, std::string::npos); break; } const size_t e = a.find ('}', k); o.append (a, i, k - i); o += std::to_string (base + std::stoi (a.substr (k + 2, e - k - 2))); i = e + 1; } return juce::String::fromUTF8 (o.data(), (int) o.size());
    }
    struct Note { double t, d; int p, v; };
    juce::String clip (const std::vector<Note>& N, double len, bool loop, const juce::String& nm, int colour, int id) const
    {
        std::map<int, std::vector<Note>, std::greater<int>> K; for (auto& n : N) if (n.t < len - 1e-6) K[juce::jlimit (0, 127, n.p)].push_back (n); juce::String keys; int k = 0, note = 1;
        for (auto& q : K)
        {
            auto& L = q.second; std::stable_sort (L.begin(), L.end(), [] (auto& a, auto& b) { return a.t < b.t; }); keys << "<KeyTrack Id=\"" << k++ << "\">\n<Notes>\n";
            for (size_t i = 0; i < L.size(); ++i) { if (i + 1 < L.size() && L[i + 1].t - L[i].t < 0.001) continue; double d = std::min (L[i].d, len - L[i].t); if (i + 1 < L.size()) d = std::min (d, L[i + 1].t - L[i].t); keys << "<MidiNoteEvent Time=\"" << num (L[i].t) << "\" Duration=\"" << num (std::max (0.01, d)) << "\" Velocity=\"" << juce::jlimit (1, 127, L[i].v) << "\" OffVelocity=\"64\" NoteId=\"" << note++ << "\" />\n"; }
            keys << "</Notes>\n<MidiKey Value=\"" << q.first << "\" />\n</KeyTrack>\n";
        }
        return T["clip"].toString().replace ("{keys}", "\n" + keys).replace ("{nextnote}", juce::String (note)).replace ("{len}", num (len)).replace ("{loop}", loop ? "true" : "false").replace ("{name}", esc (nm)).replace ("{color}", juce::String (colour)).replace ("{cid}", juce::String (id));
    }
    juce::String make (const PartList& L, const std::vector<std::vector<Note>>& notes, double bpm, bool au) const
    {
        const int first = T["first"], step = T["step"]; juce::StringArray tracks; int base = first; static const int COL[] = { 1, 8, 17, 26, 11, 20, 13 };
        for (size_t i = 0; i < L.parts.size(); ++i)
        {
            auto& p = L.parts[i]; const int n = sounds().number (p.id, 0), colour = COL[p.id == "fx" ? 4 : insInfo (n).family % 7]; auto st = instrumentState (p, L.room); if (au) st = plist (st);
            const auto info = T[au ? "au" : "vst3"].toString().replace ("{state}", hex (st)); auto dev = T["device"].toString().replace ("{info}", info); if (au) dev = dev.replace ("<PluginDevice ", "<AuPluginDevice ").replace ("</PluginDevice>", "</AuPluginDevice>");
            const auto c = clip (notes[i], L.beats, L.loop, p.nm, colour, 0); tracks.add (ids (T["track"].toString().replace ("{device}", dev).replace ("{sclip}", c).replace ("{aclip}", c).replace ("{name}", esc (p.nm)).replace ("{color}", juce::String (colour)).replace ("{vol}", num (juce::jlimit (0.0003162277571, 1.99526238, (double) p.g))).replace ("{pan}", num (p.pan * 0.8)), base)); base += step;
        }
        return T["set"].toString().replace ("{tracks}", tracks.joinIntoString ("\n")).replace ("{bpm}", num (bpm)).replace ("{next}", juce::String (base + 1)).replace ("{len}", num (L.beats)).replace ("{loop}", L.loop ? "true" : "false");
    }
    static bool write (const juce::File& f, const juce::String& xml) { f.deleteFile(); juce::FileOutputStream os (f); if (! os.openedOk()) return false; { juce::GZIPCompressorOutputStream z (os, 6, juce::GZIPCompressorOutputStream::windowBitsGZIP); z.write (xml.toRawUTF8(), xml.getNumBytesAsUTF8()); z.flush(); } os.flush(); return f.getSize() > 1000; }
};
} // namespace cs
