#include "Editor.h"
#include <algorithm>
using namespace juce;

namespace
{
    // orange is Osc A and anything selected, blue is Osc B, yellow is Hit, green is Pattern
    const Colour ground (0xff14160f), panelC (0xff20231a), raised (0xff2e3226), khaki (0xffece8d4), dim (0xffaeac95), ink (0xff14160f),
                 hot (0xffff6a1f), blue (0xff6fd0ff), yellow (0xffffd23f), green (0xff7be0a0);

    Font makeFont (float size, bool bold = false) { return Font (FontOptions (size, bold ? Font::bold : Font::plain)); }

    float value (GunfingerProcessor& p, int i) { return p.state.getRawParameterValue (gun::kParams[i].id)->load(); }
    RangedAudioParameter* param (GunfingerProcessor& p, int i) { return p.state.getParameter (gun::kParams[i].id); }
    void screen (Graphics& g, const Component& c) { g.setColour (ground); g.fillRoundedRectangle (c.getLocalBounds().toFloat(), 5.0f); }
    bool sounding (GunfingerProcessor& p) { return p.showLevel.load() > 0.002f; }
}

// ---------------------------------------------------------------- look
GunfingerLook::GunfingerLook()
{
    setColour (PopupMenu::backgroundColourId, raised);
    setColour (PopupMenu::textColourId, khaki);
    setColour (PopupMenu::highlightedBackgroundColourId, hot);
    setColour (PopupMenu::highlightedTextColourId, ::ink);
}

void GunfingerLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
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
    g.setColour (raised.brighter (0.16f));
    g.fillEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);
    Path hand;
    hand.addRoundedRectangle (-1.7f, -kr + 2.0f, 3.4f, kr * 0.62f, 1.5f);
    g.setColour (ink);
    g.fillPath (hand, AffineTransform::rotation (at).translated (cx, cy));
}

void GunfingerLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c)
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

void GunfingerLook::positionComboBoxText (ComboBox& c, Label& l)
{
    l.setBounds (3, 0, c.getWidth() - 16, c.getHeight());
    l.setFont (getComboBoxFont (c));
    l.setMinimumHorizontalScale (0.7f);
}

Font GunfingerLook::getComboBoxFont (ComboBox& c) { return makeFont (c.getHeight() > 28 ? 17.0f : 13.0f, true); }

void GunfingerLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto ink = b.findColour (TextButton::textColourOffId);
    g.setColour (b.getToggleState() ? hot : ink.withAlpha (down ? 0.3f : (over ? 0.22f : 0.13f)));
    g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 4.0f);
}

// ---------------------------------------------------------------- displays
WaveView::WaveView (GunfingerProcessor& p, int o, Colour c) : proc (p), osc (o), colour (c) { setMouseCursor (MouseCursor::UpDownResizeCursor); }

void WaveView::paint (Graphics& g)
{
    screen (g, *this);
    const int b = osc * gun::OscStride, table = (int) value (proc, gun::P_ATable + b);
    const bool heard = value (proc, gun::P_ALev + b) > 0.001f || (osc == 1 && (int) value (proc, gun::P_FmSrc) == 1);
    const auto* frames = proc.tables().w[table][2];
    const float w = (float) getWidth(), h = (float) getHeight(), slant = w * 0.20f, rise = h * 0.44f, ww = w - slant - 24.0f, amp = h * 0.25f;
    const float pos = sounding (proc) ? proc.showPos[osc].load() : proc.effectiveNorm (gun::P_APos + b);
    auto line = [&] (float at)
    {
        Path p; const float x0 = 12.0f + slant * at, y0 = h * 0.76f - rise * at; constexpr int n = 128;
        for (int i = 0; i <= n; ++i)
        {
            const float y = y0 - amp * gun::Wavetables::read (frames, at, jmin (0.99999f, (float) i / n)), x = x0 + ww * (float) i / n;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        return p;
    };
    const auto tint = heard ? colour : dim;
    for (int f = 15; f >= 0; --f) { const float at = (float) f / 15.0f; g.setColour (tint.withAlpha (0.16f + 0.18f * (1.0f - at))); g.strokePath (line (at), PathStrokeType (1.0f)); }
    g.setColour (tint);
    g.strokePath (line (pos), PathStrokeType (2.6f, PathStrokeType::curved));
}

void WaveView::mouseDown (const MouseEvent&) { auto* p = param (proc, gun::P_APos + osc * gun::OscStride); start = p->getValue(); p->beginChangeGesture(); }
void WaveView::mouseDrag (const MouseEvent& e)
{
    param (proc, gun::P_APos + osc * gun::OscStride)->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / ((float) getHeight() * 1.1f)));
}
void WaveView::mouseUp (const MouseEvent&) { param (proc, gun::P_APos + osc * gun::OscStride)->endChangeGesture(); }

