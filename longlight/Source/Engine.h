// Longlight's sound engine: morphing spectra, air, a filter and a journey, then tape, ensemble, tuned strings, echo and a hall that can
// shimmer or hold still. No allocation while playing, no framework.
#pragma once
#include "Spectrum.h"

namespace high
{
class Engine
{
public:
    static constexpr int MaxVoices = 14, Ctl = 32, Points = 8;
    Bank* bank = nullptr;            // belongs to the host. With lazy set, tables are made here when a note first needs them
    bool lazy = false;

    void prepare (float rate)
    {
        sr = rate; isr = 1 / rate;
        for (int p = 0; p < NumParams; ++p) { base[p] = kParams[p].def; norm[p] = toNorm (p, base[p]); val[p] = base[p]; lastN[p] = -1; step[p] = isStepped (p); exps[p] = kParams[p].mid != 0 ? 1 / skewOf (kParams[p]) : 1; }
        dcR = 1 - kTau * 8 / sr; snapNext = true; for (auto& v : voice) v = Voice();
        for (int i = 0; i < ShortN; ++i) tapeL[i] = tapeR[i] = ensL[i] = ensR[i] = 0;
        for (auto& l : comb) for (auto& x : l) x = 0; for (auto& x : echoL) x = 0; for (auto& x : echoR) x = 0; for (auto& l : hall) for (auto& x : l) x = 0; for (auto& x : shimBuf) x = 0; for (auto& x : pre) x = 0;
        for (int i = 0; i < 8; ++i) { damp[i] = 0; } control();
    }
    Recipe recipe() const { Recipe r; r.a = (int) base[P_MatA]; r.b = (int) base[P_MatB]; r.blur = (float) (int) (base[P_Blur] * 50 + 0.5f) / 50; r.stretch = (float) (int) ((base[P_Strch] + 1) * 50 + 0.5f) / 50 - 1; return r; }
    void setParam (int p, float v) { if (v == base[p]) return; base[p] = v; norm[p] = toNorm (p, v); }
    void setNorm (int p, float n) { if (! (n >= 0)) n = 0; if (n == lastN[p]) return; lastN[p] = n; setParam (p, fromNorm (p, n)); }
    void snap() { snapNext = true; }
    void setTempo (float b) { bpm = clampv (b, 20.0f, 400.0f); }
    void seek (float beats) { songBeats = beats; }
    void setBend (float x) { bend = x; }
    void setWheel (float x) { wheel = x; }
    // the host has a new set of tables: dip for a moment, change over, come back
    void offer (Bank* b) { nextBank = b; }
    bool settled() const { return nextBank == nullptr; }

    // one key can play a whole chord, built from the notes of the key you've picked. Returns how many notes, as steps from the one you play
    static int chordOf (int kind, int key, int scale, int n, int* out)
    {
        static const int S[2][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 } }, C[10][6] = { { 1, 0 }, { 2, 0, 7 }, { 3, 0, 4, 7 }, { 3, 0, 2, 4 }, { 3, 0, 4, 9 }, { 3, 0, 3, 4 }, { 4, 0, 2, 4, 6 }, { 5, 0, 2, 4, 6, 8 }, { 4, 0, 2, 4, 8 }, { 4, 0, 4, 6, 9 } };
        const int pc = ((n - key) % 12 + 12) % 12; int d = 0; for (int i = 0; i < 7; ++i) if (S[scale][i] <= pc) d = i; const int m = C[kind][0]; for (int i = 0; i < m; ++i) { const int q = d + C[kind][i + 1]; out[i] = S[scale][q % 7] + 12 * (q / 7) - S[scale][d]; } return m;
    }
    void noteOn (int n, float vel)
    {
        ctlLeft = 0; const int mode = (int) base[P_Mode], kind = (int) base[P_Chord]; if (mode != 2 || kind == 0) { start (n, vel, n); return; }
        int q[6]; const int m = chordOf (kind, (int) base[P_KeyR], (int) base[P_Scale], n, q); const float v = vel * (m > 2 ? 0.86f : 1.0f); for (int i = 0; i < m; ++i) { const float w = base[P_Strum] * 0.001f * sr * (float) i; if (w < 1 || nLate >= 32) start (n + q[i], v, n); else late[nLate++] = { n + q[i], n, v, w }; }
    }
    void start (int n, float vel, int by)
    {
        const int mode = (int) base[P_Mode];
        if (mode == 2)
        {
            int best = 0; float lowest = 99; for (int v = 0; v < MaxVoices; ++v) { if (voice[v].note == n && voice[v].env.stage != Env::Off && ! voice[v].gate) { best = v; break; } const float q = voice[v].env.stage == Env::Off ? -1 : voice[v].env.v + (voice[v].gate ? 2 : 0) + (float) voice[v].age * 1e-9f; if (q < lowest) { lowest = q; best = v; } }
            auto& x = voice[best]; fresh (x, n); x.note = n; x.by = by; x.target = x.pitch = (float) n; x.vel = vel; x.gate = true; x.env.on (false); last = best; touch (n, vel); return;
        }
        auto& x = voice[0]; const bool held = x.gate && heldN > 0;      // a voice left open by a chord in Poly isn't a held note
        if (heldN < 32) { drop (n); notes[heldN++] = n; }
        if (x.env.stage == Env::Off) { fresh (x, n); x.pitch = (float) n; } if (! held && base[P_Glide] < 1) x.pitch = (float) n;
        x.note = x.by = n; x.target = (float) n; x.vel = vel; x.gate = true; last = 0; if (mode == 0 || ! held) { x.env.on (false); touch (n, vel); }
    }
    void noteOff (int n)
    {
        drop (n); if ((int) base[P_Mode] == 2) { for (int i = 0; i < nLate;) if (late[i].by == n) late[i] = late[--nLate]; else ++i; for (auto& x : voice) if (x.by == n && x.gate) { x.gate = false; x.env.off(); } return; }
        auto& x = voice[0]; if (heldN > 0) { if (x.note != notes[heldN - 1]) { x.note = notes[heldN - 1]; x.target = (float) x.note; } return; }
        for (auto& v : voice) if (v.gate) { v.gate = false; v.env.off(); }
    }
    void allOff() { heldN = nLate = 0; for (auto& x : voice) { x.gate = false; x.env.off(); } }

