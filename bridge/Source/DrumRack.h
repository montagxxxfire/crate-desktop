#pragma once
// Ableton Drum Rack (.adg) presets for PocketKit kits.
// An .adg is gzipped XML, and Live is strict about which elements it holds and in what order. So rather
// than write one from nothing, this copies a Drum Rack that ships with Live on this computer (one whose
// pads each hold a single Simpler or Sampler), keeps its structure, and only changes values: each pad's
// sample file, length, note and name. Unused pads are removed. If no Live install is found it returns false
// and the caller falls back to plain samples (Live builds a Drum Rack when several samples are dropped on it).
#include <JuceHeader.h>
#include <vector>

namespace adg
{
    struct Pad { juce::String name; juce::File file; int note = 36; int frames = 0; double rate = 44100.0; int choke = 0; };   // choke: pads in the same group cut each other off

    inline void collect (juce::XmlElement* e, const char* tag, std::vector<juce::XmlElement*>& out)
    {
        if (e == nullptr) return;
        if (e->hasTagName (tag)) out.push_back (e);
        for (auto* c : e->getChildIterator()) collect (c, tag, out);
    }
    // pads directly in the rack, not pads of racks nested inside a pad
    inline void collectTop (juce::XmlElement* e, std::vector<juce::XmlElement*>& out)
    {
        if (e == nullptr) return;
        if (e->hasTagName ("DrumBranchPreset")) { out.push_back (e); return; }
        for (auto* c : e->getChildIterator()) collectTop (c, out);
    }
    // empty every element with this name. One inside another goes with it, so it must never be visited again:
    // doing that to a list collected beforehand is what crashed Live (racks nested in a kit's send effects)
    inline void emptyAll (juce::XmlElement* e, const char* tag)
    {
        if (e == nullptr) return;
        if (e->hasTagName (tag)) { e->deleteAllChildElements(); return; }
        for (auto* c : e->getChildIterator()) emptyAll (c, tag);
    }
    inline void setV (juce::XmlElement* parent, const char* child, const juce::String& v)
    {
        if (parent == nullptr) return;
        if (auto* c = parent->getChildByName (child)) c->setAttribute ("Value", v);
    }
    inline std::unique_ptr<juce::XmlElement> load (const juce::File& f)
    {
        auto in = std::make_unique<juce::FileInputStream> (f);
        if (! in->openedOk()) return {};
        juce::GZIPDecompressorInputStream gz (in.release(), true, juce::GZIPDecompressorInputStream::gzipFormat);
        const auto text = gz.readEntireStreamAsString();
        if (text.isEmpty()) return {};
        return juce::parseXML (text);
    }
    // a pad we can safely refill: one sampler device, one sample, and a plain file path (Live 11 and later)
    inline bool usable (juce::XmlElement* b)
    {
        std::vector<juce::XmlElement*> refs, parts;
        collect (b, "SampleRef", refs);
        collect (b, "MultiSamplePart", parts);
        if (refs.empty() || parts.size() > 1) return false;
        for (auto* r : refs) { auto* fr = r->getChildByName ("FileRef"); if (fr == nullptr || fr->getChildByName ("Path") == nullptr) return false; }
        auto* dp = b->getChildByName ("DevicePresets");
        return dp == nullptr || dp->getNumChildElements() == 1;
    }
    inline int usableCount (juce::XmlElement* root)
    {
        std::vector<juce::XmlElement*> br;
        collectTop (root, br);
        int n = 0;
        for (auto* b : br) if (usable (b)) ++n;
        return n;
    }

