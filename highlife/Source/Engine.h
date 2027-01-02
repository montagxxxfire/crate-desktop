// Highlife's sound engine: two wide waves and a struck layer, a bright filter for every note, air, then drive, crush, chorus, echo, a hall
// that can shimmer, and a duck. A phrase plays the notes of the chord you hold. No allocation while playing, no framework.
#pragma once
#include "Dsp.h"

namespace hil
{
// what each strike is made of: four ringing tones (times the note, level, seconds), then a burst of noise (times the note, level, seconds)
struct StrikeDef { float r[4], a[4], t[4], nf, na, nt; };
inline const StrikeDef kStrike[NumStrikes] = {
    { { 1, 3.93f, 9.2f, 0 },        { 0.9f, 0.42f, 0.2f, 0 },     { 0.5f, 0.09f, 0.03f, 1 },    3, 0.10f, 0.006f },   // mallet
    { { 2, 3.01f, 5.03f, 7.1f },    { 0.5f, 0.45f, 0.35f, 0.3f }, { 0.09f, 0.07f, 0.045f, 0.03f }, 9, 0.9f, 0.007f }, // plectrum
    { { 1, 2.76f, 5.41f, 8.93f },   { 0.6f, 0.6f, 0.42f, 0.3f },  { 1.4f, 0.9f, 0.5f, 0.3f },   12, 0.15f, 0.004f },  // glass
    { { 1, 2.57f, 4.95f, 7.2f },    { 0.9f, 0.6f, 0.35f, 0.15f }, { 0.07f, 0.04f, 0.025f, 0.015f }, 4, 0.35f, 0.008f }, // wood
    { { 1, 0, 0, 0 },               { 0.12f, 0, 0, 0 },           { 0.08f, 1, 1, 1 },           2, 1.3f, 0.09f },     // breath
    { { 0, 0, 0, 0 },               { 0, 0, 0, 0 },               { 1, 1, 1, 1 },               14, 1.4f, 0.003f },   // click
    { { 1, 2, 3, 4 },               { 0.3f, 0.25f, 0.2f, 0.12f }, { 0.16f, 0.13f, 0.1f, 0.08f }, 5, 0.7f, 0.06f },    // bow
    { { 1, 7.0f, 14.1f, 20.9f },    { 0.55f, 0.5f, 0.2f, 0.1f },  { 0.8f, 0.3f, 0.1f, 0.05f },  6, 0.12f, 0.005f },   // tine
    { { 3.01f, 4.53f, 6.79f, 9.97f }, { 0.55f, 0.5f, 0.4f, 0.3f }, { 0.5f, 0.35f, 0.28f, 0.2f }, 16, 0.2f, 0.003f },  // coin
    { { 1, 2.01f, 3.03f, 5.2f },    { 0.7f, 0.5f, 0.3f, 0.2f },   { 0.22f, 0.12f, 0.07f, 0.03f }, 2, 0.8f, 0.012f }   // hammer
};
class Engine
{
public:
    static constexpr int MaxVoices = 8, Ctl = 16;
    void prepare (float rate)
    {
        sr = rate; isr = 1 / rate;
        for (int p = 0; p < NumParams; ++p) { base[p] = kParams[p].def; norm[p] = toNorm (p, base[p]); val[p] = base[p]; lastN[p] = -9; step[p] = isStepped (p); exps[p] = kParams[p].mid != 0 ? 1 / skewOf (kParams[p]) : 1; }
        for (auto& v : voice) { v = Voice(); for (auto& o : v.ph) for (auto& x : o) x = 0.5f + 0.5f * rng.next(); } for (int i = 0; i < EchoN; ++i) echoL[i] = echoR[i] = 0; for (auto& l : hall) for (auto& x : l) x = 0; for (auto& x : shimB) x = 0; for (auto& l : chB) for (auto& x : l) x = 0;
        dcR = 1 - kTau * 12 / sr; waves.make ((int) base[P_AWave]); waves.make ((int) base[P_BWave]); snapNext = true; control();
    }
    void setParam (int p, float v) { if (v == base[p]) return; base[p] = v; norm[p] = toNorm (p, v); if (p == P_AWave || p == P_BWave) waves.make ((int) v); if (p == P_Phr && v < 0.5f) stopPhrase(); }
    void setNorm (int p, float n) { if (! (n >= 0)) n = 0; if (n == lastN[p]) return; lastN[p] = n; setParam (p, fromNorm (p, n)); }
    void warm() { for (int w = 0; w < NumWaves; ++w) waves.make (w); }
    void snap() { snapNext = true; }
    void setTempo (float b) { bpm = clampv (b, 20.0f, 400.0f); }
    void seek (float beats) { songBeats = beats; }
    void setBend (float x) { bend = x; }
    void setWheel (float x) { wheel = x; }

