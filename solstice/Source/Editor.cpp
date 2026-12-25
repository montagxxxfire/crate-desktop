#include "Editor.h"
using namespace juce;

namespace
{
    const Colour red (0xffcf1f2e), maroon (0xff32070f), pink (0xffffc4bf), bone (0xfffff3ee), black (0xff14040a), gum (0xffe8566a);

    struct Band { Colour ground, ink, accent; int y, h; };
    const Band bands[] = { { red,    bone,   bone, 52,  292 },
                           { pink,   maroon, red,  344, 124 },
                           { bone,   maroon, red,  468, 124 },
                           { maroon, pink,   gum,  592, 124 } };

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
    g.setColour (maroon.withAlpha (down ? 0.3f : (over ? 0.22f : 0.13f)));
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
SolsticeEditor::Control::Control (SolsticeProcessor& p, int param, Colour i, Colour accent, Colour ground) : ink (i)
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
}

void SolsticeEditor::Control::paint (Graphics& g)
{
    g.setColour (ink);
    g.setFont (makeFont (13.0f));
    g.drawFittedText (label, getLocalBounds().removeFromTop (17), Justification::centred, 1, 0.8f);
}

void SolsticeEditor::Control::resized()
{
    const auto r = getLocalBounds().withTrimmedTop (17);
    if (knob != nullptr) knob->setBounds (r);
    if (menu != nullptr) menu->setBounds (r.withSizeKeepingCentre (jmin (getWidth() - 6, 96), 26).translated (0, -8));
}

// ---------------------------------------------------------------- editor
SolsticeEditor::SolsticeEditor (SolsticeProcessor& p) : AudioProcessorEditor (p), proc (p), maw (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (page);
    page.addAndMakeVisible (backdrop);
    page.addAndMakeVisible (maw);

    // one submenu per category; item ids are preset index + 1
    for (int g = 0; g < sol::NumPresetGroups; ++g)
    {
        PopupMenu sub;
        for (int i = 0; i < sol::NumPresets; ++i)
            if (sol::kPresets[i].group == g) sub.addItem (i + 1, sol::kPresets[i].name);
        presets.getRootMenu()->addSubMenu (sol::kPresetGroups[g].name, sub);
    }
    presets.setColour (ComboBox::textColourId, maroon);
    presets.setTitle ("Preset");
    presets.onChange = [this]
    {
        const int i = presets.getSelectedId() - 1;
        if (i >= 0 && i != proc.getCurrentProgram()) proc.applyPreset (i);
        timerCallback();
    };
    prev.onClick = [this] { proc.applyPreset ((proc.getCurrentProgram() + sol::NumPresets - 1) % sol::NumPresets); timerCallback(); };
    next.onClick = [this] { proc.applyPreset ((proc.getCurrentProgram() + 1) % sol::NumPresets); timerCallback(); };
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

    timerCallback();
    startTimerHz (6);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setResizeLimits (W * 2 / 3, H * 2 / 3, W * 2, H * 2);
    setSize (W, H);
}

SolsticeEditor::~SolsticeEditor() { setLookAndFeel (nullptr); }

void SolsticeEditor::place (int param, Rectangle<int> area, int band)
{
    auto* c = controls.add (new Control (proc, param, bands[band].ink, bands[band].accent, bands[band].ground));
    c->setBounds (area);
    page.addAndMakeVisible (c);
}

void SolsticeEditor::timerCallback()
{
    const int i = proc.getCurrentProgram();
    if (presets.getSelectedId() != i + 1) presets.setSelectedId (i + 1, dontSendNotification);
    const auto& preset = sol::kPresets[i];
    hint.setText (String (sol::kPresetGroups[preset.group].name) + ": " + preset.hint, dontSendNotification);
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
    prev.setBounds (196, 10, 32, 32);
    presets.setBounds (234, 10, 220, 32);
    next.setBounds (460, 10, 32, 32);
    hint.setBounds (506, 10, 560, 32);
}
