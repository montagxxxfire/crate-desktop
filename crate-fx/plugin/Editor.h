#pragma once
#include "Processor.h"

struct Look : juce::LookAndFeel_V4 { Look(); juce::Font getPopupMenuFont() override; juce::Font getComboBoxFont(juce::ComboBox&) override; juce::Font getTextButtonFont(juce::TextButton&, int) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override; void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override; void drawComboBoxTextWhenNothingSelected(juce::Graphics&, juce::ComboBox&, juce::Label&) override; void fillTextEditorBackground(juce::Graphics&, int, int, juce::TextEditor&) override; void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override; void positionComboBoxText(juce::ComboBox&, juce::Label&) override; };

class CrateBassEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit CrateBassEditor(CrateBassProcessor&); ~CrateBassEditor() override;
    void paint(juce::Graphics&) override; void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; } void filesDropped(const juce::StringArray& f, int, int) override { p.loadFile(juce::File(f[0])); }
    CrateBassProcessor& p; int armed = -1, sel = -1; rp::State view; juce::Colour ground() const; void arm(int); void browse(bool); float now(int k) const; float depth(int k) const; void setDepth(int k, float v); juce::Colour armCol() const; juce::String armName() const; void modEdit(std::function<void(rp::State&)>); void openMod(int i); int modSel = 0; bool modOpen = true; bool still = false; // still: for screenshots
    static constexpr int W = 1200, H = 800;
private:
    struct Board; Look look; std::unique_ptr<Board> board; juce::TooltipWindow tips{ this, 500 };
    void timerCallback() override; int seen = -1, quiet = 0;
};
