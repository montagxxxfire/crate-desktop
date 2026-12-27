// PocketKit - synthesized drum engine (framework-independent C++17)
// All sound is generated in code: no samples needed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pk
{

constexpr int kNumVoices = 8;
constexpr int kNumSteps  = 16;
constexpr float kTwoPi   = 6.28318530717958647692f;

enum VoiceId { Kick = 0, Snare, Clap, ClosedHat, OpenHat, Tom, Rim, Cowbell };

inline const char* voiceName (int v)
{
    static const char* names[kNumVoices] = { "Kick", "Snare", "Clap", "Closed Hat",
                                             "Open Hat", "Tom", "Rim", "Cowbell" };
    return (v >= 0 && v < kNumVoices) ? names[v] : "";
}

inline const char* voiceShortName (int v)
{
    static const char* names[kNumVoices] = { "kick", "snare", "clap", "chat",
                                             "ohat", "tom", "rim", "bell" };
    return (v >= 0 && v < kNumVoices) ? names[v] : "";
}

// General MIDI drum map
inline int voiceMidiNote (int v)
{
    static const int notes[kNumVoices] = { 36, 38, 39, 42, 46, 45, 37, 56 };
    return notes[v];
}

inline int voiceForNote (int note)
{
    switch (note)
    {
        case 35: case 36:                     return Kick;
        case 38: case 40:                     return Snare;
        case 39:                              return Clap;
        case 42: case 44:                     return ClosedHat;
        case 46:                              return OpenHat;
        case 41: case 43: case 45: case 47:
        case 48: case 50:                     return Tom;
        case 37:                              return Rim;
        case 56:                              return Cowbell;
        default:                              return -1;
    }
}

struct VoiceParams
{
    float level = 0.7f;  // 0..1
    float tune  = 0.0f;  // semitones, -12..+12
    float decay = 1.0f;  // length multiplier, 0.1..3
    float tone  = 0.5f;  // 0..1, voice-specific colour
    float pan   = 0.0f;  // -1..1
    float punch = 0.5f;  // 0..1, attack / pitch-sweep amount
    float grit  = 0.0f;  // 0..1, bit-crush + saturation
};

// Time (seconds) to fall by 60 dB -> per-sample multiplier
inline float decayCoef (float seconds, float sr)
{
    return std::exp (-6.9078f / (std::max (seconds, 0.0005f) * sr));
}

struct Noise
{
    uint32_t s = 0x9E3779B9u;
    float next()
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (int32_t) s * (1.0f / 2147483648.0f);
    }
};

struct Biquad
{
    enum Type { LowPass, HighPass, BandPass };
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    void set (Type type, float fc, float q, float sr)
    {
        fc = std::clamp (fc, 10.0f, 0.45f * sr);
        const float w = kTwoPi * fc / sr, cs = std::cos (w), sn = std::sin (w);
        const float alpha = sn / (2.0f * q), a0 = 1.0f + alpha;
        switch (type)
        {
            case LowPass:  b0 = (1 - cs) * 0.5f; b1 = 1 - cs;    b2 = (1 - cs) * 0.5f; break;
            case HighPass: b0 = (1 + cs) * 0.5f; b1 = -(1 + cs); b2 = (1 + cs) * 0.5f; break;
            case BandPass: b0 = alpha;           b1 = 0;         b2 = -alpha;          break;
        }
        b0 /= a0; b1 /= a0; b2 /= a0;
        a1 = -2.0f * cs / a0;
        a2 = (1.0f - alpha) / a0;
    }

    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

class DrumVoice
{
public:
    void prepare (int voiceId, float sampleRate)
    {
        id = voiceId;
        sr = sampleRate;
        active = false;
        noise.s = 0x1234567u * (uint32_t) (voiceId + 1);
    }

    bool isActive() const { return active; }

    void choke()
    {
        if (active)
            ampCoef = std::min (ampCoef, decayCoef (0.015f, sr));
    }

