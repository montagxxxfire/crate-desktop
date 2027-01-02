// writes a Live Set, its MIDI and its stems for a few pieces of music, for Crate Instrument's checks to read
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/LiveSet.h"
#include <iostream>
using namespace cs;
int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; Processor P; P.setPlayConfigDetails (0, 2, 44100, 512); P.prepareToPlay (44100, 512); juce::File out (argv[1]); out.createDirectory(); auto job = [&] (const char* n, std::function<void()> f) { f(); P.push(); const auto a = P.liveFile(); const auto m = P.midiFile(); auto s = P.stemFiles(); auto d = out.getChildFile (n); d.deleteRecursively(); d.createDirectory(); a.copyFileTo (d.getChildFile ("set.als")); m.copyFileTo (d.getChildFile ("set.mid")); const LiveSet12 S; std::vector<std::vector<LiveSet12::Note>> N; const auto T = P.exportTimeline(); std::cout << "   ";  for (auto& q : T->parts) std::cout << q.nm << " " << q.ev.size() << ", "; size_t was = 0, now = 0; for (auto& q : P.currentTimeline()->parts) was += q.ev.size(); for (auto& q : T->parts) now += q.ev.size(); std::cout << (was == now ? " all notes kept\n" : " doubled notes joined\n"); const auto L = P.partList (*T); for (auto& p : L.parts) { juce::ignoreUnused (p); N.push_back ({ { 0, 1, 60, 100 } }); } LiveSet12::write (d.getChildFile ("au.als"), S.make (L, N, 100, true)); for (int i = 0; i < s.size(); ++i) juce::File (s[i]).copyFileTo (d.getChildFile ("stem" + juce::String (i) + ".wav")); partsFile().copyFileTo (d.getChildFile ("parts.json")); std::cout << n << " parts " << L.parts.size() << " als " << a.getSize() << "\n"; };
    job ("score", [&] { P.model->view = 0; P.setParam ("follow", 0); P.setParam ("bpm", 96); P.model->setScore ("Iron Coast"); P.setParam ("sec", 2); });
    job ("synths", [&] { P.model->setScore ("Night Bus"); });
    job ("mix", [&] { P.model->view = 1; P.model->surpriseMix ({}); });
    { P.model->view = 1; int two = 0, chords = 0, most = 0, wrong = 0, lost = 0; for (int k = 0; k < 60; ++k) { P.model->surpriseMix ({}); auto A = P.exportTimeline(); int h = 0; for (auto& q : A->parts) if (q.nm.startsWithIgnoreCase ("Harmony")) { ++h; for (size_t i = 0; i < q.ev.size(); ++i) for (size_t j = i + 1; j < q.ev.size(); ++j) chords += std::abs (q.ev[i].t - q.ev[j].t) < .02; } two += h > 1; most = std::max (most, (int) A->parts.size());
        juce::MidiFile mf; juce::FileInputStream in (P.midiFile()); mf.readFrom (in); int tr = 0, nt = 0; for (int t = 0; t < mf.getNumTracks(); ++t) { juce::String nm; bool any = false; for (auto* e : *mf.getTrack (t)) { if (e->message.isTrackNameEvent()) nm = e->message.getTextFromTextMetaEvent(); if (e->message.isNoteOn()) any = true; } nt += any; tr += any && nm.startsWithIgnoreCase ("Harmony"); } wrong += tr != h || nt != (int) A->parts.size();
        auto O = P.currentTimeline(); for (auto& p : O->parts) for (auto& e : p.ev) { bool ok = false; for (auto& q : A->parts) if (q.key[0] == p.key[0]) for (auto& x : q.ev) ok |= x.p == e.p && std::abs (x.t - e.t) < .021; lost += ! ok; } }
      std::cout << "60 mixes: " << two << " with more than one Harmony part, " << chords << " chord pairs kept together inside Harmony, " << wrong << " MIDI files whose tracks differ from the parts, most tracks " << most << "\n"; }
    job ("piece", [&] { P.model->view = 2; if (P.model->piece.size() > 3) P.model->piece.resize (3); P.model->piece[0].bars = 4; P.model->piece[1].bars = 4; if (P.model->piece.size() > 2) P.model->piece[2].bars = 4; P.model->piece[0].lead = "riser"; P.model->piece[1].hit = true; });
}
