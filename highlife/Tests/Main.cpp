// Highlife's checks: every sound plays, phrases follow the chord you hold, songs reopen the same, and pictures of the window.
#include "../Source/Plugin.h"
#include <iostream>
using namespace juce; using namespace hil;
static int failed = 0;
static void check (bool ok, const String& s) { std::cout << (ok ? "  ok    " : "  FAIL  ") << s << std::endl; if (! ok) ++failed; }
static AudioBuffer<float> play (HighlifeProcessor& p, std::vector<int> notes, double secs, double off, int block = 512)
{
    const int n = (int) (secs * 48000); AudioBuffer<float> o (2, n); o.clear();
    for (int at = 0; at < n; at += block) { const int m = jmin (block, n - at); AudioBuffer<float> b (2, m); b.clear(); MidiBuffer mb; if (at == 0) for (int k : notes) mb.addEvent (MidiMessage::noteOn (1, k, 0.8f), 0); const int q = (int) (off * 48000); if (q >= at && q < at + m) for (int k : notes) mb.addEvent (MidiMessage::noteOff (1, k), q - at); p.processBlock (b, mb); for (int c = 0; c < 2; ++c) o.copyFrom (c, at, b, c, 0, m); }
    return o;
}
static void quiet (HighlifeProcessor& p) { for (int i = 0; i < 900; ++i) { AudioBuffer<float> b (2, 512); b.clear(); MidiBuffer m; p.processBlock (b, m); if (i > 40 && b.getMagnitude (0, 512) < 1.0e-5f) break; } }
static double pitch (const AudioBuffer<float>& a, int from, int n) { const float* x = a.getReadPointer (0); int z = 0; double f = 0, l = 0; for (int k = from; k < from + n; ++k) if (x[k] <= 0 && x[k + 1] > 0) { const double t = k + x[k] / (double) (x[k] - x[k + 1]); if (! z++) f = t; l = t; } return z < 2 ? 0 : 48000.0 * (z - 1) / (l - f); }
static void shot (Component& c, const File& f, float s = 1.25f) { auto img = c.createComponentSnapshot (c.getLocalBounds(), true, s); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o); }
static int soundAt (const char* n) { int i = 0; while (String (kPresets[i].name) != n) ++i; return i; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File out (File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "out")); out.createDirectory();
    HighlifeProcessor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    {
        String bad; float top = 0; for (int i = 0; i < NumPresets; ++i) { p.loadSound (i); quiet (p); const auto a = play (p, { 57, 60, 64 }, 1.6, 1.2); const float m = a.getMagnitude (0, a.getNumSamples()); top = jmax (top, m); bool fine = m > 0.03f && m <= 1.001f; for (int k = 0; k < a.getNumSamples(); ++k) if (! std::isfinite (a.getSample (0, k))) fine = false; if (! fine) bad << kPresets[i].name << " " << m << ", "; } check (bad.isEmpty(), "every sound plays " + bad + String (top));
    }
    { p.loadSound (soundAt ("Plain Sine")); quiet (p); const double f = pitch (play (p, { 69 }, 1.5, 1.4), 24000, 30000); check (std::abs (f - 440) < 0.5, "A4 is in tune: " + String (f, 2) + " Hz"); }
    {
        // a phrase: the third step plays the third note of the chord, a rest rests, and letting go stops it
        p.loadSound (soundAt ("Plain Sine")); auto set = [&] (int q, float v) { p.control (q).setValueNotifyingHost (p.control (q).convertTo0to1 (v)); }; set (P_Phr, 1); set (P_PRate, 0); set (P_PLen, 4); set (P_Rel, 10); set (P_PGate, 0.8f); const int r[4] = { 1, 3, 0, 4 }; for (int s = 0; s < 4; ++s) { set (P_S1 + s * 3, (float) r[s]); set (P_L1 + s * 3, 1); } quiet (p);
        const auto a = play (p, { 57, 60, 64 }, 3, 2.0); const double f1 = pitch (a, 5000, 9000), f2 = pitch (a, 29000, 9000), f4 = pitch (a, 77000, 9000); check (std::abs (f1 - 220) < 1 && std::abs (f2 - 329.6) < 1 && std::abs (f4 - 440) < 1 && a.getMagnitude (55000, 8000) < 0.001f, "a phrase plays its notes: " + String (f1, 1) + " " + String (f2, 1) + " rest " + String (f4, 1)); check (a.getMagnitude (110000, 20000) < 0.001f, "and stops when you let go");
        set (P_Mode, 0); set (P_Glide, 60); set (P_L1, 9); set (P_S1 + 3, 4); quiet (p); const auto b = play (p, { 57, 60, 64 }, 1.2, 1.1); const double g = pitch (b, 24600, 1500), e = pitch (b, 33000, 6000); check (g > 230 && g < 435 && std::abs (e - 440) < 2, "a slide slides: " + String (g, 1) + " on the way to " + String (e, 1));
    }
    { int ok = Engine::harmony (1, 9, 1, 57) == 3 && Engine::harmony (1, 9, 1, 60) == 4 && Engine::harmony (4, 0, 0, 60) == 7 && Engine::harmony (2, 0, 0, 60) == -3; check (ok, "harmony stays in key"); }
    {
        p.loadSound (20); p.control (P_Spac).setValueNotifyingHost (0.77f); p.macro (2).setValueNotifyingHost (0.5f); MemoryBlock m; p.getStateInformation (m); HighlifeProcessor q; q.setPlayConfigDetails (0, 2, 48000, 512); q.setStateInformation (m.getData(), (int) m.getSize()); q.prepareToPlay (48000, 512); bool same = q.current == 20 && std::abs (q.macro (2).getValue() - 0.5f) < 0.001f; for (int k = 0; k < NumParams; ++k) same = same && std::abs (q.control (k).getValue() - p.control (k).getValue()) < 0.0005f; check (same, "a song opens with the same sound");
        bool any = true; for (double sr : { 44100.0, 96000.0 }) { q.prepareToPlay (sr, 64); auto a = play (q, { 60, 72 }, 1, 0.9, 64); any = any && a.getMagnitude (0, a.getNumSamples()) > 0.01f; } check (any, "other sample rates");
    }
    {
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (1280, 880); auto& src = Desktop::getInstance(); auto ev = [&] (float x, float y, float x2 = -1, float y2 = -1) { e->createComponentSnapshot (e->getLocalBounds(), true, 0.2f); const Point<float> a (x, y), b (x2 < 0 ? x : x2, y2 < 0 ? y : y2); const auto t = Time::getCurrentTime(); const MouseEvent m (src.getMainMouseSource(), a, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, e.get(), e.get(), t, a, t, 1, false), n (src.getMainMouseSource(), b, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, e.get(), e.get(), t, a, t, 1, true); e->mouseDown (m); if (x2 >= 0) e->mouseDrag (n); e->mouseUp (x2 < 0 ? m : n); };
        auto run = [&] (std::vector<int> on, int blocks) { AudioBuffer<float> b (2, 512); MidiBuffer m; for (int k : on) m.addEvent (MidiMessage::noteOn (1, k, 0.9f), 0); for (int i = 0; i < blocks; ++i) { b.clear(); p.processBlock (b, m); m.clear(); if (i % 3 == 0) { shot (*e, out.getChildFile ("tmp.png"), 0.2f); Thread::sleep (12); } } };
        p.loadSound (soundAt ("Night Market")); quiet (p); shot (*e, out.getChildFile ("a.png")); run ({ 57, 60, 64, 67 }, 130); shot (*e, out.getChildFile ("phrase.png")); for (int t = 1; t < 5; ++t) { ev (28.0f + 84 * (float) t + 30, 605); shot (*e, out.getChildFile ("tab" + String (t) + ".png")); } ev (60, 605);
        { MidiBuffer m; for (int k : { 57, 60, 64, 67 }) m.addEvent (MidiMessage::noteOff (1, k), 0); AudioBuffer<float> b (2, 512); b.clear(); p.processBlock (b, m); }
        // click an empty cell, then the same note again, then pull its end
        auto at = [&] (int s, int r) { return Point<float> (84 + 73 * ((float) s + 0.5f), 666 + 146.0f / 12 * ((float) (12 - r) + 0.5f)); }; auto val = [&] (int q) { return roundToInt (p.control (q).convertFrom0to1 (p.control (q).getValue())); };
        p.loadSound (soundAt ("Half Asleep")); ev (at (3, 9).x, at (3, 9).y); const int s4 = val (P_S1 + 9); const auto n4 = at (3, 9); ev (n4.x + 31, n4.y, n4.x + 31 + 73 * 2, n4.y); const int l4 = val (P_L1 + 9); ev (n4.x, n4.y); check (s4 == 9 && l4 == 3 && val (P_S1 + 9) == 0, "draw a note, stretch it, take it away: " + String (s4) + " " + String (l4));
        auto vals = [&] { String s; for (int k = 0; k < NumParams; ++k) s << String (p.control (k).getValue(), 4) << ","; return s; }; const auto v0 = vals(); ev (1037, 33); shot (*e, out.getChildFile ("dice.png")); const auto v1 = vals(); ev (973, 33); const auto v2 = vals(); ev (845, 33); const auto v3 = vals(); ev (845, 33); const auto v4 = vals(); ev (909, 33); check (v0 != v1 && v1 != v2 && v3 == v1 && v4 == v0 && vals() == v1, "Dice, Vary, Undo and Redo");
        ev (600, 33); shot (*e, out.getChildFile ("sounds.png")); ev (600, 33); ev (420, 292); shot (*e, out.getChildFile ("menu.png")); ev (5, 870);
        const double t = Time::getMillisecondCounterHiRes(); for (int k = 0; k < 20; ++k) e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); std::cout << "        a full picture takes " << (Time::getMillisecondCounterHiRes() - t) / 20 << " ms" << std::endl;
    }
    { p.loadSound (soundAt ("Main Stage")); quiet (p); const double t = Time::getMillisecondCounterHiRes(); play (p, { 57, 60, 64, 67, 69, 72, 76, 79 }, 10, 9.9); std::cout << "        eight notes of the widest sound use " << (Time::getMillisecondCounterHiRes() - t) / 100 << "% of one core" << std::endl; }
    std::cout << (failed ? "FAILED" : "All passed") << std::endl; return failed;
}