    void process (float* L, float* R, int n) { for (int i = 0; i < n;) { if (ctlLeft == 0) { control(); ctlLeft = Ctl; } const int m = n - i < ctlLeft ? n - i : ctlLeft; render (L + i, R + i, m); i += m; ctlLeft -= m; } }

    float val[NumParams] = {};       // every control as it sounds right now, movement included
    float src[NumSrcs] = {};
    float journeyAt = 0, lfoPh[2] = {}, level = 0, pitchNow = 48;
    static float journey (const float* j, float x, float curve) { x = clampv (x, 0.0f, 1.0f) * (Points - 1); const int i = clampv ((int) x, 0, Points - 2); float f = x - (float) i; const float s = f * f * (3 - 2 * f); f += (s - f) * curve; return j[i] + (j[i + 1] - j[i]) * f; }

private:
    struct Late { int n, by; float v, wait; }; Late late[32]; int nLate = 0; float pumpG = 1, pumpTo = 1;
    struct Voice { int note = -1, by = -1; float pitch = 48, target = 48, vel = 1, rand = 0; bool gate = false; unsigned age = 0; Env env; unsigned ph[4] = {}; unsigned inc[4] = {}; float hz = 130; int zone = 2; float gl = 0, amp = 0, sub = 0, subInc = 0; Svf f[2][3]; Svf::C c, c2, c3; float pan[4] = {}; float wob[4] = {}; };
    void drop (int n) { for (int i = 0; i < heldN; ++i) if (notes[i] == n) { for (int k = i; k < heldN - 1; ++k) notes[k] = notes[k + 1]; --heldN; return; } }
    void fresh (Voice& x, int) { if (x.env.stage != Env::Off) return; for (auto& p : x.ph) { rng.next(); p = rng.s; } for (auto& a : x.f) for (auto& b : a) b = Svf(); x.sub = 0; x.amp = 0; }
    void touch (int n, float vel) { voice[last].age = ++count; voice[last].rand = 0.5f + 0.5f * rng.next(); src[S_Vel] = vel; src[S_Rand] = voice[last].rand; src[S_Key] = clampv (((float) n - 24) / 72.0f, 0.0f, 1.0f); if (base[P_JTrig] > 0.5f) { bool only = true; for (int v = 0; v < MaxVoices; ++v) if (v != last && voice[v].gate) only = false; if (only) noteBeats = 0; } root = (float) n; }
    static float lfoShape (int s, float p, float a, float b) { switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: return b; default: { const float t = p * p * (3 - 2 * p); return a + (b - a) * t; } } }

    void control()
    {
        const float dt = Ctl * isr, beat = bpm / 60 * dt; songBeats += beat; noteBeats += beat;
        for (int i = 0; i < nLate;) { late[i].wait -= Ctl; if (late[i].wait <= 0) { const Late q = late[i]; late[i] = late[--nLate]; start (q.n, q.v, q.by); } else ++i; }
        { static const float pl[4] = { 0.5f, 1, 2, 4 }; const float t = wrap01 (songBeats / pl[(int) base[P_PumpR]]), u = 1 - t; pumpTo = 1 - val[P_Pump] * u * u * (t < 0.03f ? t / 0.03f : 1.0f); }
        static const float div[12] = { 0, 128, 64, 32, 16, 8, 4, 2, 1, 0.5f, 1.0f / 3, 0.25f };
        for (int l = 0; l < 2; ++l)
        {
            const int o = l ? P_L2Shape - P_L1Shape : 0, sy = (int) base[P_L1Sync + o]; float p = lfo[l]; if (sy == 0) p += val[P_L1Hz + o] * dt; else p = wrap01 (songBeats / div[sy]); if (p >= 1) p -= (float) (int) p;
            if (p < lfo[l]) { r0[l] = r1[l]; r1[l] = rng.next(); } lfo[l] = lfoPh[l] = p; const float y = lfoShape ((int) base[P_L1Shape + o], p, r0[l], r1[l]); src[S_L1 + l] += (y - src[S_L1 + l]) * 0.12f;
        }
        { wPh += base[P_WRate] * dt; if (wPh >= 1) { wPh -= (float) (int) wPh; w0 = w1; w1 = rng.next(); } const float t = wPh * wPh * (3 - 2 * wPh); src[S_Wander] = w0 + (w1 - w0) * t; }
        {
            static const float len[7] = { 128, 64, 32, 16, 8, 4, 2 }; float x = (base[P_JTrig] > 0.5f ? noteBeats : songBeats) / len[(int) base[P_JLen]]; const int md = (int) base[P_JMode];
            if (md == 0) x = minf (x, 1); else if (md == 1) x = wrap01 (x); else { x = wrap01 (x * 0.5f) * 2; if (x > 1) x = 2 - x; }
            journeyAt = x; const float y = journey (val + P_J1, x, base[P_JSmo]); src[S_Journey] += (y - src[S_Journey]) * (snapNext ? 1.0f : 0.08f);
        }
        float loud = 0; for (auto& v : voice) loud = maxf (loud, v.env.v); src[S_Env] = loud; src[S_Wheel] += (wheel - src[S_Wheel]) * 0.1f;
        float add[P_Mod1]; bool hit[P_Mod1]; for (int p = 0; p < P_Mod1; ++p) { add[p] = 0; hit[p] = false; }
        if (base[P_JAmt] > 0) { hit[P_Morph] = true; add[P_Morph] += src[S_Journey] * base[P_JAmt]; }
        for (int m = 0; m < NumMods; ++m) { const int s = (int) base[P_Mod1 + m * 3], d = (int) base[P_Mod1 + m * 3 + 1]; if (s == 0 || d == 0) continue; const int p = kDest[d]; hit[p] = true; add[p] += src[s] * base[P_Mod1 + m * 3 + 2]; }
        for (int p = 0; p < P_Mod1; ++p)
        {
            if (step[p]) { val[p] = base[p]; continue; } float t = base[p];
            if (hit[p]) { float q = clampv (norm[p] + add[p], 0.0f, 1.0f); if (exps[p] != 1 && q > 0) q = fpow (q, exps[p]); t = kParams[p].min + q * (kParams[p].max - kParams[p].min); } val[p] += (t - val[p]) * (snapNext ? 1.0f : p == P_Pitch ? 0.5f : 0.15f);
        }
        // ---- voices
        const float glide = base[P_Glide] < 1 ? 0 : fexp (-dt * 3500 / base[P_Glide]); const bool poly = (int) base[P_Mode] == 2; const int heads = (int) base[P_Layers], ft = (int) base[P_FType];
        morphNow = clampv (val[P_Morph], 0.0f, 1.0f) * (Bank::Steps - 1); mi = clampv ((int) morphNow, 0, Bank::Steps - 2); mf = morphNow - (float) mi; float gs = 0;
        for (int k = 0; k < heads; ++k) { const float pos = heads == 1 ? 0 : 2 * (float) k / (float) (heads - 1) - 1; const float w = pos * val[P_Width] * 0.8f; hl[k] = fsqrt (0.5f * (1 - w)); hr[k] = fsqrt (0.5f * (1 + w)); gs += 1; }
        for (int k = 0; k < heads; ++k) { hl[k] *= 1.35f / fsqrt (gs); hr[k] *= 1.35f / fsqrt (gs); }

        for (auto& x : voice)
        {
            if (x.env.stage == Env::Off && ! x.gate) { x.note = -1; continue; }
            x.pitch = x.target + (x.pitch - x.target) * (poly ? 0 : glide); const float st = x.pitch + val[P_Pitch] + 12 * base[P_Oct] + bend * base[P_Bend]; x.hz = 440 * exp2_ ((st - 69) / 12); x.subInc = x.hz * 0.5f * isr;
            if (bank != nullptr)
            {
                x.zone = Bank::zoneFor (x.hz); if (lazy) { bank->make (mi, x.zone); bank->make (mi + 1, x.zone); } const float ratio = x.hz / bank->hz[x.zone];
                for (int k = 0; k < heads; ++k) { const float pos = heads == 1 ? 0 : 2 * (float) k / (float) (heads - 1) - 1; x.wob[k] += (rng.next() - x.wob[k]) * 0.004f; x.inc[k] = (unsigned) (ratio * exp2_ ((pos * val[P_Spread] + x.wob[k] * 22 * (0.15f + val[P_Spread] / 60)) / 1200) * 65536.0f); }
            }
            const float q = 0.6f + 9 * val[P_Res] * val[P_Res] * val[P_Res] + 1.5f * val[P_Res]; float fc = val[P_Cut] * exp2_ (val[P_Track] * (st - 60) / 12 + val[P_FEnv] * 5 * x.env.v);
            if (ft == 4) { static const float F[5][3] = { { 320, 800, 2300 }, { 450, 880, 2500 }, { 760, 1250, 2600 }, { 560, 1850, 2550 }, { 310, 2250, 3000 } }; const float vp = clampv (flog2 (fc / 200) * 0.75f, 0.0f, 4.0f); const int a = clampv ((int) vp, 0, 3); const float t = vp - (float) a; Svf::C* cs[3] = { &x.c, &x.c2, &x.c3 }; for (int i = 0; i < 3; ++i) *cs[i] = Svf::coef (F[a][i] + (F[a + 1][i] - F[a][i]) * t, 3.5f + 7 * val[P_Res], sr); }
            else { fc = clampv (fc, 20.0f, 20000.0f); x.c = Svf::coef (fc, q, sr); x.c2 = Svf::coef (fc, 0.65f, sr); }
        }
        pitchNow += (voice[last].pitch + val[P_Pitch] + 12 * base[P_Oct] - pitchNow) * 0.2f;
        aAtk = 1 / maxf (1.0f, maxf (1.5f, base[P_Atk]) * 0.001f * sr); aDec = timeCoef (base[P_Dec], sr); aRel = timeCoef (base[P_Rel], sr); aSus = base[P_Sus];
        // ---- air
        const float note = 440 * exp2_ ((pitchNow - 69) / 12); const int at = (int) base[P_AirT]; airW += (rng.next() - airW) * (0.002f + 0.02f * val[P_AirD]);
        const float tc = val[P_AirC];
        switch (at) { case 0: for (int i = 0; i < 3; ++i) ac[i] = Svf::coef (note * (i == 0 ? 2.0f : i == 1 ? 4.0f : 7.0f) * exp2_ (2 * tc - 0.5f), 4 + 14 * (1 - val[P_AirD]), sr); break;
                      case 1: for (int i = 0; i < 3; ++i) ac[i] = Svf::coef (clampv (250 * exp2_ (5 * tc + 2.4f * airW * (i == 1 ? -1.0f : 1.0f) + 0.5f * (float) i), 60.0f, 14000.0f), 2.5f, sr); break;
                      case 2: case 4: ac[0] = Svf::coef (700 * exp2_ (4 * tc), 2, sr); break; case 5: ac[0] = Svf::coef (500 * exp2_ (3.5f * tc + airW), 7, sr); break;
                      case 6: { static const float G[2][3] = { { 340, 820, 2600 }, { 780, 1250, 2750 } }; for (int i = 0; i < 3; ++i) ac[i] = Svf::coef (G[0][i] + (G[1][i] - G[0][i]) * clampv (tc + airW * 1.2f, 0.0f, 1.0f), 9, sr); break; } default: ac[0] = Svf::coef (60 * exp2_ (3 * tc + airW), 1.2f, sr); }
        airRate = (at == 2 ? 60 : at == 3 ? 5 : 30) * (0.06f + val[P_AirD] * val[P_AirD]) * isr; airCr = (1500 + 9000 * tc) * isr;
        // ---- space
        wowPh = wrap01 (wowPh + 0.55f * dt); fluPh = wrap01 (fluPh + 6.3f * dt); const float tp = val[P_Tape]; wow = (0.004f + tp * tp * (0.0026f * fsin (kTau * wowPh) + 0.00022f * fsin (kTau * fluPh) + 0.0012f * src[S_Wander])) * sr;
        enPh = wrap01 (enPh + val[P_EnsR] * dt); for (int i = 0; i < 3; ++i) enD[i] = (0.009f + 0.0045f * (float) i + 0.0036f * fsin (kTau * (enPh + (float) i / 3)) + 0.0007f * fsin (kTau * wrap01 (enPh * 7 + (float) i * 0.4f))) * sr;
        static const float chord[8][4] = { { 0, 0.06f, -0.06f, 12 }, { 0, 12, 24, -12 }, { 0, 7, 12, 19 }, { 0, 3, 7, 12 }, { 0, 4, 7, 12 }, { 0, 5, 7, 14 }, { 0, 1, 6, 13 }, { 0, 14.03f, 21.6f, 28.3f } };
        for (int i = 0; i < 4; ++i) { const float f = clampv (440 * exp2_ ((rootNow + chord[(int) base[P_StrC]][i] - 69) / 12), 30.0f, 2400.0f); cbD[i] = minf (sr / f, (float) CombN - 4); const float t60 = 0.15f + 7 * val[P_StrD] * val[P_StrD]; cbF[i] = fpow (10.0f, -3 / (f * t60)); } rootNow += (root + val[P_Pitch] + 12 * base[P_Oct] - rootNow) * (snapNext ? 1.0f : 0.02f);
        static const float et[8] = { 0.25f, 1.0f / 3, 0.5f, 0.75f, 1, 1.5f, 2, 4 }; const float want = clampv (et[(int) base[P_EchoT]] * 60 / bpm * sr, 64.0f, (float) EchoN - 8); ecD = snapNext ? want : ecD + (want - ecD) * 0.02f;
        const float sz = 0.35f + 0.75f * val[P_HallS]; static const float L0[8] = { 0.0437f, 0.0531f, 0.0617f, 0.0713f, 0.0797f, 0.0881f, 0.0967f, 0.1049f }; haPh = wrap01 (haPh + 0.13f * dt); const bool frz = base[P_Freeze] > 0.5f; const float t60 = 1.0f + 17 * val[P_HallS] * val[P_HallS];
        for (int i = 0; i < 8; ++i) { haD[i] = clampv (L0[i] * sz * 1.25f * sr, 32.0f, (float) HallN - 64) + (1 + 0.0009f * sr * 0.3f) * fsin (kTau * (haPh + 0.125f * (float) i)) + 2; haG[i] = frz ? 1.0f : fpow (10.0f, -3 * L0[i] * sz * 1.25f / t60); }
        const float d = val[P_HallD]; haDamp = frz ? 1.0f : 1 - fexp (-kTau * (1400 + 13000 * (1 - d) * (1 - d)) * isr); haIn += ((frz ? 0.0f : 1.0f) - haIn) * 0.05f; haLo = 1 - fexp (-kTau * 110 * isr);
        cutC = Svf::coef (val[P_LoCut], 0.707f, sr); outG = dbToGain (val[P_Vol]); snapNext = false;
    }
    float noise() { return rng.next(); }
    static float tap (const float* b, int mask, int at, float d) { const int i = (int) d; const float f = d - (float) i; const float a = b[(at - i) & mask], c = b[(at - i - 1) & mask]; return a + (c - a) * f; }
    void render (float* L, float* R, int n)
    {
        const int heads = (int) base[P_Layers], ft = (int) base[P_FType]; float bl[Ctl], br[Ctl]; for (int i = 0; i < n; ++i) bl[i] = br[i] = 0; float loudest = 0;
        if (nextBank != nullptr) { duckTo = 0; if (duck < 0.01f) { bank = nextBank; nextBank = nullptr; duckTo = 1; control(); } } const float va = base[P_VelAmt], sub = val[P_Sub] * val[P_Sub] * 0.5f;
        for (auto& x : voice)
        {
            if (x.env.stage == Env::Off || bank == nullptr) { continue; } if (! bank->ready[mi][x.zone] || ! bank->ready[mi + 1][x.zone]) { for (int i = 0; i < n; ++i) x.env.run (aAtk, aDec, aSus, aRel); continue; }
            const float* A = bank->t[mi][x.zone], * B = bank->t[mi + 1][x.zone]; const float ga = fcos (mf * kPi * 0.5f), gb = fsin (mf * kPi * 0.5f), vg = (1 - va + va * x.vel) * 0.5f, stereo = val[P_Width] * minf (1.0f, base[P_Blur] * 7);      // a clean tone is one sine a partial, and its two halves would cancel
            for (int i = 0; i < n; ++i)
            {
                float l = 0, r = 0;
                for (int k = 0; k < heads; ++k)
                {
                    const unsigned p = x.ph[k], q = p + 0x80000000u; x.ph[k] = p + x.inc[k]; const int a = (int) (p >> 16), b = (int) (q >> 16); const float f = (float) (p & 65535) * 1.52587890625e-5f;
                    const float sa = (A[a] + (A[a + 1] - A[a]) * f) * ga + (B[a] + (B[a + 1] - B[a]) * f) * gb, sb = (A[b] + (A[b + 1] - A[b]) * f) * ga + (B[b] + (B[b + 1] - B[b]) * f) * gb; const float w = stereo, ml = sa, mr = sa + (sb - sa) * w;
                    l += ml * hl[k]; r += mr * hr[k];
                }
                const float e = x.env.run (aAtk, aDec, aSus, aRel), g = e * e * (3 - 2 * e);
                if (sub > 0.0001f) { x.sub = wrap01 (x.sub + x.subInc); const float s = fsinFast (x.sub) * sub; l += s; r += s; }
                float lo, bp;
                switch (ft) { case 0: l = x.f[0][1].low (x.c2, x.f[0][0].low (x.c, l)); r = x.f[1][1].low (x.c2, x.f[1][0].low (x.c, r)); break; case 1: l = x.f[0][0].low (x.c, l); r = x.f[1][0].low (x.c, r); break; case 2: l = 1.3f * x.f[0][0].band (x.c, l); r = 1.3f * x.f[1][0].band (x.c, r); break; case 3: l = x.f[0][0].high (x.c, l); r = x.f[1][0].high (x.c, r); break;
                    default: { float o[2] = { l, r }; for (int c = 0; c < 2; ++c) { float s = 0; x.f[c][0].run (x.c, o[c], lo, bp); s += x.c.k * bp; x.f[c][1].run (x.c2, o[c], lo, bp); s += 0.7f * x.c2.k * bp; x.f[c][2].run (x.c3, o[c], lo, bp); s += 0.4f * x.c3.k * bp; o[c] = 2.0f * s + 0.06f * o[c]; } l = o[0]; r = o[1]; } }
                const float a = g * vg; bl[i] += l * a; br[i] += r * a;
            }
            loudest = maxf (loudest, x.env.v * (1 - va + va * x.vel));
        }
        if (val[P_AirL] > 0.001f || airHeld > 0.0005f) air (bl, br, n, loudest);
        for (int i = 0; i < n; ++i) { duck += (duckTo - duck) * 0.004f; bl[i] *= duck; br[i] *= duck; }
        space (bl, br, n);
        float pk = 0; for (int i = 0; i < n; ++i) { float l = bl[i], r = br[i]; l = cutS[0].high (cutC, l); r = cutS[1].high (cutC, r); pumpG += (pumpTo - pumpG) * 0.006f; l *= outG * pumpG; r *= outG * pumpG; l = lim (l); r = lim (r); if (! (fabs_ (l) < 4)) l = 0; if (! (fabs_ (r) < 4)) r = 0; L[i] = l; R[i] = r; pk = maxf (pk, maxf (fabs_ (l), fabs_ (r))); } level += (pk - level) * (pk > level ? 0.3f : 0.02f);
    }
    static float lim (float x) { const float a = fabs_ (x); if (a < 0.75f) return x; const float y = 0.75f + 0.25f * tanhA ((a - 0.75f) * 4); return x < 0 ? -y : y; }
    static float fsinFast (float p) { p = p < 0.5f ? p : p - 1; const float x = p * 2; const float y = 4 * x * (1 - fabs_ (x)); return y * (0.775f + 0.225f * fabs_ (y)); }
    void air (float* L, float* R, int n, float loud)
    {
        const int at = (int) base[P_AirT]; const float lv = val[P_AirL] * val[P_AirL] * 0.55f; const float note = 440 * exp2_ ((pitchNow - 69) / 12);
        for (int i = 0; i < n; ++i)
        {
            airHeld += (loud - airHeld) * 0.0004f; float l = 0, r = 0; const float a = noise(), b = noise();
            switch (at)
            {
                case 0: l = 1.3f * (as[0].band (ac[0], a) + 0.6f * as[1].band (ac[1], a) + 0.35f * as[2].band (ac[2], a)); r = 1.3f * (as[3].band (ac[0], b) + 0.6f * as[4].band (ac[1], b) + 0.35f * as[5].band (ac[2], b)); break;
                case 1: l = 0.9f * (as[0].band (ac[0], a) + as[1].band (ac[2], a)); r = 0.9f * (as[3].band (ac[1], b) + as[4].band (ac[2], b)); break;
                case 2: { float x = 0, y = 0; if (0.5f + 0.5f * noise() < airRate) { const float g = 5 + 9 * fabs_ (noise()); (noise() > 0 ? x : y) = g; x += 0.3f * y; y += 0.3f * x; } l = as[0].band (ac[0], x) * 2.2f + 0.05f * as[1].band (ac[0], a); r = as[3].band (ac[0], y) * 2.2f + 0.05f * as[4].band (ac[0], b); break; }
                case 3: {
                    if (0.5f + 0.5f * noise() < airRate) { auto& s = ping[pingAt]; pingAt = (pingAt + 1) % 8; static const float h[10] = { 2, 3, 4, 5, 6, 8, 9, 10, 12, 16 }; const int k = (int) ((0.5f + 0.5f * noise()) * (4 + 5.99f * val[P_AirC])); const int vn = (int) ((0.5f + 0.5f * noise()) * 9.99f); const float hz = voice[vn].note >= 0 ? voice[vn].hz : note; s.w = minf (0.45f, hz * h[clampv (k, 0, 9)] * isr); s.p = 0; s.e = 0.3f + 0.4f * fabs_ (noise()); s.pan = 0.5f + 0.45f * noise(); s.d = fexp (-isr * (4.5f + 5 * fabs_ (noise()))); s.a = 0; }
                    for (auto& s : ping) { if (s.e < 1e-4f) continue; s.p = wrap01 (s.p + s.w); s.a += (1 - s.a) * 0.01f; s.e *= s.d; const float q = fsinFast (s.p) * s.e * s.a; l += q * (1 - s.pan) * 1.5f; r += q * s.pan * 1.5f; } break; }
                case 4: { float x = 0, y = 0; if (0.5f + 0.5f * noise() < airRate) x = 3 * noise(); if (0.5f + 0.5f * noise() < airRate) y = 3 * noise(); l = as[0].high (ac[0], x) + 0.02f * a; r = as[3].high (ac[0], y) + 0.02f * b; break; }
                case 5: { crPh += airCr; if (crPh >= 1) { crPh -= 1; crV = a; } rgPh = wrap01 (rgPh + note * 2.01f * isr); const float q = crV * fsinFast (rgPh); l = 1.6f * as[0].band (ac[0], q); r = 1.6f * as[3].band (ac[0], q * 0.7f + 0.3f * b); break; }
                case 6: l = 1.6f * (as[0].band (ac[0], a) + 0.7f * as[1].band (ac[1], a) + 0.35f * as[2].band (ac[2], a)); r = 1.6f * (as[3].band (ac[0], b) + 0.7f * as[4].band (ac[1], b) + 0.35f * as[5].band (ac[2], b)); break;
                default: l = 2.2f * as[0].low (ac[0], a); r = 2.2f * as[3].low (ac[0], b);
            }
            const float g = lv * airHeld * airHeld; L[i] += l * g; R[i] += r * g;
        }
    }
    void space (float* L, float* R, int n)
    {
        const float tp = val[P_Tape], en = val[P_Ens], st = val[P_Str], ec = val[P_Echo], ha = val[P_Hall] * 0.95f, sh = val[P_Shim], k = 1 + 2.6f * tp * tp, kn = 1 / k * (1 + 0.35f * tp), fb = base[P_EchoF];
        const float enDry = 1 - 0.35f * en, enWet = 0.62f * en;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            // tape: slow pitch drift, a soft ceiling, a little less top
            at = (at + 1) & (ShortN - 1); tapeL[at] = l; tapeR[at] = r; if (tp > 0.001f) { l = tap (tapeL, ShortN - 1, at, wow); r = tap (tapeR, ShortN - 1, at, wow * 1.01f); l = tanhA (l * k * 1.6f) / 1.6f * kn * k * 0.8f + l * 0.2f; r = tanhA (r * k * 1.6f) / 1.6f * kn * k * 0.8f + r * 0.2f; tlp[0] += (l - tlp[0]) * (1 - 0.75f * tp); tlp[1] += (r - tlp[1]) * (1 - 0.75f * tp); l = tlp[0]; r = tlp[1]; }
            ensL[at] = l; ensR[at] = r; if (en > 0.001f) { const float a = tap (ensL, ShortN - 1, at, enD[0]), b = tap (ensR, ShortN - 1, at, enD[1]), c = 0.5f * (tap (ensL, ShortN - 1, at, enD[2]) + tap (ensR, ShortN - 1, at, enD[2])); l = l * enDry + (a + 0.5f * c + 0.25f * b) * enWet; r = r * enDry + (b + 0.5f * c - 0.25f * a) * enWet; }
            // four tuned strings that ring along
            if (st > 0.001f || cbOn > 0) { cbAt = (cbAt + 1) & (CombN - 1); float sl = 0, srr = 0; const float in = 0.5f * (l + r); for (int c = 0; c < 4; ++c) { const float y = tap (comb[c], CombN - 1, cbAt, cbD[c]); cbLp[c] += (y - cbLp[c]) * 0.55f; comb[c][cbAt] = in * 0.3f + cbLp[c] * cbF[c]; (c & 1 ? srr : sl) += y; (c & 1 ? sl : srr) += 0.35f * y; } const float g = st * 0.55f; l = l * (1 - 0.4f * st) + sl * g; r = r * (1 - 0.4f * st) + srr * g; cbOn = st > 0.001f ? 48000 : cbOn - 1; }
            if (ec > 0.001f || ecOn > 0) { ecAt = (ecAt + 1) & (EchoN - 1); const float a = tap (echoL, EchoN - 1, ecAt, ecD), b = tap (echoR, EchoN - 1, ecAt, ecD); ecLp[0] += (a - ecLp[0]) * 0.28f; ecLp[1] += (b - ecLp[1]) * 0.28f; echoL[ecAt] = tanhA (0.5f * (l + r) * 0.9f + ecLp[1] * fb); echoR[ecAt] = tanhA (ecLp[0] * (fb + 0.05f)); l += a * ec * 0.75f; r += b * ec * 0.75f; ecOn = ec > 0.001f ? 96000 * 4 : ecOn - 1; }
            if (ha > 0.001f || haOn > 0)
            {
                haAt = (haAt + 1) & (HallN - 1); prAt = (prAt + 1) & 4095; pre[prAt] = 0.5f * (l + r) * haIn; const float in = pre[(prAt - 1100) & 4095], inS = 0.35f * (l - r) * haIn; float v[8]; float sum = 0;
                for (int c = 0; c < 8; ++c) { const float y = tap (hall[c], HallN - 1, haAt, haD[c]); damp[c] += (y - damp[c]) * haDamp; haL_[c] += (damp[c] - haL_[c]) * haLo; v[c] = (damp[c] - (haDamp >= 1 ? 0.0f : 0.35f * haL_[c] * 0.25f)) * haG[c]; sum += v[c]; }
                // an octave up, fed back in
                float up = 0; if (sh > 0.001f) { shAt = (shAt + 1) & 8191; shimBuf[shAt] = (v[0] + v[3] - v[5] + v[6]) * 0.5f; shPh += 1.0f / 3600; if (shPh >= 1) shPh -= 1; const float p2 = wrap01 (shPh + 0.5f); const float d1 = (1 - shPh) * 3600 + 4, d2 = (1 - p2) * 3600 + 4; const float w1 = fsinFast (shPh * 0.5f), w2 = fsinFast (p2 * 0.5f); up = tap (shimBuf, 8191, shAt, d1) * w1 * w1 + tap (shimBuf, 8191, shAt, d2) * w2 * w2; shHp += (up - shHp) * 0.03f; up = tanhA (up - shHp) * sh * 0.62f; }
                const float s4 = sum * 0.25f; for (int c = 0; c < 8; ++c) { const float x = v[c] - s4 + ((c & 1) ? in + inS : in - inS) * 0.42f + up * ((c & 2) ? 0.5f : -0.5f); hall[c][haAt] = fabs_ (x) < 1 ? x : tanhA (x); }
                const float wl = (v[0] + v[2] - v[4] + v[6]) * 0.62f, wr = (v[1] + v[3] - v[5] + v[7]) * 0.62f; l = l * (1 - 0.35f * ha) + wl * ha; r = r * (1 - 0.35f * ha) + wr * ha; haOn = ha > 0.001f ? 48000 * 4 : haOn - 1;
            }
            L[i] = l; R[i] = r;
        }
    }
    static constexpr int ShortN = 8192, CombN = 8192, EchoN = 1 << 19, HallN = 32768;
    float sr = 48000, isr = 1 / 48000.0f, base[NumParams] = {}, norm[NumParams] = {}, lastN[NumParams] = {}, exps[NumParams] = {}; bool step[NumParams] = {};
    Voice voice[MaxVoices]; int notes[32] = {}, heldN = 0, last = 0, ctlLeft = 0; unsigned count = 0; Rng rng; bool snapNext = true; Bank* nextBank = nullptr; float duck = 1, duckTo = 1;
    float bpm = 120, songBeats = 0, noteBeats = 0, bend = 0, wheel = 0, lfo[2] = {}, r0[2] = {}, r1[2] = {}, wPh = 0, w0 = 0, w1 = 0, root = 48, rootNow = 48, morphNow = 0, mf = 0, hl[4] = {}, hr[4] = {}, aAtk = 1, aDec = 1, aSus = 1, aRel = 1; int mi = 0;
    Svf::C ac[3] = {}; Svf as[6]; float airW = 0, airRate = 0, airCr = 0, airHeld = 0, crPh = 0, crV = 0, rgPh = 0; struct Ping { float p = 0, w = 0, e = 0, d = 0, a = 0, pan = 0; } ping[8]; int pingAt = 0;
    float tapeL[ShortN], tapeR[ShortN], ensL[ShortN], ensR[ShortN], comb[4][CombN], echoL[EchoN], echoR[EchoN], hall[8][HallN], shimBuf[8192], pre[4096]; int at = 0, cbAt = 0, ecAt = 0, haAt = 0, shAt = 0, prAt = 0, cbOn = 0, ecOn = 0, haOn = 0;
    float wow = 100, wowPh = 0, fluPh = 0, tlp[2] = {}, enPh = 0, enD[3] = { 400, 600, 800 }, cbD[4] = { 200, 200, 200, 200 }, cbF[4] = {}, cbLp[4] = {}, ecD = 20000, ecLp[2] = {}, haD[8] = {}, haG[8] = {}, damp[8] = {}, haL_[8] = {}, haDamp = 1, haIn = 1, haLo = 0, haPh = 0, shPh = 0, shHp = 0, outG = 1, dcR = 1; Svf::C cutC {}; Svf cutS[2];
};
} // namespace high