    void trigger (float velocity, const VoiceParams& p)
    {
        active = true;
        t = 0;
        vel = std::clamp (velocity, 0.0f, 1.0f);
        tone = std::clamp (p.tone, 0.0f, 1.0f);
        ratio = std::pow (2.0f, p.tune / 12.0f);
        const float dm = std::clamp (p.decay, 0.05f, 4.0f);
        punch = std::clamp (p.punch, 0.0f, 1.0f);
        grit = std::clamp (p.grit, 0.0f, 1.0f);
        holdLen = 1 + (int) (grit * grit * 12.0f * sr / 44100.0f);
        holdCount = 0; held = 0.0f;
        crushLevels = std::pow (2.0f, 15.0f - 11.0f * grit);
        amp = 1.0f; env2 = 1.0f; pEnv = 1.0f; clickEnv = 1.0f;
        for (auto& ph : phase) ph = 0.0f;
        f1.reset(); f2.reset(); f3.reset();

        switch (id)
        {
            case Kick:
                freq = 48.0f * ratio;
                pCoef = decayCoef (0.06f, sr);
                ampCoef = decayCoef (0.55f * dm, sr);
                clickCoef = decayCoef (0.006f, sr);
                f1.set (Biquad::HighPass, 1500.0f, 0.7f, sr);
                break;

            case Snare:
                freq = 185.0f * ratio;
                pCoef = decayCoef (0.02f, sr);
                ampCoef = decayCoef (0.16f * dm, sr);       // body
                env2Coef = decayCoef (0.30f * dm, sr);      // noise
                f1.set (Biquad::HighPass, 1200.0f * ratio, 0.7f, sr);
                f2.set (Biquad::LowPass, 9000.0f, 0.7f, sr);
                break;

            case Clap:
                ampCoef = decayCoef (0.025f, sr);           // individual bursts
                env2Coef = decayCoef (0.35f * dm, sr);      // tail
                env2 = 0.0f;
                f1.set (Biquad::BandPass, (800.0f + 1400.0f * tone) * ratio, 1.6f, sr);
                f2.set (Biquad::HighPass, 500.0f, 0.7f, sr);
                clickCoef = decayCoef (0.03f, sr);
                break;

            case ClosedHat:
            case OpenHat:
                ampCoef = decayCoef ((id == ClosedHat ? 0.09f : 0.65f) * dm, sr);
                f1.set (Biquad::BandPass, 10000.0f, 0.9f, sr);
                f2.set (Biquad::HighPass, (5000.0f + 4000.0f * tone) * std::sqrt (ratio), 0.7f, sr);
                clickCoef = decayCoef (0.02f, sr);
                break;

            case Tom:
                freq = 110.0f * ratio;
                pCoef = decayCoef (0.12f, sr);
                ampCoef = decayCoef (0.45f * dm, sr);
                clickCoef = decayCoef (0.004f, sr);
                break;

            case Rim:
                freq = 1700.0f * ratio;
                ampCoef = decayCoef (0.05f * dm, sr);
                f1.set (Biquad::HighPass, 400.0f, 0.7f, sr);
                f2.set (Biquad::BandPass, (1500.0f + 2500.0f * tone) * ratio, 1.2f, sr);
                clickCoef = decayCoef (0.015f, sr);
                break;

            case Cowbell:
                ampCoef = decayCoef (0.06f, sr);            // fast attack-drop stage
                env2Coef = decayCoef (0.45f * dm, sr);      // body
                f1.set (Biquad::BandPass, (1600.0f + 2000.0f * tone) * ratio, 1.4f, sr);
                clickCoef = decayCoef (0.03f, sr);
                break;
        }
    }

