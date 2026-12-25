// The Grow panel, shared by PocketKit and Crate Bridge's Kit tab: a seed, eight branches, and one click to use one.
#pragma once

#include <functional>
#include <vector>
#include "Grow.h"

class GrowPanel : public juce::Component
{
public:
    std::function<void (const std::vector<float>&)> onPlay;                      // hear this hit
    std::function<void (const pk::Gene&, const std::vector<float>&)> onUse;      // put it on the drum
    std::function<void()> onClose;

    GrowPanel()
    {
        for (auto* b : { &breedBtn, &backBtn, &closeBtn }) addAndMakeVisible (*b);
        breedBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2f5a2b));
        breedBtn.setTooltip ("Eight new branches from the same seed");
        breedBtn.onClick = [this] { breed(); };
        backBtn.setTooltip ("Back to the seed before this one");
        backBtn.onClick = [this] { goBack(); };
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        amount.setSliderStyle (juce::Slider::LinearHorizontal);
        amount.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        amount.setRange (0.05, 1.0, 0.01);
        amount.setValue (0.35, juce::dontSendNotification);
        amount.setTooltip ("How far branches stray from the seed: subtle on the left, wild on the right");
        amount.onDragEnd = [this] { breed(); };
        addAndMakeVisible (amount);
        const char* names[] = { "Brighter", "Darker", "Shorter", "Longer", "Grittier", "Noisier" };
        for (int i = 0; i < 6; ++i)
        {
            auto& b = lean[i];
            b.setButtonText (names[i]);
            b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4d8a45));
            b.setTooltip ("Lean the next branches this way");
            b.onClick = [this, i] { toggleLean (i); };
            addAndMakeVisible (b);
        }
    }

    // start from a sound; 'drum' is the row it goes back to
    void start (const pk::Gene& g, const juce::String& drum, double sampleRate)
    {
        drumName = drum;
        rate = (float) sampleRate;
        history.clear();
        bias = {};
        for (auto& b : lean) b.setToggleState (false, juce::dontSendNotification);
        lean[5].setVisible (g.sampled);   // a synth drum has no separate noise control
        seed = make (g);
        breed();
        picked = -1;
        play (seed);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff161c17));
        g.setColour (juce::Colour (0xff3c5a3a));
        g.drawRect (getLocalBounds(), 1);
        g.setColour (juce::Colour (0xffe9f5e6));
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText ("Grow: " + drumName, 14, 8, getWidth() - 100, 26, juce::Justification::centredLeft, true);
        drawWave (g, seedArea, seed, juce::Colour (0xff9be38a), picked < 0);
        g.setColour (juce::Colour (0xffe9f5e6));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText ("Seed, generation " + juce::String ((int) history.size() + 1) + " (click to hear)", seedArea.reduced (8, 4), juce::Justification::topLeft, true);
        g.setColour (juce::Colour (0xff9fb39b));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("Subtle", subtleArea, juce::Justification::centredLeft, false);
        g.drawText ("Wild", wildArea, juce::Justification::centredRight, false);
        const juce::uint32 cols[] = { 0xff7ddc6a, 0xff5fd4a8, 0xff8bd0ff, 0xffb8a6ff, 0xfff5c84b, 0xffff9f6b, 0xffff7fa8, 0xffc9e86a };
        for (int i = 0; i < (int) kids.size(); ++i)
        {
            const auto c = cardArea (i);
            drawWave (g, waveArea (c), kids[(size_t) i], juce::Colour (cols[i % 8]), picked == i);
            g.setColour (juce::Colour (0xffe9f5e6));
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText (juce::String (i + 1), waveArea (c).reduced (7, 4), juce::Justification::topLeft, false);
            drawAction (g, growArea (c), "Grow from it", juce::Colour (0xff24402a));
            drawAction (g, useArea (c), "Use", juce::Colour (0xff1f3550));
        }
    }

    void resized() override
    {
        closeBtn.setBounds (getWidth() - 78, 8, 66, 26);
        auto r = getLocalBounds().reduced (14, 0);
        r.removeFromTop (40);
        seedArea = r.removeFromTop (54);
        r.removeFromTop (8);
        auto row = r.removeFromTop (28);
        breedBtn.setBounds (row.removeFromLeft (112));
        row.removeFromLeft (6);
        backBtn.setBounds (row.removeFromLeft (64));
        row.removeFromLeft (12);
        subtleArea = row.removeFromLeft (40);
        wildArea = row.removeFromRight (32);
        amount.setBounds (row);
        r.removeFromTop (6);
        const int perRow = r.getWidth() >= 480 ? 6 : 3, gap = 5, w = (r.getWidth() - gap * (perRow - 1)) / perRow;
        for (int i = 0; i < 6; ++i) lean[i].setBounds (r.getX() + (i % perRow) * (w + gap), r.getY() + (i / perRow) * 29, w, 25);
        r.removeFromTop ((6 / perRow) * 29 + 6);
        r.removeFromBottom (12);
        cards = r;
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (seedArea.contains (p)) { picked = -1; play (seed); repaint(); return; }
        for (int i = 0; i < (int) kids.size(); ++i)
        {
            const auto c = cardArea (i);
            if (! c.contains (p)) continue;
            const auto kid = kids[(size_t) i];
            if (useArea (c).contains (p)) { if (onUse) onUse (kid.gene, kid.audio); return; }
            if (growArea (c).contains (p)) { history.push_back (seed); seed = kid; breed(); picked = -1; play (seed); return; }
            picked = i;
            play (kid);
            repaint();
            return;
        }
    }