    // ---- notes from you. With a phrase on they only say which chord it plays
    void noteOn (int n, float vel)
    {
        ctlLeft = 0; if (base[P_Phr] > 0.5f)
        {
            if (base[P_PLatch] > 0.5f && ! down) chordN = 0; bool have = false; for (int i = 0; i < chordN; ++i) have = have || chord[i] == n;
            const bool first = chordN == 0; if (! have && chordN < 16) { int i = chordN++; while (i > 0 && chord[i - 1] > n) { chord[i] = chord[i - 1]; --i; } chord[i] = n; } ++down; chordVel = vel;
            if (first) { phraseBeats = 0; stepAt = -1; started = songBeats; } return;
        }
        play (n, vel, 1);
    }
    void noteOff (int n)
    {
        if (chordN > 0) { bool mine = false; for (int i = 0; i < chordN; ++i) if (chord[i] == n) { mine = true; if (base[P_PLatch] < 0.5f || base[P_Phr] < 0.5f) { for (int k = i; k < chordN - 1; ++k) chord[k] = chord[k + 1]; --chordN; } break; } if (mine) { down = down > 0 ? down - 1 : 0; if (chordN == 0) endStep(); return; } }
        stop (n);
    }
    void allOff() { heldN = 0; stopPhrase(); for (auto& x : voice) { x.gate = false; x.amp.off(); x.mod.off(); } }
    void process (float* L, float* R, int n) { for (int i = 0; i < n;) { if (ctlLeft == 0) { control(); ctlLeft = Ctl; } const int m = n - i < ctlLeft ? n - i : ctlLeft; render (L + i, R + i, m); i += m; ctlLeft -= m; } }

