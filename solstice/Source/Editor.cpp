#include "Editor.h"
#include <algorithm>
using namespace juce;

namespace
{
    const Colour red (0xffcf1f2e), maroon (0xff32070f), pink (0xffffc4bf), bone (0xfffff3ee), black (0xff14040a), gum (0xffe8566a);

    struct Band { Colour ground, ink, accent; int y, h; };
    const Band bands[] = { { red,    bone,   bone, 52,  292 },
                           { pink,   maroon, red,  456, 124 },
                           { bone,   maroon, red,  580, 124 },
                           { maroon, pink,   gum,  704, 124 },
                           { black,  bone,   gum,  344, 112 } };   // macros

    Font makeFont (float size, bool bold = false) { return Font (FontOptions (size, bold ? Font::bold : Font::plain)); }
}

// ---------------------------------------------------------------- look
SolsticeLook::SolsticeLook()
{
    setColour (PopupMenu::backgroundColourId, bone);
    setColour (PopupMenu::textColourId, maroon);
    setColour (PopupMenu::highlightedBackgroundColourId, red);
    setColour (PopupMenu::highlightedTextColourId, bone);
}

void SolsticeLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto ink = s.findColour (Slider::rotarySliderOutlineColourId), accent = s.findColour (Slider::rotarySliderFillColourId);
    const float r = (float) jmin (w, h) * 0.5f - 3.0f, cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float at = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;

    Path track, value;
    track.addCentredArc (cx, cy, r, r, 0.0f, a0, a1, true);
    value.addCentredArc (cx, cy, r, r, 0.0f, jmin (from, at), jmax (from, at), true);
    g.setColour (ink.withAlpha (0.22f));
    g.strokePath (track, PathStrokeType (4.0f));
    g.setColour (accent);
    g.strokePath (value, PathStrokeType (4.0f));

    // where the macros have moved it, or how far the macro being mapped would
    const auto& moved = s.getProperties()["moved"];
    if (! moved.isVoid())
    {
        const float to = a0 + (float) moved * (a1 - a0);
        Path arc;
        arc.addCentredArc (cx, cy, r, r, 0.0f, jmin (at, to), jmax (at, to), true);
        g.setColour (accent.withAlpha (0.55f));
        g.strokePath (arc, PathStrokeType (4.0f));
        g.setColour (ink);
        g.fillEllipse (cx + r * std::sin (to) - 4.5f, cy - r * std::cos (to) - 4.5f, 9.0f, 9.0f);
    }

    const float kr = r - 6.0f;
    g.setColour (ink);
    g.fillEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);
    Path hand;
    hand.addRoundedRectangle (-1.7f, -kr + 2.0f, 3.4f, kr * 0.62f, 1.5f);
    g.setColour (s.findColour (Slider::backgroundColourId));
    g.fillPath (hand, AffineTransform::rotation (at).translated (cx, cy));
}

void SolsticeLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c)
{
    const auto ink = c.findColour (ComboBox::textColourId);
    g.setColour (ink.withAlpha (c.isMouseOver (true) ? 0.22f : 0.13f));
    g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
    const float tx = (float) w - 9.0f, ty = (float) h * 0.5f;
    Path tri;
    tri.addTriangle (tx - 3.5f, ty - 2.0f, tx + 3.5f, ty - 2.0f, tx, ty + 3.0f);
    g.setColour (ink);
    g.fillPath (tri);
}

void SolsticeLook::positionComboBoxText (ComboBox& c, Label& l)
{
    l.setBounds (3, 0, c.getWidth() - 16, c.getHeight());
    l.setFont (getComboBoxFont (c));
    l.setMinimumHorizontalScale (0.7f);
}

Font SolsticeLook::getComboBoxFont (ComboBox& c) { return makeFont (c.getHeight() > 28 ? 17.0f : 13.0f, true); }

void SolsticeLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto ink = b.findColour (TextButton::textColourOffId);
    g.setColour (b.getToggleState() ? red : ink.withAlpha (down ? 0.3f : (over ? 0.22f : 0.13f)));
    g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 4.0f);
}

// ---------------------------------------------------------------- mouth
Maw::Maw (SolsticeProcessor& p) : proc (p)
{
    setMouseCursor (MouseCursor::DraggingHandCursor);
    startTimerHz (40);
}