namespace
{
    constexpr float lowHz = 30.0f, highHz = 18000.0f;
    float hzToX (float hz, float w) { return w * std::log (hz / lowHz) / std::log (highHz / lowHz); }
    float xToHz (float x, float w) { return lowHz * std::pow (highHz / lowHz, x / w); }
    const int cutParam[2] = { gun::P_F1Cut, gun::P_F2Cut }, resParam[2] = { gun::P_F1Res, gun::P_F2Res }, typeParam[2] = { gun::P_F1Type, gun::P_F2Type };
}

Point<float> FilterView::dot (int f) const
{
    return { hzToX (value (proc, cutParam[f]), (float) getWidth()), (float) getHeight() * (0.84f - 0.68f * value (proc, resParam[f])) };
}

void FilterView::paint (Graphics& g)
{
    screen (g, *this);
    const float w = (float) getWidth(), h = (float) getHeight();
    g.setColour (khaki.withAlpha (0.09f));
    for (float hz : { 100.0f, 1000.0f, 10000.0f }) g.fillRect (hzToX (hz, w), 0.0f, 1.0f, h);
    if ((int) value (proc, typeParam[0]) == 0 && (int) value (proc, typeParam[1]) == 0)
    {
        g.setColour (dim); g.setFont (makeFont (14.0f)); g.drawText ("Both filters are off", getLocalBounds(), Justification::centred); return;
    }
    for (int f = 1; f >= 0; --f)
    {
        const int type = (int) value (proc, typeParam[f]);
        if (type == 0) continue;
        const float cut = sounding (proc) ? proc.showCut[f].load() : value (proc, cutParam[f]), res = value (proc, resParam[f]);
        Path p;
        for (float x = 0; x <= w; x += 2.0f)
        {
            const float db = 20.0f * std::log10 (gun::filterGain (type, cut, res, xToHz (x, w)) + 1.0e-4f), y = jlimit (2.0f, h + 4.0f, h * (0.36f - db / 46.0f));
            if (x == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (f == 0 ? khaki : dim);
        g.strokePath (p, PathStrokeType (f == 0 ? 2.2f : 1.5f));
    }
    for (int f = 0; f < 2; ++f)
    {
        if ((int) value (proc, typeParam[f]) == 0) continue;
        const auto d = dot (f);
        g.setColour (f == 0 ? khaki : dim); g.fillEllipse (d.x - 8.5f, d.y - 8.5f, 17.0f, 17.0f);
        g.setColour (ink); g.setFont (makeFont (12.0f, true)); g.drawText (String (f + 1), Rectangle<float> (d.x - 9, d.y - 9, 18, 18), Justification::centred);
    }
}

void FilterView::mouseDown (const MouseEvent& e)
{
    held = -1; float best = 1.0e9f;
    for (int f = 0; f < 2; ++f)
        if ((int) value (proc, typeParam[f]) != 0 && dot (f).getDistanceFrom (e.position) < best) { best = dot (f).getDistanceFrom (e.position); held = f; }
    if (held < 0) return;
    param (proc, cutParam[held])->beginChangeGesture(); param (proc, resParam[held])->beginChangeGesture();
    mouseDrag (e);
}
void FilterView::mouseDrag (const MouseEvent& e)
{
    if (held < 0) return;
    auto* c = param (proc, cutParam[held]);
    c->setValueNotifyingHost (c->convertTo0to1 (jlimit (40.0f, 18000.0f, xToHz (e.position.x, (float) getWidth()))));
    param (proc, resParam[held])->setValueNotifyingHost (jlimit (0.0f, 1.0f, (0.84f - e.position.y / (float) getHeight()) / 0.68f));
}
void FilterView::mouseUp (const MouseEvent&) { if (held >= 0) { param (proc, cutParam[held])->endChangeGesture(); param (proc, resParam[held])->endChangeGesture(); } held = -1; }

void HitView::paint (Graphics& g)
{
    screen (g, *this);
    const float w = (float) getWidth() - 20.0f, h = (float) getHeight() - 14.0f, tau = 0.4f * value (proc, gun::P_HitDec), span = 1000.0f;   // a second across, stretched near the start
    Path p; p.startNewSubPath (10.0f, 7.0f + h); p.lineTo (10.0f, 7.0f);
    for (int i = 0; i <= 80; ++i) { const float x = (float) i / 80.0f; p.lineTo (10.0f + w * x, 7.0f + h * (1.0f - std::exp (-x * x * span / tau))); }
    g.setColour (yellow); g.strokePath (p, PathStrokeType (2.2f));
    p.lineTo (10.0f + w, 7.0f + h); p.closeSubPath(); g.setColour (yellow.withAlpha (0.14f)); g.fillPath (p);
    if (const float env = proc.showHit.load(); env > 0.02f)
    {
        const float x = 10.0f + w * std::sqrt (jmin (1.0f, -tau * std::log (env) / span)), y = 7.0f + h * (1.0f - env);
        g.setColour (khaki); g.fillEllipse (x - 4.5f, y - 4.5f, 9.0f, 9.0f);
    }
}
void HitView::mouseDown (const MouseEvent&) { auto* p = param (proc, gun::P_HitDec); start = p->getValue(); p->beginChangeGesture(); }
void HitView::mouseDrag (const MouseEvent& e) { param (proc, gun::P_HitDec)->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (float) e.getDistanceFromDragStartX() / (float) getWidth())); }
void HitView::mouseUp (const MouseEvent&) { param (proc, gun::P_HitDec)->endChangeGesture(); }

