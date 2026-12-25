// PocketKit checks. Usage: PocketKitTests <output folder> [path to PocketKit.vst3]
#include <iostream>
#include "DrumRack.h"
#include "Kits.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Render.h"
using namespace pkit;

static int failed = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++failed; }

struct Head : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); p.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 }); return p; }
};
static juce::AudioBuffer<float> play (juce::AudioProcessor& p, Head& h, double sr, double secs, int block, juce::MidiBuffer first = {})
{
    juce::AudioBuffer<float> all (2, (int) (secs * sr)); all.clear();
    const int ch = std::max (p.getTotalNumOutputChannels(), p.getTotalNumInputChannels());
    for (int at = 0; at < all.getNumSamples(); at += block)
    {
        const int n = std::min (block, all.getNumSamples() - at);
        juce::AudioBuffer<float> b (ch, n); b.clear();
        juce::MidiBuffer m; if (at == 0) m.swapWith (first);
        p.processBlock (b, m);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, at, b, c, 0, n);
        if (h.playing) h.ppq += n * h.bpm / 60.0 / sr;
    }
    return all;
}
static bool sane (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.0f) return false; return true; }
static int onset (const juce::AudioBuffer<float>& b, int from = 0) { for (int i = from; i < b.getNumSamples(); ++i) if (std::abs (b.getSample (0, i)) > 0.002f) return i; return -1; }
static float freqAt (const juce::AudioBuffer<float>& b, double rate, double fromMs, double toMs)
{
    std::vector<double> z; const float* x = b.getReadPointer (0);
    for (int i = (int) (fromMs * rate / 1000) + 1; i < std::min (b.getNumSamples(), (int) (toMs * rate / 1000)); ++i) if (x[i - 1] < 0 && x[i] >= 0) z.push_back (i - 1 + x[i - 1] / (double) (x[i - 1] - x[i]));
    return z.size() < 2 ? 0.0f : (float) (rate * (double) (z.size() - 1) / (z.back() - z.front()));
}
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static void waitFor (Library& l, int minSounds) { for (int i = 0; i < 1200; ++i) { pump (50); if (! l.busy() && (int) l.sounds()->s.size() >= minSounds) return; } }
static void shot (juce::Component& c, const juce::File& f)
{
    pump (300);
    auto im = c.createComponentSnapshot (c.getLocalBounds(), true, 1.5f);
    f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o);
}

