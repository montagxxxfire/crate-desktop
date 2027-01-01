// Crate Kick and Crate Snare - one drum: PocketKit's designer, up to four samples stacked on it, and the finish over them all.
#pragma once
#include "Design.h"
#include "Extras.h"

namespace drum
{
using pkit::Design; using pkit::Env; using pkit::EnvPoint; using pkit::DesignParam;

enum LayerP { lLevel, lPitch, lStart, lDelay, lLen, lLow, lHigh, lDrive, lPan, kNumLayerP };
enum FinishP { fLow, fMid, fMidHz, fHigh, fPunch, fGlue, fClip, fMono, fLevel, kNumFinishP };
enum FeelP { eWeight, ePunch, eClick, eGrit, eLength, eBright, kNumFeelP };
constexpr int kLayers = 4;

inline const DesignParam& layerParam (int i)
{
    static const DesignParam p[kNumLayerP] = {
        { "level", "Level", -36, 12, 0, "dB", -4 }, { "pitch", "Pitch", -24, 24, 0, "st", 0 }, { "start", "Start", 0, 500, 0, "ms", 60 }, { "delay", "Nudge", -20, 120, 0, "ms", 12 },
        { "len", "Length", 5, 3000, 400, "ms", 300 }, { "low", "Low cut", 20, 8000, 20, "Hz", 400 }, { "high", "High cut", 100, 20000, 20000, "Hz", 3000 }, { "drive", "Drive", 0, 1, 0, "%", 0 }, { "pan", "Pan", -1, 1, 0, "pan", 0 } };
    return p[i];
}
inline const DesignParam& finishParam (int i)
{
    static const DesignParam p[kNumFinishP] = {
        { "low", "Low", -12, 12, 0, "dB", 0 }, { "mid", "Mid", -12, 12, 0, "dB", 0 }, { "midhz", "Mid pitch", 150, 5000, 420, "Hz", 800 }, { "high", "High", -12, 12, 0, "dB", 0 }, { "punch", "Punch", -1, 1, 0, "%", 0 },
        { "glue", "Glue", 0, 1, 0, "%", 0 }, { "clip", "Clip", 0, 1, 0, "%", 0 }, { "mono", "Mono below", 0, 400, 120, "Hz", 0 }, { "level", "Level", -24, 0, 0, "dB", 0 } };
    return p[i];
}
inline const char* feelName (int i, bool snare) { static const char* k[] = { "Weight", "Punch", "Click", "Grit", "Length", "Bright" }; return snare && i == eClick ? "Snap" : k[i]; }

struct Layer
{
    juce::String name, path;        // path: a file, "builtin:<name>" or empty
    Audio audio; double rate = kRate;
    bool on = true, flip = false, follow = true;
    Env env; float p[kNumLayerP];
    Layer() { clear(); }
    void clear() { name = path = {}; audio = nullptr; on = true; flip = false; follow = true; for (int i = 0; i < kNumLayerP; ++i) p[i] = layerParam (i).def; env.p = { { 0, 1, 0 }, { 400, 0, 0 } }; }
    bool used() const { return audio != nullptr && audio->getNumSamples() > 8; }
    float lengthMs() const { return used() ? (float) (audio->getNumSamples() * 1000.0 / rate) : 0.0f; }
    void setAudio (Audio a, double r, const juce::String& n, const juce::String& where, bool keepShape)
    {
        const bool had = used(); audio = std::move (a); rate = r; name = n; path = where; on = true;
        if (had && keepShape) return;
        const float l = juce::jlimit (5.0f, 3000.0f, lengthMs()); p[lLen] = l; env.p = { { 0, 1, 0 }, { l * 0.85f, 1, 0 }, { l, 0, 0 } };
    }
};

struct Patch
{
    bool snare = false; juce::String name;
    Design design; bool designOn = true;
    Layer layer[kLayers]; float fin[kNumFinishP], feel[kNumFeelP] {};
    bool follow = false; int home = 36; int solo = -1;            // solo: 0 the designer, 1-4 a layer (only for listening; not saved)
    explicit Patch (bool s = false) : snare (s), home (s ? 38 : 36)
    {
        design = s ? pkit::snarePresets()[0] : pkit::kickPresets()[0]; name = design.name;
        for (int i = 0; i < kNumFinishP; ++i) fin[i] = finishParam (i).def;
        if (s) { fin[fMidHz] = 900; fin[fMono] = 180; }
    }
    juce::ValueTree toTree() const;
    static Patch fromTree (const juce::ValueTree&, bool snare);
};

// ---- keeping the samples inside the song, so it opens the same on another computer ---------------------------
inline juce::MemoryBlock packAudio (const juce::AudioBuffer<float>& b, double rate)
{
    // 16-bit, each channel as differences, then zipped: small, and needs no codec
    juce::MemoryOutputStream o; const int n = std::min (b.getNumSamples(), (int) (rate * 6.0)), c = std::min (2, b.getNumChannels());
    const float top = std::max (1.0e-6f, b.getMagnitude (0, n));
    o.writeInt (1); o.writeInt (c); o.writeInt (n); o.writeDouble (rate); o.writeFloat (top);
    { juce::GZIPCompressorOutputStream z (o, 6); for (int ch = 0; ch < c; ++ch) { int last = 0; const float* x = b.getReadPointer (ch); std::vector<juce::uint8> lo ((size_t) n), hi ((size_t) n); for (int i = 0; i < n; ++i) { const int v = juce::roundToInt (x[i] / top * 32767.0f); const auto d = (juce::uint16) (v - last); last = v; lo[(size_t) i] = (juce::uint8) d; hi[(size_t) i] = (juce::uint8) (d >> 8); } z.write (hi.data(), hi.size()); z.write (lo.data(), lo.size()); } z.flush(); }
    return o.getMemoryBlock();
}
inline Audio unpackAudio (const juce::MemoryBlock& m, double& rate)
{
    juce::MemoryInputStream in (m, false); if (m.getSize() < 24 || in.readInt() != 1) return {};
    const int c = in.readInt(), n = in.readInt(); rate = in.readDouble(); const float top = in.readFloat();
    if (c < 1 || c > 2 || n < 1 || ! (rate >= 8000 && rate <= 400000) || n > rate * 6.0 + 1 || ! std::isfinite (top)) return {};
    juce::GZIPDecompressorInputStream z (&in, false); auto b = std::make_shared<juce::AudioBuffer<float>> (c, n); std::vector<juce::uint8> hi ((size_t) n), lo ((size_t) n);
    for (int ch = 0; ch < c; ++ch) { if (z.read (hi.data(), n) != n || z.read (lo.data(), n) != n) return {}; juce::int16 v = 0; for (int i = 0; i < n; ++i) { v = (juce::int16) (v + (juce::int16) (juce::uint16) (lo[(size_t) i] | (hi[(size_t) i] << 8))); b->setSample (ch, i, (float) v / 32767.0f * top); } }
    return b;
}
inline juce::String envText (const Env& e) { juce::StringArray a; for (auto& q : e.p) a.add (juce::String (q.ms, 3) + "," + juce::String (q.v, 5) + "," + juce::String (q.curve, 3)); return a.joinIntoString (";"); }
inline float safeValue (const juce::ValueTree& t, const DesignParam& s, float now) { const float v = (float) t.getProperty (s.id, now); return std::isfinite (v) ? juce::jlimit (s.lo, s.hi, v) : s.def; }

inline juce::ValueTree Patch::toTree() const
{
    juce::ValueTree t ("DRUM"); t.setProperty ("v", 1, nullptr); t.setProperty ("name", name, nullptr); t.setProperty ("synth", designOn, nullptr); t.setProperty ("follow", follow, nullptr); t.setProperty ("home", home, nullptr);
    t.appendChild (design.toTree(), nullptr);
    juce::ValueTree f ("FINISH"), e ("FEEL"); for (int i = 0; i < kNumFinishP; ++i) f.setProperty (finishParam (i).id, fin[i], nullptr); for (int i = 0; i < kNumFeelP; ++i) e.setProperty ("f" + juce::String (i), feel[i], nullptr);
    t.appendChild (f, nullptr); t.appendChild (e, nullptr);
    for (int k = 0; k < kLayers; ++k)
    {
        const auto& l = layer[k]; if (! l.used()) continue;
        juce::ValueTree y ("LAYER"); y.setProperty ("slot", k, nullptr); y.setProperty ("name", l.name, nullptr); y.setProperty ("path", l.path, nullptr); y.setProperty ("on", l.on, nullptr); y.setProperty ("flip", l.flip, nullptr); y.setProperty ("follow", l.follow, nullptr);
        for (int i = 0; i < kNumLayerP; ++i) y.setProperty (layerParam (i).id, l.p[i], nullptr);
        y.setProperty ("env", envText (l.env), nullptr);
        if (! l.path.startsWith ("builtin:")) y.setProperty ("audio", juce::var (packAudio (*l.audio, l.rate)), nullptr);
        t.appendChild (y, nullptr);
    }
    return t;
}
inline Patch Patch::fromTree (const juce::ValueTree& t, bool snare)
{
    Patch p (snare); if (! t.hasType ("DRUM")) return p;
    p.name = t.getProperty ("name").toString(); p.designOn = t.getProperty ("synth", true); p.follow = t.getProperty ("follow", false); p.home = juce::jlimit (0, 127, (int) t.getProperty ("home", p.home));
    p.design = Design::fromTree (t.getChildWithName (snare ? "SNARE" : "KICK"), p.design);
    const auto f = t.getChildWithName ("FINISH"), e = t.getChildWithName ("FEEL");
    for (int i = 0; i < kNumFinishP; ++i) p.fin[i] = safeValue (f, finishParam (i), p.fin[i]);
    for (int i = 0; i < kNumFeelP; ++i) { const float v = (float) e.getProperty ("f" + juce::String (i), 0.0f); p.feel[i] = std::isfinite (v) ? juce::jlimit (-1.0f, 1.0f, v) : 0.0f; }
    for (auto y : t)
    {
        if (! y.hasType ("LAYER")) continue; const int k = y.getProperty ("slot", -1); if (k < 0 || k >= kLayers) continue;
        Layer l; l.name = y.getProperty ("name").toString(); l.path = y.getProperty ("path").toString();
        if (l.path.startsWith ("builtin:")) l.audio = makeExtra (l.path.fromFirstOccurrenceOf (":", false, false));
        else if (auto* m = y.getProperty ("audio").getBinaryData()) l.audio = unpackAudio (*m, l.rate);
        if (! l.used()) continue;
        l.on = y.getProperty ("on", true); l.flip = y.getProperty ("flip", false); l.follow = y.getProperty ("follow", true);
        for (int i = 0; i < kNumLayerP; ++i) l.p[i] = safeValue (y, layerParam (i), l.p[i]);
        Env n; for (auto& s : juce::StringArray::fromTokens (y.getProperty ("env").toString(), ";", "")) { auto q = juce::StringArray::fromTokens (s, ",", ""); if (q.size() < 3 || n.p.size() >= 16) continue; const float ms = juce::jlimit (0.0f, 3000.0f, q[0].getFloatValue()); if (! n.p.empty() && ms < n.p.back().ms) continue; n.p.push_back ({ ms, juce::jlimit (0.0f, 1.0f, q[1].getFloatValue()), juce::jlimit (-1.0f, 1.0f, q[2].getFloatValue()) }); }
        if (n.p.size() >= 2) l.env = n;
        p.layer[k] = l;
    }
    return p;
}

// ---- from a patch to a finished hit ---------------------------------------------------------------------------
struct Rendered { juce::AudioBuffer<float> mix, part[kLayers + 1]; };      // the parts are for the picture

// shapes a whole buffer at 4x the rate, so the added grit doesn't fold back into the sound
template <typename F> inline void shape4x (juce::AudioBuffer<float>& b, F&& fn)
{
    juce::dsp::Oversampling<float> os ((size_t) b.getNumChannels(), 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    const int lat = 64, n = b.getNumSamples(); juce::AudioBuffer<float> x (b.getNumChannels(), n + lat); x.clear(); for (int c = 0; c < b.getNumChannels(); ++c) x.copyFrom (c, 0, b, c, 0, n);
    os.initProcessing ((size_t) x.getNumSamples()); os.reset(); juce::dsp::AudioBlock<float> bl (x); auto up = os.processSamplesUp (bl);
    for (size_t c = 0; c < up.getNumChannels(); ++c) { float* d = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = fn (d[i]); }
    os.processSamplesDown (bl); const int l = juce::jlimit (0, lat, juce::roundToInt (os.getLatencyInSamples()));
    for (int c = 0; c < b.getNumChannels(); ++c) b.copyFrom (c, 0, x, c, l, n);
}
inline void filter (juce::AudioBuffer<float>& b, const juce::IIRCoefficients& k) { for (int c = 0; c < b.getNumChannels(); ++c) { juce::IIRFilter f; f.setCoefficients (k); f.processSamples (b.getWritePointer (c), b.getNumSamples()); } }

inline Design feltDesign (const Patch& p, float semis)
{
    Design d = p.design; const float* e = p.feel; const bool s = p.snare; auto clampP = [&] (int i, float v) { const auto& q = pkit::designParams (s)[i]; d.p[i] = juce::jlimit (q.lo, q.hi, v); };
    const float stretch = std::exp2 (e[eLength]); for (int k = 0; k < Design::numEnvs (s); ++k) for (auto& q : d.env[k].p) q.ms *= stretch; clampP (0, d.p[0] * stretch);
    if (std::abs (e[ePunch]) > 0.001f) { const float t = d.tailHz(); for (size_t i = 0; i + 1 < d.env[0].p.size(); ++i) { auto& v = d.env[0].p[i].v; v = juce::jlimit (20.0f, 12000.0f, t * std::pow (std::max (1.0f, v / t), 1.0f + 0.3f * e[ePunch])); } }
    const int cl = s ? (int) pkit::sSnapLev : (int) pkit::kClickLev, dr = s ? (int) pkit::sDrive : (int) pkit::kDrive;
    clampP (cl, e[eClick] >= 0 ? d.p[cl] + e[eClick] * 0.5f : d.p[cl] * (1.0f + e[eClick]));
    clampP (dr, e[eGrit] >= 0 ? d.p[dr] + e[eGrit] * 0.5f : d.p[dr] * (1.0f + e[eGrit]));
    if (s && e[eClick] > 0) clampP (pkit::sCrack, d.p[pkit::sCrack] + 0.3f * e[eClick]);
    if (semis != 0) { d.setTail (juce::jlimit (20.0f, 4000.0f, d.tailHz() * std::exp2 (semis / 12.0f))); if (s) clampP (pkit::sCrackHz, d.p[pkit::sCrackHz] * std::exp2 (semis / 12.0f)); }
    return d;
}

inline juce::AudioBuffer<float> renderLayer (const Layer& l, float semis, float stretch)
{
    juce::AudioBuffer<float> out; if (! l.used()) return out;
    const double ratio = l.rate / kRate * std::pow (2.0, (l.p[lPitch] + (l.follow ? semis : 0.0f)) / 12.0), pre = l.p[lDelay] < 0 ? -l.p[lDelay] * 0.001 * kRate : 0.0;
    const int late = l.p[lDelay] > 0 ? (int) (l.p[lDelay] * 0.001 * kRate) : 0; const double from = l.p[lStart] * 0.001 * l.rate; const int have = l.audio->getNumSamples();
    const float endMs = std::min (l.env.p.back().ms * stretch, 4000.0f); const int n = (int) std::min ((double) endMs * 0.001 * kRate, std::max (0.0, (have - from) / ratio)) - (int) pre; if (n < 8) return out;
    juce::AudioBuffer<float> src (*l.audio);
    if (ratio > 1.02) filter (src, juce::IIRCoefficients::makeLowPass (l.rate, std::min (l.rate * 0.45, 0.45 * l.rate / ratio)));
    out.setSize (2, late + n); out.clear();
    const int edge = (int) (0.0006 * kRate);         // a start in the middle of a wave needs a very short fade
    for (int c = 0; c < 2; ++c)
    {
        const float* x = src.getReadPointer (std::min (c, src.getNumChannels() - 1)); float* o = out.getWritePointer (c) + late; auto at = [&] (int i) { return i < 0 || i >= have ? 0.0f : x[i]; };
        for (int i = 0; i < n; ++i)
        {
            const double pos = from + (i + pre) * ratio; const int k = (int) pos; const float f = (float) (pos - k), a = at (k - 1), b = at (k), d = at (k + 1), e = at (k + 2);
            const float c1 = 0.5f * (d - a), c2 = a - 2.5f * b + 2.0f * d - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - d);
            o[i] = ((c3 * f + c2) * f + c1) * f + b;
        }
    }
    if (l.p[lLow] > 21) { const auto k = juce::IIRCoefficients::makeHighPass (kRate, l.p[lLow]); filter (out, k); filter (out, k); }
    if (l.p[lHigh] < 19900) { const auto k = juce::IIRCoefficients::makeLowPass (kRate, l.p[lHigh]); filter (out, k); filter (out, k); }
    if (l.p[lDrive] > 0.004f) { const float dr = l.p[lDrive]; shape4x (out, [dr] (float s) { return pkit::driveShape (s, 0, dr); }); }
    const float g = juce::Decibels::decibelsToGain (l.p[lLevel]) * (l.flip ? -1.0f : 1.0f), pan = l.p[lPan], gl = g * (pan > 0 ? 1.0f - pan : 1.0f), gr = g * (pan < 0 ? 1.0f + pan : 1.0f);
    float* L = out.getWritePointer (0) + late; float* R = out.getWritePointer (1) + late;
    for (int i = 0; i < n; ++i)
    {
        const float ms = (float) ((i + pre) * 1000.0 / kRate), v = l.env.at (ms / stretch) * ((l.p[lStart] > 0.01f || pre > 0) ? std::min (1.0f, (float) i / (float) edge) : 1.0f) * std::min (1.0f, (float) (n - i) / 96.0f);
        L[i] *= v * gl; R[i] *= v * gr;
    }
    return out;
}

inline Rendered renderPatch (const Patch& p, float semis = 0, bool parts = false)
{
    Rendered r; const float stretch = std::exp2 (p.feel[eLength]); juce::AudioBuffer<float> b[kLayers + 1]; int n = 480;
    auto heard = [&] (int i) { return p.solo < 0 ? (i == 0 ? p.designOn : p.layer[i - 1].on) : p.solo == i; };
    const Design d = feltDesign (p, semis);
    for (int i = 0; i <= kLayers; ++i)
    {
        if (! heard (i) && ! parts) continue;
        b[i] = i == 0 ? pkit::renderDesign (d) : renderLayer (p.layer[i - 1], semis, stretch);
        if (heard (i)) n = std::max (n, b[i].getNumSamples());
    }
    auto& m = r.mix; m.setSize (2, n); m.clear();
    for (int i = 0; i <= kLayers; ++i) if (heard (i) && b[i].getNumSamples() > 0) for (int c = 0; c < 2; ++c) m.addFrom (c, 0, b[i], c, 0, b[i].getNumSamples());

    const float* f = p.fin; const float low = f[fLow] + 6.0f * p.feel[eWeight], high = f[fHigh] + 7.0f * p.feel[eBright], punch = juce::jlimit (-1.0f, 1.0f, f[fPunch] + 0.5f * p.feel[ePunch]);
    const double lowHz = p.snare ? juce::jlimit (150.0, 320.0, d.tailHz() * 1.15) : juce::jlimit (55.0, 300.0, d.tailHz() * 1.7);
    if (std::abs (low) > 0.05f) filter (m, juce::IIRCoefficients::makeLowShelf (kRate, lowHz, 0.7, juce::Decibels::decibelsToGain (low)));
    if (std::abs (f[fMid]) > 0.05f) filter (m, juce::IIRCoefficients::makePeakFilter (kRate, f[fMidHz], 0.9, juce::Decibels::decibelsToGain (f[fMid])));
    if (std::abs (high) > 0.05f) filter (m, juce::IIRCoefficients::makeHighShelf (kRate, 5200, 0.7, juce::Decibels::decibelsToGain (high)));
    if (f[fMono] > 15)
    {
        // the sides lose their low end; the middle is untouched
        juce::AudioBuffer<float> s (1, n); for (int i = 0; i < n; ++i) s.setSample (0, i, 0.5f * (m.getSample (0, i) - m.getSample (1, i)));
        juce::AudioBuffer<float> was (s); filter (s, juce::IIRCoefficients::makeHighPass (kRate, f[fMono])); for (int i = 0; i < n; ++i) { const float q = s.getSample (0, i) - was.getSample (0, i); m.addSample (0, i, q); m.addSample (1, i, -q); }
    }
    if (std::abs (punch) > 0.01f || f[fGlue] > 0.01f)
    {
        float fast = 0, slow = 0, comp = 0; const float fa = 1 - std::exp (-1.0f / (0.0004f * (float) kRate)), fr = 1 - std::exp (-1.0f / (0.012f * (float) kRate)), sa = 1 - std::exp (-1.0f / (0.018f * (float) kRate)), sr2 = 1 - std::exp (-1.0f / (0.09f * (float) kRate)), ca = 1 - std::exp (-1.0f / (0.006f * (float) kRate)), cr = 1 - std::exp (-1.0f / (0.08f * (float) kRate));
        const float top = std::max (1.0e-5f, m.getMagnitude (0, n)), glue = f[fGlue], th = 0.5f - 0.38f * glue;
        for (int i = 0; i < n; ++i)
        {
            const float x = std::max (std::abs (m.getSample (0, i)), std::abs (m.getSample (1, i))) / top; fast += (x - fast) * (x > fast ? fa : fr); slow += (x - slow) * (x > slow ? sa : sr2);
            float g = 1; if (std::abs (punch) > 0.01f) g *= std::exp2 (punch * 1.5f * juce::jlimit (-1.0f, 1.0f, (fast - slow) * 1.6f));
            comp += (x - comp) * (x > comp ? ca : cr); if (glue > 0.01f && comp > th) g *= std::pow (th / comp, 0.75f * glue);
            m.setSample (0, i, m.getSample (0, i) * g); m.setSample (1, i, m.getSample (1, i) * g);
        }
        if (glue > 0.01f) m.applyGain (top / std::max (1.0e-5f, m.getMagnitude (0, n)) * (1.0f - 0.0f * glue));
    }
    if (f[fClip] > 0.004f)
    {
        // pushes the hit into a rounded ceiling: louder for the same peak
        m.applyGain (0.95f / std::max (1.0e-5f, m.getMagnitude (0, n))); const float push = juce::Decibels::decibelsToGain (14.0f * f[fClip]);
        shape4x (m, [push] (float x) { x *= push; const float a = std::abs (x); return a < 0.6f ? x : std::copysign (0.6f + 0.36f * std::tanh ((a - 0.6f) / 0.36f), x); });
    }
    const float peak = m.getMagnitude (0, n); if (peak > 0.97f) m.applyGain (0.97f / peak);
    m.applyGain (juce::Decibels::decibelsToGain (f[fLevel]));
    int end = n; while (end > 480 && std::abs (m.getSample (0, end - 1)) < 1.0e-4f && std::abs (m.getSample (1, end - 1)) < 1.0e-4f) --end;
    const int fade = std::min (end, 144); for (int c = 0; c < 2; ++c) m.applyGainRamp (c, end - fade, fade, 1, 0); m.setSize (2, end, true);
    if (parts) for (int i = 0; i <= kLayers; ++i) r.part[i] = std::move (b[i]);
    return r;
}

// ---- helpers for stacking -------------------------------------------------------------------------------------
// slides (and if need be flips) a layer so its low end adds to the rest instead of cancelling it
inline bool lineUp (Patch& p, int k)
{
    auto& l = p.layer[k]; if (! l.used()) return false;
    Patch rest = p; rest.solo = -1; rest.layer[k].on = false; auto a = renderPatch (rest).mix; Layer q = l; q.flip = false; q.p[lDelay] = 0; auto b = renderLayer (q, 0, std::exp2 (p.feel[eLength]));
    if (b.getNumSamples() < 64 || a.getMagnitude (0, a.getNumSamples()) < 1.0e-4f) return false;
    const double cut = p.snare ? 700 : 260; for (auto* x : { &a, &b }) for (int i = 0; i < 2; ++i) filter (*x, juce::IIRCoefficients::makeLowPass (kRate, cut));
    const int n = std::min ({ a.getNumSamples(), b.getNumSamples(), (int) (0.12 * kRate) }), span = (int) (0.008 * kRate); const float* x = a.getReadPointer (0); const float* y = b.getReadPointer (0);
    float best = 0; int at = 0; for (int s = -span; s <= span; s += 2) { float c = 0; for (int i = std::max (0, s); i < n && i - s < n; ++i) c += x[i] * y[i - s]; c *= 1.0f - 0.45f * (float) std::abs (s) / (float) span; if (std::abs (c) > std::abs (best)) { best = c; at = s; } }
    if (best == 0) return false;
    l.p[lDelay] = (float) (at * 1000.0 / kRate); l.flip = best < 0; return true;
}
inline float pitchOf (const Audio& a, double rate, bool snare) { return pkit::matchDesign (snare ? pkit::snarePresets()[0] : pkit::kickPresets()[0], *a, rate).tailHz(); }
// moves a layer the shortest way to a note in the designer's pitch class
inline void tuneLayer (Patch& p, int k)
{
    auto& l = p.layer[k]; if (! l.used()) return; const float hz = pitchOf (l.audio, l.rate, p.snare); float s = 12.0f * std::log2 (p.design.tailHz() / std::max (10.0f, hz)); while (s > 6) s -= 12; while (s < -6) s += 12; l.p[lPitch] = s;
}
enum Role { rClick, rBody, rTail, rWhole };
inline void setRole (Patch& p, int k, int role)
{
    auto& l = p.layer[k]; if (! l.used()) return; const float all = juce::jlimit (5.0f, 3000.0f, l.lengthMs()); auto set = [&] (float lo, float hi, std::vector<EnvPoint> e) { l.p[lLow] = lo; l.p[lHigh] = hi; for (auto& q : e) q.ms = std::min (q.ms, 3000.0f); l.p[lLen] = e.back().ms; l.env.p = std::move (e); };
    if (role == rClick)     set (p.snare ? 2200.0f : 1400.0f, 20000, { { 0, 1, 0 }, { 6, 1, 0.3f }, { std::min (all, p.snare ? 45.0f : 32.0f), 0, 0 } });
    else if (role == rBody) set (p.snare ? 140.0f : 20.0f, p.snare ? 3200.0f : 1500.0f, { { 0, 1, 0 }, { std::min (all, 300.0f) * 0.4f, 0.9f, 0.3f }, { std::min (all, 300.0f), 0, 0 } });
    else if (role == rTail) { const float e = std::max (90.0f, all); set (p.snare ? 500.0f : 20.0f, 20000, { { 0, 0, 0 }, { 30, 0, -0.3f }, { 60, 0.9f, 0 }, { e * 0.6f, 0.7f, 0 }, { e, 0, 0 } }); }
    else set (20, 20000, { { 0, 1, 0 }, { all * 0.85f, 1, 0 }, { all, 0, 0 } });
}
} // namespace drum
