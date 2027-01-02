#include "Editor.h"
#include <algorithm>
#include <cmath>
using namespace juce;

const Theme kThemes[] = {
    { "Cobalt", Colour (0xff0d1238), Colour (0xff26307a), Colour (0xff2445e0), Colour (0xff1c37b8), Colour (0xff152a8f), Colour (0xffc6d3ff), Colour (0xfff5f7ff), Colour (0xff1a33b0), Colour (0xffdfe6ff), Colour (0xffff6b4a), Colour (0xff070a20), Colour (0xff2a3170), Colour (0xffdde4fb), Colour (0xffffb3a0), Colour (0xffe2492a), Colour (0xffff6b4a) },
    { "Swamp", Colour (0xff08281f), Colour (0xff17493a), Colour (0xff0a7a55), Colour (0xff086647), Colour (0xff054a33), Colour (0xffcdf08a), Colour (0xfff6fbea), Colour (0xff0a6044), Colour (0xffe2f7d8), Colour (0xffb6ee3f), Colour (0xff041710), Colour (0xff1c4a3b), Colour (0xffdfebcf), Colour (0xffb6ee3f), Colour (0xff7cb518), Colour (0xffff7aa2) },
    { "Grape", Colour (0xff1e0d3f), Colour (0xff3c2172), Colour (0xff6a35d9), Colour (0xff5a2abd), Colour (0xff421c94), Colour (0xffffdf6b), Colour (0xfffdf9ff), Colour (0xff5a2abd), Colour (0xffebe0ff), Colour (0xffffd23f), Colour (0xff12072a), Colour (0xff3d2669), Colour (0xffece2f8), Colour (0xffff8ac4), Colour (0xffe0509a), Colour (0xffff5fa8) },
    { "Graphite", Colour (0xff121317), Colour (0xff2d3038), Colour (0xff343843), Colour (0xff424754), Colour (0xff1d2027), Colour (0xffffc27a), Colour (0xfff1f2f4), Colour (0xff8a4600), Colour (0xffe4e6eb), Colour (0xffff8a1f), Colour (0xff0b0c0f), Colour (0xff343842), Colour (0xffdddfe4), Colour (0xffffc27a), Colour (0xffff8a1f), Colour (0xffe2574c) },
    { "Ember", Colour (0xff32070f), Colour (0xff55141f), Colour (0xffcf1f2e), Colour (0xffb31826), Colour (0xff8a1220), Colour (0xffffc4bf), Colour (0xfffff3ee), Colour (0xffa3121f), Colour (0xffffe3df), Colour (0xffe8566a), Colour (0xff14040a), Colour (0xff4a1a24), Colour (0xfff3dcd5), Colour (0xffffc4bf), Colour (0xffe8566a), Colour (0xffcf1f2e) }
};
const Theme* theme = &kThemes[0];

Font makeFont (float size, bool bold) { return Font (FontOptions (size, bold ? Font::bold : Font::plain)); }

static Colour inkOf (On on)   { return on == On::Light ? theme->dark : theme->ground; }
static Colour trackOf (On on) { return on == On::Main ? theme->track : (on == On::Light ? theme->well : theme->trackDark); }
static Colour fillOf (On on)  { return on == On::Main ? theme->ground : (on == On::Light ? theme->main : theme->pop); }
static Colour faceInk (On on) { return on == On::Main ? theme->main : (on == On::Light ? theme->ground : theme->black); }

const char* plainName (int p)
{
    using namespace sol;
    switch (p)
    {
        case P_Algo: return "Layout";          case P_Fm: return "Growl";           case P_Feedback: return "Rasp";
        case P_R1: return "Part 1 pitch";      case P_R2: return "Part 2 pitch";    case P_R3: return "Part 3 pitch";   case P_R4: return "Part 4 pitch";
        case P_L1: return "Part 1 level";      case P_L2: return "Part 2 level";    case P_L3: return "Part 3 level";   case P_L4: return "Part 4 level";
        case P_W1: return "Part 1 wave";       case P_W2: return "Part 2 wave";     case P_W3: return "Part 3 wave";    case P_W4: return "Part 4 wave";
        case P_Sustain: return "Hold";
        case P_ModDecay: return "Bite length"; case P_ModFm: return "Bite growl";   case P_ModPitch: return "Bite pitch"; case P_ModVowel: return "Bite vowel";
        case P_LfoRate: return "Speed";        case P_LfoShape: return "Wobble shape";
        case P_LfoFm: return "Wobble growl";   case P_LfoVowel: return "Wobble vowel"; case P_LfoCut: return "Wobble filter";
        case P_VocSource: return "Mouth voice"; case P_VocMix: return "Mouth";      case P_Shift: return "Size";        case P_Bite: return "Clarity";
        case P_VocAtk: return "Mouth attack";  case P_VocRel: return "Mouth release";
        case P_FiltType: return "Filter type"; case P_DriveType: return "Dirt type"; case P_Drive: return "Drive";
        default: return kParams[p].name;
    }
}

// ---------------------------------------------------------------- look
void SolsticeLook::refresh()
{
    setColour (PopupMenu::backgroundColourId, theme->ground);
    setColour (PopupMenu::textColourId, theme->dark);
    setColour (PopupMenu::headerTextColourId, theme->line);
    setColour (PopupMenu::highlightedBackgroundColourId, theme->main);
    setColour (PopupMenu::highlightedTextColourId, theme->ground);
    setColour (TooltipWindow::backgroundColourId, theme->dark);
    setColour (TooltipWindow::textColourId, theme->ground);
    setColour (BubbleComponent::backgroundColourId, theme->dark);
}

static On surfaceOf (const Slider& s) { return (On) (int) s.getProperties()["on"]; }

void SolsticeLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const On on = surfaceOf (s);
    const float size = (float) jmin (w, h), line = jmax (4.0f, size * 0.085f), r = size * 0.5f - line * 0.5f - 1.5f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f, at = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
    auto arc = [&] (float a, float b, Colour c)
    {
        Path p;
        p.addCentredArc (cx, cy, r, r, 0.0f, jmin (a, b), jmax (a, b), true);
        g.setColour (c);
        g.strokePath (p, PathStrokeType (line));
    };
    arc (a0, a1, trackOf (on));
    arc (from, at, fillOf (on));
    const auto& moved = s.getProperties()["moved"];        // where the macros have put it
    if (! moved.isVoid())
    {
        const float to = a0 + (float) moved * (a1 - a0);
        arc (at, to, fillOf (on).withAlpha (0.5f));
        g.setColour (inkOf (on));
        g.fillEllipse (cx + r * std::sin (to) - line * 0.9f, cy - r * std::cos (to) - line * 0.9f, line * 1.8f, line * 1.8f);
    }
    const float k = r - line * 1.15f;
    g.setColour (inkOf (on));
    g.fillEllipse (cx - k, cy - k, k * 2.0f, k * 2.0f);
    Path hand;
    hand.addRoundedRectangle (-size * 0.028f, -k + 2.0f, size * 0.056f, k * 0.6f, size * 0.028f);
    g.setColour (faceInk (on));
    g.fillPath (hand, AffineTransform::rotation (at).translated (cx, cy));
}

void SolsticeLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s)
{
    const On on = surfaceOf (s);
    const bool thumb = (bool) s.getProperties()["thumb"];
    const float cy = (float) y + (float) h * 0.5f, t = 10.0f, x0 = (float) x, x1 = (float) (x + w);
    const float zero = s.getMinimum() < 0 && s.getMaximum() > 0 ? x0 + (x1 - x0) * (float) s.valueToProportionOfLength (0.0) : x0;
    g.setColour (trackOf (on));
    g.fillRoundedRectangle (x0, cy - t * 0.5f, x1 - x0, t, t * 0.5f);
    const auto& moved = s.getProperties()["moved"];
    if (! moved.isVoid())
    {
        const float to = x0 + (x1 - x0) * (float) moved;
        g.setColour (fillOf (on).withAlpha (0.5f));
        g.fillRoundedRectangle (jmin (pos, to), cy - t * 0.5f, std::abs (to - pos), t, t * 0.5f);
        g.setColour (inkOf (on));
        g.fillEllipse (to - 7.0f, cy - 7.0f, 14.0f, 14.0f);
    }
    g.setColour (fillOf (on));
    g.fillRoundedRectangle (jmin (zero, pos), cy - t * 0.5f, jmax (3.0f, std::abs (pos - zero)), t, t * 0.5f);
    if (thumb) { g.setColour (inkOf (on)); g.fillEllipse (pos - 12.0f, cy - 12.0f, 24.0f, 24.0f); }
}

void drawCurve (Graphics& g, Rectangle<float> r, const Curve& f, Colour c, float thickness, Colour fill, int points)
{
    Path p;
    for (int i = 0; i <= points; ++i)
    {
        const float t = (float) i / (float) points, y = jlimit (-1.0f, 1.0f, f (t));
        const float px = r.getX() + r.getWidth() * t, py = r.getCentreY() - y * r.getHeight() * 0.5f;
        if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
    }
    if (! fill.isTransparent())
    {
        Path q (p);
        q.lineTo (r.getBottomRight());
        q.lineTo (r.getBottomLeft());
        q.closeSubPath();
        g.setColour (fill);
        g.fillPath (q);
    }
    g.setColour (c);
    g.strokePath (p, PathStrokeType (thickness, PathStrokeType::curved, PathStrokeType::rounded));
}

FlatButton::FlatButton (const String& text, Token a, Token b, Token c, Token d) : Button (text), bg (a), ink (b), onBg (c), onInk (d) { setButtonText (text); }

void FlatButton::paintButton (Graphics& g, bool over, bool down)
{
    const bool on = getToggleState();
    const auto back = theme->*(on ? onBg : bg), front = theme->*(on ? onInk : ink);
    g.setColour (back.interpolatedWith (front, down ? 0.22f : (over ? 0.11f : 0.0f)));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    if (icon)
    {
        drawCurve (g, getLocalBounds().toFloat().reduced ((float) getWidth() * 0.16f, (float) getHeight() * 0.27f), icon, front, 2.4f, Colour(), 90);
        return;
    }
    g.setColour (front);
    g.setFont (makeFont (size, true));
    g.drawFittedText (getButtonText(), getLocalBounds().reduced (4, 0), Justification::centred, 1, 0.7f);
}

// ---------------------------------------------------------------- map mode
void MapLayer::refresh()
{
    const bool should = editor.getMapping() >= 0;
    if (isVisible() != should) setVisible (should);
}

void MapLayer::paint (Graphics& g)
{
    const float amount = editor.proc.macroAmount (jmax (0, editor.getMapping()), param);
    const auto ink = inkOf (on);
    g.setColour (ink.withAlpha (amount != 0.0f ? 1.0f : (isMouseOver() ? 0.65f : 0.28f)));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.5f), 6.0f, amount != 0.0f ? 2.5f : 1.2f);
    if (amount == 0.0f) return;
    const auto tag = getLocalBounds().removeFromBottom (20).removeFromRight (56).translated (-2, -1).withHeight (18);
    g.fillRoundedRectangle (tag.toFloat(), 4.0f);
    g.setColour (on == On::Light ? theme->ground : theme->dark);
    g.setFont (makeFont (13.0f, true));
    g.drawText ((amount > 0 ? "+" : "") + String (roundToInt (amount * 100.0f)) + "%", tag, Justification::centred);
}

void MapLayer::mouseDown (const MouseEvent&) { start = editor.proc.macroAmount (jmax (0, editor.getMapping()), param); }

void MapLayer::mouseDrag (const MouseEvent& e)
{
    if (editor.getMapping() < 0) return;
    const int move = e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY();
    if (! editor.proc.setMacroAmount (editor.getMapping(), param, start + (float) move / 140.0f))
        editor.flash ("This macro already moves six controls. Double-click one to free it.");
    repaint();
}

void MapLayer::mouseDoubleClick (const MouseEvent&)
{
    if (editor.getMapping() >= 0) editor.proc.setMacroAmount (editor.getMapping(), param, 0.0f);
    repaint();
}

