// Solstice audio engine: 4-operator FM synth -> band vocoder -> filter -> drive ->
// three-band squash -> output, plus a clean sub. No allocation, no framework.
#pragma once
#include "Macros.h"

#ifdef SOL_WASM
extern "C" { double sin(double); double cos(double); double tan(double); double exp(double);
             double pow(double,double); double log2(double); }
#else
 #include <cmath>
#endif

namespace sol
{
constexpr float kPi = 3.14159265358979f;
inline float fsin (float x) { return (float) ::sin ((double) x); }
inline float fcos (float x) { return (float) ::cos ((double) x); }
inline float ftan (float x) { return (float) ::tan ((double) x); }
inline float fexp (float x) { return (float) ::exp ((double) x); }
inline float exp2f_ (float x) { return (float) ::pow (2.0, (double) x); }
inline float fpow (float a, float b) { return (float) ::pow ((double) a, (double) b); }
inline float flog2 (float x) { return (float) ::log2 ((double) x); }
inline float fabs_ (float x) { return x < 0 ? -x : x; }
#ifdef SOL_WASM
inline float fsqrt (float x) { return __builtin_sqrtf (x); }
#else
inline float fsqrt (float x) { return std::sqrt (x); }
#endif
template <class T> T clampv (T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
inline float maxf (float a, float b) { return a > b ? a : b; }
inline float minf (float a, float b) { return a < b ? a : b; }
inline float wrap01 (float x) { int i = (int) x; x -= (float) i; return x < 0 ? x + 1.0f : x; }
inline float tanhA (float x) { x = clampv (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float dbToGain (float d) { return fpow (10.0f, d * 0.05f); }
inline float gainToDb (float g) { return 6.0206f * flog2 (g + 1.0e-7f); }

// ---------------------------------------------------------------- building blocks
struct Tables
{
    static constexpr int N = 2048;
    float w[4][N + 1];
    Tables()
    {
        for (int t = 0; t < 4; ++t)
        {
            float peak = 0;
            for (int i = 0; i <= N; ++i) w[t][i] = 0;
            for (int h = 1; h <= 16; ++h)
            {
                float a = 0;
                const float lanczos = fsin (kPi * h / 17.0f) / (kPi * h / 17.0f);
                if (t == 0) a = h == 1 ? 1.0f : 0.0f;
                if (t == 1) a = lanczos / (float) h;
                if (t == 2) a = (h & 1) ? lanczos / (float) h : 0.0f;
                if (t == 3) a = fexp (-0.5f * (h - 8.0f) * (h - 8.0f) / 5.0f) + (h == 1 ? 0.35f : 0.0f);
                if (a != 0.0f)
                    for (int i = 0; i < N; ++i) w[t][i] += a * fsin (2 * kPi * (float) ((h * i) % N) / N);
            }
            for (int i = 0; i < N; ++i) peak = maxf (peak, fabs_ (w[t][i]));
            for (int i = 0; i < N; ++i) w[t][i] /= peak;
            w[t][N] = w[t][0];
        }
    }
    float get (int t, float phase) const
    {
        const float x = wrap01 (phase) * N;
        const int i = clampv ((int) x, 0, N - 1);
        const float f = x - (float) i;
        return w[t][i] + f * (w[t][i + 1] - w[t][i]);
    }
};

inline float driveShape (const Tables& tab, float x, int type)
{
    switch (type)
    {
        case 0:  return tanhA (x + 0.15f) - 0.14888f;
        case 1:  return clampv (x, -0.85f, 0.85f);
        case 2:  return tab.get (0, x * 0.16f);
        default: return tanhA (0.55f * x + 0.75f * fabs_ (x) - 0.25f);
    }
}

struct Rng { unsigned s = 22222; float next() { s = s * 196314165u + 907633515u; return (float) (int) s * 4.6566129e-10f; } };

struct Biquad
{
    float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    void bandpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * clampv (f, 10.0f, sr * 0.45f) / sr, al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b0 = al * n; b1 = 0; b2 = -al * n; a1 = -2 * fcos (w) * n; a2 = (1 - al) * n;
    }
    void lowpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * f / sr, c = fcos (w), al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b1 = (1 - c) * n; b0 = b2 = b1 * 0.5f; a1 = -2 * c * n; a2 = (1 - al) * n;
    }
    void highpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * f / sr, c = fcos (w), al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b1 = -(1 + c) * n; b0 = b2 = -b1 * 0.5f; a1 = -2 * c * n; a2 = (1 - al) * n;
    }
};
struct BqState
{
    float z1 = 0, z2 = 0;
    float run (const Biquad& c, float x)
    {
        const float y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }
};

// 47-tap half-band FIR for 2x over/undersampling
struct HalfBand
{
    static constexpr int T = 47, H = 23;
    float c[T];
    HalfBand()
    {
        float sum = 0;
        for (int i = 0; i < T; ++i)
        {
            const int k = i - H;
            const float s = k == 0 ? 0.5f : fsin (kPi * k * 0.5f) / (kPi * k);
            const float r = 2 * kPi * (float) i / (T - 1);
            const float win = 0.35875f - 0.48829f * fcos (r) + 0.14128f * fcos (2 * r) - 0.01168f * fcos (3 * r);
            c[i] = (k != 0 && (k & 1) == 0) ? 0.0f : s * win;
            sum += c[i];
        }
        for (auto& v : c) v /= sum;
    }
};
struct HbState
{
    float d[HalfBand::T * 2] = {}; int p = 0;
    void push (float x) { p = p == 0 ? HalfBand::T - 1 : p - 1; d[p] = d[p + HalfBand::T] = x; }
    float read (const HalfBand& h) const
    {
        const float* x = d + p; float y = h.c[HalfBand::H] * x[HalfBand::H];
        for (int i = 0; i < HalfBand::H; i += 2) y += h.c[i] * (x[i] + x[HalfBand::T - 1 - i]);
        return y;
    }
};

struct Env   // linear attack, exponential decay and release
{
    enum { Idle, Att, Dec, Rel } st = Idle;
    float v = 0;
    void on()  { st = Att; }
    void off() { if (st != Idle) st = Rel; }
    float next (float a, float d, float s, float r)
    {
        switch (st)
        {
            case Att: v += a; if (v >= 1) { v = 1; st = Dec; } break;
            case Dec: v += (s - v) * d; break;
            case Rel: v -= v * r; if (v < 1.0e-4f) { v = 0; st = Idle; } break;
            case Idle: break;
        }
        return v;
    }
};

// Vowels ordered so the tongue moves smoothly: oo, oh, ah, eh, ee
inline const float kVowels[5][3] = { {300,870,2240}, {450,800,2540}, {730,1090,2440}, {530,1840,2480}, {270,2290,3010} };

// ---------------------------------------------------------------- engine
class Engine
{
public:
    static constexpr int Chunk = 16, MaxVoices = 8, MaxUni = 5, MaxBands = 32, LatencySamples = 35;