void PatternView::paint (Graphics& g)
{
    screen (g, *this);
    const float w = (float) getWidth() - 20.0f, h = (float) getHeight() - 16.0f; const int shape = (int) value (proc, gun::P_PatShape), n = (int) w;
    g.setColour (khaki.withAlpha (0.09f));
    for (int i = 1; i < 8; ++i) g.fillRect (10.0f + w * (float) i / 8.0f, 0.0f, 1.0f, (float) getHeight());
    Path p;
    for (int i = 0; i <= n; ++i) { const float y = 8.0f + h * (1.0f - gun::patternShape (shape, jmin (0.99999f, (float) i / (float) n))); if (i == 0) p.startNewSubPath (10.0f, y); else p.lineTo (10.0f + (float) i, y); }
    g.setColour (green); g.strokePath (p, PathStrokeType (2.2f));
    p.lineTo (10.0f + w, 8.0f + h); p.lineTo (10.0f, 8.0f + h); p.closeSubPath(); g.setColour (green.withAlpha (0.14f)); g.fillPath (p);
    const float ph = proc.showPhase.load();
    if (ph < 1.0f && sounding (proc)) { g.setColour (khaki); g.fillRect (9.0f + w * ph, 3.0f, 2.0f, (float) getHeight() - 6.0f); }
}
void PatternView::mouseUp (const MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown()) return;
    auto* p = param (proc, gun::P_PatShape); const int next = ((int) value (proc, gun::P_PatShape) + (e.mods.isPopupMenu() ? 9 : 1)) % 10;
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) next)); p->endChangeGesture();
}

// ---------------------------------------------------------------- one labelled control
GunfingerEditor::Control::Control (GunfingerEditor& e, GunfingerProcessor& p, int index, Colour i, Colour accent, Colour ground)
    : editor (e), proc (p), param (index), ink (i)
{
    const auto& d = gun::kParams[param];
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

void GunfingerEditor::Control::showModulation()
{
    const int m = editor.getMapping();
    layer.setVisible (m >= 0);
    if (m >= 0) layer.repaint();
    if (knob == nullptr) return;
    const float base = gun::toNorm (param, (float) knob->getValue());
    const float to = m >= 0 ? jlimit (0.0f, 1.0f, base + proc.macroAmount (m, param)) : proc.effectiveNorm (param);
    auto& props = knob->getProperties();
    const bool on = std::abs (to - base) > 0.004f;
    if (on ? (props["moved"].isVoid() || std::abs ((float) props["moved"] - to) > 0.002f) : ! props["moved"].isVoid())
    {
        if (on) props.set ("moved", to); else props.remove ("moved");
        knob->repaint();
    }
}

void GunfingerEditor::Control::MapLayer::paint (Graphics& g)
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

void GunfingerEditor::Control::MapLayer::mouseDown (const MouseEvent&) { start = owner.proc.macroAmount (owner.editor.getMapping(), owner.param); }

void GunfingerEditor::Control::MapLayer::mouseDrag (const MouseEvent& e)
{
    const int move = e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY();
    if (! owner.proc.setMacroAmount (owner.editor.getMapping(), owner.param, start + (float) move / 140.0f))
        owner.editor.flash ("This macro already moves six controls. Double-click one to free it.");
    owner.showModulation();
}

void GunfingerEditor::Control::MapLayer::mouseDoubleClick (const MouseEvent&)
{
    owner.proc.setMacroAmount (owner.editor.getMapping(), owner.param, 0.0f);
    owner.showModulation();
}

void GunfingerEditor::Control::paint (Graphics& g)
{
    g.setColour (ink);
    g.setFont (makeFont (13.0f));
    g.drawFittedText (label, getLocalBounds().removeFromTop (17), Justification::centred, 1, 0.8f);
}

void GunfingerEditor::Control::resized()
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
    g.setColour (over || getToggleState() ? raised.brighter (0.2f) : raised);
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (khaki);
    for (int i = 0; i < 3; ++i)                 // library shelves
    {
        g.fillRect (14.0f, 12.0f + 6.5f * (float) i, 3.0f, 3.0f);
        g.fillRect (20.0f, 12.0f + 6.5f * (float) i, 12.0f, 3.0f);
    }
    g.setFont (makeFont (18.0f, true));
    g.drawText (name, 44, 0, 180, getHeight(), Justification::centredLeft);
    g.setColour (hot);
    g.setFont (makeFont (13.0f));
    g.drawText (category, getWidth() - 160, 0, 126, getHeight(), Justification::centredRight);
    Path arrow;
    const float ax = b.getRight() - 18.0f, ay = b.getCentreY(), d = getToggleState() ? -1.0f : 1.0f;
    arrow.addTriangle (ax - 5.0f, ay - 3.0f * d, ax + 5.0f, ay - 3.0f * d, ax, ay + 4.0f * d);
    g.fillPath (arrow);
}