// ---------------------------------------------------------------- controls
Ctl::Ctl (SolsticeEditor& e, int p, Style s, On o, const String& l)
    : label (l.isEmpty() ? String (plainName (p)) : l), param (p), editor (e), style (s), on (o), layer (e, p, o)
{
    const auto& d = sol::kParams[param];
    if (style == Vowel) { slider.getProperties().set ("thumb", true); value.setVisible (false); }
    slider.setSliderStyle (style == Bar || style == Vowel ? Slider::LinearHorizontal : Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    slider.getProperties().set ("on", (int) on);
    slider.setTitle (plainName (param));
    addAndMakeVisible (slider);
    link = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (e.proc.state, d.id, slider);
    slider.setDoubleClickReturnValue (true, d.def);

    value.setEditable (true, true, false);
    value.setTooltip ("Click to type a value");
    value.setBorderSize (BorderSize<int> (0));
    value.setMinimumHorizontalScale (0.7f);
    value.setJustificationType (style == Side ? Justification::centredLeft : (style == Stack ? Justification::centred : Justification::centredRight));
    value.onTextChange = [this]
    {
        auto* q = editor.proc.state.getParameter (sol::kParams[param].id);
        q->beginChangeGesture();
        q->setValueNotifyingHost (q->getValueForText (value.getText()));
        q->endChangeGesture();
    };
    if (style != Vowel) addAndMakeVisible (value);
    addChildComponent (layer);
}

void Ctl::resized()
{
    auto r = getLocalBounds();
    layer.setBounds (r);
    if (style == Side)
    {
        const int k = jmin (r.getHeight(), 66);
        slider.setBounds (r.removeFromLeft (k).withSizeKeepingCentre (k, k));
        r.removeFromLeft (10);
        value.setBounds (r.withSizeKeepingCentre (r.getWidth(), 20).translated (0, 10));
    }
    else if (style == Vowel) slider.setBounds (r.removeFromTop (30));
    else if (style == Stack)
    {
        value.setBounds (r.removeFromBottom (19));
        r.removeFromTop (18);
        const int k = jmin (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (k, k));
    }
    else
    {
        value.setBounds (r.removeFromTop (22).removeFromRight (90));
        slider.setBounds (getLocalBounds().withTrimmedTop (22));
    }
}

void Ctl::paint (Graphics& g)
{
    g.setColour (inkOf (on));
    g.setFont (makeFont (15.0f));
    auto r = getLocalBounds();
    if (style == Vowel)
    {
        static const char* const names[] = { "oo", "oh", "ah", "eh", "ee" };
        const float live = editor.proc.showVowel.load();
        for (int i = 0; i < 5; ++i)
        {
            const float close = jmax (0.0f, 1.0f - std::abs (live - (float) i));
            g.setColour (inkOf (on).withAlpha (0.75f + 0.25f * close));
            g.setFont (makeFont (19.0f + 5.0f * close, true));
            const float x = 12.0f + ((float) getWidth() - 24.0f) * (float) i / 4.0f;
            g.drawText (names[i], Rectangle<float> (48.0f, 28.0f).withCentre ({ jlimit (24.0f, (float) getWidth() - 24.0f, x), 45.0f }), i == 0 ? Justification::centredLeft : (i == 4 ? Justification::centredRight : Justification::centred));
        }
        return;
    }
    if (style == Side)
    {
        r.removeFromLeft (jmin (r.getHeight(), 66) + 10);
        g.drawFittedText (label, r.withSizeKeepingCentre (r.getWidth(), 20).translated (0, -9), Justification::centredLeft, 1, 0.75f);
    }
    else if (style == Stack) g.drawFittedText (label, r.removeFromTop (18).reduced (4, 0), Justification::centred, 1, 0.7f);
    else                     g.drawFittedText (label, r.removeFromTop (22), Justification::centredLeft, 1, 0.8f);
}

void Ctl::refresh()
{
    layer.refresh();
    if (style == Vowel) repaint();
    else if (! value.isBeingEdited())
    {
        value.setText (editor.proc.state.getParameter (sol::kParams[param].id)->getCurrentValueAsText(), dontSendNotification);
        if (value.findColour (Label::textColourId) != inkOf (on))
        {
            value.setFont (makeFont (15.0f, true));
            value.setColour (Label::textColourId, inkOf (on));
            value.setColour (Label::textWhenEditingColourId, inkOf (on));
        }
    }
    const int m = editor.getMapping();
    const float base = sol::toNorm (param, (float) slider.getValue());
    const float to = m >= 0 ? jlimit (0.0f, 1.0f, base + editor.proc.macroAmount (m, param)) : sol::toNorm (param, editor.now (param));
    auto& props = slider.getProperties();
    const bool shown = ! props["moved"].isVoid(), should = std::abs (to - base) > 0.004f;
    if (should && (! shown || std::abs ((float) props["moved"] - to) > 0.002f)) { props.set ("moved", to); slider.repaint(); }
    if (! should && shown) { props.remove ("moved"); slider.repaint(); }
}

Choice::Choice (SolsticeEditor& e, int p, On on, std::vector<Curve> icons)
    : layer (e, p, on),
      link (*e.proc.state.getParameter (sol::kParams[p].id), [this] (float v) { for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == roundToInt (v), dontSendNotification); })
{
    const auto names = StringArray::fromTokens (sol::kParams[p].choices, "|", "");
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new FlatButton (names[i], on == On::Light ? &Theme::ground : &Theme::track, on == On::Light ? &Theme::dark : &Theme::ground,
                                               on == On::Light ? &Theme::main : &Theme::ground, on == On::Light ? &Theme::ground : &Theme::dark));
        b->setTitle (String (plainName (p)) + ": " + names[i]);
        if (i < (int) icons.size()) { b->icon = icons[(size_t) i]; b->setTooltip (names[i]); }
        b->onClick = [this, i] { link.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    addChildComponent (layer);
    link.sendInitialUpdate();
}

void Choice::resized()
{
    const int n = buttons.size(), gap = 4;
    const float w = (float) (getWidth() - gap * (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i) buttons[i]->setBounds (Rectangle<float> ((float) i * (w + (float) gap), 0.0f, w, (float) getHeight()).toNearestInt());
    layer.setBounds (getLocalBounds());
}

Pick::Pick (SolsticeEditor& e, int p, On o, const String& l) : editor (e), param (p), on (o), label (l.isEmpty() ? String (plainName (p)) : l),
    button ("", o == On::Light ? &Theme::ground : &Theme::track, o == On::Light ? &Theme::dark : &Theme::ground), layer (e, p, o)
{
    button.onClick = [this]
    {
        PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        if (param == sol::P_Mode)
        {
            // one menu for everything about how notes share the synth: how many, and when they slide
            auto& st = editor.proc.state; auto* mode = st.getParameter ("mode"); auto* many = st.getParameter ("poly"); auto* when = st.getParameter ("gwhen");
            const int md = roundToInt (mode->convertFrom0to1 (mode->getValue())), n = roundToInt (many->convertFrom0to1 (many->getValue())); const bool every = when->getValue() > 0.5f;
            m.addItem (1, "Mono: one note, every note starts again", true, md == 0); m.addItem (2, "Legato: one note, joined notes slide", true, md == 1); m.addSeparator();
            for (int k = 2; k <= 8; ++k) m.addItem (10 + k, String (k) + " voices", true, md == 2 && n == k); m.addSeparator();
            m.addItem (30, "Glide between joined notes only", true, ! every); m.addItem (31, "Glide into every note", true, every);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (button), [mode, many, when] (int c)
            {
                const auto put = [] (RangedAudioParameter* q, float v) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
                if (c == 1 || c == 2) put (mode, (float) (c - 1)); else if (c > 10 && c < 20) { put (many, (float) (c - 10)); put (mode, 2); } else if (c >= 30) put (when, (float) (c - 30));
            });
            return;
        }
        const auto names = StringArray::fromTokens (sol::kParams[param].choices, "|", "");
        auto* q = editor.proc.state.getParameter (sol::kParams[param].id);
        const int now = roundToInt (q->convertFrom0to1 (q->getValue()));
        for (int k = 0; k < names.size(); ++k) m.addItem (k + 1, names[k], true, k == now);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (button), [q] (int c)
        {
            if (c == 0) return;
            q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) (c - 1))); q->endChangeGesture();
        });
    };
    addAndMakeVisible (button);
    addChildComponent (layer);
}
void Pick::resized() { layer.setBounds (getLocalBounds()); button.setBounds (getLocalBounds().withTrimmedTop (18).withTrimmedBottom (19).withSizeKeepingCentre (getWidth() - 8, 42)); }
void Pick::paint (Graphics& g) { g.setColour (inkOf (on)); g.setFont (makeFont (15.0f)); g.drawFittedText (label, getLocalBounds().removeFromTop (18), Justification::centred, 1, 0.75f); }
void Pick::refresh()
{
    layer.refresh();
    auto t = editor.proc.state.getParameter (sol::kParams[param].id)->getCurrentValueAsText();
    if (param == sol::P_Mode && t == "Poly") { auto* q = editor.proc.state.getParameter ("poly"); t = String (roundToInt (q->convertFrom0to1 (q->getValue()))) + " voices"; }
    if (button.getButtonText() != t) { button.setButtonText (t); button.setTitle (label + ": " + t); }
}

// ---------------------------------------------------------------- shapes
static const sol::Tables& tables() { static const sol::Tables t; return t; }

static float wobbleShape (int shape, float ph)
{
    switch (shape)
    {
        case 0:  return -std::cos (ph * MathConstants<float>::twoPi);
        case 1:  return ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;
        case 2:  return ph < 0.03f ? ph / 0.015f - 1.0f : 1.0f - 2.0f * (ph - 0.03f) / 0.97f;
        case 3:  return ph > 0.97f ? (1.0f - ph) / 0.015f - 1.0f : 2.0f * ph / 0.97f - 1.0f;
        default: return ph < 0.03f ? ph / 0.015f - 1.0f : (ph < 0.5f ? 1.0f : (ph < 0.53f ? 1.0f - (ph - 0.5f) / 0.015f : -1.0f));
    }
}
static Curve wobbleCurve (int shape, float cycles)
{
    return [shape, cycles] (float x)
    {
        const float t = jmin (x, 0.9999f) * cycles; const int n = (int) t;
        if (shape == 5) { static const float steps[] = { .1f, .8f, -.5f, .3f, -.9f, .95f, -.2f, .55f, -.7f, .0f, .7f, -.35f, .4f }; return steps[n % 13]; }
        return wobbleShape (shape, t - (float) n);
    };
}
static std::vector<Curve> wobbleIcons()
{
    std::vector<Curve> v;
    for (int i = 0; i < 6; ++i) v.push_back (wobbleCurve (i, i == 5 ? 5.0f : 1.0f));
    return v;
}
static float cyclesPerBar (float rate)
{
    static const float n[] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 };
    return n[jlimit (0, 9, roundToInt (rate))];
}