    void prepare (float sampleRate)
    {
        sr = sampleRate; sr2 = sr * 2;
        reset();
        for (int p = 0; p < NumParams; ++p) { target[p] = base[p] = cur[p] = kParams[p].def; }
        xLo.lowpass (150, 0.7071f, sr); xLoH.highpass (150, 0.7071f, sr);
        xHi.highpass (2400, 0.7071f, sr); xHiL.lowpass (2400, 0.7071f, sr);
        sideHp.highpass (220, 0.7071f, sr);
        bandsDirty = true;
    }

    void reset()
    {
        for (auto& v : voices) v = Voice();
        held = 0; lfoPhase = 0; modEnv = 0; bend = 0; wheel = 0; agc = 0; crushPh = 0;
        for (auto& f : voxA) for (auto& s : f) s = BqState();
        for (auto& c : voxS) for (auto& f : c) for (auto& s : f) s = BqState();
        for (int b = 0; b < MaxBands; ++b) env[b] = gain[b] = 0;
        for (auto& s : throat) s = BqState();
        for (int c = 0; c < 2; ++c)
        {
            hbDown[c] = hbUp[c] = hbDown2[c] = HbState(); f1[c] = f2[c] = 0; crushHold[c] = 0;
            for (auto& s : xs[c]) s = BqState();
            hpS[c] = BqState(); dc[c] = dcx[c] = 0;
        }
        for (auto& e : sqEnv) e = 0;
        for (auto& g : sqGain) g = 1;
        for (auto& x : wbuf) x = 0;
        for (auto& l : rv) for (auto& x : l) x = 0;
        for (auto& x : rvLp) x = 0;
        subPhase = 0; subAmp = 0; throatPhase = 0; mPh = 0; mFb = 0; sideS = BqState();
    }

    void setParam (int p, float v) { if (p >= 0 && p < NumParams) target[p] = clampv (v, kParams[p].min, kParams[p].max); }
    void snapParams() { for (int p = 0; p < NumParams; ++p) base[p] = cur[p] = target[p]; bandsDirty = true; }
    // ---- matrix: each entry lets one mover push one control, in fractions of its travel
    enum Mover { Wobble, Hit, Wheel, Velocity, NumMovers };
    struct Mod { int mover, param; float amount; };
    static constexpr int MaxMods = 24;
    void setMods (const Mod* m, int n) { numMods = clampv (n, 0, (int) MaxMods); for (int i = 0; i < numMods; ++i) mods[i] = m[i]; }

    void setTempo (float bpm) { if (bpm > 20 && bpm < 400) tempo = bpm; }
    void setBend (float semis) { bend = semis; }
    void setWheel (float v) { wheel = clampv (v, 0.0f, 1.0f); }

