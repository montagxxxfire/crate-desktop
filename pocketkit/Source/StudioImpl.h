// included by StudioKick.cpp and StudioSnare.cpp, once each, with SNARE_PLUGIN and the namespace set
#define CRATE_EMBEDDED 1
#include "Studio.h"
#include DRUMS_PROCESSOR_CPP
#include DRUMS_EDITOR_CPP

namespace pkit
{
struct STUDIO_CLASS : DrumStudio
{
    drum::Processor p; std::unique_ptr<juce::AudioProcessorEditor> e; int seen = -1; float sum = 0; static constexpr int kBlock = 256;
    STUDIO_CLASS() { p.setPlayConfigDetails (0, 2, drum::kRate, kBlock); p.prepareToPlay (drum::kRate, kBlock); }
    ~STUDIO_CLASS() override { closeWindow(); }
    juce::Component& window() override { if (e == nullptr) { e.reset (p.createEditorIfNeeded()); if (auto* c = dynamic_cast<juce::AudioProcessorEditor*> (e.get())) c->setResizable (false, false); ++p.loads; } return *e; }
    void closeWindow() override { e = nullptr; }
    float knobs() const { float s = 0, k = 1; for (const char* id : { "tune", "decay", "tone", "out" }) { s += k * p.params.getRawParameterValue (id)->load(); k *= 1.37f; } return s; }
    bool changed() override { const int v = p.version; const float k = knobs(); if (v == seen && k == sum) return false; seen = v; sum = k; return true; }
    int takeAsk() override { return p.ask.exchange (-1); } bool isHome (int n) const override { return n == p.patch.home; }
    juce::AudioBuffer<float> hit (int note) override
    {
        p.waitUntilReady (4000, note >= 0 && note != p.patch.home); seen = p.version; sum = knobs(); juce::AudioBuffer<float> out (2, (int) (drum::kRate * 6)), b (2, kBlock); out.clear(); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::allSoundOff (1), 0); for (int i = 0; i < 3; ++i) { p.processBlock (b, m); m.clear(); }
        p.ask = -1; m.addEvent (juce::MidiMessage::noteOn (1, note < 0 ? p.patch.home : note, 1.0f), 0); int at = 0, still = 0; while (at + kBlock <= out.getNumSamples() && still < 12) { p.processBlock (b, m); m.clear(); for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, kBlock); at += kBlock; still = b.getMagnitude (0, kBlock) < 1.0e-5f ? still + 1 : 0; } out.setSize (2, std::max (kBlock, at - still * kBlock), true); out.applyGain (juce::Decibels::decibelsToGain (3.0f)); return out;      // its output starts 3 dB down; a pad doesn't
    }
    Design design() const override { return p.patch.design; } void setDesign (const Design& d, bool play) override { p.patch.design = d; p.patch.designOn = true; if (d.name.isNotEmpty()) p.patch.name = d.name; ++p.loads; p.edited (play); } void begin (const Design& d) override { p.patch = drum::Patch (drum::kSnare); p.presetIndex = -1; p.userPreset = {}; setDesign (d, false); } juce::String name() const override { return p.patch.name; }
    void save (juce::MemoryBlock& m) override { p.getStateInformation (m); } void load (const juce::MemoryBlock& m) override { p.setStateInformation (m.getData(), (int) m.getSize()); }
};
std::unique_ptr<DrumStudio> STUDIO_MAKE() { return std::make_unique<STUDIO_CLASS>(); }
} // namespace pkit
