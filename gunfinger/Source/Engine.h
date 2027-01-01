// Gunfinger audio engine: two wavetable oscillators with warps and FM -> filter 1 ->
// split drive -> disperser -> squash -> mangle -> filter 2 -> squash -> punch -> width -> space -> output, plus a
// clean sub. Two movers: Hit (a decay on every note) and Pattern (a drawn shape in time
// with the song). No allocation, no framework.
#pragma once
#include "Presets.h"
#include "Wavetables.h"

namespace gun
{
struct ChordDef { int n; int st[4]; };
inline constexpr ChordDef kChords[8] = { {1,{0}}, {2,{0,12}}, {3,{0,7,12}}, {3,{0,3,7}}, {3,{0,4,7}}, {4,{0,3,7,10}}, {4,{0,3,10,14}}, {4,{0,5,7,12}} };

inline float patternBeats (int rate)
{
    static const float b[10] = { 8, 4, 2, 4.0f / 3, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6 };
    return b[clampv (rate, 0, 9)];
}
// the Pattern shapes, 0..1 in, 0..1 out. The displays draw them from here too.
inline float patternShape (int shape, float p)
{
    auto fall = [] (float x) { x = 1 - x; return x * x; };                            // shots stay up, then drop
    auto shot = [] (float x) { return x < 0.4f ? 1.0f : (1 - x) * (1 - x) * 2.7778f; };
    switch (shape)
    {
        case 0: return fall (p);
        case 1: return p * p;
        case 2: { const float s = fsin (kPi * p); return s * s; }
        case 3: return shot (wrap01 (p * 1.9999f));
        case 4: return shot (wrap01 (p * 2.9999f));
        case 5: return shot (wrap01 (p * 7.9999f)) * (1 - 0.35f * p);
        case 6: return p < 0.5f ? shot (p * 2) : shot (wrap01 (p * 3.9999f));
        case 7: return wrap01 (p * 3.9999f) < 0.5f ? 1.0f : 0.0f;
        case 8: return 0.5f - 0.5f * fcos (2 * kPi * p);
        default: { unsigned h = (unsigned) (int) (p * 7.9999f) * 2654435761u + 0x9e3779b9u; h = (h ^ (h >> 15)) * 2246822519u; return (float) ((h >> 12) & 0xfff) / 4095.0f; }
    }
}

class Engine
{
public:
    static constexpr int Chunk = 16, MaxVoices = 6, MaxUni = 7, MaxNotes = 4, LatencySamples = 81, ScopeSize = 1024;

    void prepare (float sampleRate)
    {
        sr = sampleRate; sr2 = sr * 2; knockK = fexp (-1 / (0.011f * sr));
        reset();
        for (int p = 0; p < NumParams; ++p) target[p] = cur[p] = kParams[p].def;
        xLo.lowpass (150, 0.7071f, sr); xLoH.highpass (150, 0.7071f, sr);
        xHi.highpass (2400, 0.7071f, sr); xHiL.lowpass (2400, 0.7071f, sr);
        dbLo.lowpass (160, 0.7071f, sr); dbLoH.highpass (160, 0.7071f, sr); dbHi.highpass (3500, 0.7071f, sr); dbHiL.lowpass (3500, 0.7071f, sr);
        sideHp.highpass (220, 0.7071f, sr); slLo.lowpass (105, 0.7071f, sr); slLoH.highpass (105, 0.7071f, sr); slAir.highpass (5200, 0.7071f, sr); chHp.highpass (85, 0.7071f, sr); chLp.lowpass (420, 0.7071f, sr); noiseHp.highpass (700, 0.7071f, sr);
    }

    void reset()
    {
        for (auto& v : voices) v = Voice();
        held = 0; hits = 0; answering = false; sinceHit = 99; bend = 0; wheel = 0; crushPh = 0; hitEnv = 0; patPhase = 1; patVal = 0; ampMod = 1; shut = 0; punchEnv = 0; noiseEnv = 0; tearPh = 0; tearLp = 0;
        for (auto& c : dsp) for (auto& s : c) s = BqState();
        for (auto& c : dbS) for (auto& s : c) s = BqState();
        for (auto& s : bodyS) s = BqState();
        for (auto& s : hbUp2) s = HbState();
        for (auto& s : hbDown3) s = HbState();
        for (auto& f : filt) f = Filter();
        for (int c = 0; c < 2; ++c)
        {
            hbDown[c] = hbUp[c] = hbDown2[c] = HbState(); crushHold[c] = 0;
            for (auto& k : xs) for (auto& s : k[c]) s = BqState();
            hpS[c] = nzS[c] = BqState(); dc[c] = dcx[c] = 0;
        }
        for (auto& k : sqEnv) for (auto& x : k) x = 0;
        for (auto& k : sqGain) for (auto& x : k) x = 1;
        for (auto& x : wbuf) x = 0;
        for (auto& l : rv) for (auto& x : l) x = 0;
        for (auto& x : rvLp) x = 0;
        rvTail = 0; subPhase = 0; subAmp = 0; sideS = BqState(); level = 0;
        for (auto& x : scope) x = 0;
        for (auto& c : slS) for (auto& q : c) q = BqState();
        for (auto& q : chS) q = BqState();
        for (auto& h : hbUp4) h = HbState();
        for (auto& h : hbDown4) h = HbState();
        for (auto& c : slDly) for (float& x : c) x = 0;
        slAt = 0; slX[0] = slX[1] = slY[0] = slY[1] = 0; knockEnv = 0; knockPh = 0; slEnv = 0;
    }

