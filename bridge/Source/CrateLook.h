#pragma once
#include <JuceHeader.h>
#include "InterFont.h"

// Crate's look: dark violet panels, rounded pills, pink accent.
namespace look
{
    // Inter, the same letters as Crate
    inline juce::Typeface::Ptr inter (bool bold)
    {
        static auto* faces = new juce::Typeface::Ptr[2];      // never freed: freeing fonts while the DAW quits, after JUCE has gone, crashed Live
        auto& f = faces[bold ? 1 : 0];
        if (f == nullptr)
        {
            juce::String s; for (auto* const* p = bold ? interfont::bold : interfont::regular; *p != nullptr; ++p) s << *p;
            juce::MemoryOutputStream m; juce::Base64::convertFromBase64 (m, s);
            f = juce::Typeface::createSystemTypefaceFor (m.getData(), m.getDataSize());
        }
        return f;
    }
    inline juce::FontOptions font (float h, int style = juce::Font::plain) { auto t = inter ((style & juce::Font::bold) != 0); return t != nullptr ? juce::FontOptions (t).withHeight (h * 1.04f) : juce::FontOptions (h, style); }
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
        const float rad = juce::jmin (8.0f, r.getHeight() * 0.5f);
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
        return juce::Font (look::font (juce::jmin (13.5f, (float) h * 0.48f), juce::Font::bold));
    }

    juce::Font getLabelFont (juce::Label& l) override { const auto f = l.getFont(); return juce::Font (look::font (f.getHeight(), f.isBold() ? juce::Font::bold : juce::Font::plain)); }
    juce::Font getPopupMenuFont() override { return juce::Font (look::font (13.5f)); }
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> area) override
    {
        const auto tl = tipLayout (t); const int w = (int) tl.getWidth() + 20, h = (int) tl.getHeight() + 14;
        return juce::Rectangle<int> (p.x > area.getCentreX() ? p.x - (w + 12) : p.x + 18, p.y > area.getCentreY() ? p.y - (h + 6) : p.y + 6, w, h).constrainedWithin (area);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override
    {
        const juce::Rectangle<float> r (0, 0, (float) w, (float) h); g.setColour (look::panel2); g.fillRect (r); g.setColour (look::line2); g.drawRect (r, 1.0f);
        tipLayout (t).draw (g, r.reduced (10, 7));
    }
    static juce::TextLayout tipLayout (const juce::String& t) { juce::AttributedString s; s.append (t, juce::Font (look::font (12.5f)), look::ink); juce::TextLayout l; l.createLayout (s, 330.0f); return l; }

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
        g.setFont (look::font (12.5f));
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

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float d = (float) juce::jmin (w, h) - 4.0f, cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f, r = d * 0.5f, a = a0 + pos * (a1 - a0); const bool on = s.isEnabled();
        auto arc = [&] (float from, float to, juce::Colour c) { juce::Path p; p.addCentredArc (cx, cy, r - 1.5f, r - 1.5f, 0.0f, from, to, true); g.setColour (c); g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
        arc (a0, a1, look::line2); if (pos > 0.002f) arc (a0, a, s.findColour (juce::Slider::trackColourId).withMultipliedAlpha (on ? 1.0f : 0.4f));
        const float k = r - 5.5f; g.setGradientFill (juce::ColourGradient (look::panel2.brighter (s.isMouseOverOrDragging() ? 0.22f : 0.1f), cx, cy - k, look::panel, cx, cy + k, false)); g.fillEllipse (cx - k, cy - k, k * 2, k * 2); g.setColour (look::line2); g.drawEllipse (cx - k, cy - k, k * 2, k * 2, 1.0f);
        juce::Path n; n.addRoundedRectangle (-1.2f, -k + 1.5f, 2.4f, k * 0.5f, 1.2f); g.setColour (look::ink); g.fillPath (n, juce::AffineTransform::rotation (a).translated (cx, cy));
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        const float rad = juce::jmin (8.0f, r.getHeight() * 0.5f);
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

    juce::Font getComboBoxFont (juce::ComboBox& b) override { return juce::Font (look::font (b.getHeight() < 28 ? 12.0f : 13.0f)); }
    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& t) override { g.setColour (t.findColour (juce::TextEditor::backgroundColourId)); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 8.0f); }
    void drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t) override { g.setColour (t.findColour (t.hasKeyboardFocus (true) ? juce::TextEditor::focusedOutlineColourId : juce::TextEditor::outlineColourId)); g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 8.0f, 1.0f); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
};