void Maw::timerCallback()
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
    const float cx = area.getCentreX(), cy = area.getCentreY() - 6.0f;
    const float hw = area.getWidth() * 0.46f * (ws[k] + (ws[k + 1] - ws[k]) * t);
    const float hh = (area.getHeight() - 60.0f) * 0.5f * (hs[k] + (hs[k + 1] - hs[k]) * t) * (0.86f + 0.14f * jmin (1.0f, level * 2.0f));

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

    const auto lips = mouth (hw + 24.0f, hh + 22.0f, 0.10f), hole = mouth (hw, hh, 0.02f);
    g.setColour (maroon.withAlpha (0.45f));
    g.fillPath (lips, AffineTransform::translation (0.0f, 9.0f));
    g.setColour (pink);
    g.fillPath (lips);
    g.setColour (gum);
    g.fillPath (mouth (hw + 7.0f, hh + 7.0f, 0.06f));
    g.setColour (black);
    g.fillPath (hole);
    {
        Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (hole);
        g.setColour (red);
        g.fillEllipse (cx - hw * 0.52f, cy + hh * 0.38f, hw * 1.04f, hh * 1.3f);

        const int n = jlimit (8, 32, proc.showBands.load());
        const float tw = hw * 2.0f / (float) n;
        g.setColour (bone);
        for (int b = 0; b < n; ++b)
        {
            const float x = cx - hw + tw * (float) b, u = ((float) b + 0.5f) / (float) n * 2.0f - 1.0f;
            const float edge = hh * 1.02f * std::sqrt (jmax (0.0f, 1.0f - u * u * 0.9f));
            const float len = 7.0f + teeth[(size_t) b] * edge * 0.92f;
            Path tooth;
            tooth.addTriangle (x + 0.8f, cy - edge - 12.0f, x + tw - 0.8f, cy - edge - 12.0f, x + tw * 0.5f, cy - edge + len);
            tooth.addTriangle (x + 0.8f, cy + edge + 12.0f, x + tw - 0.8f, cy + edge + 12.0f, x + tw * 0.5f, cy + edge - len);
            g.fillPath (tooth);
        }
    }

    static const char* const names[] = { "oo", "oh", "ah", "eh", "ee" };
    for (int i = 0; i < 5; ++i)
    {
        const float closeness = jmax (0.0f, 1.0f - std::abs (vowel - (float) i));
        g.setColour (bone.withAlpha (0.6f + 0.4f * closeness));
        g.setFont (makeFont (17.0f + 5.0f * closeness, true));
        g.drawText (names[i], Rectangle<float> (area.getWidth() * (0.1f + 0.2f * (float) i) - 24.0f, area.getBottom() - 28.0f, 48.0f, 26.0f), Justification::centred);
    }
}

void Maw::mouseDown (const MouseEvent& e)
{
    for (auto* id : { "vowel", "fm" }) proc.state.getParameter (id)->beginChangeGesture();
    mouseDrag (e);
}

void Maw::mouseDrag (const MouseEvent& e)
{
    proc.state.getParameter ("vowel")->setValueNotifyingHost (jlimit (0.0f, 1.0f, ((float) e.x / (float) getWidth() - 0.1f) / 0.8f));
    proc.state.getParameter ("fm")->setValueNotifyingHost (jlimit (0.0f, 1.0f, 1.0f - (float) e.y / (float) getHeight()));
}

void Maw::mouseUp (const MouseEvent&)
{
    for (auto* id : { "vowel", "fm" }) proc.state.getParameter (id)->endChangeGesture();
}

// ---------------------------------------------------------------- one labelled control
SolsticeEditor::Control::Control (SolsticeEditor& e, SolsticeProcessor& p, int index, Colour i, Colour accent, Colour ground)
    : editor (e), proc (p), param (index), ink (i)
{
    const auto& d = sol::kParams[param];
    const String title = String (d.group) + " " + String (d.name);
    label = d.name;

    if (d.choices != nullptr)
    {
        menu = std::make_unique<ComboBox>();
        menu->addItemList (StringArray::fromTokens (d.choices, "|", ""), 1);
        menu->setColour (ComboBox::textColourId, ink);
        menu->setTitle (title);
        addAndMakeVisible (*menu);
        menuLink = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.state, d.id, *menu);
    }
    else
    {
        knob = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow);
        knob->setColour (Slider::rotarySliderOutlineColourId, ink);
        knob->setColour (Slider::rotarySliderFillColourId, accent);
        knob->setColour (Slider::backgroundColourId, ground);
        knob->setColour (Slider::textBoxTextColourId, ink);
        knob->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        knob->setTextBoxStyle (Slider::TextBoxBelow, false, 62, 17);
        knob->setTitle (title);
        addAndMakeVisible (*knob);
        knobLink = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.state, d.id, *knob);
        knob->setDoubleClickReturnValue (true, d.def);
    }
    addChildComponent (layer);
}

