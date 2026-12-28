// Loads the built VST3 the way a host does, plays it, and saves a picture of the editor.
// Usage: PluginTests path/to/Gunfinger.vst3 editor.png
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
    Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (174.0); return p; }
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
                inst->prepareToPlay (48000.0, 512);
                const float peak = run (*inst, 260, 2, 90);
                check (peak > 0.2f && peak <= 1.0f, "makes sound, peak " + String (peak, 2));
                check (inst->getParameters().size() >= (int) gun::NumParams, "all parameters automatable");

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

    GunfingerProcessor p;
    p.setPlayHead (&head);
    p.prepareToPlay (48000.0, 512);
    {
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        auto* editor = dynamic_cast<GunfingerEditor*> (ed.get());
        const auto send = [&p] (const MidiMessage& msg) { AudioBuffer<float> b (2, 64); b.clear(); MidiBuffer mm; mm.addEvent (msg, 0); p.processBlock (b, mm); };
        const auto wait = [] (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        bool named = true, mapped = true;
        for (int i = 0; i < gun::NumPresets; ++i)
        {
            StringArray names;
            for (auto& m : gun::kPresets[i].macro) { names.add (m.name); mapped = mapped && m.to[0].p >= 0; }
            names.removeDuplicates (false);
            named = named && names.size() == gun::NumMacros;
        }
        check (mapped, "every macro in every preset is mapped");
        check (named, "no preset repeats a macro name");
        const int oldCc = p.macros[2].cc.load();
        p.learning = 2; send (MidiMessage::controllerEvent (1, 74, 64)); wait (120);
        check (p.macros[2].cc.load() == 74 && std::abs (p.macroParam (2)->getValue() - 64 / 127.0f) < 0.01f, "MIDI learn: CC 74 moves macro 3");
        send (MidiMessage::controllerEvent (1, 74, 127)); wait (120);
        check (p.macroParam (2)->getValue() > 0.99f, "the host sees the controller's moves");
        p.macros[2].cc = oldCc; p.resetMacros();
        p.clearMacro (0);
        check (p.setMacroAmount (0, gun::P_Drive, 0.5f) && p.macroTargets (0) == 1, "a control can be mapped");
        p.macros[0].name = "Mine";
        const float before = p.effectiveNorm (gun::P_Drive); p.setMacroValue (0, 0.4f);
        check (std::abs (p.effectiveNorm (gun::P_Drive) - before - 0.2f) < 0.01f, "a mapped control follows its macro");
        { MemoryBlock saved; p.getStateInformation (saved); p.applyPreset (5); p.setStateInformation (saved.getData(), (int) saved.getSize());
          check (p.macros[0].name == "Mine" && p.macroTargets (0) == 1 && std::abs (p.macroAmount (0, gun::P_Drive) - 0.5f) < 0.001f && std::abs (p.macroParam (0)->getValue() - 0.4f) < 0.01f, "your macro mapping is saved with the session"); }
        if (argc > 4)
        {
            p.applyPreset (0); p.setMacroValue (1, 0.6f); p.setMacroValue (3, 0.8f); editor->setMapping (3); wait (200);
            File file (File::getCurrentWorkingDirectory().getChildFile (String (argv[4])));
            file.deleteFile(); FileOutputStream out (file);
            PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
            editor->setMapping (-1);
        }
        p.applyPreset (0);
        auto& br = editor->browser;
        editor->showBrowser (true);
        check (br.isVisible() && (int) br.shown.size() == gun::NumPresets, "browser lists all " + String ((int) br.shown.size()) + " presets");
        for (int g = 0, total = 0; g < gun::NumPresetGroups; ++g)
        {
            br.category = g; br.refresh(); total += (int) br.shown.size();
            if (g == gun::NumPresetGroups - 1) check (total == gun::NumPresets, "every preset is in one category");
        }
        br.category = PresetBrowser::All; br.search.setText ("gun", false); br.refresh();
        check (br.shown.size() > 30 && br.shown.size() < 60, "search for gun finds " + String ((int) br.shown.size()));
        br.search.clear();
        for (unsigned t = 0; t < gun::NumTags; ++t)
        {
            br.tags = 1u << t; br.refresh();
            check (br.shown.size() > 5 && (int) br.shown.size() < gun::NumPresets * 8 / 10, String ("tag ") + gun::kTagNames[t] + ": " + String ((int) br.shown.size()));
        }
        br.tags = 0; br.category = 2; br.refresh();
        p.applyPreset (br.shown.back()); br.step (1);
        check (p.getCurrentProgram() == br.shown.front(), "next stays inside the chosen category");
        const bool was = br.isFavorite (3);
        br.setFavorite (3, true); br.open(); check (br.isFavorite (3), "favorites are remembered");
        br.setFavorite (3, was);
        br.category = 0; br.setFavorite (0, true); br.setFavorite (2, true); p.applyPreset (4); br.refresh();
        if (argc > 3)
        {
            MessageManager::getInstance()->runDispatchLoopUntil (400);
            File file (File::getCurrentWorkingDirectory().getChildFile (String (argv[3])));
            file.deleteFile();
            FileOutputStream out (file);
            PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
        }
        br.setFavorite (0, false); br.setFavorite (2, false);
        editor->showBrowser (false);
        p.applyPreset (0);
        AudioBuffer<float> buf (2, 512);
        MidiBuffer m;
        m.addEvent (MidiMessage::noteOn (1, 29, 1.0f), 0);
        for (int i = 0; i < 27; ++i) { p.processBlock (buf, m); m.clear(); }
        MessageManager::getInstance()->runDispatchLoopUntil (600);
        if (argc > 5)
            for (int tab = 1; tab < 7; ++tab)
            {
                editor->showTab (tab); MessageManager::getInstance()->runDispatchLoopUntil (120);
                File file (File::getCurrentWorkingDirectory().getChildFile (String (argv[5]) + String (tab) + ".png")); file.deleteFile(); FileOutputStream out (file);
                PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
            }
        editor->showTab (0);
        if (argc > 2)
        {
            File file (File::getCurrentWorkingDirectory().getChildFile (String (argv[2])));
            file.deleteFile();
            FileOutputStream out (file);
            PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
        }
    }
    for (int i = 0; i < gun::NumPresets; ++i)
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
        check (peak > 0.03f && peak <= 1.0f, String ("preset ") + gun::kPresets[i].name + ", peak " + String (peak, 2));
    }
    std::cout << (fails == 0 ? "all plugin checks passed\n" : "plugin checks failed\n");
    return fails;
}