    void setParam (int p, float v) { if (p >= 0 && p < NumParams) target[p] = clampv (v, kParams[p].min, kParams[p].max); }
    void snapParams() { for (int p = 0; p < NumParams; ++p) cur[p] = target[p]; fresh = true; }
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
            v = nullptr;
            for (auto& c : voices) if (c.env.st == Env::Idle) { v = &c; break; }
            if (v == nullptr) { v = &voices[0]; for (auto& c : voices) if (c.age < v->age) v = &c; }
        }
        const bool idle = v->env.st == Env::Idle;
        v->note = note; v->vel = vel; v->age = ++ageCounter; v->gate = true;
        if (idle || mode == 2) v->pitch = (float) note;
        if (idle)                        // the same start every time, so a stab is repeatable
        {
            for (int o = 0; o < 2; ++o)
                for (int c = 0; c < MaxNotes; ++c)
                    for (int u = 0; u < MaxUni; ++u) v->ph[o][c][u] = u == 0 && c == 0 ? 0.0f : wrap01 (0.37f * (float) u + 0.23f * (float) c + 0.11f * (float) o);
            for (auto& x : v->fmPh) x = 0;
            for (auto& x : v->fb) x = 0;
        }
        if (! legato)
        {
            v->env.on(); hitEnv = 1; patPhase = 0; punchEnv = 1; noiseEnv = 1; tearPh = 0; knockEnv = 1; knockPh = 0;
            // Answer: the same sound turned around, so one track can hold a call and its response
            const int am = (int) target[P_Answer]; if (sinceHit > 8 * 60 / tempo) hits = 0;
            answering = am == 1 ? (hits & 1) == 1 : am == 2 ? vel < 0.55f : am == 3 && note >= 48; ++hits; sinceHit = 0;
            if (held == 1 || mode != 2) subPhase = subAmp < 0.01f ? 0.0f : subPhase;
        }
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

    void process (float* L, float* R, int n)
    {
        while (n > 0)
        {
            const int m = n < Chunk ? n : Chunk;
            chunk (L, R, m);
            L += m; R += m; n -= m;
        }
    }

    // ---- readings for the displays
    float level = 0, hitEnv = 0, patPhase = 1, patVal = 0, posNow[2] = {}, cutNow[2] = { 1000, 1000 }, fmNow = 0;
    float scope[ScopeSize] = {}; int scopeAt = 0;
    const Wavetables& tables() const { return tab; }

private:
    struct Voice
    {
        Env env; int note = 0; float vel = 0, pitch = 0; bool gate = false; unsigned age = 0;
        float ph[2][MaxNotes][MaxUni] = {}, fmPh[MaxNotes] = {}, fb[MaxNotes] = {};
    };
    struct Held { int note; float vel; };

    // ---- one filter slot, every type
    struct Filter
    {
        static constexpr int CombN = 8192;
        float a1[2] = {}, a2[2] = {}, g = 0;                              // state variable
        float comb[2][CombN] = {}, lp[2] = {}, del = 0; int wp = 0;       // comb
        float ap[2][6] = {}, apFb[2] = {}, apC = 0;                       // phaser
        float na[2][4] = {}, nb[2][4] = {};                               // moving notches
        float va[2][3] = {}, vb[2][3] = {};                               // vowel
        int type = 0;
    };

