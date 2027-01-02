#include <set>
#include <map>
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

static void faces (const juce::File& out)
{
    { auto pr = std::make_unique<Processor>(); auto& p = *pr; p.newKit (17, 0);
        { const auto l = p.exportLogic(); juce::FileInputStream in (l.midi); juce::MidiFile mf; mf.readFrom (in); bool ok = mf.getNumTracks() == 2; int hits = 0; if (ok) for (auto* e : *mf.getTrack (1)) if (e->message.isNoteOn()) { ++hits; ok = ok && e->message.getNoteNumber() >= 36 && e->message.getNoteNumber() < 36 + l.sounds.size(); }
          check (l.sounds.size() >= kPads && ok && hits > 0 && l.sounds[0].contains ("01 ") && ! p.logicNotes, "the Logic kit has a sound per pad and a beat that matches: " + juce::String (l.sounds.size()) + " sounds, " + juce::String (hits) + " hits"); }
    }

    std::cout << "Faces, jungle and growing\n";
    Processor p; Head h; h.bpm = 172; p.setPlayHead (&h); p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
    auto rows = [&] { juce::String s; for (int b = 0; b < p.engine.pattern.bars; ++b) for (int v = 0; v < kPads; ++v) for (int k = 0; k < 16; ++k) s << (p.engine.pattern.steps[b][v][k] > 0 ? "x" : "."); return s; };
    auto brk = [&] { juce::String s; for (int b = 0; b < p.engine.pattern.brkBars; ++b) for (auto& q : p.engine.pattern.brk[b]) s << q.slice.load() << "/" << q.rep.load() << "/" << juce::String (q.pitch.load(), 0) << (q.rev ? "r" : "") << " "; return s; };
    for (int f = 0; f < pk::kNumFaces; ++f) { p.face = f; const auto b4 = rows(), k4 = brk(); p.inspire (0); check (f == pk::JungleFace ? brk() != k4 : rows() != b4, juce::String (pk::faceName (f)) + ": Inspire me changes the beat"); p.undo(); check (rows() == b4 && brk() == k4, "  and undo brings it back"); }
    p.pads[1].locked = true; p.setBars (2); auto snare = [&] { juce::String s; for (int k = 0; k < 16; ++k) s << (p.engine.pattern.steps[0][1][k] > 0 ? "x" : "."); return s; }; const auto sn = snare(); for (int i = 0; i < 40; ++i) { p.face = i % 6 == 4 ? 0 : i % 6; p.inspire (0); } check (snare() == sn, "a locked pad never changes");
    p.pads[1].locked = false; p.allBars = false; p.engine.pattern.clear(); p.pull (1); p.faces.set (0, pk::even (5)); p.push (1); int n0 = 0, n1 = 0; for (int k = 0; k < 16; ++k) { n0 += p.engine.pattern.steps[0][0][k] > 0; n1 += p.engine.pattern.steps[1][0][k] > 0; } check (n0 == 0 && n1 == 5, "one bar only means one bar only"); p.allBars = true;
    p.engine.pattern.steps[0][0][0] = 0.4f; p.pull (0); auto r = p.faces.row[0]; r[0] = true; r[8] = true; p.faces.row[0] = r; p.push (0); check (std::abs (p.engine.pattern.steps[0][0][0] - 0.4f) < 1e-6f, "hits you keep stay as loud as they were");
    // parts: what plays, in the DAW and from this window
    {
        Processor q; Head hh; q.setPlayHead (&hh); q.prepareToPlay (48000, 256); q.newKit (0); q.set ("ghost_on", 0); q.set ("loop_on", 0); q.set ("break_on", 0); hh.ppq = 0;
        auto loud = [&] { hh.ppq = 0; q.prepareToPlay (48000, 256); const auto b = play (q, hh, 48000, 2.0, 256); return b.getMagnitude (0, 2000, b.getNumSamples() - 2000); };
        check (loud() > 0.01f, "the pads play"); q.setPart (0, false); check (loud() < 0.001f, "Pads off is silent"); q.setBuiltinBreak (0); check (q.partOn (2) && loud() > 0.01f, "the break plays without the pads");
        q.setPart (2, false); hh.playing = false; q.playButton = true; q.pagePart = 1; loud(); check (loud() > 0.01f, "Just this page plays a break that is switched off"); q.pagePart = 0; check (loud() > 0.01f, "Just this page plays the pads"); q.justPage = false; loud(); check (loud() < 0.001f, "with it off, nothing that is switched off plays"); q.playButton = false; q.setPlayHead (nullptr);
    }
    // jungle
    p.setOwnBreak(); check (p.brk.cuts.size() == 16 && p.sliceKinds()[4] == 1 && p.sliceKinds()[0] == 0, "a break you write is cut into 16, kick first, snare on 5");
    const auto a1 = p.breakAudio(); p.brk.own[0][6] = 'x'; p.ownChanged(); check (p.breakAudio() != a1 && p.sliceKinds()[6] == 0, "editing its steps plays them");
    for (int m = 0; m < pk::kNumMoves; ++m) { p.breakCut (0, 0); const auto b4 = brk(); p.breakMove (0, m); check (brk() != b4, juce::String ("move: ") + pk::moveName (m)); h.ppq = 0; const auto a = play (p, h, 48000, 1.5, 256); check (sane (a), "  plays cleanly"); }
    p.breakBars (4); for (int c = 0; c < 8; ++c) p.breakCut (c % 4, c); h.ppq = 0; check (sane (play (p, h, 48000, 5.6, 256)), "ready cuts play");
    // saved
    { p.faces.word = "Tick tock"; p.faces.bo[3].b = 0.7f; p.face = 3; juce::MemoryBlock m; p.getStateInformation (m); Processor q; q.prepareToPlay (48000, 256); q.setStateInformation (m.getData(), (int) m.getSize()); juce::String x, y; for (int i = 0; i < 4; ++i) { x << p.brk.own[i]; y << q.brk.own[i]; } check (q.brk.builtin == 4 && x == y && q.faces.word == "Tick tock" && std::abs (q.faces.bo[3].b - 0.7f) < 0.01f && q.face == 3, "a project reopens with your break and faces"); }
    // MIDI out and recording
    { p.set ("midi_out", 1); p.engine.pattern.clear(); p.engine.pattern.bars = 1; for (int k = 0; k < 16; k += 4) p.engine.pattern.steps[0][0][k] = 1; h.ppq = 0; int on = 0, off = 0; juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), 256); for (int i = 0; i < 48000 * 60 / 172 * 8 / 256; ++i) { b.clear(); juce::MidiBuffer m; p.processBlock (b, m); for (const auto x : m) x.getMessage().isNoteOn() ? ++on : ++off; h.ppq += 256 * 172 / 60.0 / 48000; } check (on == 8 && off >= 7, "the beat goes out as MIDI: " + juce::String (on) + " notes in two bars"); p.set ("midi_out", 0); }
    { p.engine.pattern.clear(); p.recording = true; h.ppq = 1.02; juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 38, 0.8f), 3); play (p, h, 48000, 0.4, 256, m); p.recording = false; check (std::abs (p.engine.pattern.steps[0][1][4] - 0.8f) < 0.02f, "a recorded note lands on the nearest step"); }
    // growing and finding
    { const auto g = p.geneOf (0); check (! g.sampled, "a synth pad grows from its settings"); const auto was = p.padParams (0); check (p.growKit (0.6f) == 8 && std::abs (p.padParams (0).tune - was.tune) + std::abs (p.padParams (0).decay - was.decay) > 0.001f, "the whole kit grows");
      juce::AudioBuffer<float> hit (1, 9000); for (int i = 0; i < 9000; ++i) hit.setSample (0, i, std::sin ((float) i * 0.02f) * std::exp (-(float) i / 2000)); const auto f = out.getChildFile ("seed.wav"); writeWav (f, hit, 44100); p.loadPad (0, f, false); const auto s = p.geneOf (0); check (s.sampled, "a sample grows from its sound"); const auto a = pk::renderGene (s, 48000); p.useGrown (0, s, a, 48000); check (p.pads[0].path.contains ("Grown") && ! p.pads[0].missing, "a grown sample is saved and on its pad");
      const auto t = p.findFromLibrary(); std::cout << "        " << t << std::endl; check (t.isNotEmpty(), "finding library samples says what happened"); }
    { check (pk::kNumGenres == 20, "20 genres"); for (int g : { 17, 18, 19 }) { p.newKit (g); h.ppq = 0; const auto a = play (p, h, 48000, 2, 256); check (sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.1f && styles()[(size_t) p.style].genre == g, juce::String (pk::genreProfile (g).name) + " " + styles()[(size_t) p.style].name + " makes a kit and beat"); } }
    // the window, page by page
    std::unique_ptr<Editor> e (new Editor (p)); auto snap = [&] (const juce::String& n) { pump (150); auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1.3f); const auto f = out.getChildFile (n + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
    { float hi = 0, lo = 9; for (int g = 0; g < pk::kNumGenres; ++g) { p.newKit (g); const auto a = p.renderLoop (44100, 140); const float m = a.getMagnitude (0, a.getNumSamples()); hi = std::max (hi, m); lo = std::min (lo, m); } check (hi < 0.72f && lo > 0.3f, "new kits peak between " + juce::String (20 * std::log10 (lo), 1) + " and " + juce::String (20 * std::log10 (hi), 1) + " dB"); p.set ("output", 5.0f); p.newBeat(); { const auto a = p.renderLoop (44100, 140); check (a.getMagnitude (0, a.getNumSamples()) < 0.72f, "a new beat turns a too-loud kit down"); } }
    p.setBars (1); p.newKit (5); h.ppq = 0; snap ("page-map");
    for (int f = 0; f < pk::kNumFaces; ++f) { e->showPage (6 + f); if (f == pk::JungleFace) { p.setOwnBreak(); p.breakBars (2); } p.inspire (0); play (p, h, 48000, 0.37, 256); snap (juce::String ("page-") + pk::faceName (f)); }
    e->showPage (3); snap ("page-break"); e->showPage (6); auto* fv = child<FacesView> (*e); auto* pic = fv->getChildComponent (0); { const auto b4 = rows(); const juce::Point<float> c ((float) pic->getWidth() / 2, (float) pic->getHeight() / 2), a (c.x, 13), b (c.x + c.y - 12, c.y); pic->mouseDown (mouse (*pic, a, a)); for (int i = 1; i < 8; ++i) pic->mouseDrag (mouse (*pic, a + (b - a) * ((float) i / 7), a)); pic->mouseUp (mouse (*pic, b, a)); check (rows() != b4, "dragging a ring turns it"); }
    e->showPage (6 + pk::JungleFace); { auto* jv = child<JungleView> (*e); auto* jp = jv->getChildComponent (0); const auto b4 = brk(); juce::Point<float> w ((float) jp->getWidth() * 0.3f, 110), q ((float) jp->getWidth() * 0.5f, (float) jp->getHeight() - 14); jp->mouseDown (mouse (*jp, w, w)); jp->mouseUp (mouse (*jp, w, w)); jp->mouseDown (mouse (*jp, q, q, 1, juce::ModifierKeys::rightButtonModifier)); jp->mouseUp (mouse (*jp, q, q)); const auto cleared = brk(); jp->mouseDown (mouse (*jp, q, q)); jp->mouseUp (mouse (*jp, q, q)); check (cleared != b4 && brk() != cleared, "clearing and placing a slice"); snap ("jungle-step"); }
    for (int i = 0; i < 12; ++i) { e->showPage (i); pump (20); } check (true, "every page opens and closes");
    for (auto* c : e->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText() == "Grow") { b->triggerClick(); break; } snap ("grow");
    e->setSize (1160, 760); e->showPage (6 + pk::JungleFace); if (auto* g = child<GrowPanel> (*e)) g->setVisible (false); snap ("small"); e = nullptr; p.setPlayHead (nullptr);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "test-out"); out.createDirectory();
    if (argc > 2 && juce::String (argv[2]) == "ghosts") { // the ghost row, fills, flams and per-hit pitch
        Processor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); p.newKit (5, 16); auto& P = p.engine.pattern; for (int v = 0; v < kPads; ++v) p.setSource (v, srcSynth); p.set ("break_on", 0); p.set ("loop_on", 0);
        int n = 0; for (int b = 0; b < P.bars; ++b) for (auto& x : P.ghost[b]) n += x > 0; check (n > 0, "a new drum & bass beat brings ghosts: " + juce::String (n));
        p.ghostAmount = 0.9f; for (int d = 0; d <= kGhostMix; ++d) { p.ghostDrum = d; int m = 0; bool right = true, clear = true; for (int k = 0; k < 6; ++k) { p.makeGhosts(); for (int b = 0; b < P.bars; ++b) for (int s = 0; s < 16; ++s) if (P.ghost[b][s] > 0) { ++m; right = right && (d == kGhostMix || P.ghostPad[b][s] == d); clear = clear && P.steps[b][pk::Snare][s] <= 0; } } check (m > 0 && right && clear, "ghosts for " + juce::String (d == kGhostMix ? "a mix" : pk::voiceName (d)) + ": " + juce::String (m)); }
        P.clear(); p.hasFill = false; auto peak = [&] (float a, float b) { const auto x = p.renderLoop (48000, 120); return x.getMagnitude ((int) (a * 6000), (int) ((b - a) * 6000)); }; P.bars = 1; P.ghost[0][4] = 0.3f; P.ghostPad[0][4] = pk::Snare; p.set ("ghost_on", 1); const float on = peak (4, 6); p.set ("ghost_on", 0); const float off = peak (4, 6); P.steps[0][pk::Snare][4] = 1.0f; const float full = peak (4, 6); check (on > 0.01f && off < 1.0e-4f && on < full * 0.6f, "a ghost is heard, far under the main hit, and the switch silences it (" + juce::String (on, 3) + " / " + juce::String (full, 3) + ")"); p.set ("ghost_on", 1);
        P.clear(); P.steps[0][pk::Tom][0] = 1.0f; auto hz = [&] { const auto x = p.renderLoop (48000, 120); return freqAt (x, 48000, 60, 160); }; const float f0 = hz(); P.tune[0][pk::Tom][0] = 7.0f; const float f7 = hz(); check (std::abs (f7 / f0 - 1.498f) < 0.12f, "a hit can be tuned on its own: " + juce::String (f0) + " to " + juce::String (f7) + " Hz");
        P.clear(); P.steps[0][pk::Snare][4] = 1.0f; P.rolls[0][pk::Snare][4] = kFlam; const float grace = peak (3.75f, 3.98f), before = peak (3.0f, 3.7f); check (grace > 0.01f && before < 1.0e-4f, "a flam's grace note lands just ahead");
        bool ok = true; juce::String bad; int toms = 0; p.newKit (5, 16);
        auto sig = [&] { juce::String q; const int z = P.bars - 1; for (int v = 0; v < kPads; ++v) for (int s = 0; s < 16; ++s) q << juce::String (P.steps[z][v][s].load(), 3) << "/" << P.rolls[z][v][s].load() << "/" << juce::String (P.tune[z][v][s].load(), 1) << " "; for (int s = 0; s < 16; ++s) q << juce::String (P.ghost[z][s].load(), 3) << " "; return q; };
        for (int t = 0; t < kNumFills; ++t) for (int len : { 4, 8, 12, 16 }) for (int k = 0; k < 4; ++k)
        {
            p.removeFill(); const auto was = sig(); p.fillType = t; p.fillLen = len; p.makeFill (true); const auto now = sig(); int hits = 0; for (int s = 16 - len; s < 16; ++s) { toms += P.steps[P.bars - 1][pk::Tom][s] > 0; for (int v = 0; v < kPads; ++v) hits += P.steps[P.bars - 1][v][s] > 0; }
            p.removeFill(); if (was != sig() || (t != fillStutter && was == now) || hits < (t == fillDrop ? 1 : 2)) { ok = false; bad << pkit::fillStyles()[(size_t) t].name << " " << len << "; "; }
        }
        check (ok && toms > 100, "every fill, every length: plays, then goes without a trace (" + juce::String (toms) + " tom hits) " + bad);
        p.fillType = fillRound; p.fillLen = 16; p.makeFill (true); p.makeGhosts(); juce::MemoryBlock m; p.getStateInformation (m); Processor q; q.setStateInformation (m.getData(), (int) m.getSize()); auto a = p.renderLoop (48000, 170), b = q.renderLoop (48000, 170); check (a.getNumSamples() == b.getNumSamples() && std::abs (a.getRMSLevel (0, 0, a.getNumSamples()) - b.getRMSLevel (0, 0, b.getNumSamples())) < 0.004f && q.hasFill && q.fillType == fillRound, "ghosts, pitches and the fill come back with the project");
        q.removeFill(); p.removeFill(); bool same = true; for (int s = 0; s < 16; ++s) { const int z = P.bars - 1; same = same && std::abs (P.ghost[z][s] - q.engine.pattern.ghost[z][s]) < 0.001f && P.rolls[z][pk::Tom][s] == q.engine.pattern.rolls[z][pk::Tom][s]; } check (same, "and the fill still comes off cleanly after loading");
        const auto mf = p.dragMidi(); juce::MidiFile mid; juce::FileInputStream in (mf); check (mid.readFrom (in) && mid.getTrack (1)->getNumEvents() > 30, "MIDI goes out with the ghosts in");
        return failed > 0; }
    if (argc > 2 && juce::String (argv[2]) == "studio") { // Crate Kick and Crate Snare, inside
        Processor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); const juce::File od (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); od.createDirectory(); auto rms = [] (const juce::AudioBuffer<float>& b) { return b.getNumSamples() ? b.getRMSLevel (0, 0, b.getNumSamples()) * std::sqrt ((float) b.getNumSamples()) : 0.0f; };
        std::unique_ptr<Editor> e (dynamic_cast<Editor*> (p.createEditor())); e->setVisible (true);
        for (int w = 0; w < 2; ++w)
        {
            const int v = Processor::designPad (w); p.designs[w] = (w ? snarePresets() : kickPresets())[2]; p.designChanged (w, false); const auto plain = p.renderedDesign (w); e->showPage (w + 1); pump (50); shot (*e, od.getChildFile (w ? "snare_page.png" : "kick_page.png")); auto* dv = child<DesignerView> (*e); juce::ignoreUnused (dv); auto* fv = child<StudioView> (*e); fv->open (w); pump (400); const auto a = p.renderedDesign (w); std::cout << "lengths " << plain.getNumSamples() << " " << a.getNumSamples() << " tops " << plain.getMagnitude (0, plain.getNumSamples()) << " " << a.getMagnitude (0, a.getNumSamples()) << "\n"; check (std::abs (juce::Decibels::gainToDecibels (rms (a) / rms (plain))) < 2.5f, "opening the full designer keeps the sound: " + juce::String (juce::Decibels::gainToDecibels (rms (a) / rms (plain)), 2) + " dB"); shot (*e, od.getChildFile (w ? "snare_full.png" : "kick_full.png"));
            juce::MemoryBlock m0; p.studio[w]->save (m0); auto d = p.designs[w]; d.setTail (d.tailHz() * 1.5f); p.studio[w]->setDesign (d, false); for (int i = 0; i < 40; ++i) pump (25); check (std::abs (p.designs[w].tailHz() - d.tailHz()) < 0.5f && p.pads[v].source == srcDesign, "a change in the full designer reaches the pad"); const auto b = p.renderedDesign (w); check (b.getNumSamples() != a.getNumSamples() || std::abs (b.getSample (0, 900) - a.getSample (0, 900)) > 1.0e-4f, "and you hear it");
            fv->shut(); juce::MemoryBlock m; p.getStateInformation (m); Processor q; q.setPlayConfigDetails (0, 2, 48000, 512); q.prepareToPlay (48000, 512); q.setStateInformation (m.getData(), (int) m.getSize()); const auto c = q.renderedDesign (w); bool same = q.studioOn[w] && std::abs (c.getNumSamples() - b.getNumSamples()) < 600; for (int i = 0; same && i < std::min (b.getNumSamples(), c.getNumSamples()); i += 97) same = std::abs (b.getSample (0, i) - c.getSample (0, i)) < 0.01f; check (same, "it's saved with the song"); std::cout << "song is " << m.getSize() / 1024 << " KB\n"; p.mark(); p.designs[w].setTail (90); p.designChanged (w, false); for (int i = 0; i < 20; ++i) pump (25); p.undo(); for (int i = 0; i < 20; ++i) pump (25); check (std::abs (p.designs[w].tailHz() - d.tailHz()) < 0.6f, "Undo on the simple page still works");
        }
        std::cout << (failed ? juce::String (failed) + " failed\n" : juce::String ("All passed\n")); return failed; }
    if (argc > 2 && juce::String (argv[2]) == "grooves") { // every groove, in numbers, then the list and the tools
        int odd = 0; std::set<juce::String> seen; for (auto& q : grooves()) { const auto d = grooveSpec (q, 140); int k = 0, sn = 0, hands = 0; juce::String sig; for (int b = 0; b < d.bars * 16; ++b) { k += d.v[lnKick][b] > 0; sn += d.v[lnSnare][b] > 0.5f || d.v[lnStick][b] > 0.5f; int h = 0; for (int l = 0; l < kNumLanes; ++l) { h += isHand (l) && d.v[l][b] > 0; sig << juce::roundToInt (d.v[l][b] * 9); } hands = std::max (hands, h); } for (float x : d.p) sig << x; check (k >= d.bars, juce::String (q.name) + " has a kick"); check (sn > 0 || q.family == 12 + 50, juce::String (q.name) + " has a snare"); check (hands <= 2, juce::String (q.name) + " has two hands"); if (! seen.insert (sig).second) { ++odd; std::cout << "the same as another: " << q.name << "\n"; } } check (odd == 0, "every groove is different"); std::cout << families().size() << " players, " << grooves().size() << " grooves\n";
        HitCache hc; juce::AudioBuffer<float> all; const juce::File od (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); od.createDirectory(); float lo = 9, hi = 0; juce::String lon, hin; for (size_t i = 0; i < grooves().size(); i += 33) { const auto d = grooveSpec (grooves()[i], 128); const auto a = play (d, hc); const float e = a.audio.getRMSLevel (0, 0, a.audio.getNumSamples()); check (a.audio.getMagnitude (0, a.audio.getNumSamples()) <= 1 && e > 0.02f, juce::String (grooves()[i].name) + " plays"); if (e < lo) { lo = e; lon = d.groove; } if (e > hi) { hi = e; hin = d.groove; } } std::cout << "quietest " << lon << " " << lo << ", loudest " << hin << " " << hi << "\n";
        Processor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); auto wait = [&] { for (int i = 0; i < 400; ++i) { pump (25); if (! p.drummerBusy()) break; } pump (120); }; p.useGroove (grooveSpec (grooves()[40], 120)); wait(); check (p.drummerOn() && p.drummer.groove == juce::String::fromUTF8 (grooves()[40].name) && p.breakAudio() != nullptr, "a groove plays on the Break row");
        const auto was = p.drummer; p.drummer.keep = kpKick; p.useGroove (grooveSpec (grooves()[170], 120)); bool same = true, moved = false; for (int s = 0; s < 64; ++s) { same = same && p.drummer.v[lnKick][s] == was.v[lnKick][s]; moved = moved || p.drummer.v[lnSnare][s] != was.v[lnSnare][s]; } check (same && moved, "a part you keep stays, the rest changes"); p.newTake(); for (int s = 0; s < 64; ++s) same = same && p.drummer.v[lnKick][s] == was.v[lnKick][s]; check (same, "through a new take too");
        laneTool (p.drummer, lnHat, 0, ltOffbeats, 1); check (p.drummer.v[lnHat][2] > 0 && p.drummer.v[lnHat][0] == 0, "offbeats"); laneTool (p.drummer, lnHat, 0, ltLater, 1); check (p.drummer.v[lnHat][3] > 0 && p.drummer.v[lnHat][2] == 0, "a step later"); copyBar (p.drummer, 0, 2); check (p.drummer.v[lnHat][35] > 0, "copies a bar");
        const auto f = p.saveGroove ("Test groove"); check (f.existsAsFile() && p.myGrooves().size() >= 1, "saved as your own"); const auto mine = p.drummer; p.useGroove (grooveSpec (grooves()[3], 120)); check (p.loadGroove (f) && std::equal (&p.drummer.v[0][0], &p.drummer.v[0][0] + kNumLanes * kDSteps, &mine.v[0][0], [] (float a, float b) { return std::abs (a - b) < 0.002f; }), "and it comes back as it was"); { juce::MemoryBlock m; p.getStateInformation (m); Processor q; q.setStateInformation (m.getData(), (int) m.getSize()); check (q.drummer.keep == p.drummer.keep && q.drummer.groove == p.drummer.groove, "and with the song"); }
        std::unique_ptr<Editor> e (dynamic_cast<Editor*> (p.createEditor())); if (e != nullptr) { e->setVisible (true); e->showPage (5); wait(); shot (*e, od.getChildFile ("groove_kit.png")); auto* dv = child<DrummerView> (*e); dv->menu.now = p.drummer.groove; dv->menu.open(); pump (50); shot (*e, od.getChildFile ("groove_menu.png")); dv->menu.find ("afro"); check (dv->menu.showing() >= 5, "search finds the Afrobeat grooves"); dv->menu.pick (1); wait(); check (p.drummer.groove == "Shrine", "picking one plays it: " + p.drummer.groove); dv->menu.setVisible (false); dv->showNotes (true); pump (50); shot (*e, od.getChildFile ("groove_notes.png")); }
        std::cout << (failed ? juce::String (failed) + " failed\n" : juce::String ("All passed\n")); return failed; }
    if (argc > 2 && juce::String (argv[2]) == "drums") { // how the acoustic drummer sounds, in numbers, with the takes as files
 HitCache c;
  for (int f : { 2, 3, 0, 8, 9, 7 }) { auto d = makeDrummer (f, 4, 172, 11); if (f == 8 || f == 9) d.bpm = 96; const double t = juce::Time::getMillisecondCounterHiRes(); auto p = play (d, c); const double ms = juce::Time::getMillisecondCounterHiRes() - t; auto file = out.getChildFile (juce::String (f) + ".wav"); file.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (file.createOutputStream().release(), kMakeRate, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer (p.audio, 0, p.audio.getNumSamples());
    auto b = p.audio; const float rms = b.getRMSLevel (0, 0, b.getNumSamples()); float j = std::abs (b.getSample (0, 0) - b.getSample (0, b.getNumSamples() - 1)); float e[6]; const float fq[7] = { 30, 110, 350, 1200, 4000, 9000, 18000 }; for (int k = 0; k < 6; ++k) { auto q = b; for (int z = 0; z < 2; ++z) { studio::cutLow (q, fq[k]); studio::cutHigh (q, fq[k + 1]); } e[k] = juce::Decibels::gainToDecibels (q.getRMSLevel (0, 0, q.getNumSamples()) / rms); }
    printf ("%-18s %5.0f ms  rms %.1f dB crest %.1f  join %.3f  bands", families()[(size_t) f].name, ms, juce::Decibels::gainToDecibels (rms), juce::Decibels::gainToDecibels (b.getMagnitude (0, b.getNumSamples()) / rms), j); for (float x : e) printf (" %6.1f", x); printf ("\n"); }  return 0; }
    if (argc > 2 && juce::String (argv[2]) == "speed")
    {
        // how long a DAW waits: making the plug-in, opening its window the first time and again, and changing its size
        auto ms = [] (auto&& f) { const auto t = juce::Time::getMillisecondCounterHiRes(); f(); return juce::String (juce::Time::getMillisecondCounterHiRes() - t, 1) + " ms"; };
        for (int i = 0; i < 3; ++i)
        {
            std::unique_ptr<Processor> p; std::unique_ptr<juce::AudioProcessorEditor> e; juce::MemoryBlock m;
            std::cout << "make " << ms ([&] { p = std::make_unique<Processor>(); }); p->prepareToPlay (48000, 256);
            std::cout << " | save " << ms ([&] { p->getStateInformation (m); }) << " | load " << ms ([&] { p->setStateInformation (m.getData(), (int) m.getSize()); });
            std::cout << " | window " << ms ([&] { e.reset (p->createEditor()); }) << " | draw " << ms ([&] { e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f); });
            std::cout << " | resize " << ms ([&] { for (int k = 0; k < 10; ++k) e->setSize (1200 + k * 30, 800 + k * 20); }) << " x10 | close " << ms ([&] { e.reset(); }) << " | delete " << ms ([&] { p.reset(); }) << std::endl;
        }
        return 0;
    }
    if (argc > 2 && juce::String (argv[2]) == "faces") { faces (out); std::cout << (failed ? "FAILED" : "All passed") << std::endl; return failed; }

    std::cout << "Library and map\n";
    auto pr = std::make_unique<Processor>(); auto& p = *pr;
    auto& lib = *p.library;
    waitFor (lib, 300);
    auto set = lib.sounds();
    check (set->s.size() == (size_t) (pk::kNumGenres * 2 * 8 + kNumClassicKits * 8 + 36 + 6 * 26), "PocketKit's own sounds are on the map: " + juce::String (set->s.size()));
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
        float worst = 0; for (int i = 4800; i + 480 < a.getNumSamples(); i += 480) worst = std::max (worst, std::abs (a.getRMSLevel (0, i, 480) - b.getRMSLevel (0, i, 480)));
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
        for (int g = 0; g < pk::kNumGenres; ++g) if (stylesOf (g).size() < 3) { ok = false; bad << g << " "; }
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
        { const double own = p.brk.beats * 60.0 / (p.breakAudio()->audio.getNumSamples() / p.breakAudio()->rate); auto e = p.renderLoop (48000, own, 8); const auto& o = p.breakAudio()->audio; double xy = 0, xx = 0, yy = 0; for (int i = 0; i < std::min (e.getNumSamples(), o.getNumSamples()); ++i) { const double x = e.getSample (0, i), y = o.getSample (0, i); xy += x * y; xx += x * x; yy += y * y; } const double c = xy / std::sqrt (xx * yy + 1e-9); check (c > 0.8, "in order and at its own tempo it matches the recording: " + juce::String (c * 100, 0) + "%"); }
        for (auto& b : P.brk) for (auto& s : b) s.plain (kRest); P.brk[0][4].plain (0); h.ppq = 0; p.prepareToPlay (sr, 512); a = play (p, h, sr, 60.0 / 110 * 4, 512); const int o = onset (a), want = (int) (60.0 / 110 * sr); check (std::abs (o - want) < 600, "a slice on step 5 lands there"); check (a.getMagnitude (0, want / 2) < 0.001f && a.getRMSLevel (0, want + (int) (0.3 * sr), 4000) < 0.004f, "with silence either side");
        P.brk[0][4].rev = true; h.ppq = 0; p.prepareToPlay (sr, 512); auto rv = play (p, h, sr, 60.0 / 110 * 4, 512); float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d += std::abs (a.getSample (0, i) - rv.getSample (0, i)); check (sane (rv) && d > 10, "reverse changes it"); P.brk[0][4].rep = 4; P.brk[0][4].pitch = 5; P.brk[0][4].pan = -1; h.ppq = 0; p.prepareToPlay (sr, 512); rv = play (p, h, sr, 60.0 / 110 * 4, 512); check (sane (rv) && rv.getRMSLevel (0, 0, rv.getNumSamples()) > rv.getRMSLevel (1, 0, rv.getNumSamples()) * 20, "rolls, pitch and pan work on one step");
        p.breakOriginal(); for (int i = 0; i < 6; ++i) p.chop (1); p.set ("break_drive", 0.6f); p.set ("break_crush", 0.5f); p.set ("break_low", 200); p.set ("break_high", 6000); p.set ("break_tune", -4); h.ppq = 0; p.prepareToPlay (sr, 512); a = play (p, h, sr, 5, 333); check (sane (a) && a.getMagnitude (0, a.getNumSamples()) > 0.05f, "chopped hard with every effect on, still clean"); for (auto* q : { "break_drive", "break_crush", "break_tune" }) p.set (q, 0); p.set ("break_low", 20); p.set ("break_high", 20000);
        const auto mine = out.getChildFile ("my break.wav"); writeWav (mine, makeBreak (28, 95, 1, 77), kMakeRate, 16); check (p.addBreak (mine) && std::abs (p.brk.beats - 4) < 0.1, "a file of your own loads, " + juce::String (p.brk.cuts.size()) + " slices"); { const auto fast = out.getChildFile ("fast.wav"); juce::AudioBuffer<float> b (1, (int) (48000 * 480.0 / 168)); b.clear(); juce::Random r (4); const double st = 48000 * 15.0 / 168; for (int i = 0; i < 32; ++i) { const int q = i % 16; const bool k = q == 0 || q == 10, sn = q == 4 || q == 12; for (int j = 0; j < 7000 && (int) (i * st) + j < b.getNumSamples(); ++j) { const float t = j / 48000.0f; float v = 0; if (k) v += std::sin (6.28f * 55 * t) * std::exp (-t * 14); if (sn) v += 0.8f * (r.nextFloat() * 2 - 1) * std::exp (-t * 25); if (i % 2 == 0) v += 0.15f * (r.nextFloat() * 2 - 1) * std::exp (-t * 90); b.addSample (0, (int) (i * st) + j, v * 0.6f); } } writeWav (fast, b, 48000, 16); check (p.addBreak (fast) && std::abs (p.brk.beats - 8) < 0.1, "a break at 168 isn't taken for one at 84: " + juce::String (p.brk.beats) + " beats"); p.addBreak (mine); }
        check (! p.addBreak (juce::File ("/nowhere.wav")), "a missing one is refused"); p.sliceBreak (32); check (p.brk.cuts.size() == 32, "re-slices into 32"); p.sliceBreak (0); const int n = p.slicesToPads(); check (n >= 2, "slices become pads: " + juce::String (n)); check (p.saveBreak().existsAsFile(), "the chop saves as a loop");
    }

    std::cout << "Acoustic drummer\n";
    {
        auto waitDrums = [&] { for (int i = 0; i < 400; ++i) { pump (25); if (! p.drummerBusy()) break; } pump (120); };
        // the kit
        DrumSpec d; Ear ear; bool fine = true, right = true; juce::String heard; for (int pc = 0; pc < kNumPieces; ++pc) for (float v : { 0.1f, 0.5f, 1.0f }) { const auto x = pieceHit (pc, v, d.p, 7, 1); for (float s : x) fine = fine && std::isfinite (s) && std::abs (s) <= 1.0001f; const auto l = ear.listen (x.data(), (int) x.size(), kMakeRate, -1); if (v > 0.9f) heard << typeName (l.type) << " "; if (pc == pcKick) right = right && l.type == tKick; if (pc == pcSnare) right = right && l.type == tSnare; if (pc == pcHat) right = right && l.type == tHat; if (pc == pcTomLo) right = right && l.type == tTom; }
        check (fine, "every drum rings cleanly at every strength"); check (right, "kick, snare, hat and tom are recognised: " + heard);
        auto centre = [&] (int pc, float v, int f = 33) { const auto x = pieceHit (pc, v, d.p, 7, 1); return ear.listen (x.data(), (int) x.size(), kMakeRate, -1).f[f]; }; check (centre (pcKick, 1) > centre (pcKick, 0.15f) && centre (pcTomLo, 1) > centre (pcTomLo, 0.15f), "harder hits are brighter");
        { const auto a = pieceHit (pcSnare, 0.8f, d.p, 7, 1), b = pieceHit (pcSnare, 0.8f, d.p, 7, 2); double xy = 0, xx = 0, yy = 0; for (size_t i = 0; i < a.size(); ++i) { xy += a[i] * b[i]; xx += a[i] * a[i]; yy += b[i] * b[i]; } check (xy / std::sqrt (xx * yy) < 0.97, "no two strokes are the same (" + juce::String (100 * xy / std::sqrt (xx * yy), 0) + "% alike)"); }
        { auto body = [&] (float tune) { d.p[dSTune] = tune; d.p[dSWires] = 0; const auto x = pieceHit (pcSnare, 0.6f, d.p, 7, 1); juce::AudioBuffer<float> b = toBuffer (x); pk::Biquad l; l.set (pk::Biquad::LowPass, 330, 0.7f, 48000); for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, l.process (b.getSample (0, i))); return freqAt (b, 48000, 20, 90); }; const float lo = body (170), hi = body (300); check (hi > lo * 1.35f, "tuning the snare tunes it: " + juce::String (lo, 0) + " to " + juce::String (hi, 0) + " Hz"); d = DrumSpec(); }
        // the player
        int over = 0, foot = 0, ghosts = 0, loud = 0, kinds[kNumArts] {}; bool full = true, differ = true; for (int f = 0; f < (int) families().size(); ++f) for (int k = 0; k < 40; ++k)
        {
            const auto s = makeDrummer (f, 4, 170, (juce::uint32) (k * 977 + f + 1)); int n = 0; for (int i = 0; i < 64; ++i) { int hands = 0; for (int l = 0; l < kNumLanes; ++l) { const float v = s.v[l][i]; if (v <= 0) continue; ++n; hands += isHand (l); ++kinds[s.art[l][i]]; if (l == lnSnare) (v < 0.4f ? ghosts : loud)++; } over += hands > 2; foot += s.v[lnPedal][i] > 0 && s.v[lnHat][i] > 0; } full = full && n > 40; bool same = true; for (int l = 0; l < kNumLanes; ++l) for (int i = 0; i < 16; ++i) same = same && (s.v[l][i] > 0) == (s.v[l][48 + i] > 0); differ = differ && ! same;
        }
        check (over == 0 && foot == 0, "never needs a third hand in 480 performances"); check (full && differ, "every one is a full part, and the last bar always answers the first"); check (ghosts > loud / 2 && kinds[aFlam] && kinds[aDrag] && kinds[aDouble] && kinds[aBuzz] && kinds[aRim], "ghost notes " + juce::String (ghosts) + " to " + juce::String (loud) + " full strokes, and every kind of stroke");
        // recorded and sped up
        HitCache hc; bool clean = true; double t0 = juce::Time::getMillisecondCounterHiRes(); float cr0 = 99, cr1 = 0; for (int f = 0; f < (int) families().size(); ++f) { const auto s = makeDrummer (f, 4, 170, (juce::uint32) f + 3); const auto a = play (s, hc); const float rms = a.audio.getRMSLevel (0, 0, a.audio.getNumSamples()), crest = 20 * std::log10 (a.audio.getMagnitude (0, a.audio.getNumSamples()) / rms); cr0 = std::min (cr0, crest); cr1 = std::max (cr1, crest); clean = clean && sane (a.audio) && a.audio.getNumSamples() == (int) std::round (64 * 15.0 / 170 * 48000) && a.cuts.size() >= 24 && std::is_sorted (a.cuts.begin(), a.cuts.end()); writeWav (out.getChildFile ("drummer").getChildFile (juce::String (families()[(size_t) f].name) + ".wav"), a.audio, kMakeRate, 16); } check (clean, "every way of playing records cleanly, exactly four bars long"); check (cr0 > 4.2f && cr1 < 20, "as punchy as recorded breaks: peaks " + juce::String (cr0, 0) + " to " + juce::String (cr1, 0) + " dB over the average"); std::cout << "        " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / (double) families().size(), 0) << " ms each\n";
        { DrumSpec s; s.bars = 1; s.bpm = 170; s.v[lnTomLo][0] = 0.9f; s.p[dRTempo] = 170; s.p[dTDamp] = 0; s.p[dRVinyl] = 0; s.p[dMRoom] = 0; s.p[dLoose] = 0; HitCache c; auto low = [] (juce::AudioBuffer<float> x) { studio::cutHigh (x, 150, 3); return x; }; const float a = freqAt (low (play (s, c).audio), 48000, 200, 440); s.p[dRTempo] = 113.3f; const float b = freqAt (low (play (s, c).audio), 48000, 200, 440); check (std::abs (b / a - 1.5f) < 0.06f, "a slower take sped up comes out higher, like a record: " + juce::String (a, 0) + " to " + juce::String (b, 0) + " Hz"); }
        // in the plugin
        h.bpm = 170; h.ppq = 0; h.playing = true; play (p, h, sr, 0.1, 512); p.newKit (5); p.newTake (0); check (p.drummerOn(), "New take puts the drummer on the Break row"); waitDrums(); check (p.brk.cuts.size() >= 24 && p.breakAudio() != nullptr && std::abs (p.breakAudio()->audio.getNumSamples() / 48000.0 - 64 * 15.0 / 170) < 0.01, "worked out in the background, " + juce::String (p.brk.cuts.size()) + " exact slices");
        p.set ("loop_on", 0); p.set ("drive", 0); p.set ("room", 0); auto kept = p.brk.cuts; { Pattern pc; pc.copyFrom (p.engine.pattern); p.engine.pattern.clear(); h.ppq = 0; p.prepareToPlay (sr, 512); auto a = play (p, h, sr, 5.6, 512); check (sane (a) && a.getRMSLevel (0, 0, a.getNumSamples()) > 0.03f, "and plays in time with the song");
          const auto e = p.renderLoop (48000, 170, 8); const auto& o = p.breakAudio()->audio; double xy = 0, xx = 0, yy = 0; for (int i = 0; i < std::min (e.getNumSamples(), o.getNumSamples()); ++i) { const double x = e.getSample (0, i), y = o.getSample (0, i); xy += x * y; xx += x * x; yy += y * y; } check (xy / std::sqrt (xx * yy) > 0.8, "unedited, it's the take itself: " + juce::String (100 * xy / std::sqrt (xx * yy), 0) + "%"); }
        p.drummer.p[dSTune] = 320; p.drummerChanged(); waitDrums(); check (p.brk.cuts == kept, "changing a drum leaves your slices alone");
        h.bpm = 160; play (p, h, sr, 0.1, 512); p.atTempo(); waitDrums(); check (std::abs (p.breakAudio()->audio.getNumSamples() / 48000.0 - 64 * 15.0 / 160) < 0.01, "it follows a tempo change");
        bool edits = true, varied = false; int rolls = 0, slides = 0, stretches = 0, revs = 0; juce::String last; for (int k = 0; k < 25; ++k) { p.jungleEdit(); int n = 0; juce::String sig; for (auto& b : p.engine.pattern.brk) { edits = edits && b[0].slice >= 0; for (auto& s : b) { const int sl = s.slice; edits = edits && sl >= kHold && sl < (int) p.brk.cuts.size(); n += sl >= 0; rolls += s.rep > 1; slides += std::abs (s.slide) > 0.5f; stretches += s.stretch > 1.1f; revs += s.rev; sig << sl << ","; } } edits = edits && n > 16; varied = varied || (k && sig != last); last = sig; if (k % 5 == 0) { auto a = p.renderLoop (48000, 160, 8); edits = edits && sane (a) && a.getRMSLevel (0, 0, a.getNumSamples()) > 0.03f; writeWav (out.getChildFile ("drummer").getChildFile ("jungle edit " + juce::String (k / 5 + 1) + ".wav"), a, 48000, 16); } } check (edits && varied, "jungle edits: always four full bars, always different"); check (rolls > 20 && slides > 5 && stretches > 5 && revs > 5, "with rushes " + juce::String (rolls) + ", slides " + juce::String (slides) + ", stretches " + juce::String (stretches) + ", reverses " + juce::String (revs));
        // stretch keeps pitch, slide moves it
        { juce::AudioBuffer<float> t (1, 48000); for (int i = 0; i < 48000; ++i) t.setSample (0, i, 0.6f * std::sin (6.2831853f * 400 * (float) i / 48000)); SampleData::Ptr s = new SampleData(); s->rate = 48000; s->audio = t; auto run = [&] (float st, float sl) { SliceVoice v; v.start (s, { 0, 9600, 0 }, 1, 1, 1, false, 24000, 0, 48000, st, sl); juce::AudioBuffer<float> o (1, 24000); o.clear(); for (int i = 0; i < 24000 && v.active(); ++i) { float a = 0, b = 0; v.render (a, b); o.setSample (0, i, a); } return o; }; const auto a = run (4, 0), b = run (4, 12); check (a.getRMSLevel (0, 18000, 3000) > 0.25f && std::abs (freqAt (a, 48000, 40, 400) - 400) < 30, "a stretched slice lasts and keeps its pitch"); check (freqAt (b, 48000, 440, 490) > 1.6f * freqAt (b, 48000, 10, 60), "a slide moves it up an octave"); }
        // pads
        p.kitToPads(); waitDrums(); bool all = true; for (auto& x : p.pads) all = all && x.source == srcAcoustic; check (all, "Kit to pads"); h.playing = false; auto level = [&] (float v) { p.engine.hit (1, v); p.prepareToPlay (sr, 512); return play (p, h, sr, 0.4, 512); }; const auto soft = level (0.2f), hard = level (1), hard2 = level (1); std::cout << "        soft " << soft.getRMSLevel (0, 0, 9600) << " hard " << hard.getRMSLevel (0, 0, 9600) << "\n"; check (hard.getRMSLevel (0, 0, 9600) > soft.getRMSLevel (0, 0, 9600) * 3.0f && soft.getMagnitude (0, 9600) > 0.005f, "pads answer to how hard you hit"); float df = 0; for (int i = 0; i < 9600; ++i) df = std::max (df, std::abs (hard.getSample (0, i) - hard2.getSample (0, i))); check (df > 0.02f, "and two hits running are never the same"); h.playing = true;
        // saved, opened, exported
        p.drummer.v[lnSnare][5] = 0.5f; p.drummer.art[lnSnare][5] = aFlam; p.drummerNow(); p.jungleEdit(); juce::MemoryBlock m; p.getStateInformation (m); Processor q; q.set ("tempo", 160); q.setStateInformation (m.getData(), (int) m.getSize()); juce::MemoryBlock m2; q.getStateInformation (m2); auto a = p.renderLoop (48000, 160), b = q.renderLoop (48000, 160); float w = 0; for (int i = 0; i + 480 < std::min (a.getNumSamples(), b.getNumSamples()); i += 480) w = std::max (w, std::abs (a.getRMSLevel (0, i, 480) - b.getRMSLevel (0, i, 480))); if (m != m2 || w >= 0.02f) { out.getChildFile ("c.bin").replaceWithData (m.getData(), m.getSize()); out.getChildFile ("d.bin").replaceWithData (m2.getData(), m2.getSize()); writeWav (out.getChildFile ("c.wav"), a, 48000, 16); writeWav (out.getChildFile ("d.wav"), b, 48000, 16); } check (m == m2 && a.getNumSamples() == b.getNumSamples() && w < 0.02f, "a project reopens with its drummer, sounding the same (" + juce::String (w, 3) + ")");
        const auto mf = p.drummerMidi(); juce::MidiFile mid; juce::FileInputStream in (mf); check (mid.readFrom (in) && mid.getTrack (1)->getNumEvents() > 100, "its part exports as MIDI");
        const auto ex = p.exportKit(); check (ex.dir.getChildFile ("Samples").getNumberOfChildFiles (juce::File::findFiles, "*.wav") >= 9, "and the kit and break export");
        for (int v = 0; v < 8; ++v) p.setSource (v, srcSynth); p.setBuiltinBreak (0); p.set ("break_on", 0);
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
        if (m != m2) { out.getChildFile ("a.bin").replaceWithData (m.getData(), m.getSize()); out.getChildFile ("b.bin").replaceWithData (m2.getData(), m2.getSize()); }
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
            for (auto* b : br) { std::vector<juce::XmlElement*> fr; { std::vector<juce::XmlElement*> sr_; adg::collect (b, "SampleRef", sr_); for (auto* q : sr_) adg::collect (q, "FileRef", fr); } notes << (128 - b->getChildByName ("ZoneSettings")->getChildByName ("ReceivingNote")->getIntAttribute ("Value")) << " "; for (auto* f : fr) good = good && juce::File (f->getChildByName ("Path")->getStringAttribute ("Value")).existsAsFile(); }
            check (good, "the Drum Rack has " + juce::String ((int) br.size()) + " pads, every sample in place, on notes " + notes);
        }
        else std::cout << "        (no Ableton template here, so no Drum Rack to check)\n";
        check (mf.readFrom (in) && mf.getNumTracks() == 2 && mf.getTrack (1)->getNumEvents() > 10, "the MIDI file reads back");
        // play the exported rack the way Live does (each note plays its pad's file, louder with velocity) and compare with PocketKit itself
        for (int g : { 1, 5, 9 }) { Processor w; w.setPlayConfigDetails (0, 2, 44100, 512); w.prepareToPlay (44100, 512); w.newKit (g); w.set ("break_on", 1); w.set ("loop_on", 0); w.set ("drive", 0); w.set ("room", g == 9 ? 0.4f : 0.0f);
            const auto y = w.exportKit(); if (! y.rack.existsAsFile()) { std::cout << "        (no template: rack not compared)\n"; break; }
            auto root = adg::load (y.rack); std::vector<juce::XmlElement*> br, rt; adg::collectTop (root.get(), br); adg::collect (root.get(), "AudioEffectBranchPreset", rt); juce::AudioFormatManager fm; fm.registerBasicFormats();
            std::map<int, juce::AudioBuffer<float>> pad; std::map<int, int> choke; std::set<int> ids; for (auto* b : br) { auto* z = b->getChildByName ("ZoneSettings"); std::vector<juce::XmlElement*> fr; { std::vector<juce::XmlElement*> sr_; adg::collect (b, "SampleRef", sr_); for (auto* q : sr_) adg::collect (q, "FileRef", fr); } std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (fr[0]->getChildByName ("Path")->getStringAttribute ("Value")))); const int n = 128 - z->getChildByName ("ReceivingNote")->getIntAttribute ("Value"); pad[n].setSize (2, (int) r->lengthInSamples); r->read (&pad[n], 0, (int) r->lengthInSamples, 0, true, true); choke[n] = z->getChildByName ("ChokeGroup")->getIntAttribute ("Value"); ids.insert (b->getIntAttribute ("Id")); }
            juce::MidiFile m2; juce::FileInputStream i2 (y.midi); m2.readFrom (i2); const auto ref = w.renderLoop (44100, w.bpm()); const int N = ref.getNumSamples(); juce::AudioBuffer<float> mix (2, N); mix.clear(); const double spt = 60.0 / w.bpm() / 960 * 44100; std::map<int, int> next; std::vector<std::array<int, 3>> ev; bool all = true; for (auto* e : *m2.getTrack (1)) if (e->message.isNoteOn()) { ev.push_back ({ (int) (e->message.getTimeStamp() * spt), e->message.getNoteNumber(), e->message.getVelocity() }); all = all && pad.count (e->message.getNoteNumber()); }
            for (size_t i = 0; i < ev.size(); ++i) { const int n = ev[i][1]; if (! pad.count (n)) continue; int end = N * 2; for (size_t j = i + 1; j < ev.size(); ++j) if (ev[j][0] > ev[i][0] && (ev[j][1] == n || (choke[n] && choke[ev[j][1]] == choke[n]))) { end = ev[j][0]; break; } const auto& a = pad[n]; const int L = std::min (a.getNumSamples(), end - ev[i][0]); for (int c = 0; c < 2; ++c) for (int k = 0; k < L; ++k) mix.addSample (c, (ev[i][0] + k) % N, a.getSample (c, k) * (float) ev[i][2] / 127.0f * (L - k < 60 ? (float) (L - k) / 60.0f : 1.0f)); }
            double ab = 0, aa = 0, bb = 0; for (int c = 0; c < 2; ++c) for (int k = 0; k < N; ++k) { const double u = ref.getSample (c, k), v = mix.getSample (c, k); ab += u * v; aa += u * u; bb += v * v; }
            const double corr = ab / std::sqrt (aa * bb + 1e-12), db = 10 * std::log10 (bb / aa); check (all && ids.size() == br.size() && rt.empty() && corr > 0.88 && std::abs (db) < 1.0, "the Drum Rack and its MIDI sound like PocketKit (" + juce::String (br.size()) + " pads, match " + juce::String (corr, 3) + ", level " + juce::String (db, 2) + " dB)"); }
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
        e->showPage (3); shot (*e, out.getChildFile ("break.png")); e->showPage (4); shot (*e, out.getChildFile ("loop.png")); p.newKit (5, 16); p.newTake (0); for (int i = 0; i < 200 && p.drummerBusy(); ++i) pump (25); p.kitToPads(); for (int i = 0; i < 200 && p.drummerBusy(); ++i) pump (25); e->showPage (5); shot (*e, out.getChildFile ("drummer.png")); child<DrummerView> (*e)->showNotes (true); shot (*e, out.getChildFile ("drummer-notes.png")); child<DrummerView> (*e)->showNotes (false); p.jungleEdit(); p.changedKit(); e->showPage (3); shot (*e, out.getChildFile ("jungle.png")); p.makeNewBreak(); e->showPage (0); e->setSize (1120, 720); shot (*e, out.getChildFile ("small.png"));
        check (true, "drew every page");
        // use it with the mouse
        e->setSize (1240, 820);
        auto* rv = child<RowsView> (*e); auto& P = p.engine.pattern; P.clear(); rv->bar = 0;
        const float cw = (float) (rv->getWidth() - 312) / 16, rh = (float) rv->getHeight() / 11; const juce::Point<float> c0 (312 + cw * 2.5f, rh * 3.5f), c1 (312 + cw * 6.5f, rh * 3.5f);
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
        {
            p.newTake (0); for (int i = 0; i < 200 && p.drummerBusy(); ++i) pump (25); e->showPage (5); auto* dv2 = child<DrummerView> (*e); pump (30); dv2->showNotes (true); pump (20); const auto q = dv2->stroke (lnSnare, 1); const float was = p.drummer.v[lnSnare][1]; dv2->mouseDown (mouse (*dv2, q, q)); dv2->mouseUp (mouse (*dv2, q, q)); check ((was > 0) != (p.drummer.v[lnSnare][1] > 0), "clicking a stroke changes the drummer's part");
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