namespace { constexpr int catW = 226, infoW = 286, rowH = 38; }

PresetBrowser::PresetBrowser (GunfingerProcessor& p) : proc (p)
{
    settings = GunfingerProcessor::openSettings();

    float v[gun::NumParams];
    for (int i = 0; i < gun::NumPresets; ++i) { gun::loadPreset (i, v); presetTag.push_back (gun::presetTags (v)); }

    setOpaque (true);
    setWantsKeyboardFocus (true);
    for (auto* l : { &categoryList, &presetList })
    {
        l->setColour (ListBox::backgroundColourId, Colours::transparentBlack);
        l->setRowHeight (rowH);
        addAndMakeVisible (*l);
    }
    categoryList.setRowHeight (32);
    categoryList.setModel (&categoryRows);
    presetList.setModel (&presetRows);
    categoryList.setTitle ("Categories");
    presetList.setTitle ("Presets");
    presetList.getViewport()->setScrollBarThickness (10);
    presetList.getVerticalScrollBar().setColour (ScrollBar::thumbColourId, dim.withAlpha (0.6f));

    search.setTextToShowWhenEmpty ("Search names and descriptions", dim);
    search.setTitle ("Search presets");
    search.setFont (makeFont (16.0f));
    search.setIndents (12, 9);
    search.setColour (TextEditor::backgroundColourId, ground);
    search.setColour (TextEditor::textColourId, khaki);
    search.setColour (TextEditor::outlineColourId, dim.withAlpha (0.5f));
    search.setColour (TextEditor::focusedOutlineColourId, hot);
    search.setColour (TextEditor::highlightColourId, hot.withAlpha (0.4f));
    search.setColour (CaretComponent::caretColourId, hot);
    search.onTextChange = [this] { refresh(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) { if (onClose) onClose(); } else { search.clear(); refresh(); } };
    search.onReturnKey = [this] { if (! shown.empty()) { load (shown.front()); presetList.grabKeyboardFocus(); } };
    addAndMakeVisible (search);

    for (int t = 0; t < gun::NumTags; ++t)
    {
        auto* b = tagButtons.add (new TextButton (gun::kTagNames[t]));
        b->setClickingTogglesState (true);
        b->setColour (TextButton::textColourOffId, khaki);
        b->setColour (TextButton::textColourOnId, ink);
        b->onClick = [this, b, t] { tags = b->getToggleState() ? tags | (1u << t) : tags & ~(1u << t); refresh(); };
        addAndMakeVisible (b);
    }
    for (auto* b : { &close, &like })
    {
        b->setColour (TextButton::textColourOffId, khaki);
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
    const auto& p = gun::kPresets[i];
    if (inCategory == Favorites ? ! isFavorite (i) : (inCategory != All && p.group != inCategory)) return false;
    if ((presetTag[(size_t) i] & tags) != tags) return false;
    const String hay = String (p.name) + " " + p.hint + " " + gun::kPresetGroups[p.group].name;
    for (auto& word : StringArray::fromTokens (search.getText(), " ", ""))
        if (word.isNotEmpty() && ! hay.containsIgnoreCase (word)) return false;
    return true;
}

int PresetBrowser::countIn (int inCategory) const
{
    int n = 0;
    for (int i = 0; i < gun::NumPresets; ++i) n += matches (i, inCategory) ? 1 : 0;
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
    for (int i = 0; i < gun::NumPresets; ++i) if (matches (i, category)) shown.push_back (i);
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
    if (n == 0)                 load ((current + delta + gun::NumPresets) % gun::NumPresets);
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
    const String name (gun::kPresets[i].name);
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
    categoryList.setBounds (10, 52, catW - 20, jmin (16 * 32, getHeight() - 60));
    search.setBounds (x, 16, w, 38);
    const int bw = (w - 3 * 6) / 4;
    for (int t = 0; t < tagButtons.size(); ++t) tagButtons[t]->setBounds (x + (t % 4) * (bw + 6), 62 + (t / 4) * 33, bw, 28);
    presetList.setBounds (x, 154, w, getHeight() - 166);
    const int ix = getWidth() - infoW + 22, iw = infoW - 44;
    like.setBounds (ix, getHeight() - 100, iw, 36);
    close.setBounds (ix, getHeight() - 56, iw, 36);
}

void PresetBrowser::paint (Graphics& g)
{
    g.fillAll (panelC);
    g.setColour (ground);
    g.fillRect (0, 0, catW, getHeight());
    g.setColour (khaki);
    g.setFont (makeFont (18.0f, true));
    g.drawText ("Library", 22, 14, 180, 30, Justification::centredLeft);
    g.setColour (dim);
    g.setFont (makeFont (14.0f));
    const int n = (int) shown.size();
    g.drawText (n == 0 ? "Nothing matches. Clear the search or a tag." : (n == 1 ? "1 preset" : String (n) + " presets"),
                catW + 32, 128, 400, 24, Justification::centredLeft);

    // details of the loaded preset
    const int x = getWidth() - infoW, ix = x + 22, iw = infoW - 44;
    g.setColour (raised);
    g.fillRect (x, 0, infoW, getHeight());
    const int i = proc.getCurrentProgram();
    const auto& p = gun::kPresets[i];
    float v[gun::NumParams];
    gun::loadPreset (i, v);
    g.setColour (khaki);
    g.setFont (makeFont (30.0f, true));
    g.drawFittedText (p.name, ix, 18, iw, 70, Justification::bottomLeft, 2, 0.9f);
    g.setColour (hot);
    g.setFont (makeFont (15.0f, true));
    g.drawText (gun::kPresetGroups[p.group].name, ix, 92, iw, 22, Justification::centredLeft);
    g.setColour (khaki);
    AttributedString note;
    note.append (p.hint, makeFont (16.0f), khaki);
    note.setLineSpacing (3.0f);
    note.draw (g, Rectangle<int> (ix, 124, iw, 76).toFloat());
    for (int k = 0; k < 4; ++k)
    {
        const int y = 212 + k * 46;
        g.setColour (khaki);
        g.setFont (makeFont (14.0f));
        g.drawText (gun::kMeterNames[k], ix, y, iw, 18, Justification::centredLeft);
        g.setColour (ground);
        g.fillRoundedRectangle ((float) ix, (float) y + 22.0f, (float) iw, 9.0f, 4.5f);
        g.setColour (khaki);
        g.fillRoundedRectangle ((float) ix, (float) y + 22.0f, jmax (9.0f, (float) iw * gun::presetMeter (v, k)), 9.0f, 4.5f);
    }
    int tx = ix, ty = 408;
    g.setFont (makeFont (13.0f, true));
    for (int t = 0; t < gun::NumTags; ++t)
        if (presetTag[(size_t) i] & (1u << t))
        {
            const int w = 20 + (int) GlyphArrangement::getStringWidth (makeFont (13.0f, true), gun::kTagNames[t]);
            if (tx + w > ix + iw) { tx = ix; ty += 32; }
            g.setColour (ground);
            g.fillRoundedRectangle ((float) tx, (float) ty, (float) w, 25.0f, 4.0f);
            g.setColour (hot);
            g.drawText (gun::kTagNames[t], tx, ty, w, 25, Justification::centred);
            tx += w + 6;
        }
}

int PresetBrowser::Rows::getNumRows() { return isCategories ? gun::NumPresetGroups + 2 : (int) owner.shown.size(); }

String PresetBrowser::Rows::getNameForRow (int row)
{
    if (isCategories) { const int c = categoryForRow (row); return c == All ? "All presets" : (c == Favorites ? "Favorites" : gun::kPresetGroups[c].name); }
    return isPositiveAndBelow (row, (int) owner.shown.size()) ? String (gun::kPresets[owner.shown[(size_t) row]].name) : String();
}

void PresetBrowser::Rows::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= getNumRows()) return;
    const Rectangle<float> r (0.0f, 1.0f, (float) w, (float) h - 2.0f);
    if (isCategories)
    {
        const int n = owner.countIn (categoryForRow (row));
        if (selected) { g.setColour (hot); g.fillRoundedRectangle (r, 4.0f); }
        g.setColour ((selected ? ink : khaki).withAlpha (n == 0 && ! selected ? 0.6f : 1.0f));
        g.setFont (makeFont (14.0f, true));
        g.drawText (getNameForRow (row), 10, 0, w - 44, h, Justification::centredLeft);
        g.setFont (makeFont (13.0f));
        g.drawText (String (n), w - 42, 0, 32, h, Justification::centredRight);
        return;
    }
    const int i = owner.shown[(size_t) row];
    const auto fg = selected ? ink : khaki;
    if (selected) { g.setColour (hot); g.fillRoundedRectangle (r, 4.0f); }
    else          { g.setColour (khaki.withAlpha (0.1f)); g.fillRect (0, h - 1, w, 1); }
    const auto heart = heartPath ({ 12.0f, (float) h * 0.5f - 7.5f, 16.0f, 15.0f });
    g.setColour (selected ? ink : hot);
    if (owner.isFavorite (i)) g.fillPath (heart);
    else { g.setColour (fg.withAlpha (0.55f)); g.strokePath (heart, PathStrokeType (1.4f)); }
    g.setColour (fg);
    g.setFont (makeFont (16.0f, true));
    g.drawText (gun::kPresets[i].name, 40, 0, w - 200, h, Justification::centredLeft);
    g.setFont (makeFont (13.0f));
    g.drawText (gun::kPresetGroups[gun::kPresets[i].group].name, w - 170, 0, 156, h, Justification::centredRight);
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
MacroKnob::MacroKnob (GunfingerEditor& e, GunfingerProcessor& p, int i) : editor (e), proc (p), index (i)
{
    knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    knob.setPopupDisplayEnabled (true, false, &editor);
    knob.setColour (Slider::rotarySliderOutlineColourId, khaki);
    knob.setColour (Slider::rotarySliderFillColourId, hot);
    knob.setColour (Slider::backgroundColourId, ground);
    knob.addMouseListener (this, false);
    addAndMakeVisible (knob);
    link = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.state, "macro" + String (i + 1), knob);
    knob.setDoubleClickReturnValue (true, 0.0);

    name.setFont (makeFont (16.0f, true));
    name.setColour (Label::textColourId, khaki);
    name.setColour (Label::textWhenEditingColourId, khaki);
    name.setJustificationType (Justification::centred);
    name.setEditable (false, true, false);
    name.setTooltip ("Double-click to rename");
    name.onTextChange = [this] { proc.macros[(size_t) index].name = name.getText().substring (0, 14); refresh(); };
    addAndMakeVisible (name);

    midi.setFont (makeFont (13.0f));
    midi.setColour (Label::textColourId, dim);
    midi.setJustificationType (Justification::centred);
    midi.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (midi);

    map.setColour (TextButton::textColourOffId, khaki);
    map.onClick = [this] { editor.setMapping (editor.getMapping() == index ? -1 : index); };
    addAndMakeVisible (map);
    refresh();
}