    void noteOn (int note, float vel)
    {
        const int mode = (int) target[P_Mode];
        if (held < 32) stack[held++] = { note, vel };
        const bool legato = mode == 1 && held > 1;
        Voice* v = &voices[0];
        if (mode == 2)
        {
            // as many at once as you asked for: a free one, or the oldest
            v = nullptr; const int most = clampv ((int) target[P_Poly], 1, (int) MaxVoices);
            for (int i = 0; i < most; ++i) if (voices[i].env.st == Env::Idle) { v = &voices[i]; break; }
            if (v == nullptr) { v = &voices[0]; for (int i = 1; i < most; ++i) if (voices[i].age < v->age) v = &voices[i]; }
        }
        const bool fresh = v->env.st == Env::Idle, slide = target[P_GlideOn] > 0.5f && ageCounter > 0; const float from = lead->pitch;
        v->note = note; v->vel = vel; v->age = ++ageCounter; v->gate = true;
        if (fresh || mode == 2) v->pitch = slide ? from : (float) note;      // gliding on every note starts from the last one played
        if (fresh)
            for (int u = 0; u < MaxUni; ++u)
                for (int o = 0; o < 4; ++o) { v->ph[u][o] = u == 0 ? 0.0f : wrap01 (0.37f * u); v->fb[u] = 0; }
        if (! legato) { v->env.on(); modEnv = 1; lfoPhase = 0; rndA = rndB = rng.next(); }
        lead = v;
    }

    void noteOff (int note)
    {
        int w = 0;
        for (int i = 0; i < held; ++i) if (stack[i].note != note) stack[w++] = stack[i];
        const bool removed = w != held; held = w;
        if (! removed) return;
        if ((int) target[P_Mode] == 2)
        {
            for (auto& v : voices) if (v.gate && v.note == note) { v.gate = false; v.env.off(); }
        }
        else
        {
            for (int i = 1; i < MaxVoices; ++i) if (voices[i].gate) { voices[i].gate = false; voices[i].env.off(); }
            if (held > 0) { voices[0].note = stack[held - 1].note; voices[0].vel = stack[held - 1].vel; }
            else { voices[0].gate = false; voices[0].env.off(); }
        }
    }
    void allOff() { held = 0; for (auto& v : voices) { v.gate = false; v.env.off(); } }

    // in: mono voice signal for "Audio in" (may be null). Any block length.
    void process (const float* in, float* L, float* R, int n)
    {
        while (n > 0)
        {
            const int m = n < Chunk ? n : Chunk;
            chunk (in, L, R, m);
            if (in) in += m;
            L += m; R += m; n -= m;
        }
    }

    // for the display
    float vowelNow = 0;
    int   bandCount = 24;
    float gain[MaxBands] = {};
    float level = 0;
    float lfoNow = 0, phaseNow = 0;
    float biteNow() const { return modEnv; }

private:
    struct Voice
    {
        Env env; int note = 0; float vel = 0, pitch = 0; bool gate = false; unsigned age = 0;
        float ph[MaxUni][4] = {}, fb[MaxUni] = {}, buzz[MaxUni] = {};
    };
    struct Held { int note; float vel; };

    float lfoValue (float ph, int shape) const   // 0..1
    {
        switch (shape)
        {
            case 0: return 0.5f - 0.5f * tab.get (0, ph + 0.25f);
            case 1: return ph < 0.5f ? ph * 2 : 2 - ph * 2;
            // short ramps at the jump keep these click-free
            case 2: return ph < 0.03f ? ph / 0.03f : 1 - (ph - 0.03f) / 0.97f;
            case 3: return ph > 0.97f ? (1 - ph) / 0.03f : ph / 0.97f;
            case 4: return ph < 0.03f ? ph / 0.03f : ph < 0.5f ? 1.0f : ph < 0.53f ? 1 - (ph - 0.5f) / 0.03f : 0.0f;
            default: { const float t = minf (ph / 0.1f, 1.0f); return 0.5f + 0.5f * (rndA + (rndB - rndA) * t); }
        }
    }

    static float polyBlep (float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1; }
        if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
        return 0;
    }

    void updateBands()
    {
        const int   nb = (int) (cur[P_Bands] + 0.5f);
        const float sh = exp2f_ (cur[P_Shift] / 12.0f);
        if (! bandsDirty && nb == bandCount && fabs_ (sh - lastShift) < 1.0e-4f) return;
        if (nb != bandCount)
            for (int b = nb; b < MaxBands; ++b)
                { env[b] = gain[b] = 0; for (int s = 0; s < 2; ++s) { voxA[b][s] = BqState(); voxS[0][b][s] = voxS[1][b][s] = BqState(); } }
        bandCount = nb; lastShift = sh; bandsDirty = false;
        const float lo = 110, hi = 9000, oct = flog2 (hi / lo), sp = oct / (nb - 1);
        const float q = 0.75f / (exp2f_ (sp * 0.5f) - exp2f_ (-sp * 0.5f));
        for (int b = 0; b < nb; ++b)
        {
            const float f = lo * exp2f_ (sp * b);
            anaC[b].bandpass (f, q, sr);
            synC[b].bandpass (f * sh, q, sr);
        }
    }

