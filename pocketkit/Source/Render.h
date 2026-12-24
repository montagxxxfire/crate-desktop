// PocketKit - small offline helpers: one synth hit as audio, and writing WAV files.
#pragma once
#include <JuceHeader.h>
#include "Design.h"
#include "DrumEngine.h"

namespace pkit
{
inline juce::AudioBuffer<float> synthHit (int v, const pk::VoiceParams& p, double sr, bool normalise)
{
    pk::DrumVoice d;
    d.prepare (v, (float) sr);
    d.trigger (1.0f, p);
    std::vector<float> x;
    const size_t cap = (size_t) (4.0 * sr);
    while (x.size() < cap && (x.size() < 64 || d.isActive())) x.push_back (d.render());
    float top = 1.0e-6f; for (float s : x) top = std::max (top, std::abs (s));
    while (x.size() > 64 && std::abs (x.back()) < 1.0e-4f) x.pop_back();
    const int n = (int) x.size(), fd = std::min (n, (int) (0.005 * sr));
    juce::AudioBuffer<float> b (1, n);
    const float g = normalise ? 0.891f / top : 1.0f;
    for (int i = 0; i < n; ++i) b.setSample (0, i, x[(size_t) i] * g * (i >= n - fd ? (float) (n - i) / (float) fd : 1.0f));
    return b;
}
inline bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double rate, int bits = 24)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream> (f);
    if (static_cast<juce::FileOutputStream*> (os.get())->failedToOpen()) return false;
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (b.getNumChannels()).withBitsPerSample (bits));
    return w != nullptr && w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace pkit