void MacroKnob::resized()
{
    name.setBounds (0, 2, getWidth(), 24);
    knob.setBounds (getWidth() / 2 - 38, 28, 76, 76);
    map.setBounds (getWidth() / 2 - 26, 108, 52, 24);
    midi.setBounds (getWidth() / 2 - 40, 108, 80, 22);
}

void MacroKnob::refresh()
{
    const auto& m = proc.macros[(size_t) index];
    if (! name.isBeingEdited()) name.setText (m.name, dontSendNotification);
    const int cc = m.cc.load();
    midi.setText (proc.learning.load() == index ? "Move it" : (cc >= 0 ? "CC " + String (cc) : String()), dontSendNotification);
    const bool on = editor.getMapping() == index;
    map.setVisible (editor.getTab() != 0);        // the Play tab stays clean
    midi.setVisible (! map.isVisible());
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
GunfingerEditor::GunfingerEditor (GunfingerProcessor& p)
    : AudioProcessorEditor (p), browser (p), proc (p), waveA (p, 0, hot), waveB (p, 1, blue), filters (p), hit (p), pattern (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (page);
    page.addAndMakeVisible (backdrop);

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
        b->setColour (TextButton::textColourOffId, khaki);
        page.addAndMakeVisible (*b);
    }
    page.addAndMakeVisible (presets);
    hint.setFont (makeFont (15.0f));
    hint.setJustificationType (Justification::centred);
    hint.setColour (Label::textColourId, dim);
    page.addAndMakeVisible (hint);

    using namespace gun;
    auto grid = [this] (Rectangle<int> r, int columns, Colour c, std::initializer_list<int> params)
    {
        const int w = r.getWidth() / columns; int n = 0;
        for (int i : params) { place (i, { r.getX() + (n % columns) * w, r.getY() + (n / columns) * 106, w, 100 }, c); ++n; }
    };
    const char* const names[] = { "Play", "Osc A", "Osc B", "Movement", "Filter", "Effects", "Amp" };
    for (int t = 0; t < 7; ++t)
    {
        auto* b = tabs.add (new TextButton (names[t]));
        b->setBounds (16 + t * 136, 62, 132, 36);
        b->setColour (TextButton::textColourOffId, khaki); b->setColour (TextButton::textColourOnId, ink);
        b->onClick = [this, t] { showTab (t); };
        page.addAndMakeVisible (b);
    }
    // ---- one oscillator to a tab: its wave on the left, its controls on the right
    for (int o = 0; o < 2; ++o)
    {
        building = 1 + o; const int b = o * OscStride; const auto c = o == 0 ? hot : blue;
        const Rectangle<int> r (486, 116, 478, 320);
        grid (r, 5, c, { P_ATable + b, P_APos + b, P_AWarp + b, P_AAmt + b, P_ALev + b, P_AOct + b, P_ASemi + b, P_AUni + b, P_ADet + b });
        if (o == 0) { heading ("FM", { 494, 324, 60, 96 }, khaki); grid ({ 582, 324, 382, 100 }, 4, khaki, { P_FmSrc, P_FmRatio, P_Fm, P_Ring }); }
    }
    building = 3;
    heading ("Hit: every note", { 28, 114, 300, 26 }, yellow); hit.setBounds (28, 142, 440, 84);
    grid ({ 20, 236, 456, 100 }, 5, yellow, { P_HitDec, P_HitPos, P_HitFm, P_HitPit, P_HitCut });
    heading ("Tear", { 28, 342, 80, 80 }, khaki); grid ({ 111, 333, 184, 90 }, 2, khaki, { P_Tear, P_TearHz });
    heading ("Pattern: in time with the song", { 512, 114, 300, 26 }, green); pattern.setBounds (512, 142, 440, 84);
    grid ({ 504, 236, 456, 100 }, 6, green, { P_PatPos, P_PatFm, P_PatPit, P_PatCut, P_PatDrive, P_PatAmp });
    grid ({ 504, 346, 456, 80 }, 3, green, { P_PatShape, P_PatRate, P_PatLoop });
    building = 4;
    filters.setBounds (28, 120, W - 56, 164);
    heading ("Filter 1", { 28, 292, 200, 26 }, khaki); grid ({ 20, 318, 390, 100 }, 3, khaki, { P_F1Type, P_F1Cut, P_F1Res });
    heading ("Filter 2", { 478, 292, 200, 26 }, khaki); grid ({ 470, 318, 490, 100 }, 4, khaki, { P_F2Type, P_F2Cut, P_F2Res, P_F2Follow });
    building = 5;
    heading ("Filth", { 28, 116, 200, 26 }, khaki); grid ({ 20, 146, 936, 100 }, 9, khaki, { P_DriveType, P_Drive, P_Bands, P_Body, P_Mangle, P_Squash, P_Disp, P_DispHz, P_Crush });
    heading ("Output", { 634, 274, 200, 26 }, khaki); grid ({ 626, 304, 315, 100 }, 3, khaki, { P_Width, P_Space, P_Out });
    heading ("Weight", { 28, 274, 200, 26 }, khaki); grid ({ 20, 304, 525, 100 }, 6, khaki, { P_Slam, P_Sub, P_SubOct, P_Punch, P_Noise, P_NoiseDec });
    building = 6;
    heading ("Amp", { 28, 156, 200, 26 }, khaki); grid ({ 20, 190, 470, 100 }, 5, khaki, { P_Attack, P_Hold, P_Decay, P_Sustain, P_Release });
    heading ("Voice", { 552, 156, 200, 26 }, khaki); grid ({ 544, 190, 400, 100 }, 4, khaki, { P_Mode, P_Chord, P_Glide, P_AnswerSt });
    building = 0;
    place (P_Answer, { 16, 108, 150, 56 }, khaki);       // on the Play tab: every second hit can answer the first
    for (auto* v : std::initializer_list<Component*> { &waveA, &waveB, &filters, &hit, &pattern }) page.addChildComponent (v);
    controls.getLast()->toFront (false);

    for (int i = 0; i < NumMacros; ++i)
    {
        auto* k = macroKnobs.add (new MacroKnob (*this, proc, i));
        k->setBounds (12 + i * 108, 452, 108, 136);
        page.addAndMakeVisible (k);
    }
    for (auto* b : { &dice, &zero })
    {
        b->setColour (TextButton::textColourOffId, khaki);
        page.addAndMakeVisible (*b);
    }
    dice.setBounds (884, 482, 80, 36);
    zero.setBounds (884, 526, 80, 36);
    dice.setTooltip ("Throw the macros somewhere new");
    zero.setTooltip ("Put every macro back to zero");
    dice.onClick = [this] { proc.rollMacros(); };
    zero.onClick = [this] { proc.resetMacros(); };

    showTab (0);
    page.addChildComponent (browser);          // last, so it covers the controls
    timerCallback();
    startTimerHz (30);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setResizeLimits (W * 2 / 3, H * 2 / 3, W * 2, H * 2);
    setSize (W, H);      // fits a laptop screen; drag the corner for more
}

