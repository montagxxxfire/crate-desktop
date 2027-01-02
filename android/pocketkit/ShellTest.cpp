// Runs PocketKit in a phone-sized window and works it with pretend fingers.
//   POCKETKIT_DATA=/tmp/pk xvfb-run -a ./ShellTest [folder for pictures]
#include "Shell.h"
#include <iostream>
#define CHECK(x) do { if (! (x)) { std::cout << "FAILED line " << __LINE__ << ": " #x << std::endl; std::exit (1); } } while (false)
using crate::Shell;
static void wait (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File shots = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    auto proc = std::make_unique<pkit::Processor>(); auto& P = *proc; P.setPlayConfigDetails (0, 2, 48000, 256); P.prepareToPlay (48000, 256);
    const auto music = pkit::Library::musicDir();
    CHECK (music.isDirectory());
    juce::StringArray shared; bool left = false;
    crate::share = [&] (const juce::StringArray& f) { shared = f; };
    auto shell = std::make_unique<Shell> (P, juce::Array<juce::File> { music.getParentDirectory(), music }, [&] { left = true; }); auto& S = *shell;
    S.setSize (860, 384); S.addToDesktop (0); S.setVisible (true); S.setTopLeftPosition (0, 0); wait (500);
    auto shot = [&] (const char* n) { if (shots == juce::File()) return; wait (150); shots.createDirectory(); auto f = shots.getChildFile (juce::String ("pk-") + n + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (S.createComponentSnapshot (S.getLocalBounds(), true, 2.0f), o); };
    auto now = [] { return juce::Time::currentTimeMillis(); };
    auto tap = [&] (juce::Point<float> p, int hold = 90) { S.touch (0, Shell::Down, p, now()); wait (hold); S.touch (0, Shell::Up, p, now()); wait (60); };
    auto drag = [&] (juce::Point<float> a, juce::Point<float> b) { S.touch (0, Shell::Down, a, now()); wait (80); for (int i = 1; i <= 10; ++i) { S.touch (0, Shell::Move, a + (b - a) * (i / 10.0f), now()); wait (15); } S.touch (0, Shell::Up, b, now()); wait (60); };
    std::function<juce::Component* (juce::Component&, const juce::String&)> named = [&] (juce::Component& c, const juce::String& t) -> juce::Component* { for (auto* k : c.getChildren()) { if (! k->isVisible()) continue; if (auto* b = dynamic_cast<juce::Button*> (k)) if ((b->getButtonText() == t || b->getName() == t) && S.getLocalBounds().toFloat().contains (S.toShell (*k, k->getLocalBounds().toFloat().getCentre()))) return k; if (auto* x = named (*k, t)) return x; } return nullptr; };
    auto press = [&] (const char* t) { auto* c = named (S, t); if (c == nullptr) { std::cout << "no button " << t << std::endl; std::exit (1); } const auto p = S.toShell (*c, c->getLocalBounds().toFloat().getCentre()); CHECK (S.getLocalBounds().toFloat().contains (p)); CHECK (S.getComponentAt (p) == c); tap (p); wait (150); };
    std::function<juce::Component* (juce::Component&, std::function<bool (juce::Component*)>)> find = [&] (juce::Component& c, std::function<bool (juce::Component*)> f) -> juce::Component* { for (auto* k : c.getChildren()) { if (f (k)) return k; if (auto* x = find (*k, f)) return x; } return nullptr; };
    auto loud = [&] { juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; float pk = 0; for (int i = 0; i < 400; ++i) { b.clear(); P.processBlock (b, m); pk = std::max (pk, b.getMagnitude (0, 256)); } return pk; };
    for (int i = 0; i < 100 && P.library->busy(); ++i) wait (100);
    shot ("top");

    // the window fits the width, and every page opens with a tap
    CHECK (std::abs (S.scale() * S.window().getWidth() - 800) < 2);
    for (auto* t : { "Kick", "Snare", "Acoustic drummer", "Break", "Perc loop", "Rings", "Genre map", "Bounce", "Words", "Break Chop", "Tap" }) { press (t); auto* chip = dynamic_cast<juce::Button*> (named (S.window(), t)); CHECK (chip != nullptr && chip->getToggleState()); shot (juce::String (t).toLowerCase().replaceCharacter (' ', '-').toRawUTF8()); }
    std::cout << "ok   all pages open" << std::endl;

    // Tap: two fingers on two pads at once
    auto* faces = find (S, [] (juce::Component* c) { return dynamic_cast<pkit::FacesView*> (c) != nullptr; }); CHECK (faces != nullptr && P.face == pk::Tap);
    { for (int i = 0; i < 8; ++i) loud(); const auto a = S.toShell (*faces, { faces->getWidth() * 0.1f, faces->getHeight() * 0.25f }), b = S.toShell (*faces, { faces->getWidth() * 0.45f, faces->getHeight() * 0.25f }); const float quiet = loud(); S.touch (0, Shell::Down, a, now()); S.touch (1, Shell::Down, b, now()); CHECK (std::abs (S.scale() - 800.0f / S.window().getWidth()) < 0.01f); S.touch (1, Shell::Up, b, now()); S.touch (0, Shell::Up, a, now()); CHECK (loud() > quiet + 0.05f); }
    std::cout << "ok   pads play under several fingers" << std::endl;

    // the beat: draw a step, soft with Shift, a roll with Alt, level with Right
    press ("Sound map"); press ("Beat"); CHECK (! S.atTop()); shot ("beat");
    auto* rows = dynamic_cast<pkit::RowsView*> (find (S, [] (juce::Component* c) { return dynamic_cast<pkit::RowsView*> (c) != nullptr; })); CHECK (rows != nullptr);
    P.clearBeat(); auto& pat = P.engine.pattern;
    juce::Point<float> at[2]; int found = 0;     // where two empty steps are, found by touching
    for (float x = rows->getWidth() * 0.42f; x < rows->getWidth() * 0.95f && found < 2; x += 24) { const auto p = S.toShell (*rows, { x, rows->getHeight() * 0.12f }); float was = 0, is = 0; for (auto& s : pat.steps[0][0]) was += s; for (auto& s : pat.steps[0][1]) was += s; tap (p); for (auto& s : pat.steps[0][0]) is += s; for (auto& s : pat.steps[0][1]) is += s; if (is > was + 0.5f) { at[found++] = p; tap (p); } }
    CHECK (found == 2);
    auto total = [&] { float t = 0; for (int v = 0; v < 8; ++v) for (auto& s : pat.steps[0][v]) t += s; return t; }; auto rolls = [&] { int t = 0; for (int v = 0; v < 8; ++v) for (auto& s : pat.rolls[0][v]) t += s; return t; };
    P.clearBeat(); tap (at[0]); CHECK (total() > 0.7f); tap (at[0]); CHECK (total() < 0.01f);
    press ("Shift"); tap (at[0]); CHECK (std::abs (total() - 0.45f) < 0.01f); press ("Alt"); CHECK (! S.shiftB.lit); tap (at[0]); CHECK (rolls() == 2); press ("Right"); drag (at[0], at[0].translated (0, 30)); CHECK (total() < 0.44f && total() > 0); press ("Right"); CHECK (! S.rightB.lit);
    press ("Undo"); std::cout << "ok   steps, soft hits, rolls and levels by touch; undo" << std::endl;

    // a pinch zooms the window and draws nothing; back undoes the zoom
    P.clearBeat(); { const auto c = at[0]; S.touch (0, Shell::Down, c, now()); S.touch (1, Shell::Down, c.translated (60, 0), now()); for (int i = 1; i < 10; ++i) { S.touch (0, Shell::Move, c.translated (-6.0f * i, 0), now()); S.touch (1, Shell::Move, c.translated (60 + 6.0f * i, 0), now()); wait (15); } S.touch (1, Shell::Up, c, now()); S.touch (0, Shell::Up, c, now()); wait (100); }
    CHECK (S.scale() > 1.2f); CHECK (total() == 0); shot ("zoomed"); CHECK (S.back()); CHECK (S.scale() < 0.75f); std::cout << "ok   pinch zooms, draws nothing" << std::endl;

    // sound: Play runs the beat
    P.newBeat(); press ("Play"); CHECK (loud() > 0.1f); wait (100); CHECK (S.playB.lit); press ("Stop"); loud(); wait (100); CHECK (! P.playButton); std::cout << "ok   plays" << std::endl;

    // a tap on Share hands out a real file
    if (S.atTop()) press ("Beat");
    for (auto* t : { "Share MIDI", "Share audio", "Share Logic kit" }) { shared.clear(); press (t); CHECK (shared.size() > 0); for (auto& f : shared) CHECK (juce::File (f).getSize() > 20); std::cout << "ok   " << t << ": " << juce::File (shared[0]).getFileName() << " (" << shared.size() << ")" << std::endl; }

    // folders: choose one with the finger-sized browser
    auto pack = music.getChildFile ("Pack"); pack.createDirectory(); { juce::WavAudioFormat w; std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::FileOutputStream> (pack.getChildFile ("Kick test.wav")); auto wr = w.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (44100).withNumChannels (1).withBitsPerSample (16)); juce::AudioBuffer<float> b (1, 9000); for (int i = 0; i < 9000; ++i) b.setSample (0, i, std::sin (i * 0.01f) * (1 - i / 9000.0f)); wr->writeFromAudioSampleBuffer (b, 0, 9000); }
    juce::File chosen; crate::browse ({ "Choose a folder of drum sounds", "*", music, juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [&] (juce::File f) { chosen = f; } }); wait (100); shot ("browser");
    auto* lb = find (S.browser(), [] (juce::Component* c) { return dynamic_cast<juce::ListBox*> (c) != nullptr; }); int row = 0; for (auto& d : [&] { auto a = music.findChildFiles (juce::File::findDirectories, false); a.sort(); return a; }()) { if (d == pack) break; ++row; }
    tap (S.toShell (*lb, { 80, 44.0f * row + 22 })); CHECK (S.browser().here() == pack); press ("Use this folder"); CHECK (chosen == pack);
    P.library->addFolders ({ chosen.getFullPathName() }); for (int i = 0; i < 1800; ++i) { wait (100); if (! P.library->busy()) break; } { bool has = false; for (auto& s : P.library->sounds()->s) has |= s.path.contains ("Kick test"); CHECK (has); } std::cout << "ok   sample folder added by touch" << std::endl;
    crate::browse ({ "Save this kit", "*.pocketkit", music.getChildFile ("Kits/My kit.pocketkit"), juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [&] (juce::File f) { chosen = f; } }); wait (100); shot ("save"); press ("Save"); CHECK (chosen.getFileName() == "My kit.pocketkit");

    // menus open and close with back; so does Grow; then back leaves
    press ("Top"); press ("Sounds"); wait (300); { auto* w = juce::Component::getCurrentlyModalComponent(); CHECK (w != nullptr); CHECK (w->getScreenBounds().getHeight() >= 9 * 36); } CHECK (S.back()); wait (200);
    { auto* box = find (S, [] (juce::Component* c) { return dynamic_cast<juce::ComboBox*> (c) != nullptr && c->isShowing(); }); tap (S.toShell (*box, box->getLocalBounds().toFloat().getCentre())); wait (300); auto* w = juce::Component::getCurrentlyModalComponent(); CHECK (w != nullptr && w->getHeight() > 300); if (shots != juce::File()) { auto f = shots.getChildFile ("pk-menu.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (w->createComponentSnapshot (w->getLocalBounds()), o); } CHECK (S.back()); wait (200); }
    press ("Grow"); shot ("grow"); CHECK (S.back()); CHECK (! S.back()); tap (S.toShell (S.crateB, S.crateB.getLocalBounds().toFloat().getCentre())); wait (100); CHECK (left);
    std::cout << "ok   menus, Grow and back" << std::endl;

    // what you made is there next time
    juce::MemoryBlock state; P.getStateInformation (state); { pkit::Processor q; q.setStateInformation (state.getData(), (int) state.getSize()); CHECK (q.genre == P.genre); for (int v = 0; v < 8; ++v) for (int i = 0; i < 16; ++i) CHECK (std::abs (q.engine.pattern.steps[0][v][i] - pat.steps[0][v][i]) < 0.02f); }
    // a tablet shows the whole window
    S.setSize (1280, 800); wait (100); CHECK (! S.viewB.isVisible()); shot ("tablet"); S.setSize (800, 1240); wait (100); shot ("tablet-tall");
    { auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) S.createComponentSnapshot (S.getLocalBounds()); std::cout << "whole window drawn in " << (juce::Time::getMillisecondCounterHiRes() - t0) / 20 << " ms" << std::endl; }
    shell = nullptr; proc = nullptr; std::cout << "POCKETKIT SHELL OK" << std::endl; return 0;
}