    void runFilter (Filter& f, float* l, float* r, int n, int type, float fc, float res)
    {
        if (type != f.type || fresh)
        {
            const int wp = f.wp; if (type != f.type) { f = Filter(); f.wp = wp; }
            f.type = type; f.g = 0; f.del = 0; f.apC = 9;
        }
        if (type == 0) return;
        float* x[2] = { l, r };
        fc = clampv (fc, 30.0f, minf (18000.0f, sr * 0.45f));
        if (type <= 4)
        {
            const float g1 = ftan (kPi * fc / sr); if (f.g <= 0) f.g = g1;
            const float gs = (g1 - f.g) / n, k = 2 - 1.88f * res;
            for (int i = 0; i < n; ++i)
            {
                f.g += gs; const float c1 = 1 / (1 + f.g * (f.g + k)), c2 = f.g * c1, c3 = f.g * c2;
                for (int c = 0; c < 2; ++c)
                {
                    const float v0 = x[c][i], v3 = v0 - f.a2[c], v1 = c1 * f.a1[c] + c2 * v3, v2 = f.a2[c] + c2 * f.a1[c] + c3 * v3;
                    f.a1[c] = 2 * v1 - f.a1[c]; f.a2[c] = 2 * v2 - f.a2[c];
                    x[c][i] = type == 1 ? v2 : type == 2 ? v1 * (0.6f + 0.4f * k) : type == 3 ? v0 - k * v1 - v2 : v0 - k * v1;
                }
            }
        }
        else if (type <= 6)
        {
            const float d1 = minf (sr / maxf (fc, 40.0f), (float) Filter::CombN - 4); if (f.del <= 0) f.del = d1;
            const float ds = (d1 - f.del) / n, fb = (0.35f + 0.6f * res) * (type == 5 ? 1.0f : -1.0f), norm = 1 / (1 + 1.1f * fabs_ (fb));
            for (int i = 0; i < n; ++i)
            {
                f.del += ds; const float dd = maxf (f.del, 2.0f); const int di = (int) dd; const float t = dd - (float) di;
                for (int c = 0; c < 2; ++c)
                {
                    const float a = f.comb[c][(f.wp - di) & (Filter::CombN - 1)], b = f.comb[c][(f.wp - di - 1) & (Filter::CombN - 1)];
                    f.lp[c] += (a + t * (b - a) - f.lp[c]) * 0.72f;
                    const float y = x[c][i] + fb * f.lp[c];
                    f.comb[c][f.wp] = tanhA (y * 0.5f) * 2; x[c][i] = (y + 0.5f * fb * f.lp[c]) * norm;
                }
                f.wp = (f.wp + 1) & (Filter::CombN - 1);
            }
        }
        else if (type == 9)          // four notches that travel together, like a phaser with teeth
        {
            static const float at[4] = { 0.5f, 1.0f, 2.1f, 4.3f };
            const float q = 0.9f - 0.65f * res;
            for (int j = 0; j < 4; ++j)
            {
                const float g = ftan (kPi * clampv (fc * at[j], 30.0f, sr * 0.42f) / sr), c1 = 1 / (1 + g * (g + q)), c2 = g * c1, c3 = g * c2;
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < n; ++i)
                    {
                        const float v0 = x[c][i], v3 = v0 - f.nb[c][j], v1 = c1 * f.na[c][j] + c2 * v3, v2 = f.nb[c][j] + c2 * f.na[c][j] + c3 * v3;
                        f.na[c][j] = 2 * v1 - f.na[c][j]; f.nb[c][j] = 2 * v2 - f.nb[c][j]; x[c][i] = v0 - q * v1;
                    }
            }
        }
        else if (type == 10)         // Rage: a low-pass whose resonance is overdriven until it screams
        {
            const float g1 = ftan (kPi * fc / sr); if (f.g <= 0) f.g = g1;
            const float gs = (g1 - f.g) / n, k = 1.4f - 1.36f * res, in = 1.5f + 2.5f * res;
            for (int i = 0; i < n; ++i)
            {
                f.g += gs; const float c1 = 1 / (1 + f.g * (f.g + k)), c2 = f.g * c1, c3 = f.g * c2;
                for (int c = 0; c < 2; ++c)
                {
                    const float v3 = tanhA (x[c][i] * in) - f.a2[c], v1 = c1 * f.a1[c] + c2 * v3, v2 = f.a2[c] + c2 * f.a1[c] + c3 * v3;
                    f.a1[c] = 1.6f * tanhA ((2 * v1 - f.a1[c]) / 1.6f); f.a2[c] = 2 * v2 - f.a2[c];
                    x[c][i] = tanhA (v2 + 0.55f * res * v1) * 0.9f;
                }
            }
        }
        else if (type == 7)
        {
            static const float v[5][3] = { {300,870,2240}, {450,800,2540}, {730,1090,2440}, {530,1840,2480}, {270,2290,3010} };
            const float y = clampv (flog2 (fc / 100) / flog2 (60.0f), 0.0f, 1.0f) * 4; const int k = clampv ((int) y, 0, 3); const float m = y - (float) k;
            static const float amp[3] = { 1.3f, 1.3f, 1.1f };
            float g[3], c1[3]; const float q = 1 / (2.5f + 11 * res);
            for (int j = 0; j < 3; ++j) { g[j] = ftan (kPi * minf (v[k][j] * fpow (v[k + 1][j] / v[k][j], m), sr * 0.4f) / sr); c1[j] = 1 / (1 + g[j] * (g[j] + q)); }
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float in = x[c][i]; float o = 0.05f * in;
                    for (int j = 0; j < 3; ++j)
                    {
                        const float c2 = g[j] * c1[j], v3 = in - f.vb[c][j], v1 = c1[j] * f.va[c][j] + c2 * v3, v2 = f.vb[c][j] + c2 * f.va[c][j] + g[j] * c2 * v3;
                        f.va[c][j] = 2 * v1 - f.va[c][j]; f.vb[c][j] = 2 * v2 - f.vb[c][j];
                        o += amp[j] * v1 * q * (1 + 3 * res);
                    }
                    x[c][i] = o;
                }
        }
        else
        {
            const float t = ftan (kPi * minf (fc, sr * 0.4f) / sr), c1 = (t - 1) / (t + 1); if (f.apC > 1) f.apC = c1;
            const float cs = (c1 - f.apC) / n, fb = 0.85f * res;
            for (int i = 0; i < n; ++i)
            {
                f.apC += cs;
                for (int c = 0; c < 2; ++c)
                {
                    float y = x[c][i] + fb * tanhA (f.apFb[c]);
                    for (float& z : f.ap[c]) { const float o = f.apC * y + z; z = y - f.apC * o; y = o; }
                    f.apFb[c] = y; x[c][i] = 0.62f * (x[c][i] + y);
                }
            }
        }
    }

    static float warp (float p, int type, float a, float bendK)      // bends the phase before the table is read
    {
        switch (type)
        {
            case 1: { const float x = p * (1 + 7 * a); return x - (float) (int) x; }
            case 2: return p / (p + (1 - p) * bendK);
            case 3: { const float x = p * bendK; return x >= 1 ? 0.0f : x; }
            case 4: { const float x = p < 0.5f ? 2 * p : 2 - 2 * p; return p + a * (x - p); }
            case 6: return (float) (int) (p * bendK) / bendK;
            default: return p;
        }
    }

    // one oscillator for one note of a voice. pm is the phase push from FM in cycles
    void renderOsc (int o, float* ph, float freq, const float* env, const float* pm, float gain, float* bl, float* br, float* mono, int n2)
    {
        const int b = P_ATable + o * OscStride, uni = clampv ((int) (cur[b + 6] + 0.5f), 1, MaxUni), wt = (int) cur[b + 2];
        const float am = cur[b + 3], det = cur[b + 7], sq = am * am;
        const float bk = wt == 2 ? exp2f_ (5 * am) : wt == 3 ? 1 + 14 * sq : wt == 6 ? (float) (int) (4 + 60 * (1 - am) * (1 - am)) : 1.0f;
        const auto* tb = tab.w[(int) cur[b]][Wavetables::mipFor (freq * (wt == 1 ? 1 + 2 * am : wt == 3 ? 1 + 0.12f * (bk - 1) : 1.0f), sr2 * 0.6f)];
        const float p0 = posFrom[o], ps = (posTo[o] - p0) / n2, ug = gain / fsqrt ((float) uni);
        const Wavetables& T = tab; (void) T;
        for (int u = 0; u < uni; ++u)
        {
            const float at = uni == 1 ? 0.0f : 2.0f * u / (uni - 1) - 1;
            const float inc = minf (freq * exp2f_ (at * det / 1200.0f) / sr2, 0.45f);
            const float gL = ug * (1 - 0.75f * maxf (at, 0.0f)), gR = ug * (1 + 0.75f * minf (at, 0.0f));
            float p = ph[u], pos = p0;
            for (int i = 0; i < n2; ++i)
            {
                pos += ps;
                const float q = wrap01 (p + pm[i]);
                float y;
                switch (wt)
                {
                    case 0: y = Wavetables::read (tb, pos, q); break;
                    case 1: { const float w = q > 0.94f ? (1 - q) * 16.6667f : 1.0f; y = Wavetables::read (tb, pos, warp (q, 1, am, bk)) * (1 - am * (1 - w)); break; }
                    case 5: y = Wavetables::read (sine(), 0, wrap01 (Wavetables::read (tb, pos, q) * (0.16f + 1.3f * am))); break;
                    case 7: y = Wavetables::read (tb, pos, wrap01 (q + am * 0.22f * Wavetables::read (sine(), 0, wrap01 (q * 5)))); break;
                    default: y = Wavetables::read (tb, pos, warp (q, wt, am, bk)); break;
                }
                p += inc; if (p >= 1) p -= 1;
                y *= env[i];
                bl[i] += y * gL; br[i] += y * gR;
                if (u == 0 && mono) mono[i] = y;
            }
            ph[u] = p;
        }
    }
    const short (*sine() const)[Wavetables::N + 1] { return tab.w[0][Wavetables::Mips - 1]; }

    void chunk (float* outL, float* outR, int n)
    {
        // ---- controls and movement, once per chunk
        const float ps = 1 - fexp (-(float) n / (0.010f * sr));
        for (int p = 0; p < NumParams; ++p) cur[p] = isStepped (p) ? target[p] : cur[p] + (target[p] - cur[p]) * ps;

        sinceHit += (float) n / sr;
        const float hit = hitEnv, turn = answering ? -0.6f : 1.0f;
        hitEnv *= fexp (-(float) n / (cur[P_HitDec] * 0.001f * sr * 0.4f));
        punchEnv *= fexp (-(float) n / (0.013f * sr));
        const int shape = (int) cur[P_PatShape];
        const float raw = patternShape (shape, clampv (answering ? 1 - patPhase : patPhase, 0.0f, 0.99999f));
        patPhase += (float) n / sr * tempo / 60.0f / patternBeats ((int) cur[P_PatRate]);
        if (patPhase >= 1) patPhase = cur[P_PatLoop] > 0.5f ? wrap01 (patPhase) : 1.0f;
        patVal += (raw - patVal) * (1 - fexp (-(float) n / (0.0012f * sr)));
        const float pat = patVal;

        for (int o = 0; o < 2; ++o)
        {
            posFrom[o] = fresh ? -1.0f : posTo[o];
            const float at = cur[P_APos + o * OscStride];
            posTo[o] = clampv ((answering ? 0.9f - 0.8f * at : at) + hit * cur[P_HitPos] + pat * cur[P_PatPos] + wheel * 0.6f, 0.0f, 1.0f);
            if (posFrom[o] < 0) posFrom[o] = posTo[o];
            posNow[o] = posTo[o];
        }
        const float fm0 = fresh ? 0.0f : fmNow;
        fmNow = clampv (cur[P_Fm] + hit * cur[P_HitFm] + pat * cur[P_PatFm], 0.0f, 1.4f);
        const float sweep = (answering ? 0.8f : 0.0f) + hit * cur[P_HitCut] + pat * cur[P_PatCut] + wheel * 2;
        cutNow[0] = clampv (cur[P_F1Cut] * exp2f_ (sweep), 30.0f, 18000.0f);
        cutNow[1] = clampv (cur[P_F2Cut] * exp2f_ (sweep * cur[P_F2Follow]), 30.0f, 18000.0f);
        patDrive = pat * cur[P_PatDrive] * 24;
        const float pmod = bend + turn * (hit * cur[P_HitPit] + pat * cur[P_PatPit]) + (answering ? cur[P_AnswerSt] : 0.0f);
        float gateFrom = ampMod; ampMod = 1 - cur[P_PatAmp] * (1 - fpow (maxf (pat, 1.0e-6f), 0.75f));
        if (fresh) ampMod = 1;

        // ---- voices at 2x
        const int n2 = n * 2;
        float bl[Chunk * 2] = {}, br[Chunk * 2] = {};
        const float aA = 1.0f / (maxf (cur[P_Attack], 0.4f) * 0.001f * sr2);
        const float aD = 1 - fexp (-1 / (cur[P_Decay] * 0.001f * sr2 * 0.35f));
        const float holdN = cur[P_Hold] * 0.001f * sr2;
        const float aR = 1 - fexp (-1 / (cur[P_Release] * 0.001f * sr2 * 0.25f));
        const float gl = cur[P_Glide] < 1 ? 1.0f : 1 - fexp (-(float) n / (cur[P_Glide] * 0.001f * sr * 0.35f));
        const auto& chord = kChords[clampv ((int) cur[P_Chord], 0, 7)];
        const float cg = 0.55f / fsqrt ((float) chord.n);
        const int src = (int) cur[P_FmSrc];
        for (auto& v : voices)
        {
            if (v.env.st == Env::Idle) continue;
            v.pitch += ((float) v.note - v.pitch) * gl;
            float env[Chunk * 2];
            for (int i = 0; i < n2; ++i) env[i] = v.env.next (aA, holdN, aD, cur[P_Sustain], aR) * (0.35f + 0.65f * v.vel);
            for (int c = 0; c < chord.n; ++c)
            {
                const float f = 440 * exp2f_ ((v.pitch + pmod + (float) chord.st[c] - 69) / 12);
                const float fa = f * exp2f_ (cur[P_AOct] + cur[P_ASemi] / 12), fb = f * exp2f_ (cur[P_BOct] + cur[P_BSemi] / 12);
                const float key = minf (1.0f, fsqrt (130.0f / maxf (f, 20.0f)) * 1.1f);      // calmer FM on high notes, less aliasing
                float pm[Chunk * 2], zero[Chunk * 2] = {}, mono[Chunk * 2] = {}, one[Chunk * 2];
                const float ix0 = fm0 * fm0 * key * 1.5f, ix1 = fmNow * fmNow * key * 1.5f, ixs = (ix1 - ix0) / n2;
                float ix = ix0;
                const float ring = cur[P_Ring];
                float rg[Chunk * 2]; bool ringing = false;
                if (src == 1)      // B is the modulator: it always runs at full level into A, its Level is only what you hear
                {
                    for (auto& x : one) x = 1.0f;
                    float sl[Chunk * 2] = {}, srr[Chunk * 2] = {};
                    renderOsc (1, v.ph[1][c], fb, one, zero, 1.0f, sl, srr, mono, n2);
                    const float lv = cur[P_BLev] * cg; ringing = ring > 0.001f;
                    for (int i = 0; i < n2; ++i) { ix += ixs; pm[i] = ix * mono[i]; rg[i] = mono[i]; bl[i] += sl[i] * lv * env[i]; br[i] += srr[i] * lv * env[i]; }
                }
                else
                {
                    const float inc = minf (f * cur[P_FmRatio] / sr2, 0.45f); float p = v.fmPh[c], z = v.fb[c];
                    for (int i = 0; i < n2; ++i)
                    {
                        ix += ixs;
                        if (src == 2) { z += (rng.next() - z) * minf (1.0f, inc * 6 + 0.02f); pm[i] = ix * z * 0.8f; }
                        else
                        {
                            const float m = Wavetables::read (sine(), 0, src == 3 ? wrap01 (p + z * ix * 0.55f) : p);
                            if (src == 3) z = 0.5f * (z + m);
                            pm[i] = ix * m; p += inc; if (p >= 1) p -= 1;
                        }
                    }
                    v.fmPh[c] = p; v.fb[c] = z;
                    if (ring > 0.001f)
                    {
                        for (auto& x : one) x = 1.0f;
                        float sl[Chunk * 2] = {}, srr[Chunk * 2] = {}; const float lv = cur[P_BLev] * cg; ringing = true;
                        renderOsc (1, v.ph[1][c], fb, one, pm, 1.0f, sl, srr, mono, n2);
                        for (int i = 0; i < n2; ++i) { rg[i] = mono[i]; bl[i] += sl[i] * lv * env[i]; br[i] += srr[i] * lv * env[i]; }
                    }
                    else if (cur[P_BLev] > 0.0005f) renderOsc (1, v.ph[1][c], fb, env, pm, cur[P_BLev] * cg, bl, br, nullptr, n2);
                }
                if (ringing) for (int i = 0; i < n2; ++i) one[i] = env[i] * (1 + ring * (1.7f * rg[i] - 1));      // ring modulation: B multiplies A
                if (cur[P_ALev] > 0.0005f) renderOsc (0, v.ph[0][c], fa, ringing ? one : env, pm, cur[P_ALev] * cg, bl, br, nullptr, n2);
            }
        }

        float l[Chunk], r[Chunk];
        const float nzK = fexp (-1 / (cur[P_NoiseDec] * 0.001f * sr * 0.4f)), nz = cur[P_Noise] * 0.7f * minf (1.0f, lead->env.v * 1.5f);
        for (int i = 0; i < n; ++i)
        {
            hbDown[0].push (bl[2 * i]); hbDown[0].push (bl[2 * i + 1]); hbDown[1].push (br[2 * i]); hbDown[1].push (br[2 * i + 1]);
            noiseEnv *= nzK;
            const float ne = noiseEnv * nz + 1.0e-12f;         // the noise floor stops denormals
            l[i] = hbDown[0].read (hb) + nzS[0].run (noiseHp, rng.next()) * ne;
            r[i] = hbDown[1].read (hb) + nzS[1].run (noiseHp, rng.next()) * ne;
        }

        // Tear chops the sound dozens of times a second before the distortion, which turns each chop into a rip
        const float td = cur[P_Tear], note = 440 * exp2f_ ((lead->pitch - 69) / 12), want = cur[P_TearHz];
        // the speed snaps to a multiple or a fraction of the note, so it growls in tune instead of buzzing against it
        const float ti = (want < note ? note / (float) (int) (note / want + 0.5f) : note * (float) (int) (want / note + 0.5f)) / sr;
        for (int i = 0; i < n; ++i)
        {
            tearPh += ti; if (tearPh >= 1) tearPh -= 1;
            const float s = 1 - tearPh; tearLp += ((td > 0.001f ? 1 - td * (1 - s * s * 1.25f) : 1.0f) - tearLp) * 0.12f;
            l[i] *= tearLp; r[i] *= tearLp;
        }
        runFilter (filt[0], l, r, n, (int) cur[P_F1Type], cutNow[0], cur[P_F1Res]);
        bodyStage (l, r, n, 440 * exp2f_ ((lead->pitch + pmod - 69) / 12));
        driveStage (l, r, n);
        disperse (l, r, n);
        squashStage (l, r, n, 0, cur[P_Squash]);
        if (cur[P_Mangle] > 0.001f) mangleStage (l, r, n);
        // filter 2 comes after all the distortion, so its movement stays clear however filthy the sound is
        runFilter (filt[1], l, r, n, (int) cur[P_F2Type], cutNow[1], cur[P_F2Res]);
        squashStage (l, r, n, 1, cur[P_Squash] * 0.25f);
        // drive and squash hold a fading note up, so the envelope closes the sound again after them: stabs stop dead
        float top = 0; for (auto& v : voices) top = maxf (top, v.env.v);
        const float shutFrom = shut; shut = minf (1.0f, top * 2.5f); gateFrom *= shutFrom;
        const float gs = (ampMod * shut - gateFrom) / n, bump = 1 + 1.3f * cur[P_Punch] * punchEnv; float g = gateFrom;
        for (int i = 0; i < n; ++i) { g += gs; l[i] *= g * bump; r[i] *= g * bump; }
        outputStage (l, r, outL, outR, n, 440 * exp2f_ ((lead->pitch + pmod - 69) / 12));
        fresh = false;
    }

    float shapeSample (float x, int type) const
    {
        switch (type)
        {
            case 0:  return tanhA (x + 0.15f) - 0.14888f;
            case 1:  return clampv (x, -0.85f, 0.85f);
            case 2:  return Wavetables::read (sine(), 0, wrap01 (x * 0.16f));
            case 3:  return tanhA (0.55f * x + 0.75f * fabs_ (x) - 0.25f);
            default: { const float a = clampv (x * 0.8f, -1.0f, 1.0f); return clampv (a + 0.55f * Wavetables::read (sine(), 0, wrap01 (a * 0.95f + 0.04f)), -0.9f, 0.9f); }
        }
    }

    // lifts the second to fourth harmonics and trims the lowest one, so the distortion bites on the body, not the sub
    void bodyStage (float* l, float* r, int n, float f0)
    {
        const float b = cur[P_Body]; if (b < 0.002f) return;
        const float w = 2 * kPi * clampv (f0 * 2.7f, 70.0f, 900.0f) / sr, A = fpow (10.0f, 15 * b / 40), al = fsin (w) / 1.5f, c = fcos (w), k = 1 / (1 + al / A);
        Biquad q; q.b0 = (1 + al * A) * k; q.b1 = -2 * c * k; q.b2 = (1 - al * A) * k; q.a1 = q.b1; q.a2 = (1 - al / A) * k;
        Biquad h; h.highpass (minf (f0 * 0.9f, 200.0f), 0.7071f, sr);
        for (int i = 0; i < n; ++i) { l[i] = bodyS[2].run (h, bodyS[0].run (q, l[i])); r[i] = bodyS[3].run (h, bodyS[1].run (q, r[i])); }
    }

    // a long chain of all-pass filters smears each cycle into a zap
    void disperse (float* l, float* r, int n)
    {
        const float d = cur[P_Disp] * DispN; if (d < 0.02f) return;
        const float w = 2 * kPi * clampv (cur[P_DispHz], 30.0f, sr * 0.4f) / sr, al = fsin (w) / 1.8f, k = 1 / (1 + al);
        Biquad q; q.b0 = (1 - al) * k; q.b1 = -2 * fcos (w) * k; q.b2 = 1; q.a1 = q.b1; q.a2 = q.b0;
        const int whole = minf (d, DispN - 1.0f); const float part = d - (float) whole;
        float* x[2] = { l, r };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                float y = x[c][i]; for (int s = 0; s < whole; ++s) y = dsp[c][s].run (q, y);
                x[c][i] = y + part * (dsp[c][whole].run (q, y) - y);
            }
    }

    void driveStage (float* l, float* r, int n)
    {
        const float dB = clampv (cur[P_Drive] + patDrive, 0.0f, 48.0f), g = dbToGain (dB), post = 1 / fpow (g, 0.35f), cr = cur[P_Crush];
        const int type = (int) cur[P_DriveType]; const bool split = cur[P_Bands] > 0.5f;
        const float wet = minf (1.0f, dB / 3), q = exp2f_ (12 - 9 * cr), hold = exp2f_ (-4.5f * cr);
        const float gLo = dbToGain (dB * 0.55f), gHi = dbToGain (dB * 0.8f), pLo = 1 / fpow (gLo, 0.45f), pHi = 0.6f / fpow (gHi, 0.45f);
        for (int i = 0; i < n; ++i)
        {
            float* x[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                float in = x[c][i], lo = 0, hi = 0;
                if (split)      // lows warm, highs clipped, and only the middle gets the chosen shape
                {
                    BqState* s = dbS[c];
                    lo = s[1].run (dbLo, s[0].run (dbLo, in)); const float up = s[3].run (dbLoH, s[2].run (dbLoH, in));
                    hi = s[7].run (dbHi, s[6].run (dbHi, up)); in = s[5].run (dbHiL, s[4].run (dbHiL, up));
                    lo += wet * (tanhA (lo * gLo * 1.6f) * pLo - lo); hi += wet * (clampv (hi * gHi * 1.6f, -0.7f, 0.7f) * pHi - hi);
                }
                float s[2];
                hbUp[c].push (in * 2); s[0] = hbUp[c].read (hb);
                hbUp[c].push (0);      s[1] = hbUp[c].read (hb);
                for (float& v : s) { v += wet * (shapeSample (v * g * 1.6f, type) * post - v); hbDown2[c].push (v); }
                float y = hbDown2[c].read (hb);
                if (split) { bandDly[c][bandAt] = lo + hi; y += bandDly[c][(bandAt + 32 - 23) & 31]; }      // the other bands wait for the oversampler
                const float o = y - dcx[c] + 0.9985f * dc[c]; dcx[c] = y; dc[c] = o;
                x[c][i] = o;
            }
            bandAt = (bandAt + 1) & 31;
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

    // the second pass: what bouncing a bass and distorting it again does
    void mangleStage (float* l, float* r, int n)
    {
        const float m = cur[P_Mangle], g = dbToGain (2 + 17 * m), wet = minf (1.0f, m * 5);
        for (int i = 0; i < n; ++i)
        {
            float* x[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                float s[2];
                hbUp2[c].push (x[c][i] * 2); s[0] = hbUp2[c].read (hb);
                hbUp2[c].push (0);           s[1] = hbUp2[c].read (hb);
                for (float& v : s)
                {
                    float a = v * g; const float t = fabs_ (a);
                    if (t > 1) a = (a < 0 ? -1.0f : 1.0f) * (1 - 0.35f * Wavetables::read (sine(), 0, wrap01 (minf (t - 1, 40.0f) * 0.17f)));      // clip, with a fold on top of it
                    v += wet * (a * 0.62f - v); hbDown3[c].push (v);
                }
                x[c][i] = hbDown3[c].read (hb);
            }
        }
    }

    void squashStage (float* l, float* r, int n, int pass, float d)
    {
        float b[3][2][Chunk];
        float* x[2] = { l, r };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                BqState* s = xs[pass][c]; const float in = x[c][i];
                const float lo = s[1].run (xLo, s[0].run (xLo, in)), up = s[3].run (xLoH, s[2].run (xLoH, in));
                b[0][c][i] = lo;
                b[1][c][i] = s[5].run (xHiL, s[4].run (xHiL, up));
                b[2][c][i] = s[7].run (xHi, s[6].run (xHi, up));
            }
        static const float makeup[3] = { 5.0f, 6.5f, 4.0f }, top[3] = { -18, -18, -25 };
        for (int k = 0; k < 3; ++k)
        {
            float pk = 0; for (int i = 0; i < n; ++i) pk = maxf (pk, maxf (fabs_ (b[k][0][i]), fabs_ (b[k][1][i])));
            sqEnv[pass][k] += (pk - sqEnv[pass][k]) * (1 - fexp (-(float) n / ((pk > sqEnv[pass][k] ? 0.004f : 0.07f) * sr)));
            const float db = gainToDb (sqEnv[pass][k]);
            float gdb = makeup[k];
            if (db > top[k]) gdb -= (db - top[k]) * 0.88f;                                     // hold loud parts down
            else if (db < -30) gdb += minf ((-30 - db) * 0.7f, 18.0f) * clampv ((db + 75) / 20, 0.0f, 1.0f); // lift quiet detail
            const float to = dbToGain (gdb * d), st = (to - sqGain[pass][k]) / n; float g = sqGain[pass][k];
            for (int i = 0; i < n; ++i) { g += st; b[k][0][i] *= g; b[k][1][i] *= g; }
            sqGain[pass][k] = to;
        }
        for (int i = 0; i < n; ++i) { l[i] = b[0][0][i] + b[1][0][i] + b[2][0][i]; r[i] = b[0][1][i] + b[1][1][i] + b[2][1][i]; }
    }

    void outputStage (const float* l, const float* r, float* outL, float* outR, int n, float f0)
    {
        const float sub = cur[P_Sub], slam = cur[P_Slam], width = cur[P_Width], space = cur[P_Space], g = dbToGain (cur[P_Out]);
        Biquad hp; hp.highpass (30 + 75 * minf (1.0f, sub * 4), 0.7071f, sr);    // make room for the sub
        f0 *= exp2f_ (cur[P_SubOct]);
        const float sinc = minf (f0 * (1 + 2.2f * cur[P_Punch] * punchEnv) / sr, 0.4f);   // Punch also kicks the sub's pitch
        const float sTo = lead->env.v * (0.35f + 0.65f * lead->vel) * ampMod * (f0 > 180 ? maxf (0.0f, 1 - (f0 - 180) / 160) : clampv ((f0 - 14) / 14, 0.0f, 1.0f));
        const float sSt = (sTo - subAmp) / n;
        const float dl = sr / 48000.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = hpS[0].run (hp, l[i]), b = hpS[1].run (hp, r[i]);
            // width goes only into the side channel, so mono playback is unchanged
            chor += 0.35f / sr; if (chor >= 1) chor -= 1;
            wbuf[wp] = 0.5f * (a + b);
            const float rd = (440 + 130 * Wavetables::read (sine(), 0, chor)) * dl; const int ri = (int) rd; const float fr = rd - (float) ri;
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
            const float s = tanhA (1.4f * Wavetables::read (sine(), 0, subPhase) * subAmp) * sub * 0.62f;
            a = a * 0.8f; b = b * 0.8f; float low = s;
            if (slam > 0.001f) slamStage (a, b, low, slam, f0);
            else { float* q[3] = { &a, &b, &low }; for (int c = 0; c < 3; ++c) { slDly[c][slAt] = *q[c]; *q[c] = slDly[c][(slAt + 32 - 23) & 31]; } slAt = (slAt + 1) & 31; }      // the same delay, so switching it never shifts the timing
            a = softClip ((a + low) * g); b = softClip ((b + low) * g);
            outL[i] = a; outR[i] = b;
            scope[scopeAt] = 0.5f * (a + b); scopeAt = (scopeAt + 1) & (ScopeSize - 1);
            level += (maxf (fabs_ (a), fabs_ (b)) - level) * (fabs_ (a) > level ? 0.05f : 0.0003f);
        }
    }

    // Slam: what makes a bass hit you instead of just being loud. A knock on the front of every note, the sub's own
    // overtones pushed up into the chest (so it's felt on small speakers too), and everything above the sub
    // squeezed and clipped as one. The sub itself stays clean underneath.
    void slamStage (float& a, float& b, float& low, float m, float f0)
    {
        const float chest = chS[1].run (chLp, chS[0].run (chHp, clampv (low * 5.5f + 0.35f * fabs_ (low) * 5.5f, -1.0f, 1.0f)));
        // the knock falls from four octaves up onto the note, in about 30 ms
        const float kf = minf ((f0 < 60 ? 60.0f : f0) * (1 + 7 * knockEnv * knockEnv), 900.0f);
        knockPh += kf / sr; if (knockPh >= 1) knockPh -= 1;
        const float ke = knockEnv * minf (1.0f, (1 - knockEnv) * 60); knockEnv *= knockK;
        const float knock = ke * Wavetables::read (sine(), 0, knockPh) * minf (1.0f, lead->env.v * 2);
        float* x[2] = { &a, &b };
        const float pk = maxf (fabs_ (a), fabs_ (b)); slEnv += (pk - slEnv) * (pk > slEnv ? 0.02f : 0.0004f);
        const float lift = 1 / (0.18f + maxf (slEnv, 0.02f) * 0.9f), drive = 1 + m * (1.1f * lift), post = 1 / (1 + 0.45f * m * (1.1f * lift));
        for (int c = 0; c < 2; ++c)
        {
            const float in = *x[c], lo = slS[c][1].run (slLo, slS[c][0].run (slLo, in));
            float up = slS[c][3].run (slLoH, slS[c][2].run (slLoH, in));
            up += 0.5f * m * slS[c][4].run (slAir, up) + 0.9f * m * chest;
            float s[2];
            hbUp4[c].push (up * 2); s[0] = hbUp4[c].read (hb);
            hbUp4[c].push (0);      s[1] = hbUp4[c].read (hb);
            for (float& v : s) { v *= drive; v = clampv (tanhA (v * 0.9f) * 1.25f, -0.92f, 0.92f); hbDown4[c].push (v); }
            slDly[c][slAt] = lo; const float back = slDly[c][(slAt + 32 - 23) & 31];
            const float y = hbDown4[c].read (hb) * (post * (1 + 0.55f * m)) + back * (1 - 0.35f * m) + 0.55f * m * knock;
            const float o = y - slX[c] + 0.9975f * slY[c]; slX[c] = y; slY[c] = o; *x[c] = o;      // lopsided clipping leaves an offset: take it out
        }
        slDly[2][slAt] = low; low = slDly[2][(slAt + 32 - 23) & 31] * (1 + 0.65f * m); slAt = (slAt + 1) & 31;
    }

    static float softClip (float x)   // straight below 0.7, never beyond 0.99
    {
        const float a = fabs_ (x); if (a < 0.7f) return x;
        const float y = 0.7f + 0.29f * tanhA ((a - 0.7f) / 0.29f);
        return x < 0 ? -y : y;
    }

    static constexpr int RvMax = 16384;
    const Wavetables& tab = Wavetables::get(); HalfBand hb; Rng rng;
    float sr = 48000, sr2 = 96000, tempo = 174, bend = 0, wheel = 0; bool fresh = true;
    float target[NumParams] = {}, cur[NumParams] = {};
    Voice voices[MaxVoices]; Voice* lead = &voices[0]; unsigned ageCounter = 0;
    Held stack[32]; int held = 0;
    float posFrom[2] = {}, posTo[2] = {}, ampMod = 1, shut = 0, punchEnv = 0, noiseEnv = 0;
    Filter filt[2];
    HbState hbDown[2], hbUp[2], hbDown2[2];
    float dc[2] = {}, dcx[2] = {}, crushPh = 0, crushHold[2] = {};
    Biquad xLo, xLoH, xHi, xHiL, sideHp, noiseHp; BqState xs[2][2][8], hpS[2], nzS[2], sideS;
    Biquad slLo, slLoH, slAir, chHp, chLp; BqState slS[2][5], chS[2]; HbState hbUp4[2], hbDown4[2]; float slDly[3][32] = {}, knockEnv = 0, knockPh = 0, knockK = 0.9985f, slEnv = 0, slX[2] = {}, slY[2] = {}; int slAt = 0;
    float sqEnv[2][3] = {}, sqGain[2][3] = { { 1, 1, 1 }, { 1, 1, 1 } };
    static constexpr int DispN = 24;
    int hits = 0; bool answering = false; float sinceHit = 99;
    float tearPh = 0, tearLp = 0, patDrive = 0, bandDly[2][32] = {}; int bandAt = 0;
    Biquad dbLo, dbLoH, dbHi, dbHiL; BqState dsp[2][DispN], dbS[2][8], bodyS[4]; HbState hbUp2[2], hbDown3[2];
    float subPhase = 0, subAmp = 0, chor = 0, wbuf[4096] = {}; int wp = 0;
    float rv[4][RvMax] = {}, rvLp[4] = {}, rvTail = 0; int rvp = 0;
};
} // namespace gun