Curve SolsticeEditor::picture (int stage) const
{
    using namespace sol;
    std::array<float, NumParams> v = values;
    if (stage == 0)
        return [v] (float x)
        {
            const float t = x * 2.0f, ix = v[P_Fm] * 1.6f;
            const auto& tab = tables();
            auto op = [&] (int i, float push) { return v[(size_t) (P_L1 + i)] * tab.get ((int) v[(size_t) (P_W1 + i)], t * v[(size_t) (P_R1 + i)] + push + 64.0f); };
            const float o4 = op (3, v[P_Feedback] * v[P_Feedback] * 0.45f * op (3, 0.0f));
            switch ((int) v[P_Algo])
            {
                case 0:  return 0.9f * op (0, ix * op (1, ix * op (2, ix * o4)));
                case 1:  return 0.9f * op (0, ix * op (1, ix * (op (2, 0.0f) + o4)));
                case 2:  return 0.55f * (op (0, ix * op (1, 0.0f)) + op (2, ix * o4));
                case 3:  return 0.9f * op (0, ix * 0.7f * (op (1, 0.0f) + op (2, 0.0f) + o4));
                case 4:  { const float o3 = op (2, ix * o4); return 0.55f * (op (0, ix * o3) + op (1, ix * o3)); }
                default: return 0.4f * (op (0, ix * o4) + op (1, 0.0f) + op (2, 0.0f) + o4);
            }
        };
    if (stage == 1)
    {
        const float vow = proc.showVowel.load();
        return [v, vow] (float x)
        {
            const int k = jlimit (0, 3, (int) vow); const float t = vow - (float) k;
            const float oct = x * 6.0f - v[P_Shift] / 12.0f;            // octaves above 120 Hz
            static const float amp[] = { 1.0f, 0.78f, 0.5f };
            float y = 0;
            for (int j = 0; j < 3; ++j)
            {
                const float f = std::log2 (kVowels[k][j] / 120.0f) * (1 - t) + std::log2 (kVowels[k + 1][j] / 120.0f) * t, d = oct - f;
                y = jmax (y, amp[j] * std::exp (-d * d * (4.0f + 10.0f * v[P_Bite])));
            }
            return -0.9f + 1.75f * y * v[P_VocMix];
        };
    }
    if (stage == 2)
        return [v] (float x)
        {
            const float w = 20.0f * std::pow (1000.0f, x) / v[P_Cutoff], k = 2.0f - 1.85f * v[P_Reso], a = 1.0f - w * w, b = k * w;
            const float den = std::sqrt (a * a + b * b) + 1.0e-6f;
            float m = 1.0f;
            switch ((int) v[P_FiltType]) { case 1: m = 1.0f / den; break; case 2: m = b / den; break; case 3: m = w * w / den; break; case 4: m = std::abs (a) / den; break; default: break; }
            return jlimit (-0.95f, 0.95f, 0.35f + 20.0f * std::log10 (m + 1.0e-5f) / 30.0f);
        };
    if (stage == 3)
        return [v] (float x)
        {
            const float g = dbToGain (v[P_Drive]), post = 1.0f / std::pow (g, 0.55f), wet = jmin (1.0f, v[P_Drive] / 3.0f);
            const float in = 0.5f * std::sin (x * 4.0f * MathConstants<float>::pi);
            float y = in + wet * (driveShape (tables(), in * g * 1.6f, (int) v[P_DriveType]) * post - in);
            y *= 1.5f + 0.8f * v[P_Squash] + 0.04f * v[P_Drive];
            if (v[P_Crush] > 0.01f) { const float q = 2.0f + 14.0f * (1.0f - v[P_Crush]); y = std::round (y * q) / q; }
            return jlimit (-0.95f, 0.95f, y);
        };
    return [v] (float x)
    {
        const float s = std::sin (x * 3.0f * MathConstants<float>::pi * std::pow (2.0f, v[P_SubOct]));
        return jlimit (-0.95f, 0.95f, (0.8f * v[P_Sub] * s + 0.14f * std::sin (x * 24.0f * MathConstants<float>::pi)) * jmin (1.25f, dbToGain (v[P_Out] * 0.5f)));
    };
}

// A picture that redraws itself from the sound.
struct Chart : Component
{
    Curve curve; On on = On::Black; bool filled = false; float dot = -1.0f; int points = 260, bars = 0;
    Chart() { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        const bool dark = on == On::Black;
        g.setColour (dark ? theme->dark : theme->ground);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        const auto r = getLocalBounds().toFloat().reduced (18.0f, 14.0f);
        g.setColour (dark ? theme->trackDark : theme->well);
        for (int i = 1; i < bars; ++i) g.fillRect (r.getX() + r.getWidth() * (float) i / (float) bars - 1.0f, r.getY(), 2.0f, r.getHeight());
        if (! curve) return;
        drawCurve (g, r, curve, dark ? theme->ground : theme->main, 3.0f, filled ? (dark ? theme->main : theme->tint) : Colour(), points);
        if (dot >= 0.0f)
        {
            g.setColour (theme->pop);
            g.fillEllipse (Rectangle<float> (16.0f, 16.0f).withCentre ({ r.getX() + r.getWidth() * dot, r.getCentreY() - jlimit (-1.0f, 1.0f, curve (dot)) * r.getHeight() * 0.5f }));
        }
    }
};

// ---------------------------------------------------------------- mouth
Maw::Maw (SolsticeProcessor& p) : proc (p) { setMouseCursor (MouseCursor::DraggingHandCursor); setTitle ("Mouth. Drag across for the vowel, up and down for growl"); }

void Maw::tick()
{
    vowel += (proc.showVowel.load() - vowel) * 0.6f;
    level += (proc.showLevel.load() - level) * 0.4f;
    for (size_t b = 0; b < teeth.size(); ++b)
    {
        const float t = jlimit (0.0f, 1.0f, std::sqrt (proc.showGain[b].load() * 0.35f)) * jmin (1.0f, level * 6.0f);
        teeth[b] += (t - teeth[b]) * (t > teeth[b] ? 0.8f : 0.35f);
    }
    repaint();
}

void Maw::paint (Graphics& g)
{
    static const float ws[] = { .40f, .52f, .68f, .80f, .92f }, hs[] = { .42f, .62f, .94f, .66f, .36f };
    const int k = jlimit (0, 3, (int) vowel);
    const float t = jlimit (0.0f, 1.0f, vowel - (float) k);
    const auto area = getLocalBounds().toFloat();
    const float cx = area.getCentreX(), cy = area.getCentreY() - 4.0f;
    const float hw = area.getWidth() * 0.44f * (ws[k] + (ws[k + 1] - ws[k]) * t);
    const float hh = (area.getHeight() - 64.0f) * 0.47f * (hs[k] + (hs[k + 1] - hs[k]) * t) * (0.86f + 0.14f * jmin (1.0f, level * 2.0f));
    auto mouth = [&] (float w, float h, float bow)
    {
        Path p;
        p.startNewSubPath (cx - w, cy);
        p.cubicTo (cx - w * 0.72f, cy - h * 1.05f, cx - w * 0.30f, cy - h * 1.22f, cx, cy - h * (1.0f - bow));
        p.cubicTo (cx + w * 0.30f, cy - h * 1.22f, cx + w * 0.72f, cy - h * 1.05f, cx + w, cy);
        p.cubicTo (cx + w * 0.66f, cy + h * 1.32f, cx - w * 0.66f, cy + h * 1.32f, cx - w, cy);
        p.closeSubPath();
        return p;
    };
    const auto lips = mouth (hw + 22.0f, hh + 20.0f, 0.10f), hole = mouth (hw, hh, 0.02f);
    g.setColour (theme->track);
    g.fillPath (lips, AffineTransform::translation (0.0f, 10.0f));
    g.setColour (theme->lips);
    g.fillPath (lips);
    g.setColour (theme->gum);
    g.fillPath (mouth (hw + 7.0f, hh + 7.0f, 0.06f));
    g.setColour (theme->black);
    g.fillPath (hole);
    Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (hole);
    g.setColour (theme->tongue);
    g.fillEllipse (cx - hw * 0.52f, cy + hh * 0.38f, hw * 1.04f, hh * 1.3f);
    const int n = jlimit (8, 32, proc.showBands.load());
    const float tw = hw * 2.0f / (float) n;
    g.setColour (theme->ground);
    for (int b = 0; b < n; ++b)
    {
        const float x = cx - hw + tw * (float) b, u = ((float) b + 0.5f) / (float) n * 2.0f - 1.0f;
        const float edge = hh * 1.02f * std::sqrt (jmax (0.0f, 1.0f - u * u * 0.9f)), len = 7.0f + teeth[(size_t) b] * edge * 0.92f;
        Path tooth;
        tooth.addTriangle (x + 0.8f, cy - edge - 12.0f, x + tw - 0.8f, cy - edge - 12.0f, x + tw * 0.5f, cy - edge + len);
        tooth.addTriangle (x + 0.8f, cy + edge + 12.0f, x + tw - 0.8f, cy + edge + 12.0f, x + tw * 0.5f, cy + edge - len);
        g.fillPath (tooth);
    }
}

void Maw::mouseDown (const MouseEvent& e)
{
    for (auto* id : { "vowel", "fm" }) proc.state.getParameter (id)->beginChangeGesture();
    mouseDrag (e);
}
void Maw::mouseDrag (const MouseEvent& e)
{
    proc.state.getParameter ("vowel")->setValueNotifyingHost (jlimit (0.0f, 1.0f, ((float) e.x / (float) getWidth() - 0.08f) / 0.84f));
    proc.state.getParameter ("fm")->setValueNotifyingHost (jlimit (0.0f, 1.0f, 1.0f - (float) e.y / (float) getHeight()));
}
void Maw::mouseUp (const MouseEvent&) { for (auto* id : { "vowel", "fm" }) proc.state.getParameter (id)->endChangeGesture(); }

// ---------------------------------------------------------------- macros
MacroKnob::MacroKnob (SolsticeEditor& e, int i) : editor (e), proc (e.proc), index (i)
{
    knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    knob.getProperties().set ("on", (int) On::Black);
    knob.addMouseListener (this, false);
    addAndMakeVisible (knob);
    link = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.state, "macro" + String (i + 1), knob);
    knob.setDoubleClickReturnValue (true, 0.0);
    name.setFont (makeFont (18.0f, true));
    name.setJustificationType (Justification::centred);
    name.setBorderSize (BorderSize<int> (0));
    name.setEditable (false, true, false);
    name.setTooltip ("Double-click to rename");
    name.onTextChange = [this] { proc.macros[(size_t) index].name = name.getText().substring (0, 14); refresh(); };
    addAndMakeVisible (name);
    map.size = 13.0f;
    map.setTooltip ("Choose what this macro moves");
    map.onClick = [this] { editor.setMapping (editor.getMapping() == index ? -1 : index); };
    addAndMakeVisible (map);
}

void MacroKnob::resized()
{
    name.setBounds (0, 0, getWidth(), 22);
    knob.setBounds (getWidth() / 2 - 50, 28, 84, 84);
    map.setBounds (getWidth() - 40, 28, 40, 28);
}

void MacroKnob::paint (Graphics& g)
{
    g.setColour (theme->help);
    g.setFont (makeFont (13.0f));
    g.drawFittedText (moves, 2, getHeight() - 20, getWidth() - 4, 18, Justification::centred, 1, 0.7f);
}

void MacroKnob::refresh()
{
    const auto& m = proc.macros[(size_t) index];
    if (! name.isBeingEdited()) name.setText (m.name, dontSendNotification);
    name.setColour (Label::textColourId, theme->ground);
    name.setColour (Label::textWhenEditingColourId, theme->ground);
    const int cc = m.cc.load();
    String text;
    if (proc.learning.load() == index) text = "Move a knob now";
    else
    {
        StringArray words;
        for (auto& s : m.slots) if (s.param.load() >= 0 && s.param.load() != sol::P_Out && words.size() < 2) words.add (plainName (s.param.load()));
        text = words.isEmpty() ? String ("Moves nothing yet") : words.joinIntoString (", ");
        if (cc >= 0) text = "CC " + String (cc) + ": " + words[0];
    }
    if (text != moves) { moves = text; repaint(); }
    const bool on = editor.getMapping() == index;
    map.setToggleState (on, dontSendNotification);
    map.setButtonText (on ? "Done" : "Map");
    map.setTitle ("Map " + m.name);
    knob.setTitle ("Macro " + String (index + 1) + ", " + m.name);
}

void MacroKnob::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return;
    PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    const int cc = proc.macros[(size_t) index].cc.load();
    menu.addItem (1, "Learn MIDI controller");
    menu.addItem (2, "Forget CC " + String (cc), cc >= 0);
    menu.addSeparator();
    menu.addItem (3, "Map controls");
    menu.addItem (4, "Unmap everything", proc.macroTargets (index) > 0);
    menu.addItem (5, "Rename");
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (knob), [safe = SafePointer<MacroKnob> (this)] (int choice)
    {
        if (safe == nullptr || choice == 0) return;
        auto& self = *safe;
        if (choice == 1) { self.proc.learning = self.index; self.editor.flash ("Move a knob or slider on your MIDI controller."); }
        if (choice == 2) self.proc.macros[(size_t) self.index].cc = -1;
        if (choice == 3) self.editor.setMapping (self.index);
        if (choice == 4) self.proc.clearMacro (self.index);
        if (choice == 5) self.name.showEditor();
        self.refresh();
    });
}

// ---------------------------------------------------------------- Play
struct PlayPage : Page
{
    SolsticeEditor& ed; Maw maw; Ctl vowel;
    OwnedArray<Ctl> ctls; OwnedArray<Choice> choices; OwnedArray<Pick> picks;
    struct Title { const char* text; Rectangle<int> area; }; std::vector<Title> titles;
    FlatButton dice { "Dice", &Theme::main }, zero { "Reset" };