    void chunk (const float* in, float* outL, float* outR, int n)
    {
        // ---- parameters and modulation (once per chunk)
        const float ps = 1 - fexp (-(float) n / (0.012f * sr));
        for (int p = 0; p < NumParams; ++p)
            cur[p] = base[p] = isStepped (p) ? target[p] : base[p] + (target[p] - base[p]) * ps;
        if (numMods > 0)
        {
            const float from[NumMovers] = { lfoNow, modEnv, wheel, lead->vel };
            float move[NumParams] = {};
            for (int i = 0; i < numMods; ++i) move[mods[i].param] += from[mods[i].mover] * mods[i].amount;
            for (int i = 0; i < numMods; ++i)
            {
                const int p = mods[i].param;
                if (move[p] != 0) { cur[p] = fromNorm (p, toNorm (p, base[p]) + move[p]); move[p] = 0; }
            }
        }

        static const float beats[10] = { 4, 2, 4.0f / 3, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
        lfoPhase += (float) n / sr * tempo / 60.0f / beats[clampv ((int) cur[P_LfoRate], 0, 9)];
        if (lfoPhase >= 1) { lfoPhase = wrap01 (lfoPhase); rndA = rndB; rndB = rng.next(); }
        const float lfo = lfoValue (lfoPhase, (int) cur[P_LfoShape]);
        lfoNow = lfo; phaseNow = lfoPhase;
        modEnv *= fexp (-(float) n / (cur[P_ModDecay] * 0.001f * sr * 0.4f));

        const float vowel = clampv (cur[P_Vowel] + lfo * cur[P_LfoVowel] + modEnv * cur[P_ModVowel], 0.0f, 4.0f);
        vowelNow += (vowel - vowelNow) * (1 - fexp (-(float) n / (0.004f * sr)));
        const float fmTo = clampv (cur[P_Fm] + lfo * cur[P_LfoFm] + modEnv * cur[P_ModFm] , 0.0f, 1.5f);
        const float fmFrom = fmLast; fmLast = fmTo;

        updateBands();

        // ---- FM voices at 2x
        const int n2 = n * 2;
        float bl[Chunk * 2] = {}, br[Chunk * 2] = {}, zl[Chunk * 2] = {}, zr[Chunk * 2] = {};
        const float aA = 1.0f / (maxf (cur[P_Attack], 0.5f) * 0.001f * sr2);
        const float aD = 1 - fexp (-1 / (cur[P_Decay] * 0.001f * sr2 * 0.35f));
        const float aR = 1 - fexp (-1 / (cur[P_Release] * 0.001f * sr2 * 0.25f));
        const float gl = cur[P_Glide] < 1 ? 1.0f : 1 - fexp (-(float) n / (cur[P_Glide] * 0.001f * sr * 0.35f));
        const float pmod = bend + modEnv * cur[P_ModPitch] + 12 * cur[P_Octave] + cur[P_Tune];
        for (auto& v : voices)
        {
            if (v.env.st == Env::Idle) continue;
            v.pitch += ((float) v.note - v.pitch) * gl;
            renderVoice (v, 440 * exp2f_ ((v.pitch + pmod - 69) / 12), fmFrom, fmTo, aA, aD, aR, bl, br, zl, zr, n2);
        }

        float l[Chunk], r[Chunk], cl[Chunk], cr[Chunk];
        const float buzz = cur[P_Buzz];
        for (int i = 0; i < n; ++i)
        {
            // dry FM and the vocoder carrier (FM + buzz) share one downsampler pair each
            hbDown[0].push (bl[2 * i]); hbDown[0].push (bl[2 * i + 1]); l[i] = hbDown[0].read (hb) + 1.0e-12f * rng.next();   // the noise floor stops denormals
            hbDown[1].push (br[2 * i]); hbDown[1].push (br[2 * i + 1]); r[i] = hbDown[1].read (hb) + 1.0e-12f * rng.next();
            cl[i] = l[i] * (1 - 0.6f * buzz) + 0.5f * (zl[2 * i] + zl[2 * i + 1]) * buzz;
            cr[i] = r[i] * (1 - 0.6f * buzz) + 0.5f * (zr[2 * i] + zr[2 * i + 1]) * buzz;
        }

        const float leadF = 440 * exp2f_ ((lead->pitch + pmod - 69) / 12);
        vocoder (in, l, r, cl, cr, n, leadF, lfo);
        filterStage (l, r, n, lfo);
        driveStage (l, r, n);
        squashStage (l, r, n);
        outputStage (l, r, outL, outR, n, leadF);
    }

    void renderVoice (Voice& v, float freq, float fm0, float fm1, float aA, float aD, float aR,
                      float* bl, float* br, float* zl, float* zr, int n2)
    {
        const int uni = clampv ((int) (cur[P_Unison] + 0.5f), 1, MaxUni), algo = (int) cur[P_Algo];
        // less modulation as notes rise: keeps high notes from turning to aliasing
        const float key = minf (1.0f, fsqrt (130.0f / maxf (freq, 20.0f)) * 1.1f);
        const float ratio[4] = { cur[P_R1], cur[P_R2], cur[P_R3], cur[P_R4] };
        const float lv[4]    = { cur[P_L1], cur[P_L2] , cur[P_L3], cur[P_L4] };
        const int   wv[4]    = { (int) cur[P_W1], (int) cur[P_W2], (int) cur[P_W3], (int) cur[P_W4] };
        const float fbk = cur[P_Feedback] * cur[P_Feedback] * 0.45f;
        const float ug = 0.5f / fsqrt ((float) uni);
        float envBuf[Chunk * 2];
        for (int i = 0; i < n2; ++i) envBuf[i] = v.env.next (aA, aD, cur[P_Sustain], aR) * (0.35f + 0.65f * v.vel);

        for (int u = 0; u < uni; ++u)
        {
            const float pos = uni == 1 ? 0.0f : 2.0f * u / (uni - 1) - 1;
            const float f = freq * exp2f_ (pos * cur[P_Detune] / 1200.0f);
            const float gL = ug * (1 - 0.7f * maxf (pos, 0.0f)), gR = ug * (1 + 0.7f * minf (pos, 0.0f));
            float inc[4]; bool on[4];
            for (int o = 0; o < 4; ++o) { inc[o] = minf (f * ratio[o] / sr2, 0.45f); on[o] = lv[o] > 0.0005f; }
            float* ph = v.ph[u]; float fb = v.fb[u], bz = v.buzz[u];
            const float bi = minf (f / sr2, 0.45f), step = (fm1 - fm0) / n2;
            float fm = fm0;
            for (int i = 0; i < n2; ++i)
            {
                fm += step;
                const float ix = fm * key * 1.6f;     // peak phase deviation in cycles
                const float o4 = on[3] ? lv[3] * tab.get (wv[3], ph[3] + fb * fbk) : 0.0f;
                fb = 0.5f * (fb + o4);
                float o3, o2, o1, y;
                switch (algo)
                {
                    case 0:  o3 = lv[2] * tab.get (wv[2], ph[2] + ix * o4); o2 = lv[1] * tab.get (wv[1], ph[1] + ix * o3);
                             y = lv[0] * tab.get (wv[0], ph[0] + ix * o2); break;
                    case 1:  o3 = lv[2] * tab.get (wv[2], ph[2]); o2 = lv[1] * tab.get (wv[1], ph[1] + ix * (o3 + o4));
                             y = lv[0] * tab.get (wv[0], ph[0] + ix * o2); break;
                    case 2:  o3 = lv[2] * tab.get (wv[2], ph[2] + ix * o4); o2 = lv[1] * tab.get (wv[1], ph[1]);
                             y = 0.65f * (lv[0] * tab.get (wv[0], ph[0] + ix * o2) + o3); break;
                    case 3:  o3 = lv[2] * tab.get (wv[2], ph[2]); o2 = lv[1] * tab.get (wv[1], ph[1]);
                             y = lv[0] * tab.get (wv[0], ph[0] + ix * (o2 + o3 + o4) * 0.7f); break;
                    case 4:  o3 = lv[2] * tab.get (wv[2], ph[2] + ix * o4); o2 = lv[1] * tab.get (wv[1], ph[1] + ix * o3);
                             o1 = lv[0] * tab.get (wv[0], ph[0] + ix * o3); y = 0.65f * (o1 + o2); break;
                    default: o3 = lv[2] * tab.get (wv[2], ph[2]); o2 = lv[1] * tab.get (wv[1], ph[1]);
                             y = 0.5f * (lv[0] * tab.get (wv[0], ph[0] + ix * o4) + o2 + o3 + o4); break;
                }
                for (int o = 0; o < 4; ++o) { ph[o] += inc[o]; if (ph[o] >= 1) ph[o] -= 1; }
                bz += bi; if (bz >= 1) bz -= 1;
                const float saw = 2 * bz - 1 - polyBlep (bz, bi);
                const float e = envBuf[i];
                bl[i] += y * e * gL;   br[i] += y * e * gR;
                zl[i] += saw * e * gL; zr[i] += saw * e * gR;
            }
            v.fb[u] = fb; v.buzz[u] = bz;
        }
    }

    void vocoder (const float* in, float* l, float* r, const float* cl, const float* cr, int n, float f0, float lfo)
    {
        const int src = (int) cur[P_VocSource];
        const float mix = cur[P_VocMix];
        float mod[Chunk];
        if (src == 2) { for (int i = 0; i < n; ++i) mod[i] = (in ? in[i] : 0.0f) + 1.0e-9f * rng.next(); }
        else
        {
            // keep the voice's own pitch above 90 Hz so every formant has harmonics to work with
            float tf = clampv (f0, 10.0f, 2000.0f); while (tf < 90) tf *= 2;
            const float inc = tf / sr;
            if (src == 0)
            {
                const int k = clampv ((int) vowelNow, 0, 3); const float t = vowelNow - (float) k;
                static const float amp[4] = { 1.0f, 0.8f, 0.45f, 0.2f };
                Biquad fc[4];
                for (int j = 0; j < 4; ++j)
                {
                    const float f = j == 3 ? 3600.0f : kVowels[k][j] * fpow (kVowels[k + 1][j] / kVowels[k][j], t);
                    fc[j].bandpass (f, 5.0f + j * 1.5f, sr);
                }
                for (int i = 0; i < n; ++i)
                {
                    throatPhase += inc; if (throatPhase >= 1) throatPhase -= 1;
                    const float ex = 2 * throatPhase - 1 - polyBlep (throatPhase, inc) + 0.04f * rng.next();
                    float y = 0.03f * ex;
                    for (int j = 0; j < 4; ++j) y += amp[j] * (1.0f + j) * throat[j].run (fc[j], ex);
                    mod[i] = y;
                }
            }
            else
            {
                const float idx = 0.08f + 0.28f * vowelNow;
                for (int i = 0; i < n; ++i)
                {
                    mPh += inc; if (mPh >= 1) mPh -= 1;
                    const float m = tab.get (0, mPh * 2 + 0.12f * mFb); mFb = m;
                    mod[i] = tab.get (0, mPh + idx * m * (0.6f + 0.4f * lfo));
                }
            }
        }

        // level the voice so quiet and loud takes drive the bands alike
        float pw = 0; for (int i = 0; i < n; ++i) pw += mod[i] * mod[i];
        pw /= n;
        agc += (pw - agc) * (1 - fexp (-(float) n / ((pw > agc ? 0.01f : 0.4f) * sr)));
        const float norm = 1 / fsqrt (agc + 1.0e-5f);

        const float at = 1 - fexp (-1 / (cur[P_VocAtk] * 0.001f * sr)), re = 1 - fexp (-1 / (cur[P_VocRel] * 0.001f * sr));
        float peak = 1.0e-6f;
        for (int b = 0; b < bandCount; ++b)
        {
            float e = env[b];
            for (int i = 0; i < n; ++i)
            {
                const float x = fabs_ (voxA[b][1].run (anaC[b], voxA[b][0].run (anaC[b], mod[i] * norm)));
                e += (x - e) * (x > e ? at : re);
            }
            env[b] = e + 1.0e-15f; peak = maxf (peak, e);
        }
        const float make = 1.5f * fsqrt ((float) bandCount), ex = 1.6f * cur[P_Bite];
        float wl[Chunk] = {}, wr[Chunk] = {};
        const float nz = cur[P_Noise] * 0.35f * minf (1.0f, lead->env.v * 1.5f);
        float xl[Chunk], xr[Chunk];
        for (int i = 0; i < n; ++i) { xl[i] = cl[i] + nz * rng.next(); xr[i] = cr[i] + nz * rng.next(); }
        for (int b = 0; b < bandCount; ++b)
        {
            // articulation: push weak bands down against the strongest one
            const float rel = env[b] / peak;
            const float tilt = 1 + 1.2f * (float) b / bandCount;       // FM carriers fall off with frequency
            const float to = make * env[b] * tilt * (ex > 0.01f ? fpow (rel + 1.0e-6f, ex) * (1 + ex * 0.5f) : 1.0f);
            float g = gain[b]; const float st = (to - g) / n;
            for (int i = 0; i < n; ++i)
            {
                g += st;
                wl[i] += g * voxS[0][b][1].run (synC[b], voxS[0][b][0].run (synC[b], xl[i]));
                wr[i] += g * voxS[1][b][1].run (synC[b], voxS[1][b][0].run (synC[b], xr[i]));
            }
            gain[b] = to;
        }
        const float dry = fcos (mix * kPi * 0.5f), wet = fsin (mix * kPi * 0.5f);
        for (int i = 0; i < n; ++i) { l[i] = l[i] * dry + wl[i] * wet; r[i] = r[i] * dry + wr[i] * wet; }
    }

    void filterStage (float* l, float* r, int n, float lfo)
    {
        const int type = (int) cur[P_FiltType];
        const float fc = clampv (cur[P_Cutoff] * exp2f_ (lfo * cur[P_LfoCut]), 30.0f, minf (18000.0f, sr * 0.45f));
        const float g1 = ftan (kPi * fc / sr); if (svfG <= 0) svfG = g1;
        const float gs = (g1 - svfG) / n, k = 2 - 1.85f * cur[P_Reso];
        for (int i = 0; i < n; ++i)
        {
            svfG += gs; const float a1 = 1 / (1 + svfG * (svfG + k)), a2 = svfG * a1, a3 = svfG * a2;
            float* x[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                const float v0 = x[c][i], v3 = v0 - f2[c], v1 = a1 * f1[c] + a2 * v3, v2 = f2[c] + a2 * f1[c] + a3 * v3;
                f1[c] = 2 * v1 - f1[c]; f2[c] = 2 * v2 - f2[c];
                switch (type) { case 1: x[c][i] = v2; break; case 2: x[c][i] = v1 * k; break;
                                case 3: x[c][i] = v0 - k * v1 - v2; break; case 4: x[c][i] = v0 - k * v1; break; default: break; }
            }
        }
    }

    void driveStage (float* l, float* r, int n)
    {
        const float g = dbToGain (cur[P_Drive]), post = 1 / fpow (g, 0.55f), cr = cur[P_Crush];
        const int type = (int) cur[P_DriveType];
        const float wet = minf (1.0f, cur[P_Drive] / 3), q = exp2f_ (12 - 9 * cr), hold = exp2f_ (-4.5f * cr);
        for (int i = 0; i < n; ++i)
        {
            float* x[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                float s[2];
                hbUp[c].push (x[c][i] * 2); s[0] = hbUp[c].read (hb);
                hbUp[c].push (0);           s[1] = hbUp[c].read (hb);
                for (float& v : s) { v += wet * (driveShape (tab, v * g * 1.6f, type) * post - v); hbDown2[c].push (v); }
                float y = hbDown2[c].read (hb);
                const float o = y - dcx[c] + 0.9985f * dc[c]; dcx[c] = y; dc[c] = o;
                x[c][i] = o;
            }
            if (cr > 0.002f)
            {
                crushPh += hold;
                if (crushPh >= 1)
                {
                    crushPh -= 1;
                    for (int c = 0; c < 2; ++c) { const float v = x[c][i] * q; crushHold[c] = (float) (int) (v + (v < 0 ? -0.5f : 0.5f)) / q; }
                }
                l[i] = crushHold[0]; r[i] = crushHold[1];
            }
        }
    }

    void squashStage (float* l, float* r, int n)
    {
        const float d = cur[P_Squash];
        float b[3][2][Chunk];
        float* x[2] = { l, r };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                BqState* s = xs[c]; const float in = x[c][i];
                const float lo = s[1].run (xLo, s[0].run (xLo, in)), up = s[3].run (xLoH, s[2].run (xLoH, in));
                b[0][c][i] = lo;
                b[1][c][i] = s[5].run (xHiL, s[4].run (xHiL, up));
                b[2][c][i] = s[7].run (xHi, s[6].run (xHi, up));
            }
        static const float makeup[3] = { 2.0f, 4.0f, 6.0f };
        for (int k = 0; k < 3; ++k)
        {
            float pk = 0; for (int i = 0; i < n; ++i) pk = maxf (pk, maxf (fabs_ (b[k][0][i]), fabs_ (b[k][1][i])));
            sqEnv[k] += (pk - sqEnv[k]) * (1 - fexp (-(float) n / ((pk > sqEnv[k] ? 0.004f : 0.07f) * sr)));
            const float db = gainToDb (sqEnv[k]);
            float gdb = makeup[k];
            if (db > -18) gdb -= (db + 18) * 0.8f;                                     // hold loud parts down
            else if (db < -30) gdb += minf ((-30 - db) * 0.6f, 14.0f) * clampv ((db + 75) / 20, 0.0f, 1.0f); // lift quiet detail
            const float to = dbToGain (gdb * d), st = (to - sqGain[k]) / n; float g = sqGain[k];
            for (int i = 0; i < n; ++i) { g += st; b[k][0][i] *= g; b[k][1][i] *= g; }
            sqGain[k] = to;
        }
        for (int i = 0; i < n; ++i) { l[i] = b[0][0][i] + b[1][0][i] + b[2][0][i]; r[i] = b[0][1][i] + b[1][1][i] + b[2][1][i]; }
    }

