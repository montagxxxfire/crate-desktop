#pragma once
#include "Processor.h"

struct Look : juce::LookAndFeel_V4 { Look(); juce::Font getPopupMenuFont() override; juce::Font getComboBoxFont(juce::ComboBox&) override; juce::Font getTextButtonFont(juce::TextButton&, int) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override; void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override; void drawComboBoxTextWhenNothingSelected(juce::Graphics&, juce::ComboBox&, juce::Label&) override; void positionComboBoxText(juce::ComboBox&, juce::Label&) override; };

class CrateBassEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit CrateBassEditor(CrateBassProcessor&); ~CrateBassEditor() override;
    void paint(juce::Graphics&) override; void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; } void filesDropped(const juce::StringArray& f, int, int) override { p.loadFile(juce::File(f[0])); }
    CrateBassProcessor& p; int armed = -1, sel = -1; rp::State view; juce::Colour ground() const; void arm(int);
    static constexpr int W = 960, H = 586;
private:
    struct Board; Look look; std::unique_ptr<Board> board; juce::TooltipWindow tips{ this, 500 };
    void timerCallback() override; int seen = -1;
};
