// Longlight's checks: every sound plays, the tables swap without a click, songs reopen the same, and pictures of the window.
#include "../Source/Plugin.h"
#include <iostream>
using namespace juce; using namespace high;
static int failed = 0;
static void check (bool ok, const String& s) { std::cout << (ok ? "  ok    " : "  FAIL  ") << s << std::endl; if (! ok) ++failed; }
static AudioBuffer<float> play (LonglightProcessor& p, std::vector<int> notes, double secs, double off, int block = 512)
{
    const int n = (int) (secs * 48000); AudioBuffer<float> o (2, n); o.clear();
    for (int at = 0; at < n; at += block) { const int m = jmin (block, n - at); AudioBuffer<float> b (2, m); b.clear(); MidiBuffer mb; if (at == 0) for (int k : notes) mb.addEvent (MidiMessage::noteOn (1, k, 0.8f), 0); const int q = (int) (off * 48000); if (q >= at && q < at + m) for (int k : notes) mb.addEvent (MidiMessage::noteOff (1, k), q - at); p.processBlock (b, mb); for (int c = 0; c < 2; ++c) o.copyFrom (c, at, b, c, 0, m); } return o;
}
static void settle (LonglightProcessor& p) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 600; ++i) { b.clear(); MidiBuffer m; p.processBlock (b, m); Thread::sleep (3); if (i > 30 && p.tablesReady()) break; } for (int i = 0; i < 30; ++i) { b.clear(); MidiBuffer m; p.processBlock (b, m); } }
static void shot (Component& c, const File& f, float s = 1.5f) { auto img = c.createComponentSnapshot (c.getLocalBounds(), true, s); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o); }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File out (File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "out")); out.createDirectory();
    LonglightProcessor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    {
        bool ok = true, heard = true; String bad; float lo = 9, hi = 0; for (int i = 0; i < NumPresets; i += argc > 2 ? 12 : 1) { p.loadSound (i); settle (p); const auto a = play (p, { 55, 62, 70 }, 2.5, 2.0); const float m = a.getMagnitude (0, a.getNumSamples()), r = a.getRMSLevel (0, 48000, 48000); for (int c = 0; c < 2; ++c) for (int k = 0; k < a.getNumSamples(); ++k) ok = ok && std::isfinite (a.getSample (c, k)); if (m < 0.004f || m > 1.01f) { heard = false; bad << kPresets[i].name << " " << m << "; "; } lo = jmin (lo, r); hi = jmax (hi, r); MidiBuffer mb; mb.addEvent (MidiMessage::allNotesOff (1), 0); AudioBuffer<float> b (2, 512); b.clear(); p.processBlock (b, mb); }
        check (ok && heard, "every sound plays, none too loud " + bad); std::cout << "        loudness after a second: " << Decibels::gainToDecibels (lo) << " to " << Decibels::gainToDecibels (hi) << " dB" << std::endl;
    }
    {
        // tuning, on the plain sine
        int i = 0; while (String (kPresets[i].name) != "Pure Sine") ++i; p.loadSound (i); settle (p); const auto a = play (p, { 69 }, 1.5, 1.4); int z = 0; double first = 0, last = 0; const float* x = a.getReadPointer (0); for (int k = 24000; k < 62000; ++k) if (x[k] <= 0 && x[k + 1] > 0) { const double at = k + x[k] / (x[k] - x[k + 1]); if (z == 0) first = at; last = at; ++z; } const double hz = (z - 1) * 48000.0 / (last - first); check (std::abs (hz - 440) < 0.8, "A4 is in tune: " + String (hz, 2) + " Hz");
    }
    {
        // change the material while a note is held: new tables arrive, and nothing clicks
        p.loadSound (0); settle (p); AudioBuffer<float> b (2, 256); MidiBuffer on; on.addEvent (MidiMessage::noteOn (1, 60, 0.9f), 0); float jump = 0, lastL = 0, normal = 0; bool changed = false; for (int k = 0; k < 1400; ++k) { b.clear(); MidiBuffer m; if (k == 0) m = on; if (k == 500) p.control (P_MatA).setValueNotifyingHost (toNorm (P_MatA, 13)); p.processBlock (b, m); if (k > 500 && ! p.tablesReady()) changed = true; Thread::sleep (2); for (int q = 0; q < 256; ++q) { const float v = b.getSample (0, q), d = std::abs (v - lastL); lastL = v; if (k > 300 && k < 500) normal = jmax (normal, d); if (k >= 500) jump = jmax (jump, d); } } check (changed && jump < normal * 3 + 0.02f, "a new material slides in under a held note: biggest step " + String (jump, 4) + ", usually " + String (normal, 4)); MidiBuffer off; off.addEvent (MidiMessage::allNotesOff (1), 0); b.clear(); p.processBlock (b, off);
    }
    {
        p.loadSound (20); p.control (P_Hall).setValueNotifyingHost (0.77f); p.macro (2).setValueNotifyingHost (0.5f); MemoryBlock m; p.getStateInformation (m); LonglightProcessor q; q.setPlayConfigDetails (0, 2, 48000, 512); q.setStateInformation (m.getData(), (int) m.getSize()); q.prepareToPlay (48000, 512); bool same = q.current == 20 && std::abs (q.macro (2).getValue() - 0.5f) < 0.001f; for (int k = 0; k < NumParams; ++k) same = same && std::abs (q.control (k).getValue() - p.control (k).getValue()) < 0.0005f; if (! same) { std::cout << "        now " << q.current << " macro " << q.macro (2).getValue(); for (int k = 0; k < NumParams; ++k) if (std::abs (q.control (k).getValue() - p.control (k).getValue()) >= 0.0005f) std::cout << " " << kParams[k].id << " " << q.control (k).getValue() << "/" << p.control (k).getValue(); std::cout << std::endl; } check (same, "a song opens with the same sound");
        bool any = true; for (double sr : { 44100.0, 96000.0 }) { q.prepareToPlay (sr, 64); auto a = play (q, { 48, 72 }, 1, 0.9, 64); any = any && a.getMagnitude (0, a.getNumSamples()) > 0.01f; } check (any, "other sample rates");
    }
    {
        int i = 0; while (String (kPresets[i].name) != "First Light") ++i; p.loadSound (i); settle (p); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (1180, 760); AudioBuffer<float> b (2, 512); auto run = [&] (int n, bool on) { for (int k = 0; k < n; ++k) { b.clear(); MidiBuffer m; if (on && k == 0) for (int q : { 53, 60, 65, 68 }) m.addEvent (MidiMessage::noteOn (1, q, 0.9f), 0); p.processBlock (b, m); if (k % 6 == 0) { MessageManager::getInstance()->runDispatchLoopUntil (20); e->createComponentSnapshot (e->getLocalBounds(), true, 0.5f); } } }; run (300, true); shot (*e, out.getChildFile ("play.png"));
        auto ev = [&] (float x, float y) { const Point<float> q (x, y); const MouseEvent m (Desktop::getInstance().getMainMouseSource(), q, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, e.get(), e.get(), Time::getCurrentTime(), q, Time::getCurrentTime(), 1, false); e->mouseDown (m); e->mouseUp (m); };
        ev (170, 525); run (12, false); shot (*e, out.getChildFile ("movement.png")); ev (270, 525); run (12, false); shot (*e, out.getChildFile ("space.png")); ev (465, 30); run (12, false); shot (*e, out.getChildFile ("sounds.png")); ev (465, 30); run (12, false); ev (80, 279); run (6, false); shot (*e, out.getChildFile ("menu.png"));
        const double t = Time::getMillisecondCounterHiRes(); for (int k = 0; k < 20; ++k) e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); std::cout << "        a full picture takes " << (Time::getMillisecondCounterHiRes() - t) / 20 << " ms" << std::endl;
    }
    { // only the moving parts, as it happens while a note plays
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (1180, 760); AudioBuffer<float> b (2, 512); MidiBuffer m; m.addEvent (MidiMessage::noteOn (1, 40, 0.9f), 0); for (int i = 0; i < 40; ++i) { b.clear(); p.processBlock (b, m); m.clear(); } shot (*e, out.getChildFile ("playing.png")); m.addEvent (MidiMessage::noteOff (1, 40), 0); p.processBlock (b, m);
        Image im (Image::ARGB, 1180, 760, true); RectangleList<int> r; for (auto& q : { Rectangle<int> (16, 62, 1148, 236), Rectangle<int> (190, 316, 900, 84), Rectangle<int> (852, 578, 302, 96) }) r.add (q); const double t = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) { Graphics g (im); g.reduceClipRegion (r); e->paintEntireComponent (g, true); } std::cout << "        the moving parts take " << (Time::getMillisecondCounterHiRes() - t) / 20 << " ms" << std::endl;
    }
    {
        // one key, a chord in the key you picked; letting go of it stops them all. Strum spaces them out
        int c[6]; check (Engine::chordOf (3, 9, 1, 57, c) == 3 && c[1] == 3 && c[2] == 7 && Engine::chordOf (3, 9, 1, 60, c) == 3 && c[1] == 4 && Engine::chordOf (7, 0, 0, 62, c) == 5 && c[4] == 14, "chords stay in key");
        int i = 0; while (String (kPresets[i].name) != "Short Pluck") ++i; p.loadSound (i); p.control (P_Hall).setValueNotifyingHost (0); p.control (P_Chord).setValueNotifyingHost (p.control (P_Chord).convertTo0to1 (6)); p.control (P_Rel).setValueNotifyingHost (0); p.control (P_Strum).setValueNotifyingHost (0.5f); settle (p); auto a = play (p, { 57 }, 2, 1.0); check (a.getMagnitude (0, 48000) > 0.02f && a.getMagnitude (90000, 5000) < 0.01f, "one key plays and stops a chord");
    }
    {
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (1180, 760); p.loadSound (5); MemoryBlock a, b2, c; auto ev = [&] (float x, float y) { const Point<float> q (x, y); const MouseEvent m (Desktop::getInstance().getMainMouseSource(), q, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, e.get(), e.get(), Time::getCurrentTime(), q, Time::getCurrentTime(), 1, false); e->mouseDown (m); e->mouseUp (m); }; shot (*e, out.getChildFile ("new.png")); auto vals = [&] { String s; for (int k = 0; k < NumParams; ++k) s << String (p.control (k).getValue(), 4) << ","; return s; };
        const auto v0 = vals(); ev (750, 30); shot (*e, out.getChildFile ("dice.png")); const auto v1 = vals(); ev (672, 30); const auto v2 = vals(); ev (560, 30); const auto v3 = vals(); ev (560, 30); const auto v4 = vals(); ev (615, 30); check (v0 != v1 && v1 != v2 && v3 == v1 && v4 == v0 && vals() == v1, "Surprise me, Vary, Undo and Redo");
        ev (342, 562); const float keep = p.control (P_Blur).getValue(), other = p.control (P_Cut).getValue(); for (int k = 0; k < 6; ++k) ev (750, 30); check (p.control (P_Blur).getValue() == keep && p.control (P_Cut).getValue() != other, "a locked part is left alone"); shot (*e, out.getChildFile ("locked.png"));
    }
    std::cout << (failed ? "FAILED" : "All passed") << std::endl; return failed;
}