    float render()
    {
        if (! active)
            return 0.0f;

        float s = 0.0f;
        const float tSec = (float) t / sr;

        switch (id)
        {
            case Kick:
            {
                const float f = freq * (1.0f + (0.5f + 6.0f * punch) * pEnv);
                s = std::sin (kTwoPi * advance (0, f)) * amp;
                s += f1.process (noise.next()) * clickEnv * (0.15f + 0.6f * tone) * (0.4f + 1.2f * punch);
                s = std::tanh (s * (1.2f + 2.0f * tone));
                pEnv *= pCoef; amp *= ampCoef; clickEnv *= clickCoef;
                break;
            }

            case Snare:
            {
                const float f = freq * (1.0f + punch * pEnv);
                const float body = 0.6f * std::sin (kTwoPi * advance (0, f))
                                 + 0.4f * std::sin (kTwoPi * advance (1, f * 1.78f));
                const float n = f2.process (f1.process (noise.next()));
                s = 0.8f * (body * amp * (1.0f - 0.6f * tone) + n * env2 * (0.5f + 1.0f * tone));
                pEnv *= pCoef; amp *= ampCoef; env2 *= env2Coef;
                break;
            }

            case Clap:
            {
                // three quick re-triggers then a tail, like a hand clap
                static constexpr float burstTimes[] = { 0.0f, 0.011f, 0.023f, 0.034f };
                for (int i = 0; i < 4; ++i)
                {
                    const int bt = (int) (burstTimes[i] * sr);
                    if (t == bt)
                    {
                        amp = 1.0f;
                        if (i == 3) env2 = 1.0f;
                    }
                }
                const float n = f2.process (f1.process (noise.next()));
                s = n * (amp + 0.8f * env2) * 2.2f;
                amp *= ampCoef; env2 *= env2Coef;
                break;
            }

            case ClosedHat:
            case OpenHat:
            {
                // six detuned square oscillators at TR-808 hi-hat ratios
                static constexpr float freqs[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
                float metal = 0.0f;
                for (int i = 0; i < 6; ++i)
                    metal += advance (i, freqs[i] * ratio * 1.6f) < 0.5f ? 1.0f : -1.0f;
                metal = metal / 6.0f + 0.25f * noise.next();
                s = f2.process (f1.process (metal)) * amp * 2.5f;
                amp *= ampCoef;
                break;
            }

            case Tom:
            {
                const float f = freq * (1.0f + 1.2f * punch * pEnv);
                s = std::sin (kTwoPi * advance (0, f))
                  + tone * 0.3f * std::sin (kTwoPi * advance (1, f * 1.5f));
                s = s * amp + noise.next() * clickEnv * 0.3f;
                s = std::tanh (s * 1.3f);
                pEnv *= pCoef; amp *= ampCoef; clickEnv *= clickCoef;
                break;
            }

            case Rim:
            {
                s = 0.6f * std::sin (kTwoPi * advance (0, freq))
                  + 0.4f * std::sin (kTwoPi * advance (1, freq * 0.28f))
                  + 0.5f * f2.process (noise.next());
                s = std::tanh (f1.process (s) * amp * 3.0f) * 0.7f;
                amp *= ampCoef;
                break;
            }

            case Cowbell:
            {
                const float sq1 = advance (0, 540.0f * ratio) < 0.5f ? 1.0f : -1.0f;
                const float sq2 = advance (1, 800.0f * ratio) < 0.5f ? 1.0f : -1.0f;
                s = f1.process ((sq1 + sq2) * 0.5f) * (0.65f * amp + 0.35f * env2) * 1.6f;
                amp *= ampCoef; env2 *= env2Coef;
                break;
            }
        }

        if (id == Clap || id == ClosedHat || id == OpenHat || id == Rim || id == Cowbell)
        {
            s *= 1.0f + (punch - 0.5f) * 2.0f * clickEnv;   // punch: emphasise or soften the attack
            clickEnv *= clickCoef;
        }

        if (grit > 0.001f)
        {
            if (++holdCount >= holdLen) { holdCount = 0; held = s; }   // sample-rate reduction
            s = std::round (held * crushLevels) / crushLevels;          // bit reduction
            const float k = 1.0f + 3.0f * grit;
            s = std::tanh (s * k) / std::tanh (k) * (1.0f + 0.3f * grit);
        }

        ++t;
        const bool clapWaiting = (id == Clap && tSec < 0.04f);
        if (! clapWaiting && amp < 1.0e-4f && env2 < 1.0e-4f && t > 64)
            active = false;
        if (id != Snare && id != Clap && id != Cowbell && amp < 1.0e-4f && t > 64)
            active = false;

        return s * vel;
    }

private:
    // returns current phase (0..1) then advances it
    float advance (int i, float f)
    {
        const float p = phase[i];
        phase[i] += f / sr;
        phase[i] -= std::floor (phase[i]);
        return p;
    }

    int id = 0;
    float sr = 44100.0f;
    bool active = false;
    int64_t t = 0;
    float vel = 1, tone = 0.5f, ratio = 1, freq = 100, punch = 0.5f, grit = 0.0f;
    int holdLen = 1, holdCount = 0;
    float held = 0.0f, crushLevels = 32768.0f;
    float amp = 0, ampCoef = 0, env2 = 0, env2Coef = 0;
    float pEnv = 0, pCoef = 0, clickEnv = 0, clickCoef = 0;
    float phase[6] {};
    Biquad f1, f2, f3;
    Noise noise;
};

class DrumEngine
{
public:
    VoiceParams params[kNumVoices];
    float drive = 0.0f;     // 0..1
    float outputGain = 1.0f; // linear

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int i = 0; i < kNumVoices; ++i)
            voices[i].prepare (i, sr);
    }