    float val[NumParams] = {}, src[NumSrcs] = {}, journeyAt = 0, lfoPh[2] = {}, level = 0;       // journeyAt: where the phrase is, 0..1
    // the note of a chord that a step plays: up through the chord, then again an octave higher
    static int noteOf (const int* c, int n, int row) { const int i = row - 1; return n <= 0 ? 60 : c[i % n] + 12 * (i / n); }
    static int harmony (int kind, int key, int scale, int n)
    {
        if (kind == 0) return 0; if (kind == 5) return 12; if (kind == 7) return 24; static const int S[2][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 } }, D[8] = { 0, 2, -2, 5, 4, 7, 3, 14 };
        const int pc = ((n - key) % 12 + 12) % 12; int d = 0; for (int i = 0; i < 7; ++i) if (S[scale][i] <= pc) d = i; const int q = d + D[kind] + 7; return S[scale][q % 7] + 12 * (q / 7 - 1) - S[scale][d];
    }

private:
    struct Voice { int note = -1; float pitch = 60, target = 60, vel = 1, rand = 0, age = 0, acc = 1; bool gate = false; unsigned born = 0; Env amp, mod; float ph[2][7] = {}, inc[2][7] = {}, gl[2][7] = {}, gr[2][7] = {}; int mip[2] = {}; Svf f[2][3]; Svf::C c, c2, c3; float kp[4] = {}, ki[4] = {}, ke[4] = {}, kd[4] = {}, kn = 0, knd = 0; Svf kf; Svf::C kc; float kg = 0, noise = 0, harmTo = 0; };
    void play (int n, float vel, float acc, bool slide = false)
    {
        const int mode = (int) base[P_Mode];
        if (mode == 2) { start (n, vel, acc, n); if ((int) base[P_Harm] > 0) start (n + harmony ((int) base[P_Harm], (int) base[P_KeyR], (int) base[P_Scale], n), vel * 0.8f, acc, n); return; }
        auto& x = voice[0]; const bool held = (x.gate && heldN > 0) || slide; if (heldN < 32) { drop (n); notes[heldN++] = n; }
        for (int k = 0; k < ((int) base[P_Harm] > 0 ? 2 : 1); ++k) { auto& y = voice[k]; const int q = n + (k ? harmony ((int) base[P_Harm], (int) base[P_KeyR], (int) base[P_Scale], n) : 0); if (y.amp.stage == Env::Off || ! held) { if (y.amp.stage == Env::Off || ! held) y.pitch = base[P_Glide] >= 1 && held ? y.pitch : (float) q; } y.note = n; y.target = (float) q; y.vel = k ? vel * 0.8f : vel; y.acc = acc; y.gate = true; last = 0; if (mode == 0 ? ! slide : ! held) { y.amp.on (false); y.mod.on (true); y.age = 0; hit (y, k ? vel * 0.5f : vel); touch (y, n, vel); } }
    }
    void start (int n, float vel, float acc, int by)
    {
        int best = 0; float lowest = 99; for (int v = 0; v < MaxVoices; ++v) { const float q = voice[v].amp.stage == Env::Off ? -1 : voice[v].amp.v + (voice[v].gate ? 2 : 0) + (float) voice[v].born * 1e-9f; if (q < lowest) { lowest = q; best = v; } }
        auto& x = voice[best]; if (x.amp.stage == Env::Off) for (auto& a : x.f) for (auto& b : a) b = Svf(); x.note = by; x.target = x.pitch = (float) n; x.vel = vel; x.acc = acc; x.gate = true; x.age = 0; x.amp.on (false); x.mod.on (true); hit (x, vel); last = best; touch (x, n, vel);
    }
    void stop (int n)
    {
        drop (n); if ((int) base[P_Mode] == 2) { for (auto& x : voice) if (x.note == n && x.gate) { x.gate = false; x.amp.off(); x.mod.off(); } return; }
        if (heldN > 0) { const int m = notes[heldN - 1]; if (voice[0].note != m) { voice[0].note = voice[1].note = m; voice[0].target = (float) m; voice[1].target = (float) (m + harmony ((int) base[P_Harm], (int) base[P_KeyR], (int) base[P_Scale], m)); } return; }
        for (auto& v : voice) if (v.gate) { v.gate = false; v.amp.off(); v.mod.off(); }
    }
    void drop (int n) { for (int i = 0; i < heldN; ++i) if (notes[i] == n) { for (int k = i; k < heldN - 1; ++k) notes[k] = notes[k + 1]; --heldN; return; } }
    void touch (Voice& x, int n, float vel) { x.born = ++count; x.rand = 0.5f + 0.5f * rng.next(); src[S_Vel] = vel; src[S_Rand] = x.rand; src[S_Key] = clampv (((float) n - 36) / 60.0f, 0.0f, 1.0f); src[S_Acc] = x.acc; for (int l = 0; l < 2; ++l) if (base[l ? P_L2Trig : P_L1Trig] > 0.5f) { lfo[l] = 0; noteBeats[l] = 0; } }
    void hit (Voice& x, float vel)
    {
        const auto& k = kStrike[(int) base[P_KType]]; const float hz = 440 * exp2_ ((x.target + 12 * base[P_Oct] + val[P_Pitch] + val[P_KPit] - 69) / 12), ring = 0.25f + 3.5f * val[P_KRing] * val[P_KRing], hard = val[P_KHard];
        for (int i = 0; i < 4; ++i) { const float w = hz * k.r[i] * isr; x.ki[i] = w; x.kp[i] = 0; x.ke[i] = k.r[i] > 0 && w < 0.45f ? k.a[i] * (i == 0 ? 1.0f : 0.35f + 1.3f * hard) : 0; x.kd[i] = fexp (-isr * 4.6f / maxf (0.002f, k.t[i] * ring)); }
        x.kn = k.na * (0.25f + 1.5f * hard); x.knd = fexp (-isr * 4.6f / maxf (0.001f, k.nt * (0.5f + ring * 0.5f) * 3)); x.kc = Svf::coef (clampv (hz * k.nf * (0.5f + hard), 200.0f, 15000.0f), 0.8f, sr); x.kg = 0.35f + 0.65f * vel;
    }
    // ---- the phrase
    void endStep() { if (sounding >= 0) { stop (sounding); sounding = -1; } for (int i = 0; i < nLong; ++i) stop (longN[i]); nLong = 0; }
    void stopPhrase() { endStep(); chordN = down = 0; stepAt = -1; }
    void phrase (float beat)
    {
        if (base[P_Phr] < 0.5f) return; if (chordN == 0) { stepAt = -1; return; } phraseBeats += beat; static const float len[6] = { 1, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
        const float sl = len[(int) base[P_PRate]], at = base[P_PTrig] > 0.5f ? phraseBeats : songBeats; const int n = (int) base[P_PLen]; const int k = (int) (at / sl); const float in = at / sl - (float) k, late = (k & 1) ? base[P_PSwing] * 0.34f : 0; journeyAt = wrap01 (at / (sl * (float) n));
        if (sounding >= 0 && at >= offAt && ! sliding) endStep(); if (k == stepAt || in < late) return; stepAt = k;
        const int i = ((k % n) + n) % n, row = (int) base[P_S1 + i * 3]; if (row < 1) { if (sounding >= 0 && at + 0.0001f >= offAt) endStep(); return; } int g = (int) base[P_L1 + i * 3]; const bool sl2 = g > 8; if (sl2) g -= 8; const float v = base[P_V1 + i * 3]; const int nn = clampv (noteOf (chord, chordN, row), 0, 127); const bool join = sliding && sounding >= 0; const int was = sounding;
        if (! join) endStep(); play (nn, clampv ((0.25f + 0.75f * v) * (0.5f + 0.5f * chordVel), 0.05f, 1.0f), v, join); if (join && was != nn) stop (was); sounding = nn; sliding = sl2; offAt = ((float) k + (sl2 ? (float) g + 0.02f : maxf (0.1f, (float) g - 1 + base[P_PGate]))) * sl;
    }
    static float lfoShape (int s, float p, float a, float b) { switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: return b; default: { const float t = p * p * (3 - 2 * p); return a + (b - a) * t; } } }
    void control()
    {
        const float dt = Ctl * isr, beat = bpm / 60 * dt; songBeats += beat; noteBeats[0] += beat; noteBeats[1] += beat; phrase (beat);
        static const float div[12] = { 0, 32, 16, 8, 4, 2, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 0.125f };
        for (int l = 0; l < 2; ++l)
        {
            const int o = l ? P_L2Shape - P_L1Shape : 0, sy = (int) base[P_L1Sync + o]; float p = lfo[l]; if (sy == 0) p += val[P_L1Hz + o] * dt; else p = wrap01 ((base[P_L1Trig + o] > 0.5f ? noteBeats[l] : songBeats) / div[sy]); if (p >= 1) p -= (float) (int) p;
            if (p < lfo[l]) { r0[l] = r1[l]; r1[l] = rng.next(); } lfo[l] = lfoPh[l] = p; const float y = lfoShape ((int) base[P_L1Shape + o], p, r0[l], r1[l]); src[S_L1 + l] += (y - src[S_L1 + l]) * 0.3f;
        }
        { const auto& v = voice[last]; src[S_Env] = v.mod.v; src[S_Held] = v.gate ? minf (1.0f, v.age * 0.25f) : src[S_Held]; src[S_Wheel] += (wheel - src[S_Wheel]) * 0.1f; }
        float add[P_Mod1]; bool hitP[P_Mod1]; for (int p = 0; p < P_Mod1; ++p) { add[p] = 0; hitP[p] = false; } float envCut = val[P_FEnv];
        for (int m = 0; m < NumMods; ++m) { const int s = (int) base[P_Mod1 + m * 3], d = (int) base[P_Mod1 + m * 3 + 1]; if (s == 0 || d == 0) continue; const int p = kDest[d]; const float a = base[P_Mod1 + m * 3 + 2]; if (s == S_Env && p == P_Cut) { envCut += a; continue; } hitP[p] = true; add[p] += src[s] * a; }
        for (int p = 0; p < P_Mod1; ++p) { if (step[p]) { val[p] = base[p]; continue; } if (isPhraseStep (p)) { val[p] = base[p]; continue; } float t = base[p]; if (hitP[p]) { float q = clampv (norm[p] + add[p], 0.0f, 1.0f); if (exps[p] != 1 && q > 0) q = fpow (q, exps[p]); t = kParams[p].min + q * (kParams[p].max - kParams[p].min); } val[p] += (t - val[p]) * (snapNext ? 1.0f : p == P_Pitch ? 0.5f : 0.25f); }
        const float glide = base[P_Glide] < 1 ? 0 : fexp (-dt * 3200 / base[P_Glide]), bendSt = bend * base[P_Bend]; const bool poly = (int) base[P_Mode] == 2; const int ft = (int) base[P_FType];
        vibPh = wrap01 (vibPh + val[P_VibR] * dt); const float vs = fsin (kTau * vibPh), vd = (val[P_Vib] + 0.5f * src[S_Wheel]) * (val[P_Vib] + 0.5f * src[S_Wheel]) * 1.1f;
        const float mA = Ctl / maxf (1.0f, maxf (0.3f, base[P_EAtk]) * 0.001f * sr), mD = timeCoef (base[P_EDec], sr / Ctl), mR = timeCoef (base[P_ERel], sr / Ctl);
        for (auto& x : voice)
        {
            if (x.amp.stage == Env::Off && ! x.gate) { x.note = -1; continue; } x.age += dt; x.mod.run (mA, mD, base[P_ESus], mR);
            x.pitch = x.target + (x.pitch - x.target) * (poly && base[P_Phr] < 0.5f ? 0 : glide); const float wait = val[P_VibD] * 0.001f, vin = clampv ((x.age - wait) / (0.15f + wait * 0.6f), 0.0f, 1.0f), sc = val[P_Scoop] != 0 ? -val[P_Scoop] * fexp (-x.age * 4000 / val[P_ScoopT]) : 0;
            const float st = x.pitch + val[P_Pitch] + 12 * base[P_Oct] + bendSt + vs * vd * vin + sc, f0 = 440 * exp2_ ((st - 69) / 12);
            for (int o = 0; o < 2; ++o)
            {
                const int q = o * OscStride, n = (int) base[P_AUni + q]; const float f = f0 * exp2_ (base[P_AOct + q] + base[P_ASemi + q] / 12), det = val[P_ADet + q]; float gs = 0;
                for (int u = 0; u < n; ++u) { const float pos = n == 1 ? 0 : 2 * (float) u / (float) (n - 1) - 1; x.inc[o][u] = clampv (f * exp2_ (det * pos * (0.7f + 0.3f * pos * pos) / 1200) * isr, 0.0f, 0.45f); const float w = val[P_AWid + q] * (n == 1 ? 0.0f : ((u & 1) ? -1.0f : 1.0f) * (0.3f + 0.7f * fabs_ (pos))), g = n > 2 ? 1 - 0.3f * fabs_ (pos) : 1; gs += g * g; x.gl[o][u] = g * fsqrt (0.5f * (1 - w)) * 1.4142f; x.gr[o][u] = g * fsqrt (0.5f * (1 + w)) * 1.4142f; }
                const float lv = val[P_ALev + q], g = lv * lv / fsqrt (gs); for (int u = 0; u < n; ++u) { x.gl[o][u] *= g; x.gr[o][u] *= g; } x.mip[o] = Waves::mipFor (f * isr * (1 + 1.6f * val[P_ABend + q]));
            }
            const float rs = val[P_Res], q = 0.6f + 9 * rs * rs * rs + 1.5f * rs; float fc = val[P_Cut] * exp2_ (val[P_Track] * (st - 60) / 12 + envCut * 6 * x.mod.v * (0.6f + 0.4f * x.vel) + (x.acc - 0.7f) * 0.8f * val[P_VelAmt]);
            if (ft == 4) { static const float F[5][3] = { { 320, 800, 2300 }, { 450, 880, 2500 }, { 760, 1250, 2600 }, { 560, 1850, 2550 }, { 310, 2250, 3000 } }; const float vp = clampv (flog2 (fc / 300) * 0.8f, 0.0f, 4.0f); const int a = clampv ((int) vp, 0, 3); const float t = vp - (float) a; Svf::C* cs[3] = { &x.c, &x.c2, &x.c3 }; for (int i = 0; i < 3; ++i) *cs[i] = Svf::coef (F[a][i] + (F[a + 1][i] - F[a][i]) * t, 3.5f + 7 * rs, sr); }
            else { fc = clampv (fc, 30.0f, 20000.0f); x.c = Svf::coef (fc, q, sr); x.c2 = Svf::coef (fc, 0.65f, sr); }
        }
        aAtk = 1 / maxf (1.0f, maxf (0.6f, base[P_Atk]) * 0.001f * sr); aDec = timeCoef (base[P_Dec], sr); aRel = timeCoef (base[P_Rel], sr); aSus = base[P_Sus];
        airC = Svf::coef (val[P_AirF], 0.707f, sr); cutC = Svf::coef (val[P_LoCut], 0.707f, sr); outG = dbToGain (val[P_Vol]); crInc = minf (1.0f, val[P_CrshR] * isr);
        chPh = wrap01 (chPh + val[P_ChorR] * dt); for (int i = 0; i < 3; ++i) chD[i] = (0.008f + 0.004f * (float) i + 0.003f * fsin (kTau * (chPh + (float) i / 3))) * sr;
        static const float et[8] = { 0.25f, 1.0f / 3, 0.5f, 0.75f, 1, 1.5f, 2, 4 }; const float want = clampv (et[(int) base[P_EchoT]] * 60 / bpm * sr, 64.0f, (float) EchoN - 8); ecD = snapNext ? want : ecD + (want - ecD) * 0.02f;
        const float sz = 0.3f + 0.75f * val[P_SpacS], t60 = 0.6f + 9 * val[P_SpacS] * val[P_SpacS]; static const float L0[8] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0601f, 0.0677f, 0.0731f }; haPh = wrap01 (haPh + 0.21f * dt);
        for (int i = 0; i < 8; ++i) { haD[i] = clampv (L0[i] * sz * 1.3f * sr, 32.0f, (float) HallN - 64) + 8 * fsin (kTau * (haPh + 0.125f * (float) i)) + 10; haG[i] = fpow (10.0f, -3 * L0[i] * sz * 1.3f / t60); } haDamp = 1 - fexp (-kTau * 7200 * isr); haLo = 1 - fexp (-kTau * 200 * isr);
        { static const float pl[4] = { 0.5f, 1, 2, 4 }; const float t = wrap01 (songBeats / pl[(int) base[P_DuckR]]), u = 1 - t; duckTo = 1 - val[P_Duck] * u * u * (t < 0.03f ? t / 0.03f : 1.0f); } snapNext = false;
    }
    static float tap (const float* b, int mask, int at, float d) { const int i = (int) d; const float f = d - (float) i; const float a = b[(at - i) & mask], c = b[(at - i - 1) & mask]; return a + (c - a) * f; }
    static float sine (float p) { p = p < 0.5f ? p : p - 1; const float x = p * 2; const float y = 4 * x * (1 - fabs_ (x)); return y * (0.775f + 0.225f * fabs_ (y)); }
    static float lim (float x) { const float a = fabs_ (x); if (a < 0.75f) return x; const float y = 0.75f + 0.25f * tanhA ((a - 0.75f) * 4); return x < 0 ? -y : y; }
    float dirt (float x, float a, int t) const { if (t == 0) { const float g = 1 + 12 * a * a; return tanhA (x * g + 0.1f * a) * (1 - 0.35f * a); } if (t == 1) { const float g = 1 + 24 * a * a, y = clampv (x * g, -1.0f, 1.0f); return (1.5f * y - 0.5f * y * y * y) * (1 - 0.45f * a); } const float y = waves.sin01 (x * (0.16f + 1.0f * a * a) + 1); return (x * (1 - a) + y * (0.35f + 0.55f * a)) * 0.95f; }
    void render (float* L, float* R, int n)
    {
        const int ua = (int) base[P_AUni], ub = (int) base[P_BUni], ft = (int) base[P_FType], wa = (int) base[P_AWave], wb = (int) base[P_BWave], dt = (int) base[P_DrivT]; const float ka = warpKnee (val[P_ABend]), kb = warpKnee (val[P_BBend]), nz = val[P_Noise] * val[P_Noise] * 0.5f, kl = val[P_KLev] * val[P_KLev] * 1.2f, va = val[P_VelAmt];
        float bl[Ctl], br[Ctl]; for (int i = 0; i < n; ++i) bl[i] = br[i] = 0;
        for (auto& x : voice)
        {
            if (x.amp.stage == Env::Off) continue; const float* ta = waves.t[wa][x.mip[0]]; const float* tb = waves.t[wb][x.mip[1]]; const float vg = (1 - va + va * x.vel) * 0.42f; const bool struck = kl > 0.0001f && (x.ke[0] + x.ke[1] + x.ke[2] + x.ke[3] + x.kn) > 0.0002f;
            for (int i = 0; i < n; ++i)
            {
                float l = 0, r = 0; for (int u = 0; u < ua; ++u) { float& p = x.ph[0][u]; p += x.inc[0][u]; if (p >= 1) p -= 1; const float y = Waves::read (ta, ka == 0.5f ? p : warpPhase (p, ka)); l += y * x.gl[0][u]; r += y * x.gr[0][u]; }
                for (int u = 0; u < ub; ++u) { float& p = x.ph[1][u]; p += x.inc[1][u]; if (p >= 1) p -= 1; const float y = Waves::read (tb, kb == 0.5f ? p : warpPhase (p, kb)); l += y * x.gl[1][u]; r += y * x.gr[1][u]; }
                if (nz > 0.00001f) { l += rng.next() * nz; r += rng.next() * nz; }
                float lo, bp; switch (ft) { case 0: l = x.f[0][1].low (x.c2, x.f[0][0].low (x.c, l)); r = x.f[1][1].low (x.c2, x.f[1][0].low (x.c, r)); break; case 1: l = x.f[0][0].low (x.c, l); r = x.f[1][0].low (x.c, r); break; case 2: l = 1.3f * x.f[0][0].band (x.c, l); r = 1.3f * x.f[1][0].band (x.c, r); break; case 3: l = x.f[0][0].high (x.c, l); r = x.f[1][0].high (x.c, r); break;
                    default: { float o[2] = { l, r }; for (int c = 0; c < 2; ++c) { float s = 0; x.f[c][0].run (x.c, o[c], lo, bp); s += x.c.k * bp; x.f[c][1].run (x.c2, o[c], lo, bp); s += 0.7f * x.c2.k * bp; x.f[c][2].run (x.c3, o[c], lo, bp); s += 0.4f * x.c3.k * bp; o[c] = 2.0f * s + 0.06f * o[c]; } l = o[0]; r = o[1]; } }
                const float e = x.amp.run (aAtk, aDec, aSus, aRel), a = e * vg; l *= a; r *= a;
                // the strike goes round the filter and keeps its own time, so a pluck keeps its edge however dark the note is
                if (struck) { float s = 0; for (int k = 0; k < 4; ++k) { if (x.ke[k] < 0.0001f) continue; x.kp[k] += x.ki[k]; if (x.kp[k] >= 1) x.kp[k] -= 1; s += sine (x.kp[k]) * x.ke[k]; x.ke[k] *= x.kd[k]; } s *= 0.5f; if (x.kn > 0.0001f) { s += x.kf.band (x.kc, rng.next()) * x.kn; x.kn *= x.knd; } s *= kl * x.kg * minf (1.0f, e * 6); l += s; r += s; }
                bl[i] += l; br[i] += r;
            }
        }
        const float dr = val[P_Driv], cr = val[P_Crsh], air = val[P_AirA], ch = val[P_Chor], ec = val[P_Echo], fb = val[P_EchoF], sp = val[P_Spac], sh = val[P_Shim]; float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float l = bl[i], r = br[i];
            if (dr > 0.001f) { l = drive (0, l, dr, dt); r = drive (1, r, dr, dt); }
            if (cr > 0.001f) { crPh += crInc; if (crPh >= 1) { crPh -= 1; const float q = exp2_ (11 - 7.5f * cr); crH[0] = (float) (int) (l * q + (l < 0 ? -0.5f : 0.5f)) / q; crH[1] = (float) (int) (r * q + (r < 0 ? -0.5f : 0.5f)) / q; } const float m = minf (1.0f, cr * 1.6f); l += m * (crH[0] - l); r += m * (crH[1] - r); }
            if (air > 0.001f) { const float a = airS[0].high (airC, l), b = airS[1].high (airC, r); l += air * 1.6f * (a + 0.5f * tanhA (fabs_ (a) * 6) * a); r += air * 1.6f * (b + 0.5f * tanhA (fabs_ (b) * 6) * b); }
            l = cutS[0].high (cutC, l); r = cutS[1].high (cutC, r);
            chAt = (chAt + 1) & 2047; chB[0][chAt] = l; chB[1][chAt] = r; if (ch > 0.001f) { const float a = tap (chB[0], 2047, chAt, chD[0]), b = tap (chB[1], 2047, chAt, chD[1]), c = 0.5f * (tap (chB[0], 2047, chAt, chD[2]) + tap (chB[1], 2047, chAt, chD[2])); l = l * (1 - 0.3f * ch) + (a + 0.5f * c - 0.25f * b) * 0.66f * ch; r = r * (1 - 0.3f * ch) + (b + 0.5f * c - 0.25f * a) * 0.66f * ch; }
            float wl = 0, wr = 0;
            if (ec > 0.001f || ecOn > 0) { ecAt = (ecAt + 1) & (EchoN - 1); const float a = tap (echoL, EchoN - 1, ecAt, ecD), b = tap (echoR, EchoN - 1, ecAt, ecD); ecLp[0] += (a - ecLp[0]) * 0.42f; ecLp[1] += (b - ecLp[1]) * 0.42f; echoL[ecAt] = tanhA (0.5f * (l + r) + ecLp[1] * fb); echoR[ecAt] = tanhA (ecLp[0] * (fb + 0.06f)); wl = a * ec * 0.8f; wr = b * ec * 0.8f; ecOn = ec > 0.001f ? 96000 * 3 : ecOn - 1; }
            if (sp > 0.001f || sh > 0.001f || haOn > 0)
            {
                haAt = (haAt + 1) & (HallN - 1); const float in = 0.5f * (l + r + wl + wr), inS = 0.35f * (l - r); float v[8], sum = 0; for (int c = 0; c < 8; ++c) { const float y = tap (hall[c], HallN - 1, haAt, haD[c]); damp[c] += (y - damp[c]) * haDamp; haL_[c] += (damp[c] - haL_[c]) * haLo; v[c] = (damp[c] - 0.25f * haL_[c]) * haG[c]; sum += v[c]; }
                float up = 0; if (sh > 0.001f) { shAt = (shAt + 1) & 8191; shimB[shAt] = (v[0] + v[3] - v[5] + v[6]) * 0.5f; shPh += 1.0f / 3200; if (shPh >= 1) shPh -= 1; const float p2 = wrap01 (shPh + 0.5f), w1 = sine (shPh * 0.5f), w2 = sine (p2 * 0.5f); up = tap (shimB, 8191, shAt, (1 - shPh) * 3200 + 4) * w1 * w1 + tap (shimB, 8191, shAt, (1 - p2) * 3200 + 4) * w2 * w2; shHp += (up - shHp) * 0.04f; up = tanhA (up - shHp) * sh * 0.6f; }
                const float s4 = sum * 0.25f; for (int c = 0; c < 8; ++c) { const float x = v[c] - s4 + ((c & 1) ? in + inS : in - inS) * 0.42f + up * ((c & 2) ? 0.5f : -0.5f); hall[c][haAt] = fabs_ (x) < 1 ? x : tanhA (x); }
                const float g = maxf (sp, sh * 0.8f); wl += (v[0] + v[2] - v[4] + v[6]) * 0.62f * g; wr += (v[1] + v[3] - v[5] + v[7]) * 0.62f * g; haOn = g > 0.001f ? 48000 * 3 : haOn - 1;
            }
            duckG += (duckTo - duckG) * 0.006f; l = (l + wl) * outG * duckG; r = (r + wr) * outG * duckG; l = lim (l); r = lim (r); if (! (fabs_ (l) < 4)) l = 0; if (! (fabs_ (r) < 4)) r = 0; L[i] = l; R[i] = r; pk = maxf (pk, maxf (fabs_ (l), fabs_ (r)));
        }
        level += (pk - level) * (pk > level ? 0.3f : 0.02f);
    }
    float drive (int c, float x, float a, int t) { float p, q; up_[c].up (x, p, q); p = dirt (p, a, t); q = dirt (q, a, t); const float y = dn_[c].down (p, q), o = y - dcX[c] + dcR * dcY[c]; dcX[c] = y; dcY[c] = o; return o; }

    static constexpr int EchoN = 1 << 19, HallN = 16384;
    Voice voice[MaxVoices]; Waves waves; Rng rng; float sr = 48000, isr = 1 / 48000.0f, base[NumParams] = {}, norm[NumParams] = {}, lastN[NumParams] = {}, exps[NumParams] = {}; bool step[NumParams] = {}, snapNext = true;
    int notes[32] = {}, heldN = 0, last = 0, ctlLeft = 0; unsigned count = 0; int chord[16] = {}, chordN = 0, down = 0, stepAt = -1, sounding = -1, longN[4] = {}, nLong = 0; bool sliding = false; float chordVel = 0.8f, offAt = 0, phraseBeats = 0, started = 0;
    float bpm = 120, songBeats = 0, noteBeats[2] = {}, bend = 0, wheel = 0, lfo[2] = {}, r0[2] = {}, r1[2] = { 0.3f, -0.4f }, vibPh = 0, aAtk = 1, aDec = 1, aSus = 1, aRel = 1, outG = 1, dcR = 1;
    Svf::C airC {}, cutC {}; Svf airS[2], cutS[2]; Half up_[2], dn_[2]; float dcX[2] = {}, dcY[2] = {}, crPh = 0, crInc = 0.2f, crH[2] = {}, chB[2][2048] = {}, chD[3] = { 400, 500, 600 }, chPh = 0; int chAt = 0;
    float echoL[EchoN], echoR[EchoN], ecD = 20000, ecLp[2] = {}; int ecAt = 0, ecOn = 0; float hall[8][HallN], haD[8] = {}, haG[8] = {}, damp[8] = {}, haL_[8] = {}, haDamp = 1, haLo = 0, haPh = 0, shimB[8192], shPh = 0, shHp = 0; int haAt = 0, haOn = 0, shAt = 0; float duckG = 1, duckTo = 1;
};
} // namespace hil
