#pragma once
#include "Plugin.h"
#include <functional>
#include <vector>

// ---------------------------------------------------------------- colors
struct Theme
{
    const char* name;
    juce::Colour dark, soft, main, card, track, tint, ground, line, help, pop, black, trackDark, well, lips, gum, tongue;
};
extern const Theme* theme;                  // the palette in use
extern const Theme  kThemes[];
constexpr int NumThemes = 5;

enum class On { Main, Light, Black };       // what a control sits on
juce::Font makeFont (float size, bool bold = false);
const char* plainName (int param);          // the words used in this window

struct SolsticeLook : juce::LookAndFeel_V4
{
    void refresh();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 0; }
};

class SolsticeEditor;
using Curve = std::function<float (float)>;     // 0..1 across, -1..1 up
void drawCurve (juce::Graphics&, juce::Rectangle<float>, const Curve&, juce::Colour, float thickness, juce::Colour fill = juce::Colour(), int points = 260);

// A flat button that takes its colors from the palette when it paints.
class FlatButton : public juce::Button
{
public:
    using Token = juce::Colour Theme::*;
    FlatButton (const juce::String& text, Token bg = &Theme::soft, Token ink = &Theme::ground, Token onBg = &Theme::main, Token onInk = &Theme::ground);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Token bg, ink, onBg, onInk;
    float size = 15.0f;
    Curve icon;                              // drawn in place of the text
};

// In map mode this covers a control: drag to set how far the macro moves it.
class MapLayer : public juce::Component
{
public:
    MapLayer (SolsticeEditor& e, int p, On o) : editor (e), param (p), on (o) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    SolsticeEditor& editor; const int param; const On on; float start = 0;
};

// One control: a knob with its words beside it, a knob with its words above and
// below, or a bar.
class Ctl : public juce::Component
{
public:
    enum Style { Side, Stack, Bar, Vowel };
    Ctl (SolsticeEditor&, int param, Style, On, const juce::String& label = {});
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    juce::String label;
    const int param;
private:
    SolsticeEditor& editor; const Style style; const On on;
    juce::Slider slider; juce::Label value; MapLayer layer;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
};

// A row of buttons for a control with a few choices.
class Choice : public juce::Component
{
public:
    Choice (SolsticeEditor&, int param, On, std::vector<Curve> icons = {});
    void resized() override;
    void refresh() { layer.refresh(); }
private:
    juce::OwnedArray<FlatButton> buttons; MapLayer layer;
    juce::ParameterAttachment link;
};

// A control with a few choices, as one small button that opens a menu.
class Pick : public juce::Component
{
public:
    Pick (SolsticeEditor&, int param, On, const juce::String& label = {});
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    SolsticeEditor& editor; const int param; const On on; juce::String label;
    FlatButton button; MapLayer layer;
};

// The mouth. Its shape is the current vowel and each tooth is one vocoder band.
class Maw : public juce::Component
{
public:
    explicit Maw (SolsticeProcessor&);
    void tick();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    SolsticeProcessor& proc;
    float vowel = 0, level = 0;
    std::array<float, sol::Engine::MaxBands> teeth {};
};

class MacroKnob : public juce::Component
{
public:
    MacroKnob (SolsticeEditor&, int index);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void refresh();
    juce::Slider knob;
    FlatButton map { "Map" };
private:
    SolsticeEditor& editor; SolsticeProcessor& proc; const int index;
    juce::Label name; juce::String moves;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
};

struct Page : juce::Component { virtual void tick() = 0; };

// Everything that moves something, on one grid.
class MatrixPage : public Page
{
public:
    explicit MatrixPage (SolsticeEditor&);
    void tick() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int row, int param);
    void change (float delta);
    void clearCell() { set (0); }
    void showControl (int p);
    std::vector<int> columns;
    int row = 0, param = sol::P_Vowel;
private:
    struct Grid : juce::Component
    {
        explicit Grid (MatrixPage& o) : owner (o) { setWantsKeyboardFocus (true); setTitle ("Matrix"); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        bool keyPressed (const juce::KeyPress&) override;
        MatrixPage& owner; float start = 0;
    };
    void set (float amount);
    void rebuildColumns();
    void addColumn();
    static constexpr int ColW = 82, RowH = 40, HeadH = 42, NameW = 168;
    SolsticeEditor& editor; SolsticeProcessor& proc;
    std::vector<int> added;
    juce::String forSound;
    Grid grid { *this };
    juce::Viewport view;
    FlatButton less { "-", &Theme::track }, more { "+", &Theme::track }, clear { "Clear", &Theme::ground, &Theme::dark }, add { "Add a control", &Theme::dark };
};

