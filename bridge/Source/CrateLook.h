#pragma once
#include <JuceHeader.h>

// Crate's look: dark violet panels, rounded pills, pink accent.
namespace look
{
    const juce::Colour bg (0xff13111c), deep (0xff0e0c16), panel (0xff1f1c2e), panel2 (0xff26223a), line (0xff2f2a45), line2 (0xff3d3658),
                       ink (0xfff3f0fa), muted (0xffa7a0bf), accent (0xffff5d73), violet (0xff8b7bff), lilac (0xffc9bfff), gold (0xfff5c84b),
                       green (0xff7ddc6a), cyan (0xff3ec7e0), orange (0xffff9f43);

    inline juce::Colour instColour (const juce::String& i)
    {
        if (i == "Drums") return juce::Colour (0xffff5d73);
        if (i == "Percussion") return juce::Colour (0xffff9f43);
        if (i == "Bass") return juce::Colour (0xff8b7bff);
        if (i == "Synth") return juce::Colour (0xff3ec7e0);
        if (i == "Keys") return juce::Colour (0xfff5c84b);
        if (i == "Pads") return juce::Colour (0xff6fa8ff);
        if (i == "Strings") return juce::Colour (0xffe98b5c);
        if (i == "Horns") return juce::Colour (0xfff0b84a);
        if (i == "Vox") return juce::Colour (0xffd58cff);
        if (i == "FX") return juce::Colour (0xffff7ad1);
        if (i == "Foley") return juce::Colour (0xff9bd26a);
        if (i == "All") return juce::Colours::transparentBlack;
        return juce::Colour (0xffb7b0c9);
    }
}

class CrateLook : public juce::LookAndFeel_V4
{
public:
    CrateLook()
    {
        using namespace look;
        setColour (juce::ResizableWindow::backgroundColourId, bg);
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::TextButton::buttonOnColourId, violet.withAlpha (0.42f));
        setColour (juce::TextButton::textColourOffId, ink);
        setColour (juce::TextButton::textColourOnId, ink);
        setColour (juce::ComboBox::backgroundColourId, panel);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::ComboBox::outlineColourId, line2);
        setColour (juce::ComboBox::arrowColourId, muted);
        setColour (juce::PopupMenu::backgroundColourId, panel2);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::headerTextColourId, muted);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, violet.withAlpha (0.45f));
        setColour (juce::PopupMenu::highlightedTextColourId, ink);
        setColour (juce::Slider::thumbColourId, ink);
        setColour (juce::Slider::trackColourId, accent);
        setColour (juce::Slider::backgroundColourId, line);
        setColour (juce::ToggleButton::textColourId, ink);
        setColour (juce::ToggleButton::tickColourId, accent);
        setColour (juce::Label::textColourId, ink);
        setColour (juce::TextEditor::backgroundColourId, panel2);
        setColour (juce::TextEditor::textColourId, ink);
        setColour (juce::TextEditor::outlineColourId, line2);
        setColour (juce::TextEditor::focusedOutlineColourId, accent);
        setColour (juce::ScrollBar::thumbColourId, line2);
        setColour (juce::ListBox::backgroundColourId, bg);
        setColour (juce::TooltipWindow::backgroundColourId, panel2);
        setColour (juce::TooltipWindow::textColourId, ink);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
        if (base.getAlpha() == 0 && ! b.getToggleState())
        {
            if (over) { g.setColour (look::panel); g.fillRoundedRectangle (r, rad); }
            return;
        }
        auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : base;
        if (down) c = c.brighter (0.12f); else if (over) c = c.brighter (0.06f);
        g.setColour (c);
        g.fillRoundedRectangle (r, rad);
        if (! b.getToggleState() && base == look::panel)
        {
            g.setColour (over ? look::line2.brighter (0.25f) : look::line2);
            g.drawRoundedRectangle (r, rad, 1.0f);
        }
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (13.5f, (float) h * 0.48f), juce::Font::bold));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        auto sw = r.removeFromLeft (32.0f).withSizeKeepingCentre (30.0f, 17.0f);
        const bool on = b.getToggleState();
        g.setColour (on ? look::accent : (over ? look::line2.brighter (0.2f) : look::line2));
        g.fillRoundedRectangle (sw, 8.5f);
        g.setColour (look::ink);
        g.fillEllipse (on ? sw.getRight() - 15.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, 13.0f, 13.0f);
        g.setColour (b.isEnabled() ? b.findColour (juce::ToggleButton::textColourId) : look::muted);
        g.setFont (juce::FontOptions (12.5f));
        g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (6.0f).toNearestInt(), juce::Justification::centredLeft, 2);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, const juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        g.setColour (look::line);
        g.fillRoundedRectangle ((float) x, cy - 2.0f, (float) w, 4.0f, 2.0f);
        g.setColour (s.findColour (juce::Slider::trackColourId));
        g.fillRoundedRectangle ((float) x, cy - 2.0f, juce::jmax (0.0f, pos - (float) x), 4.0f, 2.0f);
        g.setColour (look::ink);
        g.fillEllipse (pos - 7.0f, cy - 7.0f, 14.0f, 14.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, rad);
        g.setColour (box.isMouseOver (true) ? look::line2.brighter (0.25f) : look::line2);
        g.drawRoundedRectangle (r, rad, 1.0f);
        juce::Path p;
        const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
        p.startNewSubPath (ax - 4.0f, ay - 2.0f);
        p.lineTo (ax, ay + 2.0f);
        p.lineTo (ax + 4.0f, ay - 2.0f);
        g.setColour (look::muted);
        g.strokePath (p, juce::PathStrokeType (1.6f));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (13.0f)); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
};

// A rounded chip with an optional coloured dot, like Crate's filter chips.
class Chip : public juce::TextButton
{
public:
    explicit Chip (const juce::String& text, juce::Colour d = juce::Colours::transparentBlack) : juce::TextButton (text), dot (d) {}
    juce::Colour dot;
    int idealWidth() const { return getButtonText().length() * 7 + (dot.isTransparent() ? 24 : 38); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool on = getToggleState();
        const juce::Colour c = dot.isTransparent() ? look::lilac : dot;
        g.setColour (on ? c.withAlpha (0.2f) : look::panel);
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (on ? c : (over ? look::line2.brighter (0.3f) : look::line2));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        auto t = getLocalBounds().reduced (11, 0);
        if (! dot.isTransparent())
        {
            g.setColour (dot);
            g.fillEllipse ((float) t.getX(), (float) t.getCentreY() - 4.0f, 8.0f, 8.0f);
            t.removeFromLeft (14);
        }
        g.setColour (on ? look::ink : look::muted);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (getButtonText(), t, juce::Justification::centredLeft, true);
    }
};