    void outputStage (const float* l, const float* r, float* outL, float* outR, int n, float f0)
    {
        const float sub = cur[P_Sub], width = cur[P_Width], space = cur[P_Space], g = dbToGain (cur[P_Out]);
        Biquad hp; hp.highpass (30 + 75 * minf (1.0f, sub * 4), 0.7071f, sr);    // make room for the sub
        const float sinc = minf (f0 * exp2f_ (cur[P_SubOct]) / sr, 0.4f);
        const float sTo = lead->env.v * (0.35f + 0.65f * lead->vel) * (f0 > 260 ? maxf (0.0f, 1 - (f0 - 260) / 200) : 1.0f);
        const float sSt = (sTo - subAmp) / n;
        const float dl = sr / 48000.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = hpS[0].run (hp, l[i]), b = hpS[1].run (hp, r[i]);
            // width goes only into the side channel, so mono playback is unchanged
            chor += 0.35f / sr; if (chor >= 1) chor -= 1;
            wbuf[wp] = 0.5f * (a + b);
            const float rd = (440 + 130 * tab.get (0, chor)) * dl; const int ri = (int) rd; const float fr = rd - (float) ri;
            const float d0 = wbuf[(wp - ri) & 4095], d1 = wbuf[(wp - ri - 1) & 4095];
            wp = (wp + 1) & 4095;
            const float side = sideS.run (sideHp, d0 + fr * (d1 - d0)) * width * 0.55f;
            a += side; b -= side;

            if (space > 0.001f || rvTail > 1.0e-6f)
            {
                static const int len[4] = { 1423, 1777, 2137, 2579 };
                float o[4];
                for (int k = 0; k < 4; ++k)
                {
                    const int ln = clampv ((int) (len[k] * dl), 16, RvMax - 1);
                    const float y = rv[k][(rvp - ln) & (RvMax - 1)];
                    rvLp[k] += (y - rvLp[k]) * 0.45f; o[k] = rvLp[k] * 0.84f;
                }
                const float h = 0.5f * (o[0] + o[1] + o[2] + o[3]);
                rv[0][rvp] = a - (o[0] - h) + 1e-18f; rv[1][rvp] = b - (o[1] - h);
                rv[2][rvp] = a - (o[2] - h); rv[3][rvp] = -b - (o[3] - h);
                rvp = (rvp + 1) & (RvMax - 1);
                rvTail += (fabs_ (h) - rvTail) * 0.0005f;
                a += space * 0.5f * (o[0] + o[2]); b += space * 0.5f * (o[1] - o[3]);
            }

            subPhase += sinc; if (subPhase >= 1) subPhase -= 1;
            subAmp += sSt;
            const float s = tanhA (1.4f * tab.get (0, subPhase) * subAmp) * sub * 0.62f;
            a = softClip ((a * 0.8f + s) * g); b = softClip ((b * 0.8f + s) * g);
            outL[i] = a; outR[i] = b;
            level += (maxf (fabs_ (a), fabs_ (b)) - level) * (fabs_ (a) > level ? 0.05f : 0.0003f);
        }
    }

    static float softClip (float x)   // straight below 0.7, never beyond 0.99
    {
        const float a = fabs_ (x); if (a < 0.7f) return x;
        const float y = 0.7f + 0.29f * tanhA ((a - 0.7f) / 0.29f);
        return x < 0 ? -y : y;
    }

    static constexpr int RvMax = 16384;
    Tables tab; HalfBand hb; Rng rng;
    float sr = 48000, sr2 = 96000, tempo = 140, bend = 0, wheel = 0;
    float target[NumParams] = {}, base[NumParams] = {}, cur[NumParams] = {};
    Mod mods[MaxMods] = {}; int numMods = 0;
    Voice voices[MaxVoices]; Voice* lead = &voices[0]; unsigned ageCounter = 0;
    Held stack[32]; int held = 0;
    float lfoPhase = 0, rndA = 0, rndB = 0, modEnv = 0, fmLast = 0;
    HbState hbDown[2], hbUp[2], hbDown2[2];
    bool bandsDirty = true; float lastShift = 0, agc = 0;
    Biquad anaC[MaxBands], synC[MaxBands]; BqState voxA[MaxBands][2], voxS[2][MaxBands][2], throat[4];
    float env[MaxBands] = {}, throatPhase = 0, mPh = 0, mFb = 0;
    float f1[2] = {}, f2[2] = {}, svfG = 0;
    float dc[2] = {}, dcx[2] = {}, crushPh = 0, crushHold[2] = {};
    Biquad xLo, xLoH, xHi, xHiL, sideHp; BqState xs[2][8], hpS[2], sideS;
    float sqEnv[3] = {}, sqGain[3] = { 1, 1, 1 };
    float subPhase = 0, subAmp = 0, chor = 0, wbuf[4096] = {}; int wp = 0;
    float rv[4][RvMax] = {}, rvLp[4] = {}, rvTail = 0; int rvp = 0;
};
} // namespace sol