GunfingerEditor::~GunfingerEditor() { setLookAndFeel (nullptr); }

void GunfingerEditor::place (int index, Rectangle<int> area, Colour accent, const char* label)
{
    auto* c = controls.add (new Control (*this, proc, index, khaki, accent, ground));
    if (label != nullptr) c->label = label;
    c->tab = building;
    c->setBounds (area);
    page.addChildComponent (c);
}

void GunfingerEditor::heading (const char* title, Rectangle<int> r, Colour c) { headings.push_back ({ title, r, c, building }); }

// the Play tab shows Osc B's wave only when you can hear it
void GunfingerEditor::layoutWaves()
{
    const bool both = value (proc, gun::P_BLev) > 0.001f || (int) value (proc, gun::P_FmSrc) == 1;
    const Rectangle<int> r (16, 108, W - 32, 322);
    waveA.setBounds (both ? r.withWidth (r.getWidth() / 2 - 6) : r);
    waveB.setBounds (r.withTrimmedLeft (r.getWidth() / 2 + 6));
    waveA.setVisible (true); waveB.setVisible (both);
}

void GunfingerEditor::showTab (int t)
{
    tab = t;
    if (t == 0) mapping = -1;
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == t, dontSendNotification);
    for (auto* c : controls) c->setVisible (c->tab == t);
    filters.setVisible (t == 4); hit.setVisible (t == 3); pattern.setVisible (t == 3);
    if (t == 0) layoutWaves();
    else { waveA.setVisible (t == 1); waveB.setVisible (t == 2); waveA.setBounds (16, 108, 454, 322); waveB.setBounds (16, 108, 454, 322); }
    backdrop.repaint();
    timerCallback();
}