void SolsticeEditor::Control::showModulation()
{
    const int m = editor.getMapping();
    layer.setVisible (m >= 0);
    if (m >= 0) layer.repaint();
    if (knob == nullptr) return;
    const float base = sol::toNorm (param, (float) knob->getValue());
    const float to = m >= 0 ? jlimit (0.0f, 1.0f, base + proc.macroAmount (m, param)) : proc.effectiveNorm (param);
    auto& props = knob->getProperties();
    const bool on = std::abs (to - base) > 0.004f;
    if (on ? (props["moved"].isVoid() || std::abs ((float) props["moved"] - to) > 0.002f) : ! props["moved"].isVoid())
    {
        if (on) props.set ("moved", to); else props.remove ("moved");
        knob->repaint();
    }
}

void SolsticeEditor::Control::MapLayer::paint (Graphics& g)
{
    const float amount = owner.proc.macroAmount (owner.editor.getMapping(), owner.param);
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (owner.ink.withAlpha (amount != 0.0f ? 0.95f : (isMouseOver() ? 0.5f : 0.22f)));
    g.drawRoundedRectangle (b, 5.0f, amount != 0.0f ? 2.5f : 1.2f);
    if (amount == 0.0f) return;
    const auto tag = getLocalBounds().removeFromBottom (20).withSizeKeepingCentre (52, 18);
    g.fillRoundedRectangle (tag.toFloat(), 4.0f);
    g.setColour (owner.ink.contrasting (1.0f));
    g.setFont (makeFont (13.0f, true));
    g.drawText ((amount > 0 ? "+" : "") + String (roundToInt (amount * 100.0f)) + "%", tag, Justification::centred);
}

void SolsticeEditor::Control::MapLayer::mouseDown (const MouseEvent&) { start = owner.proc.macroAmount (owner.editor.getMapping(), owner.param); }

void SolsticeEditor::Control::MapLayer::mouseDrag (const MouseEvent& e)
{
    const int move = e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY();
    if (! owner.proc.setMacroAmount (owner.editor.getMapping(), owner.param, start + (float) move / 140.0f))
        owner.editor.flash ("This macro already moves six controls. Double-click one to free it.");
    owner.showModulation();
}

void SolsticeEditor::Control::MapLayer::mouseDoubleClick (const MouseEvent&)
{
    owner.proc.setMacroAmount (owner.editor.getMapping(), owner.param, 0.0f);
    owner.showModulation();
}

void SolsticeEditor::Control::paint (Graphics& g)
{
    g.setColour (ink);
    g.setFont (makeFont (13.0f));
    g.drawFittedText (label, getLocalBounds().removeFromTop (17), Justification::centred, 1, 0.8f);
}

void SolsticeEditor::Control::resized()
{
    layer.setBounds (getLocalBounds());
    const auto r = getLocalBounds().withTrimmedTop (17);
    if (knob != nullptr) knob->setBounds (r);
    if (menu != nullptr) menu->setBounds (r.withSizeKeepingCentre (jmin (getWidth() - 6, 96), 26).translated (0, -8));
}

// ---------------------------------------------------------------- preset bar and browser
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

void PresetBar::paintButton (Graphics& g, bool over, bool)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (over || getToggleState() ? red : maroon);
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (bone);
    for (int i = 0; i < 3; ++i)                 // library shelves
    {
        g.fillRect (14.0f, 12.0f + 6.5f * (float) i, 3.0f, 3.0f);
        g.fillRect (20.0f, 12.0f + 6.5f * (float) i, 12.0f, 3.0f);
    }
    g.setFont (makeFont (18.0f, true));
    g.drawText (name, 44, 0, 180, getHeight(), Justification::centredLeft);
    g.setColour (pink);
    g.setFont (makeFont (13.0f));
    g.drawText (category, getWidth() - 160, 0, 126, getHeight(), Justification::centredRight);
    Path arrow;
    const float ax = b.getRight() - 18.0f, ay = b.getCentreY(), d = getToggleState() ? -1.0f : 1.0f;
    arrow.addTriangle (ax - 5.0f, ay - 3.0f * d, ax + 5.0f, ay - 3.0f * d, ax, ay + 4.0f * d);
    g.fillPath (arrow);
}