// Preset browser: categories, search, tags, favorites, your own sounds and details.
class PresetBrowser : public juce::Component
{
public:
    explicit PresetBrowser (SolsticeProcessor&);
    ~PresetBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void open();
    void refresh();
    void followCurrent();
    void step (int delta);
    void setFavorite (int sound, bool);
    bool isFavorite (int sound) const;
    void applyTheme();

    static constexpr int All = -1, Favorites = -2, Mine = -3;
    int category = All;
    unsigned tags = 0;
    juce::TextEditor search;
    std::vector<int> shown;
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
    bool matches (int sound, int inCategory) const;
    int countIn (int inCategory) const;
    void load (int sound);
    static int categoryForRow (int row) { return row == 0 ? All : (row == 1 ? Favorites : (row == 2 ? Mine : row - 3)); }

    SolsticeProcessor& proc;
    Rows categoryRows { *this, true }, presetRows { *this, false };
    juce::ListBox categoryList, presetList;
    juce::OwnedArray<FlatButton> tagButtons;
    FlatButton close { "Close", &Theme::track }, like { "Add to favorites", &Theme::track }, bin { "Delete this sound", &Theme::track };
    juce::StringArray favorites;
    std::unique_ptr<juce::PropertiesFile> settings;
    bool updating = false, sure = false;
};

// "New sound": eight starting points and three questions.
class StarterPage : public juce::Component
{
public:
    explicit StarterPage (SolsticeEditor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void build();
    int kind = 1, answers[3] = { 1, 1, 1 };
private:
    void refresh();
    SolsticeEditor& editor;
    juce::OwnedArray<juce::Button> tiles;
    juce::OwnedArray<FlatButton> options;
    FlatButton back { "Back" }, go { "Build it", &Theme::dark };
};

// A strip over the top bar: map mode, saving, and short messages.
class Banner : public juce::Component
{
public:
    explicit Banner (SolsticeEditor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::String text;
    juce::TextEditor name;
    FlatButton ok { "Done", &Theme::dark }, cancel { "Cancel", &Theme::dark };
};

class SolsticeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SolsticeEditor (SolsticeProcessor&);
    ~SolsticeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    enum { Play, Sound, Move, Matrix, NumPages };
    static constexpr int W = 1280, H = 800, Top = 72;
    void showPage (int);
    int  getPage() const { return page; }
    void showStage (int);                   // a step on the Sound page
    void showBrowser (bool);
    void showStarter (bool);
    void askForName (bool);
    void setMapping (int macro);            // -1 ends map mode
    int  getMapping() const { return mapping; }
    void flash (const juce::String&);
    void setTheme (int, bool remember);
    void tick();
    Curve picture (int stage) const;        // the shape a step makes of the sound
    float now (int param) const { return values[(size_t) param]; }   // with the macros added

    SolsticeProcessor& proc;
    PresetBrowser browser;
    StarterPage starter;
    juce::OwnedArray<MacroKnob> macroKnobs;
    std::unique_ptr<Page> pages[NumPages];

private:
    struct Canvas : juce::Component { explicit Canvas (SolsticeEditor& o) : owner (o) {} void paint (juce::Graphics&) override; SolsticeEditor& owner; };
    struct NameBar : juce::Button { NameBar() : juce::Button ("Preset browser") {} void paintButton (juce::Graphics&, bool, bool) override; juce::String name, category; };
    void timerCallback() override { tick(); }
    void chooseTheme();
    void updateBanner();

    SolsticeLook look;
    Canvas canvas { *this };                // laid out at W x H, then scaled to the window
    NameBar nameBar;
    FlatButton prev { "<" }, next { ">" }, fresh { "New sound", &Theme::ground, &Theme::dark }, save { "Save" }, colors { "Colors" };
    juce::OwnedArray<FlatButton> tabs;
    Banner banner { *this };
    std::array<float, sol::NumParams> values {};
    int page = Play, mapping = -1;
    bool naming = false;
    juce::uint32 flashUntil = 0;
    juce::String flashText;
};