void GunfingerEditor::timerCallback()
{
    const int i = proc.getCurrentProgram();
    const auto& preset = gun::kPresets[i];
    const String category (gun::kPresetGroups[preset.group].name);
    if (presets.name != preset.name || presets.category != category)
    {
        presets.name = preset.name;
        presets.category = category;
        presets.setTitle ("Preset: " + presets.name + ", " + category + ". Open the browser");
        presets.repaint();
        browser.followCurrent();
    }
    for (auto* k : macroKnobs) k->refresh();
    if (! browser.isVisible())
    {
        for (auto* c : controls) c->showModulation();
        if (tab == 0) layoutWaves();
        for (auto* v : std::initializer_list<Component*> { &waveA, &waveB, &filters, &hit, &pattern }) if (v->isVisible()) v->repaint();
    }
    if (Time::getMillisecondCounter() < flashUntil) return;
    hint.setText (mapping >= 0 ? "Mapping " + proc.macros[(size_t) mapping].name + ": drag any control. Double-click unmaps." : String (preset.hint), dontSendNotification);
}

void GunfingerEditor::setMapping (int m)
{
    if (m >= 0 && tab == 0) showTab (1);       // somewhere with controls to map
    mapping = m;
    flashUntil = 0;
    timerCallback();
}

void GunfingerEditor::flash (const String& message)
{
    hint.setText (message, dontSendNotification);
    flashUntil = Time::getMillisecondCounter() + 3000;
}