// an on/off switch drawn as a small button that lights up, like the ones in Crate's top bar
class Pill : public juce::ToggleButton
{
public:
    explicit Pill (const juce::String& t) : juce::ToggleButton (t) {}
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); const bool on = getToggleState();
        g.setColour (on ? look::violet.withAlpha (over ? 0.62f : 0.5f) : over ? look::panel2 : look::panel); g.fillRoundedRectangle (r, 8.0f);
        g.setColour (on ? look::violet.withAlpha (0.8f) : look::line2); g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (on ? look::ink : look::muted); g.setFont (look::font (12.5f, juce::Font::bold)); g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
    }
};

// A rounded chip with an optional coloured dot, like Crate's filter chips. "flat" ones have no outline until they're on, and a quiet count.
class Chip : public juce::TextButton
{
public:
    explicit Chip (const juce::String& text, juce::Colour d = juce::Colours::transparentBlack) : juce::TextButton (text), dot (d) {}
    juce::Colour dot;
    static inline bool flat = true;
    bool soft = false; bool isFlat() const { return flat && soft; }   // the browser's filters; chips in the tools keep their outline
    bool wide = false;   // in a column: the count sits on the right
    static float width (const juce::String& t, float h, bool b) { return juce::GlyphArrangement::getStringWidth (juce::Font (look::font (h, b ? juce::Font::bold : juce::Font::plain)), t); }
    juce::String label() const { const int k = getButtonText().lastIndexOf ("  "); return k > 0 ? getButtonText().substring (0, k) : getButtonText(); }
    juce::String count() const { const int k = getButtonText().lastIndexOf ("  "); return k > 0 ? getButtonText().substring (k + 2) : juce::String(); }
    int idealWidth() const
    {
        if (! isFlat()) return juce::roundToInt (width (getButtonText(), 12.5f, true)) + (dot.isTransparent() ? 26 : 40);
        const auto c = count(); return juce::roundToInt (width (label(), 12.5f, true) + (c.isEmpty() ? 0.0f : width (c, 11.0f, false) + 8)) + (dot.isTransparent() ? 22 : 35);
    }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool on = getToggleState();
        const juce::Colour c = dot.isTransparent() ? look::lilac : dot;
        const float rad = isFlat() ? 6.0f : r.getHeight() * 0.5f;
        if (! isFlat() || on || over) { g.setColour (on ? c.withAlpha (0.2f) : look::panel); g.fillRoundedRectangle (r, rad); }
        if (! isFlat() || on) { g.setColour (on ? c.withAlpha (isFlat() ? 0.75f : 1.0f) : (over ? look::line2.brighter (0.3f) : look::line2)); g.drawRoundedRectangle (r, rad, 1.0f); }
        auto t = getLocalBounds().reduced (isFlat() ? 9 : 11, 0);
        if (! dot.isTransparent())
        {
            g.setColour (dot);
            if (isFlat()) g.fillRoundedRectangle ((float) t.getX(), (float) t.getCentreY() - 3.5f, 7.0f, 7.0f, 2.0f); else g.fillEllipse ((float) t.getX(), (float) t.getCentreY() - 4.0f, 8.0f, 8.0f);
            t.removeFromLeft (isFlat() ? 13 : 14);
        }
        g.setColour (on ? look::ink : isFlat() && over ? look::ink : look::muted);
        g.setFont (look::font (12.5f, juce::Font::bold));
        if (! isFlat()) { g.drawText (getButtonText(), t, juce::Justification::centredLeft, true); return; }
        const auto n = count(); const int nw = n.isEmpty() ? 0 : juce::roundToInt (width (n, 11.0f, false)) + 5, lw = juce::roundToInt (width (label(), 12.5f, true)) + 2;
        g.drawText (label(), t.withTrimmedRight (wide ? nw + 4 : 0), juce::Justification::centredLeft, true);
        g.setColour (look::muted.withAlpha (0.6f)); g.setFont (look::font (11.0f)); g.drawText (n, wide ? t.removeFromRight (nw) : t.withTrimmedLeft (lw + 3), wide ? juce::Justification::centredRight : juce::Justification::centredLeft, false);
    }
};