    explicit PlayPage (SolsticeEditor& e) : ed (e), maw (e.proc), vowel (e, sol::P_Vowel, Ctl::Vowel, On::Main)
    {
        using namespace sol;
        addAndMakeVisible (maw);
        addAndMakeVisible (vowel);
        maw.setBounds (376, 2, 528, 250);
        vowel.setBounds (392, 246, 496, 60);
        // four blocks of eight around the mouth
        block ("Voice",  24,   8, { P_Fm, P_Feedback, P_Tune, P_Algo, P_Glide, P_Unison, P_Detune, P_Mode });
        block ("Mouth",  24, 272, { P_VocMix, P_Shift, P_Bite, P_VocSource, P_Buzz, P_Noise, P_Bands, P_VocRel });
        block ("Filter and dirt", 920, 8, { P_Cutoff, P_Reso, P_LfoCut, P_FiltType, P_Drive, P_Crush, P_Squash, P_DriveType });
        block ("Note and output", 920, 272, { P_Attack, P_Decay, P_Sustain, P_Release, P_Sub, P_Width, P_Space, P_Out });
        // the wobble, under the mouth
        titles.push_back ({ "Wobble", { 392, 316, 200, 26 } });
        addChoice (P_LfoShape, { 560, 314, 328, 32 }, wobbleIcons());
        addChoice (P_LfoRate, { 392, 354, 496, 34 }, {});
        int x = 392;
        for (int p : { P_LfoFm, P_LfoVowel, P_ModDecay, P_ModFm, P_ModPitch, P_ModVowel }) { add (p, Ctl::Stack, { x, 406, 83, 116 }); x += 83; }

        for (int i = 0; i < NumMacros; ++i)
        {
            auto* k = ed.macroKnobs.add (new MacroKnob (ed, i));
            k->setBounds (24 + i * 138, 560, 134, 142);
            addAndMakeVisible (k);
        }
        for (auto* b : { &dice, &zero }) { b->size = 17.0f; addAndMakeVisible (*b); }
        dice.setBounds (1144, 582, 112, 46);
        zero.setBounds (1144, 638, 112, 46);
        dice.setTooltip ("Throw the macros somewhere new");
        zero.setTooltip ("Put every macro back to zero");
        dice.onClick = [this] { ed.proc.rollMacros(); };
        zero.onClick = [this] { ed.proc.resetMacros(); };
    }
    void add (int p, Ctl::Style style, Rectangle<int> r) { auto* c = ctls.add (new Ctl (ed, p, style, On::Main)); c->setBounds (r); addAndMakeVisible (c); }
    void addChoice (int p, Rectangle<int> r, std::vector<Curve> icons) { auto* c = choices.add (new Choice (ed, p, On::Main, std::move (icons))); c->setBounds (r); addAndMakeVisible (c); }
    void block (const char* title, int x, int y, std::initializer_list<int> ps)
    {
        titles.push_back ({ title, { x + 8, y, 300, 26 } });
        int i = 0;
        for (int p : ps)
        {
            const Rectangle<int> r (x + (i % 4) * 84, y + 30 + (i / 4) * 112, 84, 106);
            if (sol::kParams[p].choices != nullptr) { auto* k = picks.add (new Pick (ed, p, On::Main, p == sol::P_VocSource ? "Voice" : "")); k->setBounds (r); addAndMakeVisible (k); }
            else add (p, Ctl::Stack, r);
            ++i;
        }
    }
    void paint (Graphics& g) override
    {
        g.fillAll (theme->main);
        g.setColour (theme->card);
        for (auto r : { Rectangle<int> (16, 4, 352, 260), Rectangle<int> (16, 268, 352, 262), Rectangle<int> (912, 4, 352, 260), Rectangle<int> (912, 268, 352, 262), Rectangle<int> (376, 310, 528, 220) })
            g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (theme->black);
        g.fillRect (0, 538, getWidth(), getHeight() - 538);
        g.setColour (theme->ground);
        g.setFont (makeFont (18.0f, true));
        for (auto& t : titles) g.drawText (t.text, t.area, Justification::centredLeft);
    }
    void tick() override
    {
        maw.tick();
        vowel.refresh();
        for (auto* c : ctls) c->refresh();
        for (auto* c : choices) c->refresh();
        for (auto* c : picks) c->refresh();
    }
};

// ---------------------------------------------------------------- Sound
static const char* const stageNames[] = { "Voice", "Mouth", "Filter", "Dirt", "Output" };
static const char* const stageHelp[]  = { "Four waves push each other around. More push means more growl.", "Shapes the voice into vowels. Peaks are where the sound rings.",
                                          "The line shows what gets through: low notes left, high notes right.", "This is what happens to a smooth wave. Flatter and rougher is dirtier.",
                                          "The clean low wave underneath, plus room and volume." };

struct StageTab : Button
{
    SolsticeEditor& ed; const int stage;
    StageTab (SolsticeEditor& e, int s) : Button (stageNames[s]), ed (e), stage (s) { setTitle (stageNames[s]); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        const bool on = getToggleState();
        Path p;
        p.addRoundedRectangle (0.0f, 0.0f, (float) getWidth(), (float) getHeight() + 8.0f, 8.0f);
        g.setColour (on ? theme->main : theme->tint.interpolatedWith (theme->main, over ? 0.15f : 0.0f));
        g.fillPath (p);
        g.setColour (on ? theme->ground : theme->dark);
        g.setFont (makeFont (20.0f, true));
        g.drawText (stageNames[stage], 16, 10, 120, 26, Justification::centredLeft);
        g.setFont (makeFont (15.0f));
        static const int shows[] = { sol::P_Algo, sol::P_VocMix, sol::P_FiltType, sol::P_Drive, sol::P_Out };
        g.drawText (ed.proc.state.getParameter (sol::kParams[shows[stage]].id)->getCurrentValueAsText(), getWidth() - 116, 10, 100, 26, Justification::centredRight);
        drawCurve (g, Rectangle<float> (16.0f, 44.0f, (float) getWidth() - 32.0f, 44.0f), ed.picture (stage), on ? theme->ground : theme->line, 2.6f, Colour(), 160);
    }
};

// Who pushes whom, for each of the six layouts.
struct Wiring { const char* name; float at[4][2]; int links[4][2]; const char* role[4]; bool heard[4]; };
static const Wiring wirings[] = {
    { "Stack",  { {1,3},{1,2},{1,1},{1,0} },          { {3,2},{2,1},{1,0},{-1,-1} }, { "You hear this", "Pushes part 1", "Pushes part 2", "Pushes part 3" }, { true, false, false, false } },
    { "Y",      { {1,2},{1,1},{.5f,0},{1.5f,0} },     { {3,1},{2,1},{1,0},{-1,-1} }, { "You hear this", "Pushes part 1", "Pushes part 2", "Pushes part 2" }, { true, false, false, false } },
    { "Twin",   { {.5f,1},{.5f,0},{1.5f,1},{1.5f,0} },{ {1,0},{3,2},{-1,-1},{-1,-1} }, { "You hear this", "Pushes part 1", "You hear this", "Pushes part 3" }, { true, false, true, false } },
    { "Triple", { {1,1},{0,0},{1,0},{2,0} },          { {1,0},{2,0},{3,0},{-1,-1} }, { "You hear this", "Pushes part 1", "Pushes part 1", "Pushes part 1" }, { true, false, false, false } },
    { "Split",  { {.5f,2},{1.5f,2},{1,1},{1,0} },     { {3,2},{2,0},{2,1},{-1,-1} }, { "You hear this", "You hear this", "Pushes 1 and 2", "Pushes part 3" }, { true, true, false, false } },
    { "Add",    { {0,1},{1,1},{2,1},{0,0} },          { {3,0},{-1,-1},{-1,-1},{-1,-1} }, { "You hear this", "You hear this", "You hear this", "Heard, pushes 1" }, { true, true, true, true } } };

struct SoundPage : Page
{
    SolsticeEditor& ed; int stage = 0, layout = -1;
    OwnedArray<StageTab> tabs; OwnedArray<Component> groups;
    OwnedArray<Ctl> ctls; OwnedArray<Choice> choices; OwnedArray<FlatButton> waves;
    Chart chart; FlatButton back { "<" }, forward { ">" };
    Ctl* levels[4] = {};

    explicit SoundPage (SolsticeEditor& e) : ed (e)
    {
        using namespace sol;
        for (int i = 0; i < 5; ++i)
        {
            auto* t = tabs.add (new StageTab (e, i));
            t->setBounds (24 + i * 248, 16, 240, 98);
            t->onClick = [this, i] { show (i); };
            addAndMakeVisible (t);
            auto* g = groups.add (new Component());
            g->setBounds (24, 114, 1232, 594);
            g->setInterceptsMouseClicks (false, true);
            addChildComponent (g);
        }
        for (int i = 0; i < 4; ++i)
        {
            const int y = 62 + i * 98;
            auto* w = waves.add (new FlatButton ("Wave", &Theme::dark));
            w->setBounds (490, y + 16, 116, 58);
            w->onClick = [this, i] { pickWave (i); };
            groups[0]->addAndMakeVisible (w);
            add (0, P_R1 + i, Ctl::Bar, { 636, y + 18, 264, 54 }, "Pitch ratio");
            levels[i] = add (0, P_L1 + i, Ctl::Bar, { 930, y + 18, 252, 54 }, "Push");
        }
        add (0, P_Fm, Ctl::Side, { 42, 440, 116, 60 });
        add (0, P_Feedback, Ctl::Side, { 166, 440, 116, 60 });
        back.setBounds (42, 388, 44, 40);    forward.setBounds (238, 388, 44, 40);
        back.setTitle ("Previous layout");   forward.setTitle ("Next layout");
        back.onClick = [this] { stepLayout (-1); };
        forward.onClick = [this] { stepLayout (1); };
        groups[0]->addAndMakeVisible (back); groups[0]->addAndMakeVisible (forward);
        choose (0, P_Mode, { 28, 528, 264, 44 });
        int x = 320;
        for (int p : { P_Octave, P_Tune, P_Glide, P_Unison, P_Detune }) { add (0, p, Ctl::Side, { x, 472, 170, 66 }); x += 178; }

        choose (1, P_VocSource, { 820, 22, 384, 42 });
        grid (1, { P_VocMix, P_Vowel, P_Shift, P_Bite, P_Bands, P_Buzz, P_Noise, P_VocAtk, P_VocRel }, 412, 5);
        choose (2, P_FiltType, { 760, 22, 444, 42 });
        grid (2, { P_Cutoff, P_Reso, P_LfoCut }, 490, 4);
        choose (3, P_DriveType, { 760, 22, 444, 42 });
        grid (3, { P_Drive, P_Crush, P_Squash }, 490, 4);
        grid (4, { P_Sub, P_SubOct, P_Width, P_Space, P_Out }, 490, 5);
        addAndMakeVisible (chart);
        show (0);
    }
    Ctl* add (int group, int p, Ctl::Style style, Rectangle<int> r, const String& label = {})
    {
        auto* c = ctls.add (new Ctl (ed, p, style, On::Main, label));
        c->setBounds (r); groups[group]->addAndMakeVisible (c); return c;
    }
    void choose (int group, int p, Rectangle<int> r) { auto* c = choices.add (new Choice (ed, p, On::Main)); c->setBounds (r); groups[group]->addAndMakeVisible (c); }
    void grid (int group, std::initializer_list<int> ps, int y, int across)
    {
        int i = 0; const int w = 1176 / across;
        for (int p : ps) { add (group, p, Ctl::Side, { 28 + (i % across) * w, y + (i / across) * 84, w - 12, 72 }); ++i; }
    }
    void show (int s)
    {
        stage = s;
        for (int i = 0; i < 5; ++i) { tabs[i]->setToggleState (i == s, dontSendNotification); groups[i]->setVisible (i == s); }
        chart.setVisible (s > 0);
        chart.setBounds (52, 114 + 78, 1176, s == 1 ? 312 : 388);
        tick();
        repaint();
    }
    void stepLayout (int d)
    {
        auto* p = ed.proc.state.getParameter ("algo");
        const int now = roundToInt (p->convertFrom0to1 (p->getValue()));
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) ((now + d + 6) % 6))); p->endChangeGesture();
    }
    void pickWave (int i)
    {
        PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        const auto names = StringArray::fromTokens (SOL_WAVES, "|", "");
        auto* p = ed.proc.state.getParameter (sol::kParams[sol::P_W1 + i].id);
        const int now = roundToInt (p->convertFrom0to1 (p->getValue()));
        for (int k = 0; k < names.size(); ++k) m.addItem (k + 1, names[k], true, k == now);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (waves[i]), [p] (int c)
        {
            if (c == 0) return;
            p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) (c - 1))); p->endChangeGesture();
        });
    }
    void tick() override
    {
        for (auto* t : tabs) t->repaint();
        for (auto* c : ctls) if (c->getParentComponent()->isVisible()) c->refresh();
        for (auto* c : choices) if (c->getParentComponent()->isVisible()) c->refresh();
        if (stage > 0) { chart.curve = ed.picture (stage); chart.repaint(); return; }
        for (int i = 0; i < 4; ++i)
        {
            const int w = (int) ed.now (sol::P_W1 + i);
            waves[i]->icon = [w] (float x) { return tables().get (w, x); };
            waves[i]->setTitle ("Part " + String (i + 1) + " wave: " + StringArray::fromTokens (SOL_WAVES, "|", "")[w]);
            waves[i]->repaint();
        }
        const int l = jlimit (0, 5, (int) ed.now (sol::P_Algo));
        if (l != layout)
        {
            layout = l;
            for (int i = 0; i < 4; ++i) { levels[i]->label = wirings[l].heard[i] ? "Loudness" : "Push"; levels[i]->repaint(); }
            repaint();
        }
    }
    void paint (Graphics& g) override
    {
        g.fillAll (theme->ground);
        g.setColour (theme->main);
        g.fillRoundedRectangle (24.0f, 114.0f, 1232.0f, 594.0f, 10.0f);
        g.fillRect (24, 114, 1232, 12);
        g.setColour (theme->ground);
        g.setFont (makeFont (30.0f, true));
        g.drawText (stageNames[stage], 52, 128, 200, 40, Justification::centredLeft);
        g.setColour (theme->help);
        g.setFont (makeFont (16.0f));
        g.drawText (stageHelp[stage], 168, 131, 590, 40, Justification::centredLeft);
        if (stage != 0) return;

        const auto& w = wirings[jmax (0, layout)];
        g.setColour (theme->dark);
        g.fillRoundedRectangle (52.0f, 176.0f, 264.0f, 452.0f, 8.0f);
        g.setColour (theme->ground);
        g.setFont (makeFont (17.0f, true));
        g.drawText ("How they connect", 70, 186, 220, 26, Justification::centredLeft);
        g.drawText (w.name, 112, 502, 148, 40, Justification::centred);
        float deep = 0;
        for (auto& p : w.at) deep = jmax (deep, p[1]);
        const float top = 360.0f - deep * 34.0f;
        auto spot = [&] (int i) { return Point<float> (184.0f + (w.at[i][0] - 1.0f) * 76.0f, top + w.at[i][1] * 68.0f); };
        g.setColour (theme->tint);
        for (auto& l : w.links)
            if (l[0] >= 0)
            {
                const auto a = spot (l[0]), b = spot (l[1]);
                const float mid = (a.y + b.y) * 0.5f;
                Path p; p.startNewSubPath (a); p.lineTo (a.x, mid); p.lineTo (b.x, mid); p.lineTo (b);
                g.strokePath (p, PathStrokeType (3.0f));
            }
        g.setFont (makeFont (20.0f, true));
        for (int i = 0; i < 4; ++i)
        {
            const auto r = Rectangle<float> (58.0f, 44.0f).withCentre (spot (i));
            g.setColour (w.heard[i] ? theme->pop : theme->tint);
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (theme->dark);
            g.drawText (String (i + 1), r, Justification::centred);
        }
        for (int i = 0; i < 4; ++i)
        {
            const int y = 176 + i * 98;
            g.setColour (theme->card);
            g.fillRoundedRectangle (332.0f, (float) y, 896.0f, 90.0f, 8.0f);
            g.setColour (w.heard[i] ? theme->pop : theme->tint);
            g.fillRoundedRectangle (348.0f, (float) y + 25.0f, 38.0f, 38.0f, 6.0f);
            g.setColour (theme->dark);
            g.setFont (makeFont (18.0f, true));
            g.drawText (String (i + 1), 348, y + 25, 38, 38, Justification::centred);
            g.setColour (theme->ground);
            g.setFont (makeFont (15.0f));
            g.drawFittedText (w.role[i], 396, y + 20, 112, 50, Justification::centredLeft, 2, 0.9f);
        }
    }
};

