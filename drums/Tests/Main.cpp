// Checks for Crate Kick and Crate Snare. With a folder as the argument it also saves pictures of the window and every preset as a WAV.
#include "Editor.h"
#include "Render.h"
#include <iostream>
using namespace drum;
static int bad = 0;
static void check (bool ok, const juce::String& s) { if (! ok) { ++bad; std::cout << "FAIL  " << s << "\n"; } }
static float loud (const juce::AudioBuffer<float>& b) { double e = 0, top = 0; const int w = 2400; for (int i = 0; i < b.getNumSamples(); ++i) { const double s = b.getSample (0, i); e += s * s; if (i >= w) { const double o = b.getSample (0, i - w); e -= o * o; } top = std::max (top, e / w); } return (float) (10 * std::log10 (std::max (1e-12, top))); }
static bool sound (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return b.getMagnitude (0, b.getNumSamples()) > 0.05f; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out = argc > 1 ? juce::File (argv[1]) : juce::File(); if (argc > 1) out.createDirectory();
    const auto& ps = presets (kSnare); juce::StringArray names; double slow = 0;
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto p = makePreset (kSnare, i); const auto t1 = juce::Time::getMillisecondCounterHiRes(); auto b = renderPatch (p).mix; const auto t2 = juce::Time::getMillisecondCounterHiRes(); slow = std::max (slow, t2 - t0);
        check (! names.contains (ps[(size_t) i].name), "two presets called " + ps[(size_t) i].name); names.add (ps[(size_t) i].name); check (sound (b) && b.getMagnitude (0, b.getNumSamples()) <= 0.975f, ps[(size_t) i].name + " renders");
        check (std::abs (b.getSample (0, b.getNumSamples() - 1)) < 0.002f, ps[(size_t) i].name + " ends quietly");
        std::cout << ps[(size_t) i].group.paddedRight (' ', 24) << ps[(size_t) i].name.paddedRight (' ', 20) << juce::String (loud (b), 1) << " dB  " << b.getNumSamples() / 48 << " ms  pick " << juce::String (t1 - t0, 0) << " render " << juce::String (t2 - t1, 0) << " ms";
        for (auto& l : p.layer) if (l.used()) std::cout << "  | " << l.name << " " << juce::String (l.p[lDelay], 1) << (l.flip ? " flip" : ""); std::cout << "\n";
        if (argc > 1) pkit::writeWav (out.getChildFile (ps[(size_t) i].name + ".wav"), b, kRate);
    }
    check (pkit::matchDesign (ps[0].make().design, juce::AudioBuffer<float> (1, 9000), 48000).p[0] > 0, "copying silence does nothing");
    std::cout << "slowest preset " << juce::String (slow, 0) << " ms\n";
    for (auto& e : extras()) { const auto a = makeExtra (e.name); check (a != nullptr && sound (*a), juce::String ("built-in ") + e.name); }

    // following the keys: an octave up is twice the pitch
    { auto p = makePreset (kSnare, 0); p.designOn = true; p.design = kSnare ? pkit::snarePresets()[0] : tomDesigns()[1]; for (auto& l : p.layer) l.clear(); const float a = feltDesign (p, 0).tailHz(), b = feltDesign (p, 12).tailHz(); check (std::abs (b / a - 2) < 0.01f, "an octave up"); if (! kSnare) { auto m = std::make_shared<juce::AudioBuffer<float>> (renderPatch (p, 7).mix); const float hz = pitchOf (m, kRate, false); check (std::abs (12 * std::log2 (hz / (a * std::exp2 (7.0f / 12)))) < 0.7f, "the tom is in tune: " + juce::String (hz)); } }

    // a sample laid over its own opposite: Line up must find the flip, or the shift
    { Patch p (kSnare); p.design = (kSnare ? pkit::snarePresets()[3] : pkit::kickPresets()[1]); auto a = std::make_shared<juce::AudioBuffer<float>> (renderPatch (p).mix); juce::AudioBuffer<float> c (2, a->getNumSamples() + 120); c.clear(); for (int k = 0; k < 2; ++k) c.addFrom (k, 120, *a, k, 0, a->getNumSamples(), -1.0f); p.layer[0].setAudio (std::make_shared<juce::AudioBuffer<float>> (c), kRate, "x", "x", false); const float before = loud (renderPatch (p).mix); lineUp (p, 0); const float after = loud (renderPatch (p).mix); check (after > before - 0.01f && std::abs (p.layer[0].p[lDelay] + 2.5f) < 0.4f && p.layer[0].flip, "line up: " + juce::String (before) + " to " + juce::String (after) + ", " + juce::String (p.layer[0].p[lDelay]) + (p.layer[0].flip ? " flipped" : "")); }

    // saved and opened again, with a sample inside
    Processor pr; pr.prepareToPlay (44100, 512); const auto wav = juce::File::createTempFile (".wav"); { juce::AudioBuffer<float> b (2, 22050); juce::Random r (3); for (int i = 0; i < 22050; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, std::exp (-(float) i / 3000.0f) * (r.nextFloat() - 0.5f)); pkit::writeWav (wav, b, 44100); }
    check (pr.loadInto (2, wav, false), "load a sample"); pr.patch.layer[2].p[lPitch] = 3; pr.patch.fin[fClip] = 0.3f; pr.patch.feel[eWeight] = 0.4f; pr.edited (false); check (pr.waitUntilReady (3000), "ready"); juce::MemoryBlock st; pr.getStateInformation (st); std::cout << "state " << st.getSize() / 1024 << " KB\n";
    { Processor q; q.setStateInformation (st.getData(), (int) st.getSize()); q.prepareToPlay (44100, 512); check (q.patch.layer[2].used() && q.patch.layer[2].p[lPitch] == 3, "the sample came back"); const auto a = pr.picture()->mix, b = q.picture()->mix; float d = 0; check (a.getNumSamples() == b.getNumSamples(), "same length"); for (int i = 0; i < std::min (a.getNumSamples(), b.getNumSamples()); ++i) d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); check (d < 0.002f, "same sound: " + juce::String (d)); juce::MemoryBlock junk ("nonsense", 8); q.setStateInformation (junk.getData(), 8); check (q.patch.layer[2].used(), "junk is ignored"); for (int k = 0; k < 200; ++k) { juce::MemoryBlock m (st); juce::Random r (k); for (int j = 0; j < 6; ++j) ((char*) m.getData())[r.nextInt ((int) m.getSize())] = (char) r.nextInt (256); q.setStateInformation (m.getData(), (int) m.getSize()); } q.waitUntilReady (5000); }
    check (pr.canUndo() && pr.undo() , "undo"); pr.redo();

    // playing: in time, not clipping, and the same note twice cuts the first
    for (double rate : { 44100.0, 48000.0, 96000.0 }) { Processor q; q.prepareToPlay (rate, 256); juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 100); q.processBlock (b, m); check (b.getMagnitude (0, 99) == 0 && b.getMagnitude (100, 156) > 0.01f, "starts on its sample at " + juce::String (rate)); float top = 0; for (int i = 0; i < 400; ++i) { m.clear(); if (i % 20 == 0) m.addEvent (juce::MidiMessage::noteOn (1, 30 + i % 30, 0.3f + 0.1f * (float) (i % 7)), i % 256); q.processBlock (b, m); top = std::max (top, b.getMagnitude (0, 256)); } check (top > 0.1f && top < 1.3f, "level while playing " + juce::String (top)); }

    // turning every knob at random never breaks it
    { juce::Random r (9); for (int k = 0; k < 60; ++k) { Patch p = makePreset (kSnare, r.nextInt ((int) ps.size())); for (int i = 0; i < pkit::numDesignParams (kSnare); ++i) { const auto& q = pkit::designParams (kSnare)[i]; p.design.p[i] = q.lo + r.nextFloat() * (q.hi - q.lo); } if (kSnare == false) p.design.p[pkit::kClickType] = (float) r.nextInt (4); for (auto& l : p.layer) if (l.used()) for (int i = 0; i < kNumLayerP; ++i) l.p[i] = layerParam (i).lo + r.nextFloat() * (layerParam (i).hi - layerParam (i).lo); for (int i = 0; i < kNumFinishP; ++i) p.fin[i] = finishParam (i).lo + r.nextFloat() * (finishParam (i).hi - finishParam (i).lo); for (auto& f : p.feel) f = r.nextFloat() * 2 - 1; const auto b = renderPatch (p, (float) (r.nextInt (60) - 30)).mix; bool ok = b.getNumSamples() > 0; for (int i = 0; i < b.getNumSamples(); ++i) ok = ok && std::abs (b.getSample (0, i)) < 1.0f; check (ok, "random knobs " + juce::String (k)); }
      Patch p (kSnare); for (int k = 0; k < 60; ++k) { if (k % 2) vary (p, r); else fresh (p, r); check (sound (renderPatch (p).mix), "New and Vary " + juce::String (k)); } }

    const auto t = juce::Time::getMillisecondCounterHiRes(); { Processor q; std::unique_ptr<juce::AudioProcessorEditor> e (q.createEditor()); std::cout << "window opens in " << juce::String (juce::Time::getMillisecondCounterHiRes() - t, 0) << " ms\n"; }
    if (argc > 1)
    {
        Processor q; q.prepareToPlay (48000, 512); std::unique_ptr<Editor> e (static_cast<Editor*> (q.createEditor())); auto shot = [&] (const char* n) { q.waitUntilReady (4000); e->pic = q.picture(); e->refresh(); const auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f); const auto f = out.getChildFile (juce::String (n) + (kSnare ? "-snare.png" : "-kick.png")); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
        shot ("1-design"); q.loadInto (2, wav, false); e->select (3); shot ("2-layer"); e->select (4); shot ("3-empty"); e->select (5); e->say ("Saved Front line in Music/Crate Kick/Hits"); shot ("4-finish"); e->setSize (960, 620); e->select (0); shot ("5-small"); e->select (1); shot ("6-small-layer"); e->setSize (1600, 1000); shot ("7-big");
        if (! kSnare) { e->setSize (1040, 700); for (int i = 0; i < (int) ps.size(); ++i) if (ps[(size_t) i].name == "Floor tom") q.usePreset (i); e->select (0); shot ("8-tom"); }
    }
    wav.deleteFile(); std::cout << (bad == 0 ? "All passed\n" : juce::String (bad) + " FAILED\n"); return bad != 0;
}