    void trigger (int v, float velocity)
    {
        if (v < 0 || v >= kNumVoices)
            return;
        if (v == ClosedHat)
            voices[OpenHat].choke();
        voices[v].trigger (velocity, params[v]);
    }

    bool anyActive() const
    {
        for (const auto& v : voices)
            if (v.isActive()) return true;
        return false;
    }

    // Sum of all voices, before the bus drive and output gain
    void renderDry (float& left, float& right)
    {
        float l = 0.0f, r = 0.0f;
        for (int i = 0; i < kNumVoices; ++i)
        {
            if (! voices[i].isActive())
                continue;
            const float s = voices[i].render() * params[i].level;
            const float angle = (std::clamp (params[i].pan, -1.0f, 1.0f) + 1.0f) * (kTwoPi / 8.0f);
            l += s * std::cos (angle) * 1.41421356f;
            r += s * std::sin (angle) * 1.41421356f;
        }
        left = l;
        right = r;
    }

    // Bus drive (soft saturation) and output gain
    void finish (float& left, float& right) const
    {
        if (drive > 0.001f)
        {
            const float k = 1.0f + drive * 5.0f;
            const float norm = 1.0f / std::tanh (k);
            left  = std::tanh (left * k) * norm;
            right = std::tanh (right * k) * norm;
        }
        left  *= outputGain;
        right *= outputGain;
    }

    void renderSample (float& left, float& right)
    {
        renderDry (left, right);
        finish (left, right);
    }

private:
    float sr = 44100.0f;
    DrumVoice voices[kNumVoices];
};

// Steps are 16th notes (0.25 quarter notes). Calls fn(stepIndex 0..15, ppqOfStep)
// for every step that falls in [ppqStart, ppqEnd). Swing (0..0.5) delays odd steps.
// Stateless, so it stays correct when the host jumps or loops.
template <typename Fn>
void forEachStepInRange (double ppqStart, double ppqEnd, double swing, Fn&& fn)
{
    const long long kStart = (long long) std::floor (ppqStart * 4.0) - 1;
    const long long kEnd   = (long long) std::floor (ppqEnd * 4.0);
    for (long long k = kStart; k <= kEnd; ++k)
    {
        const double stepPpq = ((double) k + ((k & 1) ? swing : 0.0)) * 0.25;
        if (stepPpq >= ppqStart && stepPpq < ppqEnd)
            fn ((int) (((k % kNumSteps) + kNumSteps) % kNumSteps), stepPpq);
    }
}

} // namespace pk
