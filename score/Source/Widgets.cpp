#include "Widgets.h"

namespace cs
{
using namespace juce;
ScoreLook::ScoreLook()
{
    regular = Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize); semi = Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize); title = Typeface::createSystemTypefaceFor (BinaryData::SoraBold_ttf, BinaryData::SoraBold_ttfSize);
    setColour (ListBox::backgroundColourId, Colours::transparentBlack); setColour (Slider::textBoxTextColourId, look::ink); setColour (Slider::textBoxOutlineColourId, look::line2); setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack); LookAndFeel::setDefaultLookAndFeel (this);
}
void ScoreLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float a, float b, const Slider::SliderStyle st, Slider& s)
{
    if (st != Slider::LinearBar) { CrateLook::drawLinearSlider (g, x, y, w, h, pos, a, b, st, s); return; }
    auto r = s.getLocalBounds().toFloat().reduced (0.5f); g.setColour (look::panel); g.fillRoundedRectangle (r, 9); g.setColour (look::line2); g.drawRoundedRectangle (r, 9, 1);
}
Typeface::Ptr ScoreLook::getTypefaceForFont (const Font& f) { if (f.getTypefaceName() == Font::getDefaultSansSerifFontName()) return f.isBold() ? semi : regular; return CrateLook::getTypefaceForFont (f); }

Rectangle<int> Seg::cell (int i) const { Array<int> w; int tot = 0; for (auto& s : names) { w.add (GlyphArrangement::getStringWidthInt (font (13, true), s) + 24); tot += w.getLast(); } const float k = (float) (getWidth() - 4) / (float) jmax (1, tot); float x = 2; for (int j = 0; j < i; ++j) x += (float) w[j] * k; return Rectangle<float> (x, 2, (float) w[i] * k, (float) getHeight() - 4).toNearestInt(); }
int Seg::at (int x) const { for (int i = 0; i < names.size(); ++i) if (x < cell (i).getRight()) return i; return names.size() - 1; }
void Seg::mouseDown (const MouseEvent& e) { const int i = at (e.x); if (i >= 0 && pick) pick (i); }
void Seg::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (look::deep); g.fillRoundedRectangle (r, 9); g.setColour (look::line2); g.drawRoundedRectangle (r, 9, 1);
    for (int i = 0; i < names.size(); ++i) { auto c = cell (i); if (i == sel) { g.setColour (look::violet.withAlpha (0.42f)); g.fillRoundedRectangle (c.toFloat(), 7); } else if (i == wait) { g.setColour (Colour (0xffffb86b)); g.drawRoundedRectangle (c.toFloat().reduced (1), 7, 1.4f); } g.setColour (i == sel || i == over ? look::ink : look::muted); g.setFont (font (13, true)); g.drawFittedText (names[i], c.reduced (4, 0), Justification::centred, 1, 0.8f); }
}
} // namespace cs