// ---------------------------------------------------------------- Move
struct MovePage : Page
{
    SolsticeEditor& ed; Chart wobble, bite, note;
    Choice shape, rate; OwnedArray<Ctl> ctls; FlatButton more { "Move something else", &Theme::dark };
    explicit MovePage (SolsticeEditor& e) : ed (e), shape (e, sol::P_LfoShape, On::Light, wobbleIcons()), rate (e, sol::P_LfoRate, On::Light)
    {
        using namespace sol;
        for (auto* c : std::initializer_list<Component*> { &wobble, &bite, &note, &shape, &rate, &more }) addAndMakeVisible (*c);
        shape.setBounds (480, 18, 420, 42);
        wobble.setBounds (28, 70, 872, 226);
        wobble.filled = true; wobble.bars = 4; wobble.points = 900;
        rate.setBounds (28, 306, 872, 44);
        int y = 70;
        for (int p : { P_LfoFm, P_LfoVowel, P_LfoCut }) { add (p, Ctl::Bar, { 946, y, 286, 56 }, p == P_LfoFm ? "Growl" : (p == P_LfoVowel ? "Vowel" : "Filter")); y += 70; }
        more.setBounds (946, 290, 286, 46);
        more.size = 16.0f;
        more.onClick = [this] { ed.showPage (SolsticeEditor::Matrix); };
        bite.on = note.on = On::Light; bite.filled = note.filled = true;
        bite.setBounds (28, 410, 600, 190); note.setBounds (652, 410, 600, 190);
        int x = 32; const char* names[] = { "Length", "Growl", "Pitch", "Vowel" }; int i = 0;
        for (int p : { P_ModDecay, P_ModFm, P_ModPitch, P_ModVowel }) { add (p, Ctl::Side, { x, 618, 144, 66 }, names[i++]); x += 150; }
        x = 656;
        for (int p : { P_Attack, P_Decay, P_Sustain, P_Release }) { add (p, Ctl::Side, { x, 618, 144, 66 }); x += 150; }
    }
    void add (int p, Ctl::Style s, Rectangle<int> r, const String& l = {}) { auto* c = ctls.add (new Ctl (ed, p, s, On::Light, l)); c->setBounds (r); addAndMakeVisible (c); }
    void tick() override
    {
        using namespace sol;
        for (auto* c : ctls) c->refresh();
        shape.refresh(); rate.refresh();
        const float n = cyclesPerBar (ed.now (P_LfoRate));
        wobble.curve = wobbleCurve ((int) ed.now (P_LfoShape), n);
        wobble.dot = jlimit (0.0f, 0.999f, ed.proc.showPhase.load() / n);
        const float len = ed.now (P_ModDecay) * 0.4f, span = jlimit (60.0f, 3000.0f, len * 5.0f);
        bite.curve = [len, span] (float x) { return -0.95f + 1.9f * std::exp (-x * span / len); };
        const float seg[] = { 0.02f + 0.25f * toNorm (P_Attack, ed.now (P_Attack)), 0.04f + 0.25f * toNorm (P_Decay, ed.now (P_Decay)), 0.25f, 0.02f + 0.25f * toNorm (P_Release, ed.now (P_Release)) };
        const float s = ed.now (P_Sustain), a = seg[0], d = a + seg[1], h = d + seg[2], e = h + seg[3];
        note.curve = [=] (float x)
        {
            float y = 0;
            if (x < a) y = x / a; else if (x < d) y = s + (1 - s) * std::exp (-4.0f * (x - a) / (d - a)); else if (x < h) y = s + (1 - s) * 0.018f; else if (x < e) y = s * std::exp (-4.0f * (x - h) / (e - h));
            return -0.95f + 1.9f * y;
        };
        for (auto* c : { &wobble, &bite, &note }) c->repaint();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (theme->tint);
        g.setColour (theme->ground);
        g.fillRoundedRectangle (924.0f, 18.0f, 328.0f, 332.0f, 8.0f);
        g.setColour (theme->dark);
        auto title = [&] (const char* t, const char* s, int x, int y, int w)
        {
            g.setFont (makeFont (26.0f, true)); g.drawText (t, x, y, w, 36, Justification::centredLeft);
            g.setFont (makeFont (16.0f));       g.drawText (s, x + w, y + 3, 330, 36, Justification::centredLeft);
        };
        title ("Wobble", "Repeats in time with your song", 28, 20, 112);
        title ("Bite", "One hit at the start of each note", 28, 368, 66);
        title ("Note volume", "How each note starts, holds and ends", 652, 368, 168);
        g.setFont (makeFont (19.0f, true));
        g.drawText ("Wobble moves", 946, 30, 280, 30, Justification::centredLeft);
    }
};

// ---------------------------------------------------------------- Matrix
static const int usualColumns[] = { sol::P_Fm, sol::P_Feedback, sol::P_Vowel, sol::P_Shift, sol::P_Cutoff, sol::P_Drive, sol::P_Crush, sol::P_Tune, sol::P_Space, sol::P_LfoRate };

MatrixPage::MatrixPage (SolsticeEditor& e) : editor (e), proc (e.proc)
{
    view.setViewedComponent (&grid, false);
    view.setScrollBarsShown (false, true);
    view.setScrollBarThickness (12);
    for (auto* c : std::initializer_list<Component*> { &view, &less, &more, &clear, &add }) addAndMakeVisible (*c);
    less.size = more.size = 24.0f; clear.size = add.size = 16.0f;
    less.setTitle ("Less"); more.setTitle ("More");
    less.onClick = [this] { change (-0.05f); };
    more.onClick = [this] { change (0.05f); };
    clear.onClick = [this] { clearCell(); };
    add.onClick = [this] { addColumn(); };
    rebuildColumns();
}

void MatrixPage::resized()
{
    view.setBounds (28 + NameW, 56, getWidth() - 56 - NameW, HeadH + RowH * SolsticeProcessor::MatrixRows + 16);
    add.setBounds (getWidth() - 28 - 160, 12, 160, 38);
    const int y = getHeight() - 66;
    clear.setBounds (getWidth() - 48 - 90, y + 6, 90, 42);
    more.setBounds (clear.getX() - 66, y + 6, 54, 42);
    less.setBounds (more.getX() - 150, y + 6, 54, 42);
}

void MatrixPage::rebuildColumns()
{
    if (forSound != proc.soundName()) { forSound = proc.soundName(); columns.clear(); }
    std::vector<int> want (columns);
    auto need = [&want] (int p) { if (std::find (want.begin(), want.end(), p) == want.end()) want.push_back (p); };
    if (want.empty())                       // the busiest controls first, in the order of the signal
        for (int p = 0; p < sol::NumParams; ++p)
        {
            bool used = false;
            for (int r = 0; r < SolsticeProcessor::MatrixRows; ++r) used = used || (p != sol::P_Out && std::abs (proc.matrixAmount (r, p)) > 0.004f);
            if (used) need (p);
        }
    for (int p : usualColumns) need (p);
    for (int p : added) need (p);
    for (auto& row_ : proc.movers) for (auto& s : row_) if (s.param.load() >= 0) need (s.param.load());
    for (auto& m : proc.macros) for (auto& s : m.slots) if (s.param.load() >= 0) need (s.param.load());
    if (want == columns) return;
    columns = want;
    grid.setSize ((int) columns.size() * ColW, HeadH + RowH * SolsticeProcessor::MatrixRows);
}

void MatrixPage::tick() { rebuildColumns(); view.getHorizontalScrollBar().setColour (ScrollBar::thumbColourId, theme->line); grid.repaint(); repaint (0, 0, 28 + NameW, getHeight()); repaint (0, getHeight() - 80, getWidth(), 80); }
void MatrixPage::select (int r, int p) { row = r; param = p; tick(); }

void MatrixPage::set (float amount)
{
    if (! proc.setMatrixAmount (row, param, amount)) editor.flash ("This row already moves six controls. Clear one to free it.");
    tick();
}
void MatrixPage::change (float d)
{
    const float v = (float) roundToInt ((proc.matrixAmount (row, param) + d) * 100.0f) / 100.0f;
    set (v);
}