// Chips on one line that slides sideways, or in a column that scrolls
class ChipLane : public juce::Component
{
public:
    juce::String title; bool column = false;
    void take (juce::OwnedArray<Chip>& chips, bool asColumn, const juce::String& name)
    {
        title = name; column = asColumn; items.clearQuick(); juce::Component* on = nullptr;
        for (auto* c : chips) { if (c->getParentComponent() != &box) box.addAndMakeVisible (c); c->setVisible (true); c->wide = asColumn; c->soft = true; items.add (c); if (c->getToggleState()) on = c; }
        if (box.getParentComponent() == nullptr) { addAndMakeVisible (box); box.addMouseListener (this, true); }
        layout();
        if (on != nullptr) { if (column) { if (on->getY() + off < 0 || on->getBottom() + off > box.getHeight()) off = -on->getY() + 20; } else if (on->getX() + off < 0 || on->getRight() + off > box.getWidth() - 30) off = -on->getX() + 40; layout(); }
        repaint();
    }
    void resized() override { layout(); }
    void layout()
    {
        items.removeIf ([] (const juce::Component::SafePointer<Chip>& c) { return c == nullptr; });
        auto r = getLocalBounds(); if (column) r = r.withTrimmedTop (18).reduced (4, 2); else r.removeFromLeft (title.isEmpty() ? 0 : 44); box.setBounds (r);
        len = 0; for (auto& c : items) len += column ? 22 : c->idealWidth() + 1; off = juce::jlimit (juce::jmin (0, (column ? r.getHeight() : r.getWidth()) - len), 0, off);
        int p = off; for (auto& c : items) { if (column) { c->setBounds (0, p, r.getWidth() - (len > r.getHeight() ? 5 : 0), 22); p += 22; } else { const int w = c->idealWidth(); c->setBounds (p, 0, w, r.getHeight()); p += w + 1; } }
    }
    void paint (juce::Graphics& g) override { if (title.isEmpty()) return; g.setColour (look::muted); g.setFont (look::font (column ? 10.0f : 11.5f, column ? juce::Font::bold : juce::Font::plain)); g.drawText (column ? title.toUpperCase() : title, column ? juce::Rectangle<int> (12, 3, getWidth() - 14, 15) : juce::Rectangle<int> (2, 0, 42, getHeight()), juce::Justification::centredLeft); }
    void paintOverChildren (juce::Graphics& g) override
    {
        auto b = box.getBounds().toFloat();
        if (column) { if (len > box.getHeight()) { const float h = b.getHeight(), t = h * h / (float) len; g.setColour (look::line2); g.fillRoundedRectangle ((float) getWidth() - 5, b.getY() + (h - t) * (float) -off / (float) (len - box.getHeight()), 3, t, 1.5f); } return; }
        auto fade = [&] (float x0, float x1) { g.setGradientFill (juce::ColourGradient (look::bg, x0, 0, look::bg.withAlpha (0.0f), x1, 0, false)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x0, x1), 0, juce::jmax (x0, x1), (float) getHeight())); };
        if (off < 0) fade (b.getX(), b.getX() + 30); if (off + len > box.getWidth() + 1) fade (b.getRight(), b.getRight() - 44);
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; const int was = off; off += juce::roundToInt (d * 260); layout(); if (off != was) repaint(); }
private:
    juce::Component box; juce::Array<juce::Component::SafePointer<Chip>> items; int off = 0, len = 0;
};
