// Crate Drop - finding the instruments on this computer, and reading what a DAW needs to load one again on a track of its own
#pragma once
#include "Live.h"
#if JUCE_MAC
 // Apple's headers have a Point and a Component of their own, which clash with JUCE's. Renamed while they're read, the way JUCE does it
 #define Point AppleOldPoint
 #define Component AppleOldComponent
 #include <CoreFoundation/CoreFoundation.h>
 #undef Point
 #undef Component
#endif

namespace drp
{
#if JUCE_WINDOWS
static const char* const kLib = "*.vst3";
#else
[[maybe_unused]] static const char* const kLib = "*.so";
#endif
struct Found { String name, maker, format, ident; };      // ident: a file, or an Audio Unit's own id
// listing never loads a plug-in, so one that crashes can't take the DAW with it. Audio Units say what they are; a VST3 may or may not
inline std::vector<Found> findInstruments (juce::AudioPluginFormatManager& m)
{
    std::vector<Found> o;
    for (auto* f : m.getFormats())
    {
        const bool au = f->getName() == "AudioUnit"; const auto ids = f->searchPathsForPlugins (f->getDefaultLocationsToSearch(), true, false);
        for (auto& id : ids)
        {
            if (au) { if (! id.startsWith ("AudioUnit:Synths/")) continue; auto n = f->getNameOfPluginFromIdentifier (id); String maker = n.contains (": ") ? n.upToFirstOccurrenceOf (": ", false, false) : String(); if (maker.isNotEmpty()) n = n.fromFirstOccurrenceOf (": ", false, false); if (n == "Crate Drop") continue; o.push_back ({ n, maker, "AudioUnit", id }); }
            else
            {
                const juce::File p (id); const auto n = p.getFileNameWithoutExtension(); if (n == "Crate Drop") continue; String kind, maker; for (auto* w : { "Contents/Resources/moduleinfo.json", "Contents/moduleinfo.json" }) { const auto j = p.getChildFile (w); if (! j.existsAsFile()) continue; const auto t = j.loadFileAsString(); kind = t.contains ("\"Instrument\"") ? "yes" : "no"; if (t.contains ("\"Vendor\"")) maker = t.fromFirstOccurrenceOf ("\"Vendor\"", false, false).fromFirstOccurrenceOf ("\"", false, false).upToFirstOccurrenceOf ("\"", false, false); }
                if (kind == "no") continue; o.push_back ({ n, maker, kind == "yes" ? "VST3" : "VST3?", id });
            }
        }
    }
    // an Audio Unit of the same name settles whether an unlabelled VST3 is an instrument
    std::set<String> synths; for (auto& x : o) if (x.format == "AudioUnit") synths.insert (x.name); for (auto& x : o) if (x.format == "VST3?" && synths.count (x.name)) x.format = "VST3";
    std::stable_sort (o.begin(), o.end(), [] (const Found& a, const Found& b) { return a.name.compareNatural (b.name) < 0; }); return o;
}

// a VST3's own 16-byte id, read from the plug-in itself. This is the published VST3 interface, cut down to the calls needed
namespace vst3
{
    struct ClassInfo { char cid[16]; juce::int32 many; char category[32]; char name[64]; };
   #if JUCE_WINDOWS
    #define DRP_CALL __stdcall
   #else
    #define DRP_CALL
   #endif
    struct Factory { virtual juce::int32 DRP_CALL query (const char*, void**) = 0; virtual juce::uint32 DRP_CALL add() = 0; virtual juce::uint32 DRP_CALL release() = 0; virtual juce::int32 DRP_CALL info (void*) = 0; virtual juce::int32 DRP_CALL count() = 0; virtual juce::int32 DRP_CALL get (juce::int32, ClassInfo*) = 0; virtual juce::int32 DRP_CALL make (const char*, const char*, void**) = 0; };
    // only for a plug-in that is already loaded: the module is running, so asking it again is safe
    inline bool classId (const juce::File& bundle, const String& name, juce::int32* out)
    {
        juce::File bin = bundle; if (bundle.isDirectory()) { const auto n = bundle.getFileNameWithoutExtension();
           #if JUCE_MAC
            auto fs = bundle.getChildFile ("Contents/MacOS").findChildFiles (juce::File::findFiles, false); bin = bundle.getChildFile ("Contents/MacOS").getChildFile (n); if (! bin.existsAsFile() && ! fs.isEmpty()) bin = fs[0];
           #else
            auto fs = bundle.getChildFile ("Contents").findChildFiles (juce::File::findFiles, true, kLib); if (! fs.isEmpty()) bin = fs[0];
           #endif
        }
        juce::DynamicLibrary lib; if (! lib.open (bin.getFullPathName())) return false; using Get = Factory* (DRP_CALL*)(); auto get = (Get) lib.getFunction ("GetPluginFactory"); if (get == nullptr) return false; auto* f = get(); if (f == nullptr) return false; bool ok = false; const int n = f->count();
        for (int pass = 0; pass < 2 && ! ok; ++pass) for (int i = 0; i < n && ! ok; ++i) { ClassInfo c {}; if (f->get (i, &c) != 0 || String (c.category) != "Audio Module Class" || (pass == 0 && String::fromUTF8 (c.name) != name)) continue;
           #if JUCE_WINDOWS
            juce::uint32 a; juce::uint16 b, d; std::memcpy (&a, c.cid, 4); std::memcpy (&b, c.cid + 4, 2); std::memcpy (&d, c.cid + 6, 2); out[0] = (juce::int32) a; out[1] = (juce::int32) (((juce::uint32) b << 16) | d); for (int k = 2; k < 4; ++k) out[k] = (juce::int32) juce::ByteOrder::bigEndianInt (c.cid + k * 4);
           #else
            for (int k = 0; k < 4; ++k) out[k] = (juce::int32) juce::ByteOrder::bigEndianInt (c.cid + k * 4);
           #endif
            ok = true; }
        f->release(); return ok;
    }
}
inline juce::MemoryBlock plistAsText (const juce::MemoryBlock& m)
{
   #if JUCE_MAC
    if (auto d = CFDataCreate (nullptr, (const UInt8*) m.getData(), (CFIndex) m.getSize())) { juce::MemoryBlock o; if (auto p = CFPropertyListCreateWithData (nullptr, d, kCFPropertyListImmutable, nullptr, nullptr)) { if (auto x = CFPropertyListCreateData (nullptr, p, kCFPropertyListXMLFormat_v1_0, 0, nullptr)) { o.append (CFDataGetBytePtr (x), (size_t) CFDataGetLength (x)); CFRelease (x); } CFRelease (p); } CFRelease (d); if (o.getSize() > 0) return o; }
   #endif
    return m;
}
// puts a running plug-in on a track, exactly as it is now
inline bool describe (juce::AudioPluginInstance& p, LiveTrack& t)
{
    const auto d = p.getPluginDescription(); t.plugin = d.name; t.maker = d.manufacturerName; juce::MemoryBlock m; p.getStateInformation (m);
    if (d.pluginFormatName == "AudioUnit") { const auto c = StringArray::fromTokens (d.fileOrIdentifier.fromLastOccurrenceOf ("/", false, false), ",", ""); if (c.size() != 3) return false; t.what = LiveTrack::au; t.type = four (c[0]); t.sub = four (c[1]); t.manu = four (c[2]); t.state = plistAsText (m); return true; }
    if (d.pluginFormatName != "VST3" || ! vst3::classId (juce::File (d.fileOrIdentifier), d.name, t.uid)) return false; t.what = LiveTrack::vst3; if (auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize())) { auto get = [&] (const char* n, juce::MemoryBlock& b) { if (auto* e = x->getChildByName (n)) b.fromBase64Encoding (e->getAllSubText()); }; get ("IComponent", t.state); get ("IEditController", t.control); } return true;
}
} // namespace drp