void GunfingerEditor::showBrowser (bool shouldShow)
{
    if (shouldShow) { mapping = -1; browser.open(); }
    browser.setVisible (shouldShow);
    if (shouldShow) browser.toFront (true);
    presets.setToggleState (shouldShow, dontSendNotification);
}

void GunfingerEditor::paint (Graphics& g) { g.fillAll (ground); }

void GunfingerEditor::Backdrop::paint (Graphics& g)
{
    g.fillAll (ground);
    g.setColour (panelC);
    if (owner.tab != 0) g.fillRoundedRectangle (16.0f, 108.0f, (float) W - 32.0f, 322.0f, 7.0f);
    g.setColour (hot);
    g.setFont (makeFont (29.0f, true));
    g.drawText ("Gunfinger", 16, 6, 170, 40, Justification::centredLeft);
    g.setFont (makeFont (16.0f, true));
    for (auto& h : owner.headings) if (h.tab == owner.tab) { g.setColour (h.ink); g.drawText (h.text, h.area, Justification::centredLeft); }
}

void GunfingerEditor::resized()
{
    page.setBounds (0, 0, W, H);
    page.setTransform (AffineTransform::scale ((float) getWidth() / (float) W, (float) getHeight() / (float) H));
    backdrop.setBounds (0, 0, W, H);
    presets.setBounds (188, 9, 684, 40);
    prev.setBounds (880, 9, 40, 40);
    next.setBounds (924, 9, 40, 40);
    hint.setBounds (16, 598, W - 32, 30);
    browser.setBounds (0, 56, W, H - 56);
}
