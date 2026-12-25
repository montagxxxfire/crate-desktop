// Loads the built VST3 the way a host does, plays it, and saves a picture of the editor.
// Usage: PluginTests path/to/Solstice.vst3 editor.png
#include "../Source/Plugin.h"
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
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        for (auto* child : ed->getChildren())      // the preset menu must offer every preset once
            for (auto* c : child->getChildren())
                if (auto* box = dynamic_cast<ComboBox*> (c))
                {
                    check (box->getNumItems() == sol::NumPresets, "preset menu lists all " + String (box->getNumItems()));
                    p.applyPreset (sol::NumPresets - 1);
                    MessageManager::getInstance()->runDispatchLoopUntil (400);
                    check (box->getText() == sol::kPresets[sol::NumPresets - 1].name, "menu follows the current preset: " + box->getText());
                    box->setSelectedId (1, sendNotificationSync);
                    check (p.getCurrentProgram() == 0, "choosing from the menu loads the preset");
                }
        AudioBuffer<float> buf (2, 512);
        MidiBuffer m;
        m.addEvent (MidiMessage::noteOn (1, 29, 1.0f), 0);
        for (int i = 0; i < 27; ++i) { p.processBlock (buf, m); m.clear(); }
        MessageManager::getInstance()->runDispatchLoopUntil (600);
        if (argc > 2)
        {
            File file (File::getCurrentWorkingDirectory().getChildFile (String (argv[2])));
            file.deleteFile();
            FileOutputStream out (file);
            PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
        }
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