void MatrixPage::showControl (int p)
{
    if (std::find (added.begin(), added.end(), p) == added.end()) added.push_back (p);
    rebuildColumns();
    select (row, p);
    const auto at = std::find (columns.begin(), columns.end(), p);
    view.setViewPosition (jmax (0, (int) (at - columns.begin() + 1) * ColW - view.getWidth()), 0);
}

void MatrixPage::addColumn()
{
    PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    PopupMenu sub; String group;
    auto flush = [&] { if (sub.getNumItems() > 0) menu.addSubMenu (group, sub); sub.clear(); };
    for (int p = 0; p < sol::NumParams; ++p)
    {
        const String its = String (sol::kParams[p].group) == "Filth" ? "Dirt" : (String (sol::kParams[p].group) == "Vocoder" ? "Mouth" : (String (sol::kParams[p].group) == "FM" ? "Voice" : (String (sol::kParams[p].group) == "Voice" ? "Pitch and unison" : sol::kParams[p].group)));
        if (its != group) { flush(); group = its; }
        if (std::find (columns.begin(), columns.end(), p) == columns.end()) sub.addItem (p + 1, plainName (p));
    }
    flush();
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (add), [safe = SafePointer<MatrixPage> (this)] (int c) { if (safe != nullptr && c > 0) safe->showControl (c - 1); });
}

static String moverName (SolsticeProcessor& p, int row)
{
    static const char* const n[] = { "Wobble", "Bite", "Mod wheel", "Velocity" };
    return row < sol::Engine::NumMovers ? String (n[row]) : p.macros[(size_t) (row - sol::Engine::NumMovers)].name + " macro";
}

void MatrixPage::paint (Graphics& g)
{
    g.fillAll (theme->ground);
    g.setColour (theme->dark);
    g.setFont (makeFont (28.0f, true));
    g.drawText ("What moves what", 28, 10, 250, 40, Justification::centredLeft);
    g.setFont (makeFont (16.0f));
    g.drawText ("Drag a square up or down. Solid adds, outlined takes away.", 286, 13, 560, 40, Justification::centredLeft);
    for (int r = 0; r < SolsticeProcessor::MatrixRows; ++r)
    {
        const auto box = Rectangle<int> (28, 56 + HeadH + r * RowH, NameW, RowH).reduced (0, 2).withTrimmedRight (4);
        const bool big = r < sol::Engine::NumMovers;
        g.setColour (r == row ? theme->main : (big ? theme->dark : theme->tint));
        g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (r == row || big ? theme->ground : theme->dark);
        g.setFont (makeFont (15.0f, true));
        g.drawFittedText (moverName (proc, r), box.reduced (12, 0), Justification::centredLeft, 1, 0.8f);
    }
    const int y = getHeight() - 66;
    g.setColour (theme->main);
    g.fillRoundedRectangle (28.0f, (float) y, (float) getWidth() - 56.0f, 54.0f, 8.0f);
    const float v = proc.matrixAmount (row, param);
    const String what (plainName (param)), who = moverName (proc, row);
    g.setColour (theme->ground);
    g.setFont (makeFont (20.0f, true));
    g.drawFittedText (std::abs (v) < 0.005f ? who + " does not move " + what + " yet" : who + (v > 0 ? " turns " : " pulls ") + what + (v > 0 ? " up" : " down"), 48, y, 760, 54, Justification::centredLeft, 1, 0.8f);
    g.setFont (makeFont (23.0f, true));
    g.drawText ((v > 0.004f ? "+" : "") + String (roundToInt (v * 100.0f)) + "%", less.getRight(), y, more.getX() - less.getRight(), 54, Justification::centred);
}

void MatrixPage::Grid::paint (Graphics& g)
{
    for (int c = 0; c < (int) owner.columns.size(); ++c)
    {
        const int p = owner.columns[(size_t) c];
        g.setColour (p == owner.param ? theme->line : theme->dark);
        g.setFont (makeFont (15.0f, true));
        g.drawFittedText (plainName (p), c * ColW + 2, 0, ColW - 4, HeadH - 4, Justification::centredBottom, 2, 0.8f);
        for (int r = 0; r < SolsticeProcessor::MatrixRows; ++r)
        {
            const auto box = Rectangle<int> (c * ColW, HeadH + r * RowH, ColW, RowH).reduced (2).toFloat();
            const float v = owner.proc.matrixAmount (r, p);
            const bool used = std::abs (v) >= 0.005f;
            g.setColour (used && v > 0 ? theme->main.interpolatedWith (theme->tint, 0.45f * (1.0f - jmin (1.0f, v * 1.6f))) : (used ? theme->ground : theme->well));
            g.fillRoundedRectangle (box, 5.0f);
            if (used && v < 0) { g.setColour (theme->main); g.drawRoundedRectangle (box.reduced (1.5f), 4.0f, 3.0f); }
            if (used)
            {
                const bool pale = v > 0 && v < 0.3f;
                g.setColour (v > 0 ? (pale ? theme->dark : theme->ground) : theme->line);
                g.drawText ((v > 0 ? "+" : "") + String (roundToInt (v * 100.0f)), box, Justification::centred);
            }
            if (r == owner.row && p == owner.param) { g.setColour (theme->dark); g.drawRoundedRectangle (box.expanded (0.5f), 5.5f, 3.0f); }
        }
    }
}

void MatrixPage::Grid::mouseDown (const MouseEvent& e)
{
    const int c = e.x / ColW, r = (e.y - HeadH) / RowH;
    if (e.y < HeadH || ! isPositiveAndBelow (c, (int) owner.columns.size()) || ! isPositiveAndBelow (r, SolsticeProcessor::MatrixRows)) return;
    owner.select (r, owner.columns[(size_t) c]);
    start = owner.proc.matrixAmount (owner.row, owner.param);
}
void MatrixPage::Grid::mouseDrag (const MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 3) return;
    owner.set ((float) roundToInt ((start - (float) e.getDistanceFromDragStartY() / 150.0f) * 100.0f) / 100.0f);
}
void MatrixPage::Grid::mouseDoubleClick (const MouseEvent&) { owner.clearCell(); }
bool MatrixPage::Grid::keyPressed (const KeyPress& k)
{
    const int at = (int) (std::find (owner.columns.begin(), owner.columns.end(), owner.param) - owner.columns.begin()), n = (int) owner.columns.size();
    if (k == KeyPress::leftKey)  { owner.select (owner.row, owner.columns[(size_t) jmax (0, at - 1)]); return true; }
    if (k == KeyPress::rightKey) { owner.select (owner.row, owner.columns[(size_t) jmin (n - 1, at + 1)]); return true; }
    if (k == KeyPress::upKey)    { owner.select (jmax (0, owner.row - 1), owner.param); return true; }
    if (k == KeyPress::downKey)  { owner.select (jmin (SolsticeProcessor::MatrixRows - 1, owner.row + 1), owner.param); return true; }
    if (k == KeyPress::deleteKey || k == KeyPress::backspaceKey) { owner.clearCell(); return true; }
    if (k.getTextCharacter() == '+' || k.getTextCharacter() == '=') { owner.change (0.05f); return true; }
    if (k.getTextCharacter() == '-') { owner.change (-0.05f); return true; }
    return false;
}

// ---------------------------------------------------------------- preset browser
static Path heartPath (Rectangle<float> r)
{
    Path p;
    p.startNewSubPath (0.5f, 0.95f);
    p.cubicTo (-0.25f, 0.45f, 0.05f, -0.10f, 0.5f, 0.24f);
    p.cubicTo (0.95f, -0.10f, 1.25f, 0.45f, 0.5f, 0.95f);
    p.closeSubPath();
    p.applyTransform (AffineTransform::scale (r.getWidth(), r.getHeight()).translated (r.getX(), r.getY()));
    return p;
}

namespace { constexpr int catW = 250, infoW = 330, rowH = 38; }

PresetBrowser::PresetBrowser (SolsticeProcessor& p) : proc (p)
{
    settings = SolsticeProcessor::openSettings();
    setOpaque (true);
    setWantsKeyboardFocus (true);
    for (auto* l : { &categoryList, &presetList })
    {
        l->setColour (ListBox::backgroundColourId, Colours::transparentBlack);
        l->setRowHeight (rowH);
        addAndMakeVisible (*l);
    }
    categoryList.setModel (&categoryRows);
    presetList.setModel (&presetRows);
    categoryList.setTitle ("Categories");
    presetList.setTitle ("Presets");
    presetList.getViewport()->setScrollBarThickness (10);
    search.setTitle ("Search presets");
    search.setFont (makeFont (17.0f));
    search.setIndents (12, 10);
    search.onTextChange = [this] { refresh(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) { if (onClose) onClose(); } else { search.clear(); refresh(); } };
    search.onReturnKey = [this] { if (! shown.empty()) { load (shown.front()); presetList.grabKeyboardFocus(); } };
    addAndMakeVisible (search);
    for (int t = 0; t < sol::NumTags; ++t)
    {
        auto* b = tagButtons.add (new FlatButton (sol::kTagNames[t], &Theme::well, &Theme::dark));
        b->setClickingTogglesState (true);
        b->onClick = [this, b, t] { tags = b->getToggleState() ? tags | (1u << t) : tags & ~(1u << t); refresh(); };
        addAndMakeVisible (b);
    }
    for (auto* b : { &like, &bin, &close }) { b->size = 16.0f; addAndMakeVisible (*b); }
    close.onClick = [this] { if (onClose) onClose(); };
    like.onClick = [this] { const int i = proc.currentSound(); if (i >= 0) setFavorite (i, ! isFavorite (i)); };
    bin.onClick = [this]
    {
        if (! sure) { sure = true; bin.setButtonText ("Click again to delete"); return; }
        proc.deleteSound (proc.currentSound());
        refresh();
        if (onLoad) onLoad();
    };
    applyTheme();
    refresh();
}
PresetBrowser::~PresetBrowser() { categoryList.setModel (nullptr); presetList.setModel (nullptr); }

void PresetBrowser::applyTheme()
{
    search.setTextToShowWhenEmpty ("Search names and descriptions", theme->dark.withAlpha (0.65f));
    search.setColour (TextEditor::backgroundColourId, Colours::white);
    search.setColour (TextEditor::textColourId, theme->dark);
    search.setColour (TextEditor::outlineColourId, theme->dark.withAlpha (0.3f));
    search.setColour (TextEditor::focusedOutlineColourId, theme->main);
    search.setColour (TextEditor::highlightColourId, theme->tint);
    search.setColour (TextEditor::highlightedTextColourId, theme->dark);
    search.setColour (CaretComponent::caretColourId, theme->main);
    search.applyColourToAllText (theme->dark);
    presetList.getVerticalScrollBar().setColour (ScrollBar::thumbColourId, theme->dark.withAlpha (0.45f));
}

bool PresetBrowser::isFavorite (int i) const { return isPositiveAndBelow (i, (int) proc.sounds.size()) && favorites.contains (proc.sounds[(size_t) i].name); }

bool PresetBrowser::matches (int i, int inCategory) const
{
    const auto& s = proc.sounds[(size_t) i];
    if (inCategory == Favorites && ! isFavorite (i)) return false;
    if (inCategory == Mine && s.group >= 0) return false;
    if (inCategory >= 0 && s.group != inCategory) return false;
    if ((s.tags & tags) != tags) return false;
    const String hay = s.name + " " + s.hint + " " + s.category;
    for (auto& word : StringArray::fromTokens (search.getText(), " ", ""))
        if (word.isNotEmpty() && ! hay.containsIgnoreCase (word)) return false;
    return true;
}
int PresetBrowser::countIn (int c) const { int n = 0; for (int i = 0; i < (int) proc.sounds.size(); ++i) n += matches (i, c) ? 1 : 0; return n; }