private:
    struct Sound { pk::Gene gene; std::vector<float> audio; };

    Sound make (const pk::Gene& g) const { return { g, pk::renderGene (g, rate) }; }
    void play (const Sound& s) { if (onPlay) onPlay (s.audio); }
    void breed()
    {
        pk::GrowRandom r ((uint32_t) juce::Random::getSystemRandom().nextInt());
        kids.clear();
        for (int i = 0; i < 8; ++i) kids.push_back (make (pk::mutateGene (seed.gene, (float) amount.getValue() * (0.45f + (float) i * 0.13f), r, bias)));
        picked = -1;
        backBtn.setEnabled (! history.empty());
        repaint();
    }
    void goBack()
    {
        if (history.empty()) return;
        seed = history.back();
        history.pop_back();
        breed();
        play (seed);
    }
    void toggleLean (int i)
    {
        int* const which[] = { &bias.bright, &bias.bright, &bias.length, &bias.length, &bias.grit, &bias.noise };
        const int way = i == 1 || i == 2 ? -1 : 1;
        *which[i] = *which[i] == way ? 0 : way;
        const bool on[] = { bias.bright > 0, bias.bright < 0, bias.length < 0, bias.length > 0, bias.grit > 0, bias.noise > 0 };
        for (int k = 0; k < 6; ++k) lean[k].setToggleState (on[k], juce::dontSendNotification);
        breed();
    }

    int columns() const { return cards.getWidth() >= 440 ? 4 : 2; }
    juce::Rectangle<int> cardArea (int i) const
    {
        const int cols = columns(), rows = 8 / cols, gap = 8;
        const int w = (cards.getWidth() - gap * (cols - 1)) / cols, h = juce::jmin (150, (cards.getHeight() - gap * (rows - 1)) / rows);
        return { cards.getX() + (i % cols) * (w + gap), cards.getY() + (i / cols) * (h + gap), w, h };
    }
    static juce::Rectangle<int> waveArea (juce::Rectangle<int> c) { return c.withTrimmedBottom (30); }
    static juce::Rectangle<int> growArea (juce::Rectangle<int> c) { auto b = c.removeFromBottom (26); return b.removeFromLeft (b.getWidth() * 3 / 5 - 2); }
    static juce::Rectangle<int> useArea (juce::Rectangle<int> c) { auto b = c.removeFromBottom (26); return b.removeFromRight (b.getWidth() * 2 / 5 - 2); }

    static void drawAction (juce::Graphics& g, juce::Rectangle<int> r, const char* text, juce::Colour c)
    {
        g.setColour (c);
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (juce::Colour (0xffe9f5e6));
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (text, r, juce::Justification::centred, true);
    }
    static void drawWave (juce::Graphics& g, juce::Rectangle<int> r, const Sound& s, juce::Colour c, bool on)
    {
        g.setColour (juce::Colour (0xff232c24));
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        if (on) { g.setColour (c); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.5f); }
        const auto in = r.reduced (8, 6);
        const int n = (int) s.audio.size(), w = in.getWidth();
        if (n < 1 || w < 1) return;
        g.setColour (c.withAlpha (0.85f));
        for (int x = 0; x < w; ++x)
        {
            float m = 0.0f;
            const int from = (int) ((juce::int64) x * n / w), to = juce::jmax (from + 1, (int) ((juce::int64) (x + 1) * n / w));
            for (int i = from; i < juce::jmin (n, to); ++i) m = juce::jmax (m, std::abs (s.audio[(size_t) i]));
            const float h = juce::jmax (1.0f, m * (float) in.getHeight());
            g.fillRect ((float) (in.getX() + x), (float) in.getCentreY() - h * 0.5f, 1.0f, h);
        }
    }

    juce::String drumName;
    float rate = 44100.0f;
    Sound seed;
    std::vector<Sound> kids, history;
    pk::GrowBias bias;
    int picked = -1;
    juce::Slider amount;
    juce::TextButton breedBtn { "New branches" }, backBtn { "Back" }, closeBtn { "Close" }, lean[6];
    juce::Rectangle<int> seedArea, subtleArea, wildArea, cards;
};