static juce::MouseEvent mouse (juce::Component& c, juce::Point<float> at, juce::Point<float> down, int clicks = 1, int mods = juce::ModifierKeys::leftButtonModifier)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys (mods), 1.0f, 0, 0, 0, 0, &c, &c, now, down, now, clicks, at != down };
}
template <typename T> static T* child (juce::Component& c) { for (auto* k : c.getChildren()) if (auto* t = dynamic_cast<T*> (k)) return t; return nullptr; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "test-out"); out.createDirectory();

    std::cout << "Library and map\n";
    auto pr = std::make_unique<Processor>(); auto& p = *pr;
    auto& lib = *p.library;
    waitFor (lib, 300);
    auto set = lib.sounds();
    check (set->s.size() == (size_t) (17 * 2 * 8 + kNumClassicKits * 8 + 20), "PocketKit's own sounds are on the map: " + juce::String (set->s.size()));
    {
        int same = 0, all = 0; for (int i = 0; i < (int) set->s.size(); ++i) for (int j : Library::similar (*set, i, 5, false)) { ++all; same += set->s[(size_t) i].type == set->s[(size_t) j].type; }
        check (same > all * 0.8, "nearest sounds are the same kind of drum: " + juce::String (100 * same / all) + "%");
        // on the map itself: is the closest dot the same kind?
        same = 0; bool in = true;
        for (auto& a : set->s) { float bd = 9; int bt = -1; for (auto& b : set->s) if (&a != &b) { const float d = (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y); if (d < bd) { bd = d; bt = b.type; } } same += bt == a.type; in = in && a.x >= 0 && a.x <= 1 && a.y >= 0 && a.y <= 1; }
        check (in && same > (int) set->s.size() * 0.8, "closest dots on the map are the same kind: " + juce::String (100 * same / (int) set->s.size()) + "%");
        // files whose names say nothing: told apart by ear
        Ear ear; int right = 0, n = 0; int conf[kNumTypes][kNumTypes] {};
        for (auto& s : set->s)
        {
            auto d = p.readSound (juce::File (s.path), 4); if (d == nullptr) continue;
            const auto l = ear.listen (d->audio.getReadPointer (0), d->audio.getNumSamples(), d->rate, -1);
            ++n; conf[s.type][l.type]++; right += l.type == s.type || (s.type == tHat && l.type == tOpenHat) || (s.type == tOpenHat && (l.type == tHat || l.type == tCymbal));
        }
        std::cout << "        by ear alone: " << 100 * right / n << "%\n";
        for (int a = 0; a < kNumTypes; ++a) { int t = 0; for (int b : conf[a]) t += b; if (t == 0) continue; std::cout << "        " << typeName (a) << ":"; for (int b = 0; b < kNumTypes; ++b) if (conf[a][b]) std::cout << " " << typeName (b) << " " << conf[a][b]; std::cout << "\n"; }
        check (right > n * 0.65, "unnamed sounds are recognised by ear most of the time");
    }
    check (typeFromName ("BD_Deep01", .3f) == tKick && typeFromName ("SNR-Crack", .3f) == tSnare && typeFromName ("HH Open 3", .3f) == tOpenHat && typeFromName ("CH_tight", .1f) == tHat && typeFromName ("SnareRimshot", .1f) == tRim && typeFromName ("Bass Drum 2", .1f) == tKick && typeFromName ("untitled", .1f) == -1 && typeFromName ("Drum & Bass A Snare", .1f) == tSnare, "file names are understood");

    std::cout << "Sequencer\n";
    const double sr = 48000;
    Head h; h.bpm = 120; p.setPlayHead (&h); p.prepareToPlay (sr, 512);
    p.set ("room", 0); p.set ("drive", 0); p.set ("output", 0); p.set ("swing", 0);
    p.engine.pattern.clear(); p.engine.pattern.bars = 1; p.engine.pattern.steps[0][pk::Kick][4] = 1.0f; p.engine.pattern.steps[0][pk::Kick][7] = 1.0f;
    { auto b = play (p, h, sr, 2.0, 512); const int o = onset (b); check (std::abs (o - 24000) < 40, "step 5 lands on beat 2: sample " + juce::String (o)); check (sane (b), "output is clean"); }
    {
        p.newKit (5); p.set ("loop_on", 0); p.set ("break_on", 1);
        juce::AudioBuffer<float> a, b;
        for (int k = 0; k < 2; ++k) { h.ppq = 0; p.prepareToPlay (sr, 512); auto x = play (p, h, sr, 8.0, k ? 333 : 64); (k ? b : a) = x; }
        float d = 0; int ons = 0; for (int i = 4800; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i)));
        juce::ignoreUnused (ons);
        // block size may move a hit by a sample at most, so compare the loudness of each 10 ms
        float worst = 0; for (int i = 0; i + 480 < a.getNumSamples(); i += 480) worst = std::max (worst, std::abs (a.getRMSLevel (0, i, 480) - b.getRMSLevel (0, i, 480)));
        check (worst < 0.06f, "the same beat at any buffer size (largest 10 ms difference " + juce::String (worst, 3) + ")"); check (sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.1f, "full kit with break: peak " + juce::String (a.getMagnitude (0, a.getNumSamples()), 2));
    }
    {
        // the host jumps back: each step still plays once
        p.set ("break_on", 0); p.engine.pattern.clear(); p.engine.pattern.bars = 1; p.engine.pattern.steps[0][pk::Rim][0] = 1; h.ppq = 3.9; p.prepareToPlay (sr, 512);
        auto a = play (p, h, sr, 0.3, 512); h.ppq = 0; auto b = play (p, h, sr, 0.3, 512);
        check (onset (a) > 0 && onset (b) >= 0 && onset (b) < 100, "looping in the host retriggers step 1");
        h.playing = false; h.ppq = 0; juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (10, 36, 1.0f), 100); auto c = play (p, h, sr, 0.5, 512, m);
        check (std::abs (onset (c) - 100) < 40, "MIDI note C1 plays the kick when stopped"); h.playing = true;
    }

    std::cout << "Samples on pads\n";
    int hatAt = -1; for (int i = 0; i < (int) set->s.size(); ++i) if (set->s[(size_t) i].type == tSnare) { hatAt = i; break; }
    {
        const auto path = set->s[(size_t) hatAt].path;
        p.selected = 1; check (p.loadPad (1, juce::File (path)), "a map sound goes on a pad");
        p.engine.pattern.clear(); p.engine.pattern.steps[0][1][0] = 1; h.ppq = 0; p.prepareToPlay (sr, 512); auto a = play (p, h, sr, 1, 512);
        check (a.getMagnitude (0, a.getNumSamples()) > 0.1f && onset (a) < 60, "and plays");
        p.set ("p2_decay", 0.2f); h.ppq = 0; p.prepareToPlay (sr, 512); auto b = play (p, h, sr, 1, 512); check (b.getRMSLevel (0, 4800, 9600) < a.getRMSLevel (0, 4800, 9600) * 0.6f, "decay shortens it");
        p.set ("p2_decay", 1); p.stepPad (1, 1); check (p.pads[1].path != path && p.pads[1].source == srcSample, "the arrow moves to a similar one: " + p.pads[1].name); p.stepPad (1, -1); check (p.pads[1].path == path, "and back again");
        p.shuffleFromLibrary (false); bool all = true; for (auto& x : p.pads) all = all && x.source == srcSample; check (all, "every pad can fill from the library");
    }

    std::cout << "Genres\n";
    {
        bool ok = true, swing = true; juce::String bad; pk::Rng rr (9); int rolls = 0, ghosts = 0;
        for (int g = 0; g < pk::kNumGenres; ++g) if (stylesOf (g).size() != 3) { ok = false; bad << g << " "; }
        for (auto& st : styles())
        {
            for (int k = 0; k < 6; ++k) { const auto b = makeBeat (st, rr); int hits = 0, low = 0; for (int s = 0; s < 16; ++s) for (int v = 0; v < 8; ++v) { hits += b.v[0][v][s] > 0; low += (v == 0 || v == 5) && b.v[0][v][s] > 0; rolls += b.rep[0][v][s] > 1; ghosts += v == 1 && b.v[0][v][s] > 0 && b.v[0][v][s] < 0.45f; } if (hits < 8 || low < 1) { ok = false; bad << st.name << " "; } swing = swing && b.swing >= 0 && b.swing <= 0.5f && b.bpm >= 60; }
            for (auto& i : splitText (st.perc, ',')) if (instruments()[(size_t) instrumentIndex (i)].id != i) { ok = false; bad << st.name << ":" << i << " "; }
            for (auto& i : splitText (st.cells, ',')) { bool f = i == "euclid"; for (auto& c : cells()) f = f || i == c.id; if (! f) { ok = false; bad << st.name << ":" << i << " "; } }
        }
        for (auto& c : cells()) for (auto& q : splitText (c.parts, '|')) { const auto i = q.substr (0, q.find ('=')); if (instruments()[(size_t) instrumentIndex (i)].id != i) { ok = false; bad << c.id << ":" << i << " "; } }
        check (ok && swing, juce::String (styles().size()) + " styles all make a full beat " + bad); check (rolls > 20 && ghosts > 100, "with rolls (" + juce::String (rolls) + ") and ghost notes (" + juce::String (ghosts) + ")");
        // generated samples: every style, every pad
        Ear ear; int miss[5][kNumTypes] {}; bool fine = true; int right = 0, n = 0; double t0 = juce::Time::getMillisecondCounterHiRes(); float kLo[2] = {}, brightness[2] = {}; juce::String wrong;
        for (int i = 0; i < (int) styles().size(); ++i) for (int v = 0; v < 8; ++v)
        {
            const auto m = makeSample (styles()[(size_t) i], v, (juce::uint64) (i * 8 + v + 1)); const float pk = m.audio.getMagnitude (0, m.audio.getNumSamples()); fine = fine && sane (m.audio) && pk > 0.5f && m.audio.getNumSamples() > 400; if (! (pk > 0.5f)) wrong << styles()[(size_t) i].name << "/" << m.what << " ";
            juce::AudioBuffer<float> mono (1, m.audio.getNumSamples()); mono.copyFrom (0, 0, m.audio, 0, 0, mono.getNumSamples()); const auto l = ear.listen (mono.getReadPointer (0), mono.getNumSamples(), kMakeRate, -1); if (v < 5) { ++n; ++miss[v][l.type]; right += typeSuitsPad (l.type, v) || (v == 3 && l.type == tOpenHat) || (v == 4 && l.type == tHat) || (v == 1 && l.type == tClap) || (v == 2 && l.type == tSnare); }
            if (i % 9 == 0) writeWav (out.getChildFile ("made").getChildFile (juce::String (pk::genreProfile (styles()[(size_t) i].genre).name).replace ("&", "and") + " " + juce::String (styles()[(size_t) i].name).replace ("/", "") + " " + m.what + ".wav"), m.audio, kMakeRate, 16);
        }
        for (int v = 0; v < 5; ++v) { std::cout << "        " << pk::voiceName (v) << ":"; for (int t = 0; t < kNumTypes; ++t) if (miss[v][t]) std::cout << " " << typeName (t) << " " << miss[v][t]; std::cout << "\n"; }
        check (fine, "samples for every style and pad come out clean " + wrong); check (right > n * 0.85, "and are heard as the drum they're meant to be: " + juce::String (100 * right / n) + "%"); std::cout << "        " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / (double) (styles().size() * 8), 1) << " ms each\n";
        auto feature = [&] (const char* name, int pad, int f) { float sum = 0; for (auto& st : styles()) if (juce::String (st.name) == name) for (int k = 0; k < 6; ++k) { auto m = makeSample (st, pad, (juce::uint64) (k + 50)); juce::AudioBuffer<float> mono (1, m.audio.getNumSamples()); mono.copyFrom (0, 0, m.audio, 0, 0, mono.getNumSamples()); sum += ear.listen (mono.getReadPointer (0), mono.getNumSamples(), kMakeRate, -1).f[f] / 6; } return sum; };
        juce::ignoreUnused (kLo, brightness); const float longK = feature ("Dark", 0, 32), shortK = feature ("Two-step", 0, 32), dull = feature ("Study", 3, 33), bright = feature ("2-step", 3, 33);
        check (longK > shortK + 0.05f, "a dark trap kick rings longer than a drum & bass one"); check (dull < bright - 0.02f, "lo-fi hats are duller than garage hats");
        p.newKit (0); for (auto& x : p.pads) x.locked = false; const int have = (int) lib.sounds()->s.size(); check (p.generateSamples(), "Generate samples fills the pads"); bool all = true; for (int v = 0; v < 8; ++v) all = all && p.isGenerated (v) && ! p.pads[v].missing; check (all, "e.g. " + p.pads[0].name + ", " + p.pads[7].name);
        for (int i = 0; i < 100 && (int) lib.sounds()->s.size() < have + 8; ++i) pump (100); check ((int) lib.sounds()->s.size() >= have + 8, "and they join the map"); const auto was = p.pads[1].path; p.newKit (5); check (p.isGenerated (1) && p.pads[1].path != was && p.pads[1].name.contains ("Drum and Bass"), "a new genre brings samples that suit it: " + p.pads[1].name);
    }

    std::cout << "Percussion loops\n";
    {
        const ReadSample none; bool fine = true, full = true; double ms = 0, again = 0; juce::String few;
        for (int i = 0; i < (int) styles().size(); ++i) { const auto sp = makeLoop (i, 4, 0.8f, (juce::uint32) i + 5); const double t0 = juce::Time::getMillisecondCounterHiRes(); const auto a = renderLoopSpec (sp, styles()[(size_t) i].bpmLo, none); ms = std::max (ms, juce::Time::getMillisecondCounterHiRes() - t0); { StrikeCache c; renderLoopSpec (sp, styles()[(size_t) i].bpmLo, none, &c); const double t1 = juce::Time::getMillisecondCounterHiRes(); renderLoopSpec (sp, styles()[(size_t) i].bpmLo, none, &c); again = std::max (again, juce::Time::getMillisecondCounterHiRes() - t1); } fine = fine && sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.3f; if (sp.layers.size() < 5) { full = false; few << styles()[(size_t) i].name << " "; } for (int q = 0; q < 4; ++q) fine = fine && a.getRMSLevel (0, a.getNumSamples() * q / 4, a.getNumSamples() / 4) > 0.01f;
            if (i % 7 == 0) writeWav (out.getChildFile ("loops").getChildFile (juce::String (styles()[(size_t) i].name).replace ("/", "") + " perc.wav"), a, kMakeRate, 16); }
        check (fine, "every style weaves a clean four-bar loop"); check (full, "of five to eight players " + few); std::cout << "        longest took " << juce::String (ms, 0) << " ms, an edit after that " << juce::String (again, 0) << " ms\n";
        const auto a = makeLoop (20, 4, 0.9f, 3); int diff = 0; for (auto& l : a.layers) for (int i = 0; i < 16; ++i) diff += (l.v[i] > 0) != (l.v[48 + i] > 0); check (diff > 3, "the last bar isn't a copy of the first: " + juce::String (diff) + " hits differ");
        p.set ("tempo", 100); h.bpm = 100; h.ppq = 0; p.prepareToPlay (sr, 512); play (p, h, sr, 0.1, 512); p.newLoop(); const auto n1 = p.renderLoop (sr, 100, 9).getNumSamples(); h.bpm = 140; play (p, h, sr, 0.1, 512); p.atTempo(); const auto n2 = p.renderLoop (sr, 140, 9).getNumSamples(); check (p.loop.made && std::abs (n1 / (double) n2 - 1.4) < 0.01, "it follows the tempo, worked out afresh so the pitch stays put");
        const auto sv = p.saveLoop(); check (sv.existsAsFile(), "saves as " + sv.getFileName());
        // a recorded loop keeps its pitch as well
        juce::AudioBuffer<float> tone (1, 96000); for (int i = 0; i < 96000; ++i) tone.setSample (0, i, 0.7f * std::sin (2 * 3.14159265f * 300 * (float) i / 48000.0f) * std::exp (-(float) (i % 12000) / 3500.0f)); const auto str = stretchBySlices (tone, findHits (tone, 48000, 0.6f), 70000); check (findHits (tone, 48000, 0.6f).size() == 8, "hits are found: " + juce::String (findHits (tone, 48000, 0.6f).size()) + " of 8"); check (std::abs (freqAt (str, 48000, 5, 80) - 300) < 4, "and a sped-up recording keeps its pitch: " + juce::String (freqAt (str, 48000, 5, 80), 0) + " Hz");
    }

    std::cout << "Breaks\n";
    {
        bool fine = true; for (int i = 0; i < (int) styles().size(); i += 3) { auto a = makeBreak (i, 100, 2, (juce::uint32) i + 1); fine = fine && sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.5f; if (i % 9 == 0) writeWav (out.getChildFile ("breaks").getChildFile (juce::String (styles()[(size_t) i].name).replace ("/", "") + " break 100bpm.wav"), a, kMakeRate, 16); } check (fine, "breaks for every genre come out clean");
        p.newKit (9); h.bpm = 110; h.ppq = 0; play (p, h, sr, 0.1, 512); const bool mk = p.makeNewBreak(); check (mk && p.brk.builtin < 0 && p.brk.cuts.size() >= 8, "a new break: " + p.brk.name + ", " + juce::String (p.brk.cuts.size()) + " slices, " + juce::String (p.brk.beats) + " beats");
        auto& P = p.engine.pattern; P.clear(); p.set ("loop_on", 0); p.set ("drive", 0); p.set ("room", 0); h.ppq = 0; p.prepareToPlay (sr, 512); auto a = play (p, h, sr, 4, 512); check (sane (a) && a.getRMSLevel (0, 0, a.getNumSamples()) > 0.02f, "it plays, loudness " + juce::String (a.getRMSLevel (0, 0, a.getNumSamples()), 3));
        // played back in order at its own tempo, it's the recording
        { const double own = p.brk.beats * 60.0 / (p.breakAudio()->audio.getNumSamples() / p.breakAudio()->rate); auto e = p.renderLoop (48000, own, 8); const auto& o = p.breakAudio()->audio; double xy = 0, xx = 0, yy = 0; for (int i = 0; i < std::min (e.getNumSamples(), o.getNumSamples()); ++i) { const double x = e.getSample (0, i), y = o.getSample (0, i); xy += x * y; xx += x * x; yy += y * y; } const double c = xy / std::sqrt (xx * yy + 1e-9); check (c > 0.9, "in order and at its own tempo it matches the recording: " + juce::String (c * 100, 0) + "%"); }
        for (auto& b : P.brk) for (auto& s : b) s.plain (kRest); P.brk[0][4].plain (0); h.ppq = 0; p.prepareToPlay (sr, 512); a = play (p, h, sr, 60.0 / 110 * 4, 512); const int o = onset (a), want = (int) (60.0 / 110 * sr); check (std::abs (o - want) < 600, "a slice on step 5 lands there"); check (a.getMagnitude (0, want / 2) < 0.001f && a.getRMSLevel (0, want + (int) (0.3 * sr), 4000) < 0.004f, "with silence either side");
        P.brk[0][4].rev = true; h.ppq = 0; p.prepareToPlay (sr, 512); auto rv = play (p, h, sr, 60.0 / 110 * 4, 512); float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d += std::abs (a.getSample (0, i) - rv.getSample (0, i)); check (sane (rv) && d > 10, "reverse changes it"); P.brk[0][4].rep = 4; P.brk[0][4].pitch = 5; P.brk[0][4].pan = -1; h.ppq = 0; p.prepareToPlay (sr, 512); rv = play (p, h, sr, 60.0 / 110 * 4, 512); check (sane (rv) && rv.getRMSLevel (0, 0, rv.getNumSamples()) > rv.getRMSLevel (1, 0, rv.getNumSamples()) * 20, "rolls, pitch and pan work on one step");
        p.breakOriginal(); for (int i = 0; i < 6; ++i) p.chop (1); p.set ("break_drive", 0.6f); p.set ("break_crush", 0.5f); p.set ("break_low", 200); p.set ("break_high", 6000); p.set ("break_tune", -4); h.ppq = 0; p.prepareToPlay (sr, 512); a = play (p, h, sr, 5, 333); check (sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.05f, "chopped hard with every effect on, still clean"); for (auto* q : { "break_drive", "break_crush", "break_tune" }) p.set (q, 0); p.set ("break_low", 20); p.set ("break_high", 20000);
        const auto mine = out.getChildFile ("my break.wav"); writeWav (mine, makeBreak (28, 95, 1, 77), kMakeRate, 16); check (p.addBreak (mine) && std::abs (p.brk.beats - 4) < 0.1, "a file of your own loads, " + juce::String (p.brk.cuts.size()) + " slices"); check (! p.addBreak (juce::File ("/nowhere.wav")), "a missing one is refused"); p.sliceBreak (32); check (p.brk.cuts.size() == 32, "re-slices into 32"); p.sliceBreak (0); const int n = p.slicesToPads(); check (n >= 2, "slices become pads: " + juce::String (n)); check (p.saveBreak().existsAsFile(), "the chop saves as a loop");
    }

    std::cout << "Designers\n";
    {
        const double t0 = juce::Time::getMillisecondCounterHiRes(); int n = 0; bool ok = true, quietEnd = true;
        for (int w = 0; w < 2; ++w) for (auto& d : w ? snarePresets() : kickPresets())
        {
            auto b = renderDesign (d); ++n; const float pk = b.getMagnitude (0, b.getNumSamples()); ok = ok && sane (b) && pk > 0.25f; quietEnd = quietEnd && b.getMagnitude (b.getNumSamples() - 60, 60) < 0.01f;
            writeWav (out.getChildFile ("designs").getChildFile (d.name + (w ? " snare" : " kick") + ".wav"), b, kDesignRate, 16);
            std::cout << "        " << d.name << ": peak " << juce::String (pk, 2) << ", " << b.getNumSamples() / 48 << " ms, settles on " << noteName (d.tailHz()) << "\n";
        }
        check (ok, "every preset renders cleanly"); check (quietEnd, "and ends without a click"); std::cout << "        " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / n, 1) << " ms each\n";
        juce::Random r (5); bool rok = true; for (int i = 0; i < 200; ++i) { auto b = renderDesign (randomDesign (i % 2, r)); rok = rok && sane (b) && b.getMagnitude (0, b.getNumSamples()) > 0.08f; } check (rok, "200 random designs all make a sound");
        auto d = kickPresets()[2]; d.p[kClickLev] = 0; d.p[kDrive] = 0; d.p[kH2] = 0; d.setTail (55); d.env[0].p[2].v = 55;
        const float f = freqAt (renderDesign (d), kDesignRate, 200, 900); check (std::abs (f - 55) < 0.6f, "a kick set to A plays A: " + juce::String (f, 1) + " Hz");
        auto src = renderDesign (kickPresets()[1]); auto m = matchDesign (kickPresets()[0], src, kDesignRate); auto mb = renderDesign (m);
        const float a1 = freqAt (src, kDesignRate, 200, 450), a2 = freqAt (mb, kDesignRate, 200, 450); check (std::abs (a1 - a2) < a1 * 0.08f, "match follows a kick's pitch: " + juce::String (a1, 1) + " vs " + juce::String (a2, 1) + " Hz");
        float worst = 0; const float g1 = src.getMagnitude (0, src.getNumSamples()), g2 = mb.getMagnitude (0, mb.getNumSamples()); for (int ms = 20; ms < 500; ms += 40) { const int i = ms * 48; if (i + 1920 > std::min (src.getNumSamples(), mb.getNumSamples())) break; worst = std::max (worst, std::abs (src.getRMSLevel (0, i, 1920) / g1 - mb.getRMSLevel (0, i, 1920) / g2)); } check (worst < 0.2f, "and its volume shape (largest difference " + juce::String (worst, 2) + ")");
        p.designs[0] = kickPresets()[3]; p.designChanged (0, false); check (p.pads[0].source == srcDesign, "editing the kick designer puts it on the Kick pad");
        p.pads[0].path = set->s[0].path; check (p.matchPad (0), "Match works from the pad's sample");
        p.designs[1] = snarePresets()[2]; p.designChanged (1, false);
        const auto f2 = p.saveDesign (1); check (f2.existsAsFile(), "Save to map writes " + f2.getFileName()); waitFor (lib, 373); for (int i = 0; i < 100 && lib.sounds()->find (f2.getFullPathName()) < 0; ++i) pump (100); check (lib.sounds()->find (f2.getFullPathName()) >= 0, "and it shows up on the map");
    }

    std::cout << "State, undo and export\n";
    {
        p.set ("tempo", 140); h.bpm = 140; play (p, h, sr, 0.05, 512); p.newLoop(); p.newKit (0); p.loadPad (3, juce::File (set->s[40].path)); p.setBars (2); p.fillType = 1; p.makeFill (true); p.set ("p1_tune", 3);
        juce::MemoryBlock m; p.getStateInformation (m);
        Processor q; q.set ("tempo", 140); q.setStateInformation (m.getData(), (int) m.getSize()); q.atTempo(); juce::MemoryBlock m2; q.getStateInformation (m2);
        check (m == m2, "a saved project comes back the same (" + juce::String (m.getSize() / 1024) + " KB)");
        p.set ("loop_on", 0); q.set ("loop_on", 0); p.set ("break_on", 0); q.set ("break_on", 0); auto a = p.renderLoop (48000, 140), b = q.renderLoop (48000, 140); float d = 0, e = 0; int at = -1; for (int i = 0; i < a.getNumSamples(); ++i) { const float x = std::abs (a.getSample (0, i) - b.getSample (0, i)); if (x > 1.0e-4f && at < 0) at = i; d = std::max (d, x); }
        for (int i = 0; i + 480 < a.getNumSamples(); i += 480) e = std::max (e, std::abs (a.getRMSLevel (0, i, 480) - b.getRMSLevel (0, i, 480)));
        for (auto* prm : p.getParameters()) if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (prm)) if (std::abs (p.get (w->paramID) - q.get (w->paramID)) > 1.0e-7f) std::cout << "        " << w->paramID << " " << p.get (w->paramID) << " / " << q.get (w->paramID) << "\n";
        std::cout << "        sample difference " << d << " from " << at << ", loudness " << e << "\n";
        check (e < 0.01f, "and sounds the same");
        check (a.getNumSamples() == (int) std::round (8 * 60.0 / 140 * 48000), "the loop is exactly two bars long");
        p.set ("loop_on", 1); p.set ("break_on", 1); { auto x = p.renderLoop (48000, 140), y = [&] { q.set ("loop_on", 1); q.set ("break_on", 1); return q.renderLoop (48000, 140); }(); float w = 0; for (int i = 0; i + 480 < x.getNumSamples(); i += 480) w = std::max (w, std::abs (x.getRMSLevel (0, i, 480) - y.getRMSLevel (0, i, 480))); check (x.getNumSamples() == y.getNumSamples() && w < 0.03f, "with the break and perc loop too: " + juce::String (w, 3)); }
        q.setStateInformation ("garbage", 7); check (true, "a damaged project doesn't crash it");
        const float before = p.engine.pattern.steps[0][0][0]; p.clearBeat(); p.undo(); check (std::abs (before - p.engine.pattern.steps[0][0][0]) < 0.001f && p.hasFill, "undo restores the beat");
        {
            // a project saved by the first version: 16 slice numbers and a built-in break
            auto old = juce::ValueTree::readFromData (m.getData(), m.getSize()); old.removeChild (old.getChildWithName ("BREAK"), nullptr); old.removeProperty ("style", nullptr); auto bt = old.getChildWithName ("BEAT"); bt.setProperty ("slices", "0,1,2,3,4,5,6,-1,8,8,10,11,4,13,14,15", nullptr); bt.setProperty ("break", 2, nullptr); bt.setProperty ("breakSeed", 77, nullptr);
            juce::MemoryOutputStream mo; old.writeToStream (mo); Processor w; w.setStateInformation (mo.getData(), (int) mo.getDataSize()); const auto& B = w.engine.pattern.brk[0]; w.set ("break_on", 1);
            check (w.brk.builtin == 2 && B[9].slice == 8 && B[7].slice == kRest && w.brk.cuts.size() == 16 && sane (w.renderLoop (48000, 100)), "a project from the first PocketKit opens with its break");
        }
        const auto x = p.exportKit(); check (x.midi.existsAsFile() && x.dir.getChildFile ("Samples").getNumberOfChildFiles (juce::File::findFiles, "*.wav") >= 8, "export writes the sounds and MIDI");
        juce::MidiFile mf; juce::FileInputStream in (x.midi); if (x.rack.existsAsFile())
        {
            auto root = adg::load (x.rack); std::vector<juce::XmlElement*> br; adg::collectTop (root.get(), br); bool good = br.size() >= 8; juce::String notes;
            for (auto* b : br) { std::vector<juce::XmlElement*> fr; adg::collect (b, "FileRef", fr); notes << (128 - b->getChildByName ("ZoneSettings")->getChildByName ("ReceivingNote")->getIntAttribute ("Value")) << " "; for (auto* f : fr) good = good && juce::File (f->getChildByName ("Path")->getStringAttribute ("Value")).existsAsFile(); }
            check (good, "the Drum Rack has " + juce::String ((int) br.size()) + " pads, every sample in place, on notes " + notes);
        }
        else std::cout << "        (no Ableton template here, so no Drum Rack to check)\n";
        check (mf.readFrom (in) && mf.getNumTracks() == 2 && mf.getTrack (1)->getNumEvents() > 10, "the MIDI file reads back");
        check (p.saveKit ("Test kit") && p.loadKit (Processor::kitDir().getChildFile ("Test kit.pocketkit")), "kits save and load");
    }

    std::cout << "Window\n";
    {
        p.newKit (1); p.generateSamples(); p.newLoop(); p.makeNewBreak(); p.chop (0.6f); p.setBars (2); for (int i = 0; i < 60; ++i) { pump (50); if (! lib.busy()) break; } p.set ("break_on", 1); p.selected = 0;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto* e = dynamic_cast<Editor*> (ed.get());
        ed->addToDesktop (0); ed->setVisible (true); pump (300);
        const auto s = lib.sounds(); e->pick (s->s[(size_t) hatAt].path, false); shot (*e, out.getChildFile ("map.png"));
        p.designs[0] = kickPresets()[3]; p.designChanged (0, false); e->showPage (1); shot (*e, out.getChildFile ("kick.png"));
        p.designs[1] = snarePresets()[6]; p.designChanged (1, false); e->showPage (2); shot (*e, out.getChildFile ("snare.png"));
        e->showPage (3); shot (*e, out.getChildFile ("break.png")); e->showPage (4); shot (*e, out.getChildFile ("loop.png")); e->showPage (0); e->setSize (1120, 720); shot (*e, out.getChildFile ("small.png"));
        check (true, "drew every page");
        // use it with the mouse
        e->setSize (1240, 820);
        auto* rv = child<RowsView> (*e); auto& P = p.engine.pattern; P.clear(); rv->bar = 0;
        const float cw = (float) (rv->getWidth() - 312) / 16, rh = (float) rv->getHeight() / 10; const juce::Point<float> c0 (312 + cw * 2.5f, rh * 3.5f), c1 (312 + cw * 6.5f, rh * 3.5f);
        rv->mouseDown (mouse (*rv, c0, c0)); for (float x = c0.x; x <= c1.x; x += 8) rv->mouseDrag (mouse (*rv, { x, c0.y }, c0)); rv->mouseUp (mouse (*rv, c1, c0));
        int n = 0; for (int s = 0; s < 16; ++s) n += P.steps[0][3][s] > 0; check (n == 5, "dragging across the grid draws steps: " + juce::String (n));
        p.undo(); n = 0; for (int s = 0; s < 16; ++s) n += P.steps[0][3][s] > 0; check (n == 0, "one undo takes the stroke back");
        p.designs[0] = kickPresets()[0]; e->showPage (1); auto* dv = child<DesignerView> (*e); pump (50);
        const auto env0 = p.designs[0].env[0].p; const juce::Point<float> mid ((float) dv->getWidth() * 0.6f, 60);
        dv->mouseDoubleClick (mouse (*dv, mid, mid, 2)); check (p.designs[0].env[0].p.size() == env0.size() + 1, "double-click adds a pitch point");
        dv->mouseDoubleClick (mouse (*dv, mid, mid, 2)); check (p.designs[0].env[0].p.size() == env0.size(), "double-click on it removes it");
        dv->mouseDoubleClick (mouse (*dv, mid, mid, 2)); const auto to = mid.translated (-40, 50); dv->mouseDown (mouse (*dv, mid, mid)); dv->mouseDrag (mouse (*dv, to, mid)); pump (80); dv->mouseUp (mouse (*dv, to, mid));
        bool order = true; for (size_t i = 1; i < p.designs[0].env[0].p.size(); ++i) order = order && p.designs[0].env[0].p[i].ms > p.designs[0].env[0].p[i - 1].ms; check (order && p.pads[0].source == srcDesign, "dragging a point reshapes the kick on the pad");
        {
            e->showPage (3); auto* bv = child<BreakView> (*e); pump (30); const float bw = (float) bv->getWidth(); const auto n0 = p.brk.cuts.size(); const juce::Point<float> gap (bw * (p.brk.cuts[1] + p.brk.cuts[2]) * 0.5f, 70);
            bv->mouseDoubleClick (mouse (*bv, gap, gap, 2)); check (p.brk.cuts.size() == n0 + 1, "double-click on the break adds a cut"); const float x1 = bw * p.brk.cuts[1]; const juce::Point<float> m1 (x1, 70), m2 (x1 + 8, 70); const float c0_ = p.brk.cuts[1]; bv->mouseDown (mouse (*bv, m1, m1)); bv->mouseDrag (mouse (*bv, m2, m1)); bv->mouseUp (mouse (*bv, m2, m1)); check (p.brk.cuts[1] > c0_ && std::is_sorted (p.brk.cuts.begin(), p.brk.cuts.end()), "dragging a line moves the cut");
            e->showPage (4); auto* lv = child<LoopView> (*e); pump (30); const float lx = 252 + ((float) lv->getWidth() - 256) / 16 * 2.5f; const float before = p.spec.layers[0].v[2]; const juce::Point<float> q (lx, 50); lv->mouseDown (mouse (*lv, q, q)); lv->mouseUp (mouse (*lv, q, q)); check ((before > 0) != (p.spec.layers[0].v[2] > 0), "clicking a step in the loop changes it");
        }
        e->showPage (0); auto* mv = child<MapView> (*e); p.selected = 2; const auto was = p.pads[2].path; const juce::Point<float> spot ((float) mv->getWidth() * 0.5f, (float) mv->getHeight() * 0.5f);
        bool put = false; for (float x = 20; x < (float) mv->getWidth() && ! put; x += 15) { const juce::Point<float> q (x, spot.y); mv->mouseDown (mouse (*mv, q, q)); mv->mouseUp (mouse (*mv, q, q)); if (p.selectedSound.isNotEmpty()) { mv->mouseDoubleClick (mouse (*mv, q, q, 2)); put = p.pads[2].path != was; } } check (put, "double-click on the map puts the sound on the pad");
        juce::MouseWheelDetails wd; wd.deltaX = 0; wd.deltaY = 0.8f; wd.isReversed = wd.isSmooth = wd.isInertial = false; for (int i = 0; i < 4; ++i) mv->mouseWheelMove (mouse (*mv, spot, spot), wd); shot (*e, out.getChildFile ("zoomed.png"));
        rv->filesDropped ({ s->s[5].path, "/nowhere/missing.wav" }, 50, (int) (rh * 0.5f)); check (p.pads[0].path == s->s[5].path, "dropping a file on a row loads it");
        // two windows' worth of kits in one project, and a sample that has gone missing
        juce::MemoryBlock mb; p.getStateInformation (mb); Processor other; auto x = juce::ValueTree::readFromData (mb.getData(), mb.getSize()); x.getChild (1).setProperty ("path", "/gone/away.wav", nullptr); juce::MemoryOutputStream mo; x.writeToStream (mo); other.setStateInformation (mo.getData(), (int) mo.getDataSize());
        check (other.pads[0].missing && sane (other.renderLoop (44100, 100)), "a missing sample is flagged and the pad still plays");
    }

    if (const auto big = juce::SystemStats::getEnvironmentVariable ("POCKETKIT_BIG", {}); big.isNotEmpty())
    {
        std::cout << "A big folder\n";
        auto t = juce::Time::getMillisecondCounterHiRes(); lib.addFolders ({ big }); pump (200); waitFor (lib, 3000);
        const auto now = lib.sounds(); int loops = 0; for (auto& x : now->s) loops += x.loop;
        std::cout << "        " << now->s.size() << " sounds in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t) / 1000, 1) << " s, " << loops << " loops\n";
        check (now->s.size() > 6300 && loops >= 100, "all read, broken files skipped");
        t = juce::Time::getMillisecondCounterHiRes(); const auto old = now.get(); lib.rescan(); pump (100); for (int i = 0; i < 400 && (lib.busy() || lib.sounds().get() == old); ++i) pump (20);
        std::cout << "        opened again from the cache in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t) / 1000, 2) << " s\n";
        const auto same = lib.sounds(); bool still = same->s.size() == now->s.size(); for (size_t i = 0; still && i < same->s.size(); ++i) { const int j = now->find (same->s[i].path); still = j >= 0 && (now->s[(size_t) j].loop || std::abs (now->s[(size_t) j].x - same->s[i].x) < 1.0e-5f); } check (still, "and nothing moved on the map");
        p.loop = {}; p.stepLoop (1); check (p.loop.path.isNotEmpty() && p.get ("loop_on") > 0.5f && sane (p.renderLoop (44100, 120)), "a percussion loop joins in: " + p.loop.name);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->addToDesktop (0); ed->setVisible (true); t = juce::Time::getMillisecondCounterHiRes(); shot (*ed, out.getChildFile ("big.png"));
    }

    if (argc > 2)
    {
        std::cout << "The built plugin, loaded like a DAW does\n";
        juce::VST3PluginFormat fmt; juce::OwnedArray<juce::PluginDescription> found; fmt.findAllTypesForFile (found, juce::File (argv[2]).getFullPathName());
        check (found.size() == 1 && found[0]->isInstrument, "found as an instrument");
        juce::String err; auto pl = found.isEmpty() ? nullptr : fmt.createInstanceFromDescription (*found[0], 44100, 256, err);
        check (pl != nullptr, "opens " + err);
        if (pl != nullptr)
        {
            Head hh; hh.bpm = 90; pl->setPlayHead (&hh); check (pl->getBusCount (false) == 9, "main output and one per pad");
            pl->prepareToPlay (44100, 256); auto b = play (*pl, hh, 44100, 6, 256); check (sane (b) && b.getMagnitude (0, b.getNumSamples()) > 0.05f, "plays with the transport: peak " + juce::String (b.getMagnitude (0, b.getNumSamples()), 2)); writeWav (out.getChildFile ("host.wav"), b, 44100, 16);
            {
                // Ableton Live switches on every output a plugin offers; the kit must still come out of the main one
                pl->releaseResources(); auto lay = pl->getBusesLayout(); for (int i = 1; i < lay.outputBuses.size(); ++i) lay.outputBuses.getReference (i) = juce::AudioChannelSet::stereo();
                const bool took = pl->setBusesLayout (lay); pl->prepareToPlay (44100, 256); hh.ppq = 0;
                auto w = play (*pl, hh, 44100, 6, 256);
                check (took && w.getRMSLevel (0, 0, w.getNumSamples()) > b.getRMSLevel (0, 0, b.getNumSamples()) * 0.8f, "still heard on the main output when the DAW opens every output: loudness " + juce::String (w.getRMSLevel (0, 0, w.getNumSamples()), 3) + " vs " + juce::String (b.getRMSLevel (0, 0, b.getNumSamples()), 3));
            }
            check (pl->getParameters().size() >= 82 && pl->getParameters().size() < 110, juce::String (pl->getParameters().size()) + " parameters to automate");
            juce::MemoryBlock m; pl->getStateInformation (m); pl->setStateInformation (m.getData(), (int) m.getSize());
            if (auto* ed = pl->createEditorIfNeeded()) { ed->addToDesktop (0); ed->setVisible (true); pump (1500); check (ed->getWidth() == 1240, "its window opens at " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight())); delete ed; } else check (false, "its window opens");
            pump (200); pl->releaseResources();
        }
    }
    p.setPlayHead (nullptr);
    std::cout << (failed ? juce::String (failed) + " FAILED" : juce::String ("All passed")) << std::endl;
    return failed ? 1 : 0;
}