namespace { constexpr int catW = 226, infoW = 286, rowH = 38; }

PresetBrowser::PresetBrowser (SolsticeProcessor& p) : proc (p)
{
    settings = SolsticeProcessor::openSettings();

    float v[sol::NumParams];
    for (int i = 0; i < sol::NumPresets; ++i) { sol::loadPreset (i, v); presetTag.push_back (sol::presetTags (v)); }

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
    presetList.getVerticalScrollBar().setColour (ScrollBar::thumbColourId, maroon.withAlpha (0.45f));

    search.setTextToShowWhenEmpty ("Search names and descriptions", maroon.withAlpha (0.65f));
    search.setTitle ("Search presets");
    search.setFont (makeFont (16.0f));
    search.setIndents (12, 9);
    search.setColour (TextEditor::backgroundColourId, Colours::white);
    search.setColour (TextEditor::textColourId, maroon);
    search.setColour (TextEditor::outlineColourId, maroon.withAlpha (0.25f));
    search.setColour (TextEditor::focusedOutlineColourId, red);
    search.setColour (TextEditor::highlightColourId, pink);
    search.setColour (CaretComponent::caretColourId, red);
    search.onTextChange = [this] { refresh(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) { if (onClose) onClose(); } else { search.clear(); refresh(); } };
    search.onReturnKey = [this] { if (! shown.empty()) { load (shown.front()); presetList.grabKeyboardFocus(); } };
    addAndMakeVisible (search);

    for (int t = 0; t < sol::NumTags; ++t)
    {
        auto* b = tagButtons.add (new TextButton (sol::kTagNames[t]));
        b->setClickingTogglesState (true);
        b->setColour (TextButton::textColourOffId, maroon);
        b->setColour (TextButton::textColourOnId, bone);
        b->onClick = [this, b, t] { tags = b->getToggleState() ? tags | (1u << t) : tags & ~(1u << t); refresh(); };
        addAndMakeVisible (b);
    }
    for (auto* b : { &close, &like })
    {
        b->setColour (TextButton::textColourOffId, bone);
        addAndMakeVisible (*b);
    }
    close.onClick = [this] { if (onClose) onClose(); };
    like.onClick = [this] { const int i = proc.getCurrentProgram(); setFavorite (i, ! isFavorite (i)); };
    refresh();
}

PresetBrowser::~PresetBrowser()
{
    categoryList.setModel (nullptr);
    presetList.setModel (nullptr);
}

bool PresetBrowser::matches (int i, int inCategory) const
{
    const auto& p = sol::kPresets[i];
    if (inCategory == Favorites ? ! isFavorite (i) : (inCategory != All && p.group != inCategory)) return false;
    if ((presetTag[(size_t) i] & tags) != tags) return false;
    const String hay = String (p.name) + " " + p.hint + " " + sol::kPresetGroups[p.group].name;
    for (auto& word : StringArray::fromTokens (search.getText(), " ", ""))
        if (word.isNotEmpty() && ! hay.containsIgnoreCase (word)) return false;
    return true;
}

int PresetBrowser::countIn (int inCategory) const
{
    int n = 0;
    for (int i = 0; i < sol::NumPresets; ++i) n += matches (i, inCategory) ? 1 : 0;
    return n;
}

void PresetBrowser::open()
{
    settings->reload();                         // another instance may have changed them
    favorites = StringArray::fromTokens (settings->getValue ("favorites"), "|", "");
    refresh();
}

void PresetBrowser::refresh()
{
    shown.clear();
    for (int i = 0; i < sol::NumPresets; ++i) if (matches (i, category)) shown.push_back (i);
    categoryList.updateContent();
    presetList.updateContent();
    categoryList.repaint();
    followCurrent();
}

void PresetBrowser::followCurrent()
{
    const ScopedValueSetter<bool> guard (updating, true);
    const int current = proc.getCurrentProgram();
    const auto at = std::find (shown.begin(), shown.end(), current);
    if (at != shown.end()) presetList.selectRow ((int) (at - shown.begin()));
    else                   presetList.deselectAllRows();
    categoryList.selectRow (category == All ? 0 : (category == Favorites ? 1 : category + 2));
    like.setButtonText (isFavorite (current) ? "Remove from favorites" : "Add to favorites");
    repaint();
    presetList.repaint();
}