void PresetBrowser::open()
{
    settings->reload();                         // another instance may have changed them
    favorites = StringArray::fromTokens (settings->getValue ("favorites"), "|", "");
    proc.rescanSounds();
    refresh();
}
void PresetBrowser::refresh()
{
    shown.clear();
    for (int i = 0; i < (int) proc.sounds.size(); ++i) if (matches (i, category)) shown.push_back (i);
    categoryList.updateContent();
    presetList.updateContent();
    categoryList.repaint();
    followCurrent();
}
void PresetBrowser::followCurrent()
{
    const ScopedValueSetter<bool> guard (updating, true);
    const int current = proc.currentSound();
    const auto at = std::find (shown.begin(), shown.end(), current);
    if (at != shown.end()) presetList.selectRow ((int) (at - shown.begin())); else presetList.deselectAllRows();
    categoryList.selectRow (category == All ? 0 : (category == Favorites ? 1 : (category == Mine ? 2 : category + 3)));
    like.setButtonText (isFavorite (current) ? "Remove from favorites" : "Add to favorites");
    like.setEnabled (current >= 0);
    sure = false;
    bin.setButtonText ("Delete this sound");
    bin.setVisible (current >= sol::NumPresets);
    repaint();
    presetList.repaint();
}
void PresetBrowser::step (int delta)
{
    const int current = proc.currentSound(), n = (int) shown.size();
    const auto at = std::find (shown.begin(), shown.end(), current);
    if (n == 0)                 load ((jmax (0, current) + delta + (int) proc.sounds.size()) % (int) proc.sounds.size());
    else if (at == shown.end()) load (delta > 0 ? shown.front() : shown.back());
    else                        load (shown[(size_t) (((int) (at - shown.begin()) + delta + n) % n)]);
}
void PresetBrowser::load (int i) { proc.loadSound (i); followCurrent(); if (onLoad) onLoad(); }
void PresetBrowser::setFavorite (int i, bool on)
{
    const String name = proc.sounds[(size_t) i].name;
    if (on) favorites.addIfNotAlreadyThere (name); else favorites.removeString (name);
    settings->reload();
    settings->setValue ("favorites", favorites.joinIntoString ("|"));
    settings->saveIfNeeded();
    refresh();
}
bool PresetBrowser::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; }

void PresetBrowser::resized()
{
    const int x = catW + 24, w = getWidth() - catW - infoW - 48, bw = (w - 7 * 6) / 8;
    categoryList.setBounds (12, 50, catW - 24, getHeight() - 56);
    search.setBounds (x, 18, w, 42);
    for (int t = 0; t < tagButtons.size(); ++t) tagButtons[t]->setBounds (x + t * (bw + 6), 70, bw, 32);
    presetList.setBounds (x, 138, w, getHeight() - 148);
    const int ix = getWidth() - infoW + 26, iw = infoW - 52;
    bin.setBounds (ix, getHeight() - 166, iw, 42);
    like.setBounds (ix, getHeight() - 116, iw, 42);
    close.setBounds (ix, getHeight() - 66, iw, 42);
}

void PresetBrowser::paint (Graphics& g)
{
    g.fillAll (theme->ground);
    g.setColour (theme->dark);
    g.fillRect (0, 0, catW, getHeight());
    g.setColour (theme->ground);
    g.setFont (makeFont (20.0f, true));
    g.drawText ("Library", 24, 12, 180, 32, Justification::centredLeft);
    g.setColour (theme->dark);
    g.setFont (makeFont (15.0f));
    const int n = (int) shown.size();
    const String none = category == Mine && search.isEmpty() && tags == 0 ? "Nothing here yet. Press Save to keep a sound." : "Nothing matches. Clear the search or a tag.";
    g.drawText (n == 0 ? none : (n == 1 ? String ("1 sound") : String (n) + " sounds"), catW + 36, 108, 420, 26, Justification::centredLeft);

    const int x = getWidth() - infoW, ix = x + 26, iw = infoW - 52, i = proc.currentSound();
    g.setColour (theme->main);
    g.fillRect (x, 0, infoW, getHeight());
    g.setColour (theme->ground);
    g.setFont (makeFont (32.0f, true));
    g.drawFittedText (proc.soundName(), ix, 18, iw, 76, Justification::bottomLeft, 2, 0.85f);
    g.setColour (theme->help);
    g.setFont (makeFont (16.0f, true));
    g.drawText (proc.soundCategory(), ix, 98, iw, 24, Justification::centredLeft);
    AttributedString text;
    text.append (i >= 0 ? proc.sounds[(size_t) i].hint : String ("Press Save to keep it."), makeFont (17.0f), theme->ground);
    text.draw (g, Rectangle<int> (ix, 130, iw, 66).toFloat());
    float v[sol::NumParams];
    for (int p = 0; p < sol::NumParams; ++p) v[p] = proc.state.getRawParameterValue (sol::kParams[p].id)->load();
    for (int k = 0; k < 4; ++k)
    {
        const int y = 206 + k * 44;
        g.setColour (theme->ground);
        g.setFont (makeFont (15.0f));
        g.drawText (sol::kMeterNames[k], ix, y, iw, 20, Justification::centredLeft);
        g.setColour (theme->track);
        g.fillRoundedRectangle ((float) ix, (float) y + 23.0f, (float) iw, 9.0f, 4.5f);
        g.setColour (theme->ground);
        g.fillRoundedRectangle ((float) ix, (float) y + 23.0f, jmax (9.0f, (float) iw * sol::presetMeter (v, k)), 9.0f, 4.5f);
    }
    g.setFont (makeFont (16.0f, true));
    g.drawText ("Macros", ix, 394, iw, 24, Justification::centredLeft);
    g.setFont (makeFont (16.0f));
    for (int m = 0; m < sol::NumMacros; ++m)
        g.drawText (proc.macros[(size_t) m].name, ix + (m / 4) * iw / 2, 422 + (m % 4) * 26, iw / 2 - 6, 24, Justification::centredLeft);
}

int PresetBrowser::Rows::getNumRows() { return isCategories ? sol::NumPresetGroups + 3 : (int) owner.shown.size(); }
String PresetBrowser::Rows::getNameForRow (int row)
{
    if (isCategories) { const int c = categoryForRow (row); return c == All ? "All sounds" : (c == Favorites ? "Favorites" : (c == Mine ? "My sounds" : sol::kPresetGroups[jlimit (0, sol::NumPresetGroups - 1, c)].name)); }
    return isPositiveAndBelow (row, (int) owner.shown.size()) ? owner.proc.sounds[(size_t) owner.shown[(size_t) row]].name : String();
}
void PresetBrowser::Rows::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= getNumRows()) return;
    const Rectangle<float> r (0.0f, 1.0f, (float) w, (float) h - 2.0f);
    if (isCategories)
    {
        const int n = owner.countIn (categoryForRow (row));
        if (selected) { g.setColour (theme->tint); g.fillRoundedRectangle (r, 5.0f); }
        g.setColour (selected ? theme->dark : theme->ground.withAlpha (n == 0 ? 0.6f : 1.0f));
        g.setFont (makeFont (16.0f, true));
        g.drawText (getNameForRow (row), 12, 0, w - 56, h, Justification::centredLeft);
        g.setFont (makeFont (14.0f));
        g.drawText (String (n), w - 50, 0, 38, h, Justification::centredRight);
        return;
    }
    const int i = owner.shown[(size_t) row];
    const auto& s = owner.proc.sounds[(size_t) i];
    const auto ink = selected ? theme->ground : theme->dark;
    if (selected) { g.setColour (theme->main); g.fillRoundedRectangle (r, 5.0f); }
    else          { g.setColour (theme->dark.withAlpha (0.12f)); g.fillRect (0, h - 1, w, 1); }
    const auto heart = heartPath ({ 12.0f, (float) h * 0.5f - 7.5f, 16.0f, 15.0f });
    g.setColour (selected ? theme->ground : theme->main);
    if (owner.isFavorite (i)) g.fillPath (heart);
    else { g.setColour (ink.withAlpha (0.55f)); g.strokePath (heart, PathStrokeType (1.4f)); }
    g.setColour (ink);
    g.setFont (makeFont (17.0f, true));
    g.drawText (s.name, 42, 0, w - 220, h, Justification::centredLeft);
    g.setFont (makeFont (14.0f));
    g.drawText (s.category, w - 190, 0, 176, h, Justification::centredRight);
}
void PresetBrowser::Rows::listBoxItemClicked (int row, const MouseEvent& e)
{
    if (isCategories || e.x > 36 || ! isPositiveAndBelow (row, (int) owner.shown.size())) return;
    const int i = owner.shown[(size_t) row];
    owner.setFavorite (i, ! owner.isFavorite (i));
}
void PresetBrowser::Rows::selectedRowsChanged (int row)
{
    if (owner.updating || row < 0) return;
    // a click on the heart only changes the favorite, it doesn't load the sound
    if (! isCategories && ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown() && owner.presetList.getMouseXYRelative().x < 36) { owner.followCurrent(); return; }
    if (isCategories) { owner.category = categoryForRow (row); owner.refresh(); }
    else if (row < (int) owner.shown.size() && owner.shown[(size_t) row] != owner.proc.currentSound()) owner.load (owner.shown[(size_t) row]);
}
void PresetBrowser::Rows::returnKeyPressed (int) { if (owner.onClose) owner.onClose(); }

// ---------------------------------------------------------------- New sound
struct StarterTile : Button
{
    const int kind;
    explicit StarterTile (int k) : Button (sol::kStarters[k].name), kind (k) { setTitle (String (sol::kStarters[k].name) + ". " + sol::kStarters[k].does); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        const bool on = getToggleState();
        g.setColour (on ? theme->ground : theme->soft.interpolatedWith (theme->ground, over ? 0.1f : 0.0f));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        const float tp = MathConstants<float>::twoPi;
        Curve c;
        switch (kind)
        {
            case 0:  c = [tp] (float x) { return std::sin (tp * 2 * x); }; break;
            case 1:  c = [tp] (float x) { return std::sin (tp * 3 * x + 2.4f * std::sin (tp * 6 * x + std::sin (tp * 9 * x))); }; break;
            case 2:  c = [tp] (float x) { return std::sin (tp * 5 * x) * jmin (1.0f, x * 1.8f); }; break;
            case 3:  c = [] (float x) { return std::fmod (x * 5, 1.0f) + std::fmod (x * 5.5f, 1.0f) - 1.0f; }; break;
            case 4:  c = [tp] (float x) { return 0.9f * std::sin (tp * 1.5f * x); }; break;
            case 5:  c = [tp] (float x) { return std::sin (tp * 14 * x) * (0.55f + 0.45f * std::sin (tp * 3 * x)); }; break;
            case 6:  c = [tp] (float x) { return std::sin (tp * 12 * x) * std::exp (-5 * x); }; break;
            default: c = [tp] (float x) { return 0.5f * std::sin (tp * 4 * x) + 0.3f * std::sin (tp * 6 * x) + 0.2f * std::sin (tp * 8 * x); }; break;
        }
        drawCurve (g, Rectangle<float> (22.0f, 20.0f, (float) getWidth() - 44.0f, (float) getHeight() - 92.0f), c, on ? theme->line : theme->tint, 3.0f);
        g.setColour (on ? theme->dark : theme->ground);
        g.setFont (makeFont (22.0f, true));
        g.drawText (sol::kStarters[kind].name, 22, getHeight() - 62, getWidth() - 44, 28, Justification::centredLeft);
        g.setFont (makeFont (15.0f));
        g.drawFittedText (sol::kStarters[kind].does, 22, getHeight() - 35, getWidth() - 44, 22, Justification::centredLeft, 1, 0.8f);
    }
};

StarterPage::StarterPage (SolsticeEditor& e) : editor (e)
{
    setOpaque (true);
    for (int i = 0; i < sol::NumStarters; ++i)
    {
        auto* t = tiles.add (new StarterTile (i));
        t->onClick = [this, i] { kind = i; refresh(); };
        addAndMakeVisible (t);
    }
    for (int q = 0; q < 3; ++q)
        for (int a = 0; a < 3; ++a)
        {
            auto* b = options.add (new FlatButton (sol::kStarterQuestions[q].answers[a], &Theme::track, &Theme::ground, &Theme::ground, &Theme::dark));
            b->size = 16.0f;
            b->onClick = [this, q, a] { answers[q] = a; refresh(); };
            addAndMakeVisible (b);
        }
    for (auto* b : { &back, &go }) { b->size = 18.0f; addAndMakeVisible (*b); }
    back.onClick = [this] { editor.showStarter (false); };
    go.onClick = [this] { build(); };
    refresh();
}
void StarterPage::refresh()
{
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->setToggleState (i == kind, dontSendNotification);
    for (int i = 0; i < options.size(); ++i) { options[i]->setToggleState (kind != 0 && answers[i / 3] == i % 3, dontSendNotification); options[i]->setEnabled (kind != 0); options[i]->setAlpha (kind != 0 ? 1.0f : 0.5f); }
}
void StarterPage::build()
{
    editor.proc.newSound (kind, answers[0], answers[1], answers[2]);
    editor.showStarter (false);
    editor.showPage (SolsticeEditor::Sound);
}
void StarterPage::resized()
{
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->setBounds (48 + (i % 4) * 298, 112 + (i / 4) * 218, 286, 206);
    for (int i = 0; i < options.size(); ++i) options[i]->setBounds (76 + (i / 3) * 330 + (i % 3) * 102, 622, 98, 50);
    back.setBounds (1112, 32, 120, 44);
    go.setBounds (1072, 622, 132, 50);
}
void StarterPage::paint (Graphics& g)
{
    g.fillAll (theme->dark);
    g.setColour (theme->ground);
    g.setFont (makeFont (38.0f, true));
    g.drawText ("Make a new sound", 48, 26, 500, 52, Justification::centredLeft);
    g.setFont (makeFont (18.0f));
    g.drawText ("Pick a starting point, answer three questions, then shape it yourself.", 48, 74, 800, 28, Justification::centredLeft);
    g.setColour (theme->main);
    g.fillRoundedRectangle (48.0f, 560.0f, 1184.0f, 136.0f, 10.0f);
    g.setColour (theme->ground);
    g.setFont (makeFont (18.0f, true));
    for (int q = 0; q < 3; ++q) g.drawText (sol::kStarterQuestions[q].ask, 76 + q * 330, 582, 310, 28, Justification::centredLeft);
}

