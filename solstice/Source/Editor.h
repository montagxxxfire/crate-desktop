#pragma once
#include "Plugin.h"
#include <functional>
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

// The preset name in the top bar: click it to open the browser.
class PresetBar : public juce::Button
{
public:
    PresetBar() : juce::Button ("Preset browser") {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::String name, category;
};

// Full-window preset browser: categories, search, tags, favorites and details.
// Selecting a row loads it straight away, so you can keep playing while you look.
class PresetBrowser : public juce::Component
{
public:
    explicit PresetBrowser (SolsticeProcessor&);
    ~PresetBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    void open();
    void refresh();                          // apply the filters again
    void followCurrent();                    // the preset changed somewhere else
    void step (int delta);                   // previous / next within the filtered list
    void setFavorite (int preset, bool);
    bool isFavorite (int preset) const       { return favorites.contains (sol::kPresets[preset].name); }

    static constexpr int All = -1, Favorites = -2;
    int category = All;
    unsigned tags = 0;
    juce::TextEditor search;
    std::vector<int> shown;                  // preset indices in the list
    std::function<void()> onClose, onLoad;

private:
    struct Rows : juce::ListBoxModel
    {
        Rows (PresetBrowser& b, bool c) : owner (b), isCategories (c) {}
        int getNumRows() override;
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
        void listBoxItemClicked (int, const juce::MouseEvent&) override;
        void selectedRowsChanged (int) override;
        void returnKeyPressed (int) override;
        juce::String getNameForRow (int) override;
        PresetBrowser& owner; const bool isCategories;
    };
    bool matches (int preset, int inCategory) const;
    int countIn (int inCategory) const;
    void load (int preset);
    static int categoryForRow (int row)      { return row == 0 ? All : (row == 1 ? Favorites : row - 2); }

    SolsticeProcessor& proc;
    Rows categoryRows { *this, true }, presetRows { *this, false };
    juce::ListBox categoryList, presetList;
    juce::OwnedArray<juce::TextButton> tagButtons;
    juce::TextButton close { "Close" }, like { "Add to favorites" };
    juce::StringArray favorites;
    std::unique_ptr<juce::PropertiesFile> settings;
    std::vector<unsigned> presetTag;
    bool updating = false;
};

class SolsticeEditor;

// One macro: a big knob with its name, a Map button and its MIDI controller.
// Double-click the name to rename it; right-click the knob for MIDI learn.
class MacroKnob : public juce::Component
{
public:
    MacroKnob (SolsticeEditor&, SolsticeProcessor&, int index);
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void refresh();
    juce::Slider knob;
    juce::TextButton map { "Map" };
private:
    SolsticeEditor& editor;
    SolsticeProcessor& proc;
    const int index;
    juce::Label name, midi;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
};

class SolsticeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SolsticeEditor (SolsticeProcessor&);
    ~SolsticeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int W = 1080, H = 828;
    void setMapping (int macro);             // -1 ends map mode
    int  getMapping() const { return mapping; }
    void flash (const juce::String&);        // a short message in the top bar
    juce::OwnedArray<MacroKnob> macroKnobs;
    void showBrowser (bool);
    PresetBrowser browser;

private:
    struct Control : juce::Component
    {
        // covers the control in map mode: drag to set how far the macro moves it
        struct MapLayer : juce::Component
        {
            explicit MapLayer (Control& c) : owner (c) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
            void paint (juce::Graphics&) override;
            void mouseDown (const juce::MouseEvent&) override;
            void mouseDrag (const juce::MouseEvent&) override;
            void mouseDoubleClick (const juce::MouseEvent&) override;
            Control& owner; float start = 0;
        };
        void showModulation();
        SolsticeEditor& editor; SolsticeProcessor& proc; const int param;
        MapLayer layer { *this };
        Control (SolsticeEditor&, SolsticeProcessor&, int param, juce::Colour ink, juce::Colour accent, juce::Colour ground);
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
    int mapping = -1, slow = 0;
    juce::uint32 flashUntil = 0;
    juce::TextButton dice { "Dice" }, zero { "Reset" };
    void place (int param, juce::Rectangle<int> area, int band);

    SolsticeProcessor& proc;
    SolsticeLook look;
    juce::Component page;               // laid out at W x H, then scaled to the window
    Backdrop backdrop { *this };
    Maw maw;
    PresetBar presets;
    juce::TextButton prev { "<" }, next { ">" };
    juce::Label hint;
    juce::OwnedArray<Control> controls;
    std::vector<Heading> headings;
};