void PresetBrowser::step (int delta)
{
    const int current = proc.getCurrentProgram(), n = (int) shown.size();
    const auto at = std::find (shown.begin(), shown.end(), current);
    if (n == 0)                 load ((current + delta + sol::NumPresets) % sol::NumPresets);
    else if (at == shown.end()) load (delta > 0 ? shown.front() : shown.back());
    else                        load (shown[(size_t) (((int) (at - shown.begin()) + delta + n) % n)]);
}

void PresetBrowser::load (int i)
{
    proc.applyPreset (i);
    followCurrent();
    if (onLoad) onLoad();
}

void PresetBrowser::setFavorite (int i, bool on)
{
    const String name (sol::kPresets[i].name);
    if (on) favorites.addIfNotAlreadyThere (name); else favorites.removeString (name);
    settings->reload();
    settings->setValue ("favorites", favorites.joinIntoString ("|"));
    settings->saveIfNeeded();
    refresh();
}

bool PresetBrowser::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    return false;
}

void PresetBrowser::resized()
{
    const int mid = getWidth() - catW - infoW, x = catW + 20, w = mid - 40;
    categoryList.setBounds (10, 52, catW - 20, 16 * rowH);
    search.setBounds (x, 16, w, 38);
    const int bw = (w - 7 * 6) / 8;
    for (int t = 0; t < tagButtons.size(); ++t) tagButtons[t]->setBounds (x + t * (bw + 6), 64, bw, 28);
    presetList.setBounds (x, 126, w, getHeight() - 126 - 12);
    const int ix = getWidth() - infoW + 22, iw = infoW - 44;
    like.setBounds (ix, getHeight() - 100, iw, 36);
    close.setBounds (ix, getHeight() - 56, iw, 36);
}

void PresetBrowser::paint (Graphics& g)
{
    g.fillAll (bone);
    g.setColour (maroon);
    g.fillRect (0, 0, catW, getHeight());
    g.setColour (pink);
    g.setFont (makeFont (18.0f, true));
    g.drawText ("Library", 22, 14, 180, 30, Justification::centredLeft);
    g.setColour (maroon);
    g.setFont (makeFont (14.0f));
    const int n = (int) shown.size();
    g.drawText (n == 0 ? "Nothing matches. Clear the search or a tag." : (n == 1 ? "1 preset" : String (n) + " presets"),
                catW + 32, 98, 400, 24, Justification::centredLeft);

    // details of the loaded preset
    const int x = getWidth() - infoW, ix = x + 22, iw = infoW - 44;
    g.setColour (red);
    g.fillRect (x, 0, infoW, getHeight());
    const int i = proc.getCurrentProgram();
    const auto& p = sol::kPresets[i];
    float v[sol::NumParams];
    sol::loadPreset (i, v);
    g.setColour (bone);
    g.setFont (makeFont (30.0f, true));
    g.drawFittedText (p.name, ix, 18, iw, 70, Justification::bottomLeft, 2, 0.9f);
    g.setColour (pink);
    g.setFont (makeFont (15.0f, true));
    g.drawText (sol::kPresetGroups[p.group].name, ix, 92, iw, 22, Justification::centredLeft);
    g.setColour (bone);
    AttributedString text;
    text.append (p.hint, makeFont (16.0f), bone);
    text.setLineSpacing (3.0f);
    text.draw (g, Rectangle<int> (ix, 124, iw, 76).toFloat());
    for (int k = 0; k < 4; ++k)
    {
        const int y = 212 + k * 46;
        g.setColour (bone);
        g.setFont (makeFont (14.0f));
        g.drawText (sol::kMeterNames[k], ix, y, iw, 18, Justification::centredLeft);
        g.setColour (maroon.withAlpha (0.4f));
        g.fillRoundedRectangle ((float) ix, (float) y + 22.0f, (float) iw, 9.0f, 4.5f);
        g.setColour (bone);
        g.fillRoundedRectangle ((float) ix, (float) y + 22.0f, jmax (9.0f, (float) iw * sol::presetMeter (v, k)), 9.0f, 4.5f);
    }
    int tx = ix, ty = 408;
    g.setFont (makeFont (13.0f, true));
    for (int t = 0; t < sol::NumTags; ++t)
        if (presetTag[(size_t) i] & (1u << t))
        {
            const int w = 20 + (int) GlyphArrangement::getStringWidth (makeFont (13.0f, true), sol::kTagNames[t]);
            if (tx + w > ix + iw) { tx = ix; ty += 32; }
            g.setColour (maroon);
            g.fillRoundedRectangle ((float) tx, (float) ty, (float) w, 25.0f, 4.0f);
            g.setColour (pink);
            g.drawText (sol::kTagNames[t], tx, ty, w, 25, Justification::centred);
            tx += w + 6;
        }
    g.setColour (pink);
    g.setFont (makeFont (15.0f, true));
    g.drawText ("Macros", ix, 500, iw, 22, Justification::centredLeft);
    g.setColour (bone);
    g.setFont (makeFont (15.0f));
    for (int m = 0; m < sol::NumMacros; ++m)
        g.drawText (proc.macros[(size_t) m].name, ix + (m / 4) * iw / 2, 528 + (m % 4) * 25, iw / 2 - 6, 24, Justification::centredLeft);
}