// ---------------------------------------------------------------- banner
Banner::Banner (SolsticeEditor& e)
{
    for (auto* b : { &ok, &cancel }) { b->size = 16.0f; addAndMakeVisible (*b); }
    name.setFont (makeFont (18.0f));
    name.setIndents (12, 9);
    name.setTitle ("Name for this sound");
    name.setInputRestrictions (40);
    name.onReturnKey = [this] { ok.triggerClick(); };
    name.onEscapeKey = [this] { cancel.triggerClick(); };
    addAndMakeVisible (name);
    cancel.onClick = [&e] { e.askForName (false); };
}
void Banner::paint (Graphics& g)
{
    g.setColour (theme->pop);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    g.setColour (theme->dark);
    g.setFont (makeFont (17.0f, true));
    g.drawFittedText (text, 18, 0, (name.isVisible() ? name.getX() : (ok.isVisible() ? ok.getX() : getWidth())) - 26, getHeight(), Justification::centredLeft, 1, 0.75f);
}
void Banner::resized()
{
    cancel.setBounds (getWidth() - 96, 5, 90, getHeight() - 10);
    ok.setBounds (name.isVisible() ? getWidth() - 192 : getWidth() - 96, 5, 90, getHeight() - 10);
    name.setBounds (190, 4, getWidth() - 392, getHeight() - 8);
}

// ---------------------------------------------------------------- editor
SolsticeEditor::SolsticeEditor (SolsticeProcessor& p) : AudioProcessorEditor (p), proc (p), browser (p), starter (*this)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    for (auto* b : std::initializer_list<Component*> { &nameBar, &prev, &next, &fresh, &save, &colors }) canvas.addAndMakeVisible (*b);
    nameBar.onClick = [this] { showBrowser (! browser.isVisible()); };
    prev.onClick = [this] { browser.step (-1); tick(); };
    next.onClick = [this] { browser.step (1); tick(); };
    fresh.onClick = [this] { showStarter (! starter.isVisible()); };
    save.onClick = [this] { askForName (true); };
    colors.onClick = [this] { chooseTheme(); };
    prev.setTitle ("Previous sound"); next.setTitle ("Next sound");
    browser.onClose = [this] { showBrowser (false); };
    browser.onLoad = [this] { tick(); };
    for (auto* b : { &fresh, &save, &colors }) b->size = 15.0f;

    static const char* const names[] = { "Play", "Sound", "Move", "Matrix" };
    for (int i = 0; i < NumPages; ++i)
    {
        auto* t = tabs.add (new FlatButton (names[i], &Theme::dark, &Theme::tint));
        t->size = 18.0f;
        t->onClick = [this, i] { showBrowser (false); showStarter (false); showPage (i); };
        canvas.addAndMakeVisible (t);
    }
    banner.ok.onClick = [this]
    {
        if (naming)
        {
            const String wanted = banner.name.getText();
            if (proc.saveSound (wanted)) { askForName (false); browser.refresh(); flash ("Saved in My sounds."); }
            else flash ("That name can't be saved. Try another.");
        }
        else setMapping (-1);
    };

    for (int q = 0; q < sol::NumParams; ++q) values[(size_t) q] = sol::fromNorm (q, proc.effectiveNorm (q));
    pages[Play]   = std::make_unique<PlayPage> (*this);
    pages[Sound]  = std::make_unique<SoundPage> (*this);
    pages[Move]   = std::make_unique<MovePage> (*this);
    pages[Matrix] = std::make_unique<MatrixPage> (*this);
    for (auto& q : pages) canvas.addChildComponent (*q);
    canvas.addChildComponent (browser);
    canvas.addChildComponent (starter);
    canvas.addChildComponent (banner);

    setTheme (jlimit (0, NumThemes - 1, SolsticeProcessor::openSettings()->getIntValue ("colors", 0)), false);
    showPage (Play);
    startTimerHz (24);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setResizeLimits (W * 6 / 10, H * 6 / 10, W * 2, H * 2);
    setSize (W * 17 / 20, H * 17 / 20);         // fits a laptop; drag the corner for more
}
SolsticeEditor::~SolsticeEditor() { setLookAndFeel (nullptr); }

void SolsticeEditor::paint (Graphics& g) { g.fillAll (theme->dark); }

void SolsticeEditor::Canvas::paint (Graphics& g)
{
    g.fillAll (theme->dark);
    g.setColour (theme->ground);
    g.setFont (makeFont (30.0f, true));
    g.drawText ("Solstice", 26, 0, 126, Top, Justification::centredLeft);
}

void SolsticeEditor::NameBar::paintButton (Graphics& g, bool over, bool)
{
    g.setColour (getToggleState() ? theme->main : theme->soft.interpolatedWith (theme->ground, over ? 0.1f : 0.0f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    g.setColour (theme->ground);
    for (int i = 0; i < 3; ++i) { g.fillRect (14.0f, 14.0f + 6.5f * (float) i, 3.0f, 3.0f); g.fillRect (20.0f, 14.0f + 6.5f * (float) i, 12.0f, 3.0f); }
    g.setFont (makeFont (18.0f, true));
    g.drawFittedText (name, 44, 0, 160, getHeight(), Justification::centredLeft, 1, 0.75f);
    g.setColour (theme->help);
    g.setFont (makeFont (14.0f));
    g.drawFittedText (category, 206, 0, getWidth() - 220, getHeight(), Justification::centredRight, 1, 0.75f);
}

void SolsticeEditor::resized()
{
    canvas.setBounds (0, 0, W, H);
    canvas.setTransform (AffineTransform::scale ((float) getWidth() / (float) W, (float) getHeight() / (float) H));
    nameBar.setBounds (158, 14, 322, 44);
    prev.setBounds (486, 14, 38, 44);
    next.setBounds (528, 14, 38, 44);
    fresh.setBounds (584, 14, 110, 44);
    save.setBounds (700, 14, 66, 44);
    colors.setBounds (772, 14, 76, 44);
    for (int i = 0; i < NumPages; ++i) tabs[i]->setBounds (870 + i * 98, 14, 94, 44);
    const Rectangle<int> body (0, Top, W, H - Top);
    for (auto& p : pages) p->setBounds (body);
    browser.setBounds (body);
    starter.setBounds (body);
    banner.setBounds (158, 12, 694, 48);
}

void SolsticeEditor::showPage (int p)
{
    page = p;
    for (int i = 0; i < NumPages; ++i) { pages[i]->setVisible (i == p); tabs[i]->setToggleState (i == p, dontSendNotification); }
    tick();
}
void SolsticeEditor::showStage (int s) { showPage (Sound); static_cast<SoundPage*> (pages[Sound].get())->show (s); }

void SolsticeEditor::showBrowser (bool should)
{
    if (should) { starter.setVisible (false); fresh.setToggleState (false, dontSendNotification); setMapping (-1); browser.open(); }
    browser.setVisible (should);
    if (should) browser.toFront (true);
    nameBar.setToggleState (should, dontSendNotification);
}
void SolsticeEditor::showStarter (bool should)
{
    if (should) { showBrowser (false); setMapping (-1); }
    starter.setVisible (should);
    if (should) starter.toFront (true);
}
void SolsticeEditor::askForName (bool should)
{
    naming = should;
    if (should)
    {
        mapping = -1;
        banner.name.setColour (TextEditor::backgroundColourId, Colours::white);
        banner.name.setColour (TextEditor::textColourId, theme->dark);
        banner.name.setColour (TextEditor::outlineColourId, Colours::transparentBlack);
        banner.name.setColour (TextEditor::focusedOutlineColourId, theme->dark);
        banner.name.setColour (TextEditor::highlightColourId, theme->tint);
        banner.name.setColour (TextEditor::highlightedTextColourId, theme->dark);
        banner.name.setColour (CaretComponent::caretColourId, theme->dark);
        banner.name.setText (proc.soundName(), false);
        banner.name.applyColourToAllText (theme->dark);
    }
    updateBanner();
    if (should) { banner.name.grabKeyboardFocus(); banner.name.selectAll(); }
}
void SolsticeEditor::setMapping (int m)
{
    mapping = m;
    if (m >= 0) naming = false;
    flashUntil = 0;
    updateBanner();
    tick();
}
void SolsticeEditor::flash (const String& text) { flashText = text; flashUntil = Time::getMillisecondCounter() + 3000; updateBanner(); }

void SolsticeEditor::updateBanner()
{
    const bool message = Time::getMillisecondCounter() < flashUntil, should = naming || mapping >= 0 || message;
    banner.name.setVisible (naming && ! message);
    banner.cancel.setVisible (naming && ! message);
    banner.ok.setVisible ((naming || mapping >= 0) && ! message);
    banner.ok.setButtonText (naming ? "Save" : "Done");
    banner.text = message ? flashText : (naming ? String ("Name this sound") : (mapping >= 0 ? proc.macros[(size_t) mapping].name + ": drag any control on any page. Double-click unmaps." : String()));
    banner.setVisible (should);
    banner.resized();
    banner.repaint();
    if (should) banner.toFront (false);
}

void SolsticeEditor::chooseTheme()
{
    PopupMenu m;
    m.setLookAndFeel (&look);
    for (int i = 0; i < NumThemes; ++i)
    {
        auto swatch = std::make_unique<DrawableComposite>();
        int n = 0;
        for (auto c : { kThemes[i].dark, kThemes[i].main, kThemes[i].tint, kThemes[i].pop })
        {
            auto* r = new DrawableRectangle();
            r->setRectangle (Rectangle<float> ((float) n++ * 10.0f, 0.0f, 10.0f, 20.0f));
            r->setFill (c);
            swatch->addAndMakeVisible (r);
        }
        m.addItem (i + 1, kThemes[i].name, true, theme == &kThemes[i], std::move (swatch));
    }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (colors), [safe = SafePointer<SolsticeEditor> (this)] (int c) { if (safe != nullptr && c > 0) safe->setTheme (c - 1, true); });
}
void SolsticeEditor::setTheme (int i, bool remember)
{
    theme = &kThemes[i];
    look.refresh();
    browser.applyTheme();
    for (auto* k : macroKnobs) k->refresh();
    if (remember) { auto s = SolsticeProcessor::openSettings(); s->setValue ("colors", i); s->saveIfNeeded(); }
    tick();
    sendLookAndFeelChange();
    repaint();
    canvas.repaint();
}

void SolsticeEditor::tick()
{
    for (int p = 0; p < sol::NumParams; ++p) values[(size_t) p] = sol::fromNorm (p, proc.effectiveNorm (p));
    const String name = proc.soundName(), category = proc.soundCategory();
    if (name != nameBar.name || category != nameBar.category)
    {
        nameBar.name = name; nameBar.category = category;
        nameBar.setTitle ("Sound: " + name + ", " + category + ". Open the browser");
        nameBar.repaint();
        browser.followCurrent();
    }
    for (auto* k : macroKnobs) k->refresh();
    if (flashUntil != 0 && Time::getMillisecondCounter() >= flashUntil) { flashUntil = 0; updateBanner(); }
    if (pages[page] != nullptr && ! browser.isVisible() && ! starter.isVisible()) pages[page]->tick();
}
