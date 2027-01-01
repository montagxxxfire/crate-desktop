// Loads the built VST3 the way a host does, plays it, and saves pictures of its window.
// Usage: PluginTests path/to/Solstice.vst3 folder-for-pictures
#include "../Source/Editor.h"
#include <iostream>
using namespace juce;

static int fails = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "ok    " : "FAIL  ") << what << "\n";
    if (! ok) ++fails;
}

struct Head : AudioPlayHead
{
    Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (150.0); return p; }
};

static float run (AudioProcessor& p, int blocks, int onBlock, int offBlock)
{
    float peak = 0;
    for (int b = 0; b < blocks; ++b)
    {
        AudioBuffer<float> buf (jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 512);
        buf.clear();
        MidiBuffer m;
        if (b == onBlock)  m.addEvent (MidiMessage::noteOn (1, 29, 0.9f), 100);
        if (b == offBlock) m.addEvent (MidiMessage::noteOff (1, 29), 300);
        p.processBlock (buf, m);
        peak = jmax (peak, buf.getMagnitude (0, 512));
        if (b == blocks - 1) check (buf.getMagnitude (0, 512) < 0.02f, "silent after release");
    }
    return peak;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    Head head;
    if (argc > 1)
    {
        VST3PluginFormat format;
        OwnedArray<PluginDescription> found;
        format.findAllTypesForFile (found, String (argv[1]));
        check (found.size() == 1, "VST3 is found by a scan");
        if (found.size() == 1)
        {
            check (found[0]->isInstrument, "listed as an instrument");
            String error;
            auto inst = format.createInstanceFromDescription (*found[0], 48000.0, 512, error);
            check (inst != nullptr, "VST3 opens " + error);
            if (inst != nullptr)
            {
                inst->setPlayHead (&head);
                inst->enableAllBuses();
                inst->prepareToPlay (48000.0, 512);
                check (inst->getTotalNumInputChannels() == 2, "voice sidechain input available");
                const float peak = run (*inst, 260, 2, 90);
                check (peak > 0.2f && peak <= 1.0f, "makes sound, peak " + String (peak, 2));
                check (inst->getParameters().size() >= (int) sol::NumParams, "all parameters automatable");

                auto* param = inst->getParameters()[3];
                param->setValueNotifyingHost (0.77f);
                run (*inst, 200, 2, 40);
                MemoryBlock saved;
                inst->getStateInformation (saved);
                const float was = param->getValue();
                param->setValueNotifyingHost (0.1f);
                inst->setStateInformation (saved.getData(), (int) saved.getSize());
                check (std::abs (param->getValue() - was) < 0.01f, "session state is restored");
            }
        }
    }

    SolsticeProcessor p;
    p.setPlayHead (&head);
    p.prepareToPlay (48000.0, 512);
    {
        const File shots = argc > 2 ? File::getCurrentWorkingDirectory().getChildFile (String (argv[2])) : File();
        if (argc > 2) shots.createDirectory();
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        auto* editor = dynamic_cast<SolsticeEditor*> (ed.get());
        ed->setSize (SolsticeEditor::W, SolsticeEditor::H);
        auto& br = editor->browser;
        const auto send = [&p] (const MidiMessage& msg) { AudioBuffer<float> b (2, 64); b.clear(); MidiBuffer mm; mm.addEvent (msg, 0); p.processBlock (b, mm); };
        const auto wait = [] (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        const auto play = [&p] (int blocks) { AudioBuffer<float> b (2, 512); MidiBuffer m; for (int i = 0; i < blocks; ++i) { b.clear(); p.processBlock (b, m); } };
        const auto shot = [&] (const String& name)
        {
            if (argc <= 2) return;
            wait (250);
            auto f = shots.getChildFile (name + ".png"); f.deleteFile(); FileOutputStream out (f);
            PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
        };

        // ---- macros
        bool named = true, mapped = true;
        for (auto& preset : sol::kPresets)
        {
            StringArray names;
            for (auto& m : preset.macro) { names.add (m.name); mapped = mapped && m.to[0].p >= 0; }
            names.removeDuplicates (false);
            named = named && names.size() == sol::NumMacros;
        }
        check (mapped, "every macro in every preset is mapped");
        check (named, "no preset repeats a macro name");
        const int oldCc = p.macros[2].cc.load();
        p.learning = 2; send (MidiMessage::controllerEvent (1, 74, 64)); wait (120);
        check (p.macros[2].cc.load() == 74 && std::abs (p.macroParam (2)->getValue() - 64 / 127.0f) < 0.01f, "MIDI learn: CC 74 moves macro 3");
        p.macros[2].cc = oldCc; p.resetMacros();
        p.clearMacro (0);
        check (p.setMacroAmount (0, sol::P_Drive, 0.5f) && p.macroTargets (0) == 1, "a control can be mapped");
        p.macros[0].name = "Mine";
        const float before = p.effectiveNorm (sol::P_Drive); p.setMacroValue (0, 0.4f);
        check (std::abs (p.effectiveNorm (sol::P_Drive) - before - 0.2f) < 0.01f, "a mapped control follows its macro");

        // ---- matrix
        using E = sol::Engine;
        p.applyPreset (0);
        check (std::abs (p.matrixAmount (E::Wobble, sol::P_Fm) - 0.45f) < 0.01f, "the matrix shows the wobble's own knobs");
        p.setMatrixAmount (E::Wobble, sol::P_Fm, -0.3f);
        check (std::abs (p.state.getRawParameterValue ("lfm")->load() + 0.3f) < 0.01f, "and changes them");
        check (std::abs (p.matrixAmount (E::Wheel, sol::P_Vowel) - 1.0f) < 0.01f, "the mod wheel opens the vowel by default");
        check (p.setMatrixAmount (E::Velocity, sol::P_Drive, 0.6f) && p.setMatrixAmount (E::Wobble, sol::P_Space, 0.25f) && p.setMatrixAmount (E::NumMovers + 1, sol::P_Tune, 0.1f), "any mover can move any control");
        bool full = true; for (int i = 0; i < 8; ++i) full = p.setMatrixAmount (E::Velocity, sol::P_R1 + i, 0.2f);
        check (! full, "a full row says so");
        for (int i = 0; i < 8; ++i) p.setMatrixAmount (E::Velocity, sol::P_R1 + i, 0.0f);
        p.applyPreset (sol::presetNamed ("Two Operator"));
        { const auto bright = [&] (float amount) { p.applyPreset (sol::presetNamed ("Two Operator")); p.setMatrixAmount (E::Velocity, sol::P_Fm, amount); p.prepareToPlay (48000.0, 512);
              AudioBuffer<float> b (2, 512); double edge = 0, all = 0; for (int k = 0; k < 40; ++k) { b.clear(); MidiBuffer m; if (k == 0) m.addEvent (MidiMessage::noteOn (1, 48, 1.0f), 0); p.processBlock (b, m);
              for (int i = 1; i < 512; ++i) { const double d = b.getSample (0, i) - b.getSample (0, i - 1); edge += d * d; all += b.getSample (0, i) * b.getSample (0, i); } } return edge / (all + 1.0e-9); };
          check (bright (0.8f) > bright (0.0f) * 1.5, "velocity to growl is heard"); }

        // ---- your own sounds
        const int factory = sol::NumPresets;
        p.newSound (1, 2, 1, 2);
        check (p.currentSound() == -1 && p.soundName() == "New growl", "New sound starts an unsaved sound");
        p.setMatrixAmount (E::Velocity, sol::P_Crush, 0.3f); p.macros[3].name = "Ouch";
        check (p.saveSound ("zz test sound") && p.currentSound() >= factory && p.soundName() == "zz test sound", "it saves");
        const float drive = p.state.getRawParameterValue ("drive")->load();
        MemoryBlock session; p.getStateInformation (session);
        p.applyPreset (5);
        int mine = -1; for (int i = factory; i < (int) p.sounds.size(); ++i) if (p.sounds[(size_t) i].name == "zz test sound") mine = i;
        check (mine >= 0, "it shows up in My sounds");
        p.loadSound (mine);
        check (std::abs (p.state.getRawParameterValue ("drive")->load() - drive) < 0.01f && std::abs (p.matrixAmount (E::Velocity, sol::P_Crush) - 0.3f) < 0.01f && p.macros[3].name == "Ouch", "it loads back with its matrix and macros");
        p.applyPreset (5); p.setStateInformation (session.getData(), (int) session.getSize());
        check (p.soundName() == "zz test sound" && std::abs (p.matrixAmount (E::Velocity, sol::P_Crush) - 0.3f) < 0.01f, "a DAW session restores it");

        // ---- browser
        editor->showBrowser (true);
        check (br.isVisible() && (int) br.shown.size() == (int) p.sounds.size(), "browser lists all " + String ((int) br.shown.size()) + " sounds");
        br.category = PresetBrowser::Mine; br.refresh();
        check ((int) br.shown.size() == (int) p.sounds.size() - factory, "My sounds holds only yours");
        p.deleteSound (mine); br.refresh();
        check ((int) p.sounds.size() == (int) br.shown.size() + factory && p.currentSound() == -1, "a saved sound can be deleted");
        br.category = PresetBrowser::All; br.search.setText ("yoi", false); br.refresh();
        check (br.shown.size() == 4, "search finds the four yois, found " + String ((int) br.shown.size()));
        br.search.clear(); br.category = 2; br.refresh();
        p.applyPreset (br.shown.back()); br.step (1);
        check (p.getCurrentProgram() == br.shown.front(), "next stays inside the chosen category");
        const bool was = br.isFavorite (3);
        br.setFavorite (3, true); br.open(); check (br.isFavorite (3), "favorites are remembered");
        br.setFavorite (3, was);
        br.category = 0; p.applyPreset (4); br.refresh();
        shot ("browser");
        editor->showBrowser (false);

        // ---- pictures of every page, and every palette
        p.applyPreset (0); p.prepareToPlay (48000.0, 512);
        send (MidiMessage::noteOn (1, 29, 1.0f)); play (27);
        editor->setTheme (0, false);
        p.setMacroValue (3, 0.5f); play (2);
        editor->showPage (SolsticeEditor::Play); wait (400); shot ("play");
        for (int s = 0; s < 5; ++s) { editor->showStage (s); shot ("sound" + String (s + 1)); }
        editor->showPage (SolsticeEditor::Move); shot ("move");
        editor->showPage (SolsticeEditor::Matrix); shot ("matrix");
        editor->setMapping (3); editor->showPage (SolsticeEditor::Play); shot ("mapping");
        check (editor->getMapping() == 3, "map mode carries across pages");
        editor->setMapping (-1);
        editor->askForName (true); shot ("save"); editor->askForName (false);
        editor->showStarter (true); shot ("starter"); editor->showStarter (false);
        for (int t = 1; t < NumThemes; ++t) { editor->setTheme (t, false); editor->showPage (SolsticeEditor::Play); wait (200); shot ("play-" + String (kThemes[t].name)); editor->showPage (SolsticeEditor::Matrix); shot ("matrix-" + String (kThemes[t].name)); }
        editor->setTheme (0, false);
        send (MidiMessage::allNotesOff (1));
        p.applyPreset (0);
    }
    for (int i = 0; i < sol::NumPresets; ++i)
    {
        p.applyPreset (i);
        p.prepareToPlay (48000.0, 512);
        float peak = 0;
        for (int b = 0; b < 60; ++b)
        {
            AudioBuffer<float> buf (2, 512);
            buf.clear();
            MidiBuffer m;
            if (b == 0) m.addEvent (MidiMessage::noteOn (1, 36, 1.0f), 0);
            p.processBlock (buf, m);
            peak = jmax (peak, buf.getMagnitude (0, 512));
        }
        // the "Your Voice" presets stay near silent without a voice, so only check they are safe
        const bool needsVoice = String (sol::kPresetGroups[sol::kPresets[i].group].name) == "Your Voice";
        check ((peak > 0.03f || needsVoice) && peak <= 1.0f, String ("preset ") + sol::kPresets[i].name + ", peak " + String (peak, 2));
    }
    std::cout << (fails == 0 ? "all plugin checks passed\n" : "plugin checks failed\n");
    return fails;
}