int PresetBrowser::Rows::getNumRows() { return isCategories ? sol::NumPresetGroups + 2 : (int) owner.shown.size(); }

String PresetBrowser::Rows::getNameForRow (int row)
{
    if (isCategories) { const int c = categoryForRow (row); return c == All ? "All presets" : (c == Favorites ? "Favorites" : sol::kPresetGroups[c].name); }
    return isPositiveAndBelow (row, (int) owner.shown.size()) ? String (sol::kPresets[owner.shown[(size_t) row]].name) : String();
}

void PresetBrowser::Rows::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= getNumRows()) return;
    const Rectangle<float> r (0.0f, 1.0f, (float) w, (float) h - 2.0f);
    if (isCategories)
    {
        const int n = owner.countIn (categoryForRow (row));
        if (selected) { g.setColour (pink); g.fillRoundedRectangle (r, 4.0f); }
        g.setColour ((selected ? maroon : pink).withAlpha (n == 0 && ! selected ? 0.6f : 1.0f));
        g.setFont (makeFont (15.0f, true));
        g.drawText (getNameForRow (row), 12, 0, w - 56, h, Justification::centredLeft);
        g.setFont (makeFont (13.0f));
        g.drawText (String (n), w - 50, 0, 38, h, Justification::centredRight);
        return;
    }
    const int i = owner.shown[(size_t) row];
    const auto ink = selected ? bone : maroon;
    if (selected) { g.setColour (red); g.fillRoundedRectangle (r, 4.0f); }
    else          { g.setColour (maroon.withAlpha (0.12f)); g.fillRect (0, h - 1, w, 1); }
    const auto heart = heartPath ({ 12.0f, (float) h * 0.5f - 7.5f, 16.0f, 15.0f });
    g.setColour (selected ? bone : red);
    if (owner.isFavorite (i)) g.fillPath (heart);
    else { g.setColour (ink.withAlpha (0.55f)); g.strokePath (heart, PathStrokeType (1.4f)); }
    g.setColour (ink);
    g.setFont (makeFont (16.0f, true));
    g.drawText (sol::kPresets[i].name, 40, 0, w - 200, h, Justification::centredLeft);
    g.setFont (makeFont (13.0f));
    g.drawText (sol::kPresetGroups[sol::kPresets[i].group].name, w - 170, 0, 156, h, Justification::centredRight);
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
    else if (row < (int) owner.shown.size() && owner.shown[(size_t) row] != owner.proc.getCurrentProgram()) owner.load (owner.shown[(size_t) row]);
}

void PresetBrowser::Rows::returnKeyPressed (int) { if (owner.onClose) owner.onClose(); }

// ---------------------------------------------------------------- macros
MacroKnob::MacroKnob (SolsticeEditor& e, SolsticeProcessor& p, int i) : editor (e), proc (p), index (i)
{
    knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    knob.setPopupDisplayEnabled (true, false, &editor);
    knob.setColour (Slider::rotarySliderOutlineColourId, bone);
    knob.setColour (Slider::rotarySliderFillColourId, gum);
    knob.setColour (Slider::backgroundColourId, black);
    knob.addMouseListener (this, false);
    addAndMakeVisible (knob);
    link = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.state, "macro" + String (i + 1), knob);
    knob.setDoubleClickReturnValue (true, 0.0);

    name.setFont (makeFont (15.0f, true));
    name.setColour (Label::textColourId, bone);
    name.setColour (Label::textWhenEditingColourId, bone);
    name.setJustificationType (Justification::centred);
    name.setEditable (false, true, false);
    name.setTooltip ("Double-click to rename");
    name.onTextChange = [this] { proc.macros[(size_t) index].name = name.getText().substring (0, 14); refresh(); };
    addAndMakeVisible (name);

    midi.setFont (makeFont (13.0f));
    midi.setColour (Label::textColourId, pink);
    midi.setJustificationType (Justification::centredLeft);
    midi.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (midi);

    map.setColour (TextButton::textColourOffId, bone);
    map.onClick = [this] { editor.setMapping (editor.getMapping() == index ? -1 : index); };
    addAndMakeVisible (map);
    refresh();
}

