#pragma once
#include "Plugin.h"
#include <vector>

struct SolsticeLook : juce::LookAndFeel_V4
{
    SolsticeLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

// The mouth. Its shape is the current vowel and each tooth is one vocoder band.
// Drag across for the vowel, up and down for growl.
class Maw : public juce::Component, private juce::Timer
{
public:
    explicit Maw (SolsticeProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    SolsticeProcessor& proc;
    float vowel = 0, level = 0;
    std::array<float, sol::Engine::MaxBands> teeth {};
};

class SolsticeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SolsticeEditor (SolsticeProcessor&);
    ~SolsticeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int W = 1080, H = 716;

private:
    struct Control : juce::Component
    {
        Control (SolsticeProcessor&, int param, juce::Colour ink, juce::Colour accent, juce::Colour ground);
        void paint (juce::Graphics&) override;
        void resized() override;
        juce::String label;
        juce::Colour ink;
        std::unique_ptr<juce::Slider> knob;
        std::unique_ptr<juce::ComboBox> menu;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobLink;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> menuLink;
    };
    struct Heading { juce::String text; juce::Rectangle<int> area; juce::Colour ink; };
    struct Backdrop : juce::Component
    {
        explicit Backdrop (SolsticeEditor& o) : owner (o) {}
        void paint (juce::Graphics&) override;
        SolsticeEditor& owner;
    };

    void timerCallback() override;
    void place (int param, juce::Rectangle<int> area, int band);

    SolsticeProcessor& proc;
    SolsticeLook look;
    juce::Component page;               // laid out at W x H, then scaled to the window
    Backdrop backdrop { *this };
    Maw maw;
    juce::ComboBox presets;
    juce::TextButton prev { "<" }, next { ">" };
    juce::Label hint;
    juce::OwnedArray<Control> controls;
    std::vector<Heading> headings;
};
