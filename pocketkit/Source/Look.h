// PocketKit - the look: Crate's colours and type, plus knobs and small icons.
#pragma once
#include <JuceHeader.h>
#include "CrateLook.h"
#include "DrumEngine.h"
#include "SoundTypes.h"

namespace pkit
{
inline juce::Colour padColour (int v)
{
    static const juce::uint32 c[8] = { 0xffff5a4e, 0xffffa03a, 0xfff5c842, 0xff7ddc6a, 0xff3ed6b5, 0xff46a8ff, 0xff9b7bff, 0xffea6fcf };
    return juce::Colour (c[v & 7]);
}
inline juce::Colour soundColour (int type) { return juce::Colour (typeColour (type)); }
inline juce::Font font (float size, bool bold = false) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }

class KitLook : public CrateLook
{
public:
    KitLook()
    {
        regular = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
        semi = juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
        title = juce::Typeface::createSystemTypefaceFor (BinaryData::SoraBold_ttf, BinaryData::SoraBold_ttfSize);
        setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        juce::LookAndFeel::setDefaultLookAndFeel (this);
    }
    ~KitLook() override { juce::LookAndFeel::setDefaultLookAndFeel (nullptr); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName()) return f.isBold() ? semi : regular;
        return CrateLook::getTypefaceForFont (f);
    }
    juce::Font titleFont (float h) const { return juce::Font (juce::FontOptions (title).withHeight (h)); }
    juce::Font getPopupMenuFont() override { return font (14.0f); }
private:
    juce::Typeface::Ptr regular, semi, title;
};

// a knob with its name under it; the value takes the name's place while you use it
class Knob : public juce::Slider
{
public:
    Knob (const juce::String& n, juce::Colour c) : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), label (n), colour (c)
    {
        setMouseDragSensitivity (180);
        setTitle (n);
        setPopupMenuEnabled (false);
    }
    juce::String label; juce::Colour colour;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const auto text = r.removeFromBottom (15.0f);
        const float d = std::min (r.getWidth(), r.getHeight()) - 6.0f;
        r = r.withSizeKeepingCentre (d, d);
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const float pos = (float) valueToProportionOfLength (getValue()), a = a0 + (a1 - a0) * pos;
        const bool two = getMinimum() < 0 && std::abs (getMinimum() + getMaximum()) < 0.01;
        juce::Path back, on;
        back.addCentredArc (r.getCentreX(), r.getCentreY(), d * 0.5f, d * 0.5f, 0, a0, a1, true);
        on.addCentredArc (r.getCentreX(), r.getCentreY(), d * 0.5f, d * 0.5f, 0, two ? (a0 + a1) * 0.5f : a0, a, true);
        const juce::PathStrokeType st (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (look::line2); g.strokePath (back, st);
        g.setColour (isEnabled() ? colour : look::muted.withAlpha (0.5f)); g.strokePath (on, st);
        g.setColour (isMouseOverOrDragging() ? look::panel2.brighter (0.15f) : look::panel2); g.fillEllipse (r.reduced (5.0f));
        const float rr = d * 0.5f - 7.5f;
        g.setColour (isEnabled() ? look::ink : look::muted);
        g.drawLine (juce::Line<float> (r.getCentre().getPointOnCircumference (rr * 0.45f, a), r.getCentre().getPointOnCircumference (rr, a)), 2.2f);
        const bool show = isMouseOverOrDragging();
        g.setColour (show ? look::ink : look::muted); g.setFont (font (11.5f, show));
        g.drawFittedText (show ? getTextFromValue (getValue()) : label, text.expanded (6, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    void mouseEnter (const juce::MouseEvent& e) override { juce::Slider::mouseEnter (e); repaint(); }
    void mouseExit (const juce::MouseEvent& e) override { juce::Slider::mouseExit (e); repaint(); }
};

inline juce::Path starPath (juce::Rectangle<float> r) { juce::Path p; p.addStar (r.getCentre(), 5, r.getWidth() * 0.22f, r.getWidth() * 0.5f); return p; }
inline void drawLock (juce::Graphics& g, juce::Rectangle<float> r, bool shut)
{
    auto body = r.withTrimmedTop (r.getHeight() * 0.45f);
    g.fillRoundedRectangle (body, 1.5f);
    juce::Path p; const float w = r.getWidth() * 0.6f, x = r.getCentreX() - w * 0.5f + (shut ? 0.0f : w * 0.55f), y = body.getY();
    p.startNewSubPath (x, y); p.lineTo (x, y - r.getHeight() * 0.15f); p.addArc (x, r.getY(), w, w, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi); if (shut) p.lineTo (x + w, y);
    g.strokePath (p, juce::PathStrokeType (1.4f));
}
inline void drawPeaks (juce::Graphics& g, juce::Rectangle<float> r, const juce::uint8* p, int n)
{
    juce::Path w; const float m = r.getCentreY(), h = r.getHeight() * 0.5f, dx = r.getWidth() / (float) (n - 1);
    w.startNewSubPath (r.getX(), m);
    for (int i = 0; i < n; ++i) w.lineTo (r.getX() + dx * (float) i, m - std::max (0.5f, h * (float) p[i] / 255.0f));
    for (int i = n; --i >= 0;) w.lineTo (r.getX() + dx * (float) i, m + std::max (0.5f, h * (float) p[i] / 255.0f));
    w.closeSubPath(); g.fillPath (w);
}

// a button you drag out of: into the DAW's timeline, a pad, or a folder
class DragButton : public juce::TextButton
{
public:
    DragButton (const juce::String& t, std::function<juce::File()> f) : juce::TextButton (t), make (std::move (f)) {}
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (going || e.getDistanceFromDragStart() < 6) return;
        going = true;
        const auto f = make();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
    }
    void mouseUp (const juce::MouseEvent& e) override { going = false; juce::TextButton::mouseUp (e); }
private:
    std::function<juce::File()> make; bool going = false;
};
// the same, for several files at once
class DragFilesButton : public juce::TextButton
{
public:
    DragFilesButton (const juce::String& t, std::function<juce::StringArray()> f) : juce::TextButton (t), make (std::move (f)) {}
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (going || e.getDistanceFromDragStart() < 6) return;
        going = true;
        const auto f = make();
        if (! f.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles (f, false, this);
    }
    void mouseUp (const juce::MouseEvent& e) override { going = false; juce::TextButton::mouseUp (e); }
private:
    std::function<juce::StringArray()> make; bool going = false;
};
} // namespace pkit