void MacroKnob::resized()
{
    name.setBounds (0, 4, getWidth(), 20);
    knob.setBounds (getWidth() / 2 - 48, 25, 58, 58);
    map.setBounds (getWidth() / 2 + 14, 30, 40, 24);
    midi.setBounds (getWidth() / 2 + 10, 58, 52, 20);
}

void MacroKnob::refresh()
{
    const auto& m = proc.macros[(size_t) index];
    if (! name.isBeingEdited()) name.setText (m.name, dontSendNotification);
    const int cc = m.cc.load();
    midi.setText (proc.learning.load() == index ? "Move it" : (cc >= 0 ? "CC " + String (cc) : String()), dontSendNotification);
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

// ---------------------------------------------------------------- editor
SolsticeEditor::SolsticeEditor (SolsticeProcessor& p) : AudioProcessorEditor (p), browser (p), proc (p), maw (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (page);
    page.addAndMakeVisible (backdrop);
    page.addAndMakeVisible (maw);

    presets.setTooltip ("Browse presets");
    presets.onClick = [this] { showBrowser (! browser.isVisible()); };
    browser.onClose = [this] { showBrowser (false); };
    browser.onLoad  = [this] { timerCallback(); };
    prev.onClick = [this] { browser.step (-1); timerCallback(); };
    next.onClick = [this] { browser.step (1); timerCallback(); };
    prev.setTitle ("Previous preset");
    next.setTitle ("Next preset");
    for (auto* b : { &prev, &next })
    {
        b->setColour (TextButton::textColourOffId, maroon);
        page.addAndMakeVisible (*b);
    }
    page.addAndMakeVisible (presets);
    hint.setFont (makeFont (14.0f));
    hint.setColour (Label::textColourId, maroon);
    page.addAndMakeVisible (hint);

    using namespace sol;
    const int voc[] = { P_VocSource, P_VocMix, P_Vowel, P_Bite, P_Shift, P_Bands, P_Buzz, P_Noise, P_VocAtk, P_VocRel };
    headings.push_back ({ "Vocoder", { 572, 64, 300, 24 }, bone });
    for (int i = 0; i < 10; ++i) place (voc[i], { 562 + (i % 5) * 100, 96 + (i / 5) * 118, 100, 108 }, 0);

    struct Group { const char* title; std::vector<int> params; };
    auto row = [this] (int band, const std::vector<Group>& groups)
    {
        int cells = 0;
        for (auto& g : groups) cells += (int) g.params.size();
        const int gap = 16, w = (W - 32 - gap * ((int) groups.size() - 1)) / cells;
        int x = 16;
        for (auto& g : groups)
        {
            headings.push_back ({ g.title, { x + 6, bands[band].y + 7, 200, 22 }, bands[band].ink });
            for (int param : g.params) { place (param, { x, bands[band].y + 29, w, 90 }, band); x += w; }
            x += gap;
        }
    };
    row (1, { { "Wobble", { P_LfoRate, P_LfoShape, P_LfoFm, P_LfoVowel, P_LfoCut } },
              { "Bite",   { P_ModDecay, P_ModFm, P_ModPitch, P_ModVowel } },
              { "Filter", { P_FiltType, P_Cutoff, P_Reso } },
              { "Amp",    { P_Attack, P_Decay, P_Sustain, P_Release } } });
    row (2, { { "FM",         { P_Algo, P_Fm, P_Feedback } },
              { "Operator 1", { P_R1, P_L1, P_W1 } }, { "Operator 2", { P_R2, P_L2, P_W2 } },
              { "Operator 3", { P_R3, P_L3, P_W3 } }, { "Operator 4", { P_R4, P_L4, P_W4 } } });
    row (3, { { "Voice",  { P_Mode, P_Octave, P_Glide, P_Unison, P_Detune } },
              { "Filth",  { P_DriveType, P_Drive, P_Crush, P_Squash } },
              { "Output", { P_Sub, P_SubOct, P_Width, P_Space, P_Out } } });

    for (int i = 0; i < NumMacros; ++i)
    {
        auto* k = macroKnobs.add (new MacroKnob (*this, proc, i));
        k->setBounds (12 + i * 122, bands[4].y + 8, 122, 96);
        page.addAndMakeVisible (k);
    }
    for (auto* b : { &dice, &zero })
    {
        b->setColour (TextButton::textColourOffId, bone);
        page.addAndMakeVisible (*b);
    }
    dice.setBounds (994, bands[4].y + 20, 70, 32);
    zero.setBounds (994, bands[4].y + 60, 70, 32);
    dice.setTooltip ("Throw the macros somewhere new");
    zero.setTooltip ("Put every macro back to zero");
    dice.onClick = [this] { proc.rollMacros(); };
    zero.onClick = [this] { proc.resetMacros(); };

    page.addChildComponent (browser);          // last, so it covers the controls
    timerCallback();
    startTimerHz (24);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setResizeLimits (W * 2 / 3, H * 2 / 3, W * 2, H * 2);
    setSize (W * 9 / 10, H * 9 / 10);      // fits a laptop screen; drag the corner for more
}

SolsticeEditor::~SolsticeEditor() { setLookAndFeel (nullptr); }

void SolsticeEditor::place (int param, Rectangle<int> area, int band)
{
    auto* c = controls.add (new Control (*this, proc, param, bands[band].ink, bands[band].accent, bands[band].ground));
    c->setBounds (area);
    page.addAndMakeVisible (c);
}

void SolsticeEditor::timerCallback()
{
    const int i = proc.getCurrentProgram();
    const auto& preset = sol::kPresets[i];
    const String category (sol::kPresetGroups[preset.group].name);
    if (presets.name != preset.name || presets.category != category)
    {
        presets.name = preset.name;
        presets.category = category;
        presets.setTitle ("Preset: " + presets.name + ", " + category + ". Open the browser");
        presets.repaint();
        browser.followCurrent();
    }
    for (auto* k : macroKnobs) k->refresh();
    if (! browser.isVisible()) for (auto* c : controls) c->showModulation();
    if (Time::getMillisecondCounter() < flashUntil) return;
    hint.setText (mapping >= 0 ? "Mapping " + proc.macros[(size_t) mapping].name + ": drag any control. Double-click unmaps." : String (preset.hint), dontSendNotification);
}

void SolsticeEditor::setMapping (int m)
{
    mapping = m;
    flashUntil = 0;
    timerCallback();
}

void SolsticeEditor::flash (const String& text)
{
    hint.setText (text, dontSendNotification);
    flashUntil = Time::getMillisecondCounter() + 3000;
}

void SolsticeEditor::showBrowser (bool shouldShow)
{
    if (shouldShow) { mapping = -1; browser.open(); }
    browser.setVisible (shouldShow);
    if (shouldShow) browser.toFront (true);
    presets.setToggleState (shouldShow, dontSendNotification);
}

void SolsticeEditor::paint (Graphics& g) { g.fillAll (maroon); }

void SolsticeEditor::Backdrop::paint (Graphics& g)
{
    g.fillAll (bone);
    for (auto& b : bands) { g.setColour (b.ground); g.fillRect (0, b.y, W, b.h); }
    g.setColour (red);
    g.setFont (makeFont (32.0f, true));
    g.drawText ("Solstice", 20, 6, 170, 40, Justification::centredLeft);
    g.setFont (makeFont (18.0f, true));
    for (auto& h : owner.headings) { g.setColour (h.ink); g.drawText (h.text, h.area, Justification::centredLeft); }
}

void SolsticeEditor::resized()
{
    page.setBounds (0, 0, W, H);
    page.setTransform (AffineTransform::scale ((float) getWidth() / (float) W, (float) getHeight() / (float) H));
    backdrop.setBounds (0, 0, W, H);
    maw.setBounds (16, 60, 530, 276);
    presets.setBounds (186, 6, 360, 40);
    prev.setBounds (552, 6, 36, 40);
    next.setBounds (592, 6, 36, 40);
    hint.setBounds (638, 6, 430, 40);
    browser.setBounds (0, 52, W, H - 52);
}