    // look for a factory Drum Rack kit in Live's Core Library or the user's Ableton folders
    inline juce::File findTemplate (int need = 8)
    {
        static juce::File cached;
        static bool searched = false;
        if (searched) return cached;
        searched = true;
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
        auto note = home.getChildFile ("Music/Crate/.bridge/rack-template.txt");
        if (note.existsAsFile()) { juce::File f (note.loadFileAsString().trim()); if (f.existsAsFile()) { cached = f; return cached; } }
        juce::Array<juce::File> roots;
        for (auto& app : juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).findChildFiles (juce::File::findDirectories, false, "*Ableton*"))
        {
            roots.add (app.getChildFile ("Contents/App-Resources/Core Library"));
            roots.add (app.getChildFile ("Resources/Core Library"));   // Windows layout
        }
        roots.add (juce::File ("C:\\ProgramData\\Ableton"));
        roots.add (home.getChildFile ("Music/Ableton"));
        roots.add (home.getChildFile ("Documents/Ableton"));
        juce::Array<juce::File> cands;
        for (auto& r : roots)
        {
            if (! r.isDirectory()) continue;
            for (auto& f : r.findChildFiles (juce::File::findFiles, true, "*.adg"))
            {
                const auto p = f.getFullPathName();
                if (! p.containsIgnoreCase ("drum")) continue;
                // simple sampled kits first: their pads hold one Simpler each (drum-machine kits nest racks in every pad)
                if (p.endsWith ("Boom Bap Kit.adg")) cands.insert (0, f);
                else if (p.contains ("/Sampled/") || p.contains ("/Acoustic/")) cands.insert (juce::jmin (1, cands.size()), f);
                else cands.add (f);
            }
            if (cands.size() > 400) break;
        }
        int tried = 0;
        for (auto& f : cands)
        {
            if (++tried > 40) break;
            auto x = load (f);
            if (x != nullptr && usableCount (x.get()) >= need) { cached = f; note.getParentDirectory().createDirectory(); note.replaceWithText (f.getFullPathName()); return cached; }
        }
        return cached;
    }

    // write a Drum Rack holding these pads to 'out'; returns false if there was no template to copy
    inline bool write (const juce::File& out, std::vector<Pad> pads, const juce::String& rackName)
    {
        const auto tpl = findTemplate ((int) pads.size());
        if (! tpl.existsAsFile()) return false;
        auto root = load (tpl);
        if (root == nullptr) return false;
        // the factory kit's own send effects (EQ, bit reduction, compressor, Drum Buss...) are not part of this kit.
        // They go first, before anything below holds on to a piece of the tree
        emptyAll (root.get(), "ReturnBranchPresets"); emptyAll (root.get(), "SendInfos");
        std::vector<juce::XmlElement*> br, ok;
        collectTop (root.get(), br);
        for (auto* b : br) if (usable (b)) ok.push_back (b);
        if (ok.empty()) return false;
        // more pads than the kit has: copies of its last usable one, each with a number of its own
        if (pads.size() > ok.size())
        {
            auto* last = ok.back(); auto* home = root->findParentElementOf (last); if (home == nullptr) return false;
            int id = 0; for (auto* b : br) id = juce::jmax (id, b->getIntAttribute ("Id"));
            for (auto* after = last; ok.size() < pads.size();) { auto* c = new juce::XmlElement (*last); c->setAttribute ("Id", ++id); int at = 0; for (auto* q : home->getChildIterator()) { ++at; if (q == after) break; } home->insertChildElement (c, at); after = c; ok.push_back (c); }
        }
        std::vector<juce::XmlElement*> keep (ok.begin(), ok.begin() + (long) pads.size());
        for (auto* b : br)
            if (std::find (keep.begin(), keep.end(), b) == keep.end())
                if (auto* p = root->findParentElementOf (b)) p->removeChildElement (b, true);
        const auto dir = out.getParentDirectory();
        for (size_t i = 0; i < pads.size(); ++i)
        {
            auto* b = keep[i];
            const auto& pd = pads[i];
            setV (b, "Name", pd.name);
            setV (b->getChildByName ("ZoneSettings"), "ReceivingNote", juce::String (128 - pd.note));   // Live stores pad notes as 128 - note
            setV (b->getChildByName ("ZoneSettings"), "ChokeGroup", juce::String (pd.choke));
            emptyAll (b, "SourceContext");      // drop the references back to Live's own sample, before listing what's left
            std::vector<juce::XmlElement*> refs, parts;
            collect (b, "SampleRef", refs);
            collect (b, "MultiSamplePart", parts);
            for (auto* r : refs)
            {
                auto* fr = r->getChildByName ("FileRef");
                setV (fr, "RelativePathType", "1");
                setV (fr, "RelativePath", pd.file.getRelativePathFrom (dir).replaceCharacter ('\\', '/'));
                setV (fr, "Path", pd.file.getFullPathName());
                setV (fr, "Type", "2");
                setV (fr, "LivePackName", "");
                setV (fr, "LivePackId", "");
                setV (fr, "OriginalFileSize", juce::String (pd.file.getSize()));
                setV (fr, "OriginalCrc", "0");
                setV (r, "LastModDate", juce::String (pd.file.getLastModificationTime().toMilliseconds() / 1000));
                setV (r, "DefaultDuration", juce::String (pd.frames));
                setV (r, "DefaultSampleRate", juce::String ((int) pd.rate));
            }
            // the sampler on each pad back to neutral, so the pad sounds like the file: 0 dB, full velocity,
            // no transpose, filter, shaper or LFO, one-shot playback that plays the whole sample, one voice (a new hit cuts the last)
            std::vector<juce::XmlElement*> sims;
            collect (b, "OriginalSimpler", sims);
            for (auto* sm : sims)
            {
                auto man = [sm] (const char* a, const char* c, const juce::String& v) { if (auto* x = sm->getChildByName (a)) setV (x->getChildByName (c), "Manual", v); };
                man ("Filter", "IsOn", "false");
                man ("Shaper", "IsOn", "false");
                man ("Lfo", "IsOn", "false");
                man ("VolumeAndPan", "Volume", "0");
                man ("VolumeAndPan", "VolumeVelScale", "1");
                man ("VolumeAndPan", "Panorama", "0");
                man ("VolumeAndPan", "PanoramaRnd", "0");
                man ("Pitch", "TransposeKey", "0");
                man ("Pitch", "TransposeFine", "0");
                man ("Player", "Reverse", "false");
                if (auto* vp = sm->getChildByName ("VolumeAndPan"))
                    if (auto* os = vp->getChildByName ("OneShotEnvelope"))
                    {
                        setV (os->getChildByName ("FadeInTime"), "Manual", "0");
                        setV (os->getChildByName ("SustainMode"), "Manual", "0");
                        setV (os->getChildByName ("FadeOutTime"), "Manual", "0.1000000089");
                    }
                auto* gl = sm->getChildByName ("Globals");
                setV (gl, "PlaybackMode", "1");
                setV (gl, "NumVoices", "0");
                setV (gl, "SpreadAmount", "0");
                setV (gl, "KeyZoneShift", "0");
            }
            // the pad's own mixer: unity level, centre
            std::vector<juce::XmlElement*> mixers;
            collect (b, "AudioBranchMixerDevice", mixers);
            for (auto* mx : mixers)
            {
                setV (mx->getChildByName ("Volume"), "Manual", "1");
                setV (mx->getChildByName ("Panorama"), "Manual", "0");
            }
            std::vector<juce::XmlElement*> warp;
            collect (b, "IsWarped", warp);
            for (auto* w : warp) w->setAttribute ("Value", "false");
            for (auto* p : parts)
            {
                setV (p, "Name", pd.name);
                setV (p, "SampleStart", "0");
                setV (p, "SampleEnd", juce::String (juce::jmax (1, pd.frames - 1)));
                setV (p, "RootKey", "60");
                setV (p, "Detune", "0");
                setV (p, "TuneScale", "100");
                setV (p, "Panorama", "0");
                setV (p, "Volume", "1");
                for (auto* lp : { "SustainLoop", "ReleaseLoop" })
                    if (auto* l = p->getChildByName (lp)) { setV (l, "Start", "0"); setV (l, "End", juce::String (juce::jmax (1, pd.frames - 1))); }
            }
        }
        std::vector<juce::XmlElement*> dg;
        collect (root.get(), "DrumGroupDevice", dg);
        if (! dg.empty()) setV (dg.front(), "UserName", rackName);
        const auto text = root->toString();
        out.deleteFile();
        juce::FileOutputStream fo (out);
        if (! fo.openedOk()) return false;
        {
            juce::GZIPCompressorOutputStream gz (fo, 9, juce::GZIPCompressorOutputStream::windowBitsGZIP);
            gz.writeText (text, false, false, nullptr);
            gz.flush();
        }
        fo.flush();
        return true;
    }

    // beats/bpm: an ACID chunk, so the DAW knows the loop's length and tempo and doesn't guess (Live warps it right);
    // oneShot: marked as a one-shot, so the DAW plays it as it is, without warping
    inline bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double rate, double beats = 0.0, double bpm = 0.0, bool oneShot = false)
    {
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (new juce::FileOutputStream (f));
        juce::WavAudioFormat wav;
        juce::StringPairArray meta;
        if (oneShot || (beats > 0.0 && bpm > 0.0))
        {
            meta.set (juce::WavAudioFormat::acidizerFlag, "1");
            meta.set (juce::WavAudioFormat::acidOneShot, oneShot ? "1" : "0");
            meta.set (juce::WavAudioFormat::acidStretch, oneShot ? "0" : "1");
            if (! oneShot)
            {
                meta.set (juce::WavAudioFormat::acidBeats, juce::String (juce::roundToInt (beats)));
                meta.set (juce::WavAudioFormat::acidTempo, juce::String (bpm, 3));
                meta.set (juce::WavAudioFormat::acidNumerator, "4");
                meta.set (juce::WavAudioFormat::acidDenominator, "4");
            }
        }
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (stream.get(), rate, (unsigned int) b.getNumChannels(), 32, meta, 0));   // 32-bit float: no rounding, no clipping
        if (w == nullptr) return false;
        stream.release();
        return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
}
