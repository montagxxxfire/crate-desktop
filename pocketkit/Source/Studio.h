// PocketKit - the whole of Crate Kick and Crate Snare, inside PocketKit: the same engine and the same window as the plug-ins.
#pragma once
#include "Design.h"

namespace pkit
{
struct DrumStudio
{
    virtual ~DrumStudio() = default;
    virtual juce::Component& window() = 0; virtual void closeWindow() = 0;
    virtual bool changed() = 0;                                  // there's a newer finished sound than the last one you took
    virtual int takeAsk() = 0;                                   // a note the window wants to hear, or -1
    virtual bool isHome (int note) const = 0;
    virtual juce::AudioBuffer<float> hit (int note = -1) = 0;    // the finished sound, through its tune, decay, tone and output. Waits for it
    virtual Design design() const = 0; virtual void setDesign (const Design&, bool play) = 0; virtual void begin (const Design&) = 0; virtual juce::String name() const = 0;      // begin: that design alone, with nothing stacked on it
    virtual void save (juce::MemoryBlock&) = 0; virtual void load (const juce::MemoryBlock&) = 0;
};
std::unique_ptr<DrumStudio> makeKickStudio(); std::unique_ptr<DrumStudio> makeSnareStudio();
} // namespace pkit
