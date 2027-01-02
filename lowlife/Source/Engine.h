// Lowlife's sound engine. Two detunable stacks and a clean sub -> filter -> moving notches -> eight effects.
// No allocation while playing, no framework.
#pragma once
#include "Perform.h"

namespace low
{
class Engine
{
public:
    static constexpr int MaxVoices = 6, Ctl = 16, ScopeN = 512;

    void prepare (float rate)
    {
        sr = rate; isr = 1 / rate;
        for (int p = 0; p < NumParams; ++p) { base[p] = kParams[p].def; norm[p] = toNorm (p, base[p]); val[p] = base[p]; }
        for (int p = 0; p < NumParams; ++p) exps[p] = kParams[p].mid != 0 ? 1.0f / skewOf (kParams[p]) : 1.0f;
        for (auto& d : drawn) d = 0;
        loadPattern ((int) base[P_PPat]);
        waves.make (0);
        for (int v = 0; v < MaxVoices; ++v) for (int o = 0; o < 2; ++o) for (int u = 0; u < 9; ++u) { voice[v].ph[o][u] = 0.5f + 0.5f * rng.next(); voice[v].wob[o][u] = 0; }
        fxHp = Svf::coef (70, 0.707f, sr); sideHp = Svf::coef (130, 0.707f, sr);
        xLo = Svf::coef (160, 0.707f, sr); xHi = Svf::coef (2200, 0.707f, sr);
        dcR = 1 - kTau * 12 / sr;
        snap();
    }
    void setParam (int p, float v)
    {
        if (v == base[p]) return;
        base[p] = v; norm[p] = toNorm (p, v);
        if (p == P_AWave || p == P_BWave) waves.make ((int) v);
        if (p == P_PPat) loadPattern ((int) v);
    }
    void setNorm (int p, float n) { if (! (n >= 0)) n = 0; if (n == lastN[p]) return; lastN[p] = n; setParam (p, fromNorm (p, n)); }
    void warm (int w) { waves.make (w); }                     // build a wave ahead of time, off the audio thread
    void snap() { snapNext = true; }
    void setTempo (float b) { bpm = clampv (b, 20.0f, 400.0f); }
    void seek (float beats) { songBeats = beats; }            // where the song is, in beats from the top
    void setBend (float x) { bend = x; }                      // -1..1
    void setWheel (float x) { wheel = x; }
    float* drawnPoints() { return drawn; }                    // Lanes * LanePts values, 0..1
    void drawnChanged() { if (pattern == 0) loadPattern (0); }

    void noteOn (int n, float vel)
    {
        ctlLeft = 0;      // work out this voice's settings before its first sample, not up to 16 samples after it
        const int mode = (int) base[P_Mode];
        if (mode == 2)
        {
            int best = 0; float lowest = 9;
            for (int v = 0; v < MaxVoices; ++v) { if (voice[v].note == n) { best = v; break; } const float q = voice[v].amp.stage == Env::Off ? -1 : voice[v].amp.v + (voice[v].gate ? 2 : 0); if (q < lowest) { lowest = q; best = v; } }
            auto& x = voice[best]; if (x.amp.stage == Env::Off) { x.pitch = (float) n; x.sub = 0; }
            x.note = n; x.target = (float) n; x.pitch = (float) n; x.gate = true; x.vel = vel; x.amp.on (false);
            trigger (n, vel); return;
        }
        auto& x = voice[0];
        const bool held = x.gate && heldN > 0;      // a voice left open by a chord in Poly isn't a held note
        if (heldN < 32) { for (int i = 0; i < heldN; ++i) if (heldNotes[i] == n) { for (int k = i; k < heldN - 1; ++k) { heldNotes[k] = heldNotes[k + 1]; } --heldN; break; } heldNotes[heldN++] = n; }
        x.note = n; x.target = (float) n; x.vel = vel;
        if (x.amp.stage == Env::Off || (! held && base[P_Glide] < 1)) x.pitch = (float) n;
        if (x.amp.stage == Env::Off) x.sub = 0;
        x.gate = true;
        if (mode == 0 || ! held) { x.amp.on (false); trigger (n, vel); }
    }
    void noteOff (int n)
    {
        for (int i = 0; i < heldN; ++i) if (heldNotes[i] == n) { for (int k = i; k < heldN - 1; ++k) heldNotes[k] = heldNotes[k + 1]; --heldN; break; }
        if ((int) base[P_Mode] == 2)
        {
            bool any = false;
            for (auto& x : voice) { if (x.note == n && x.gate) { x.gate = false; x.amp.off(); } any = any || x.gate; }
            if (! any) mod.off();
            return;
        }
        auto& x = voice[0];
        if (heldN > 0) { if (x.note != heldNotes[heldN - 1]) { x.note = heldNotes[heldN - 1]; x.target = (float) x.note; if ((int) base[P_Mode] == 0) { x.amp.on (false); mod.on (true); } } return; }
        if (x.gate) { x.gate = false; x.amp.off(); mod.off(); }
        for (int v = 1; v < MaxVoices; ++v) if (voice[v].gate) { voice[v].gate = false; voice[v].amp.off(); }
    }
    // only the movers, for when the other layer is the one playing
    void movers (int n) { for (; n > 0;) { if (ctlLeft == 0) { control(); ctlLeft = Ctl; } const int m = n < ctlLeft ? n : ctlLeft; n -= m; ctlLeft -= m; } }
    void touch (int n, float vel) { trigger (n, vel); } void untouch() { mod.off(); }
    void allOff() { heldN = 0; for (auto& x : voice) { x.gate = false; x.amp.off(); } mod.off(); }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n;)
        {
            if (ctlLeft == 0) { control(); ctlLeft = Ctl; }
            const int m = n - i < ctlLeft ? n - i : ctlLeft;
            render (L + i, R + i, m); i += m; ctlLeft -= m;
        }
    }

    // readings for the window
    float val[NumParams] = {};          // every control as it sounds right now, movement included
    float src[NumSrcs] = {};       // every mover right now
    float perfPos = 0;             // 0..1 through the Performer
    float level = 0, lfoPh[2] = {};
    float scope[ScopeN] = {}; int scopeAt = 0;

private:
    struct Voice { int note = -1; float pitch = 36, target = 36, vel = 1, sub = 0; bool gate = false; Env amp; float ph[2][9] = {}, wob[2][9] = {}; float ampNow = 0; float lastB = 0; };

    void trigger (int n, float vel)
    {
        mod.on (true); noteBeats = 0; src[S_Vel] = vel; src[S_Rand] = 0.5f + 0.5f * rng.next(); src[S_Key] = clampv (((float) n - 24) / 48.0f, 0.0f, 1.0f);
        for (int l = 0; l < 2; ++l) if (base[l ? P_L2Trig : P_L1Trig] > 0.5f) lfo[l] = 0;
    }
    void loadPattern (int p)
    {
        pattern = p;
        for (int l = 0; l < Lanes; ++l) for (int i = 0; i < LanePts; ++i) lanes[l][i] = p == 0 ? drawn[l * LanePts + i] : patternAt (p, l, i);
    }
    static float lfoShape (int s, float p, float r0, float r1)
    {
        switch (s)
        {
            case 0: return fsin (p * kTau);
            case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4);
            case 2: return 1 - 2 * p;
            case 3: return 2 * p - 1;
            case 4: return p < 0.5f ? 1.0f : -1.0f;
            case 5: return r1;
            default: { const float t = p * p * (3 - 2 * p); return r0 + (r1 - r0) * t; }
        }
    }
    void control()
    {
        const float dt = Ctl * isr, beat = bpm / 60 * dt;
        songBeats += beat; noteBeats += beat;
        // ---- movers
        static const float div[14] = { 0, 32, 16, 8, 4, 2, 4.0f / 3, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
        for (int l = 0; l < 2; ++l)
        {
            const int o = l ? P_L2Shape - P_L1Shape : 0, sy = (int) base[P_L1Sync + o]; const bool note = base[P_L1Trig + o] > 0.5f;
            float p = lfo[l];
            if (sy == 0) p += val[P_L1Hz + o] * dt;
            else { const float at = (note ? noteBeats : songBeats) / div[sy]; p = at - (float) (int) at; if (p < 0) p += 1; }
            if (p >= 1) { p -= (float) (int) p; }
            if (p < lfo[l]) { r0[l] = r1[l]; r1[l] = rng.next(); }
            lfo[l] = lfoPh[l] = p; const float y = lfoShape ((int) base[P_L1Shape + o], p, r0[l], r1[l]);
            src[S_L1 + l] += (y - src[S_L1 + l]) * 0.35f;      // takes the click off hard edges
        }
        const int bars = 1 << (int) base[P_PBars]; const float total = (float) bars * 4;
        float at = base[P_PTrig] > 0.5f ? noteBeats : songBeats; at /= total; at -= (float) (int) at; if (at < 0) at += 1;
        perfPos = at;
        const float x = at * (float) (bars * BarPts); const int i0 = clampv ((int) x, 0, bars * BarPts - 1), i1 = (i0 + 1) % (bars * BarPts); const float fr = x - (float) i0;
        const float sm = base[P_PSmo] < 0.5f ? 1 : 1 - fexp (-dt * 2200 / base[P_PSmo]);
        for (int l = 0; l < Lanes; ++l) { const float a = lanes[l][i0], b = lanes[l][i1], y = fabs_ (b - a) > 0.45f ? a : a + (b - a) * fr; src[S_P1 + l] += ((snapNext ? y : y) - src[S_P1 + l]) * (snapNext ? 1 : sm); }
        src[S_Env] = mod.run (Ctl / maxf (1.0f, base[P_EAtk] * 0.001f * sr), timeCoef (base[P_EDec], sr / Ctl), base[P_ESus], timeCoef (base[P_ERel], sr / Ctl));
        float loud = 0; for (auto& v : voice) loud = maxf (loud, v.ampNow); src[S_Amp] = loud;
        src[S_Wheel] += (wheel - src[S_Wheel]) * 0.1f;
        // ---- what they move
        float add[NumParams]; bool hit[NumParams]; for (int p = 0; p < P_Mod1; ++p) { add[p] = 0; hit[p] = false; }
        for (int m = 0; m < NumMods; ++m)
        {
            const int s = (int) base[P_Mod1 + m * 3], d = (int) base[P_Mod1 + m * 3 + 1]; if (s == 0 || d == 0) continue;
            const int p = kDest[d]; if (p >= P_Mod1) continue; hit[p] = true; add[p] += src[s] * base[P_Mod1 + m * 3 + 2];
        }
        const float k = snapNext ? 1 : 0.25f;
        for (int p = 0; p < P_Mod1; ++p)
        {
            if (isStep[p] < 0) isStep[p] = isStepped (p) ? 1 : 0;
            if (isStep[p]) { val[p] = base[p]; continue; }
            float t = base[p];
            if (hit[p]) { float q = clampv (norm[p] + add[p], 0.0f, 1.0f); if (exps[p] != 1 && q > 0) q = fpow (q, exps[p]); t = kParams[p].min + q * (kParams[p].max - kParams[p].min); }
            val[p] += (t - val[p]) * (p == P_Pitch ? (snapNext ? 1 : 0.5f) : k);
        }
        // ---- turn that into coefficients
        const float glide = base[P_Glide] < 1 ? 0 : fexp (-dt * 3200 / base[P_Glide]);
        const float bendSt = bend * base[P_Bend], drift = val[P_Drift];
        const int poly = (int) base[P_Mode] == 2;
        for (int v = 0; v < MaxVoices; ++v)
        {
            auto& x2 = voice[v]; if (x2.amp.stage == Env::Off && ! x2.gate) { x2.ampNow = 0; continue; }
            x2.pitch = x2.target + (x2.pitch - x2.target) * (poly ? 0 : glide);
            const float st = x2.pitch + val[P_Pitch] + bendSt;
            auto& c = vc[v];
            const float f0 = 440 * exp2_ ((st - 69) / 12);
            c.subInc = f0 * exp2_ (val[P_SOct]) * isr;
            for (int o = 0; o < 2; ++o)
            {
                const int q = o * OscStride; const int n = (int) base[P_AUni + q];
                const float f = f0 * exp2_ (val[P_AOct + q] + val[P_ASemi + q] / 12), det = val[P_ADet + q], slip = (o ? 0.5f : -0.5f) * val[P_Slip];
                float gsum = 0;
                for (int u = 0; u < n; ++u)
                {
                    const float pos = n == 1 ? 0 : 2 * (float) u / (float) (n - 1) - 1;
                    x2.wob[o][u] += (rng.next() * 0.9f - x2.wob[o][u]) * minf (1.0f, dt * 2.2f) * 1.0f;
                    const float cents = det * pos * (0.72f + 0.28f * pos * pos) + x2.wob[o][u] * drift * 260;
                    c.inc[o][u] = clampv ((f * exp2_ (cents / 1200) + slip) * isr, 0.0f, 0.45f);
                    const float w = val[P_AWid + q] * (n == 1 ? 0.0f : ((u & 1) ? -1.0f : 1.0f) * (0.35f + 0.65f * fabs_ (pos)));
                    const float g = n > 2 ? 1 - 0.35f * fabs_ (pos) : 1; gsum += g * g;
                    c.gl[o][u] = g * fsqrt (0.5f * (1 - w)) * 1.4142f; c.gr[o][u] = g * fsqrt (0.5f * (1 + w)) * 1.4142f;
                }
                const float lev = val[P_ALev + q], g = lev * lev / fsqrt (gsum);
                for (int u = 0; u < n; ++u) { c.gl[o][u] *= g; c.gr[o][u] *= g; }
                c.mip[o] = Waves::mipFor (f * isr * (1 + 0.9f * val[P_AWarp + q]));
            }
            if (v == 0 || poly) lastHz = f0;
        }
        const float ktr = exp2_ (val[P_Track] * (voice[0].pitch + val[P_Pitch] - 36) / 12);
        const float q = 0.55f + 11 * val[P_Res] * val[P_Res] * val[P_Res] + 1.6f * val[P_Res];
        fc = Svf::coef (val[P_Cut] * ktr, q, sr); fc2 = Svf::coef (val[P_Cut] * ktr, 0.6f, sr);
        const int nn = (int) base[P_NCnt]; const float ratio = 1.16f + 1.9f * val[P_NSpr] * val[P_NSpr] + 0.5f * val[P_NSpr];
        for (int i = 0; i < nn; ++i) nc[i] = Svf::coef (clampv (val[P_NPos] * fpow (ratio, (float) i - 0.5f * (float) (nn - 1)), 40.0f, 16000.0f), 1.1f, sr);
        split = Svf::coef (val[P_Split], 0.707f, sr);
        const auto amt = [&] (int on) { return base[on] > 0.5f ? val[on + 1] : 0.0f; };
        fx.ph = amt (P_PhOn); fx.gr = amt (P_GrOn); fx.co = amt (P_CoOn); fx.vo = amt (P_VoOn); fx.cr = amt (P_CrOn); fx.sq = amt (P_SqOn); fx.wi = amt (P_WiOn); fx.sp = amt (P_SpOn);
        // phaser sweep
        phLfo = wrap01 (phLfo + val[P_PhRate] * dt);
        for (int c = 0; c < 2; ++c) { const float s = 0.5f + 0.5f * fsin (kTau * (phLfo + 0.16f * (float) c)); const float g = ftan (kPi * minf (0.45f, 140 * exp2_ (s * 5.2f) * isr)); phA[c] = (g - 1) / (g + 1); }
        // comb follows the note
        combLen = clampv (sr / maxf (20.0f, lastHz * exp2_ (val[P_CoTune] / 12)), 4.0f, (float) CombN - 4);
        // vowel
        if (fx.vo > 0.001f)
        {
            static const float F[5][3] = { { 320, 800, 2300 }, { 450, 880, 2500 }, { 760, 1250, 2600 }, { 560, 1850, 2550 }, { 310, 2250, 3000 } };
            const float vp = val[P_VoPos]; const int a = clampv ((int) vp, 0, 3); const float t = vp - (float) a;
            for (int i = 0; i < 3; ++i) vcf[i] = Svf::coef (F[a][i] + (F[a + 1][i] - F[a][i]) * t, 6.5f + 1.5f * (float) i, sr);
        }
        crInc = minf (1.0f, val[P_CrRate] * isr);
        wiPh = wrap01 (wiPh + val[P_WiRate] * dt);
        for (int i = 0; i < 2; ++i) { const float d = (0.007f + 0.0045f * (float) i + 0.0024f * fsin (kTau * (wiPh + 0.37f * (float) i))) * sr; wiD[i] = d; }
        spFb = 0.55f + 0.42f * val[P_SpSize];
        outG = dbToGain (val[P_Vol]);
        aAtk = 1 / maxf (1.0f, maxf (0.7f, base[P_AAtk]) * 0.001f * sr); aDec = timeCoef (base[P_ADec], sr); aRel = timeCoef (base[P_ARel], sr); aSus = base[P_ASus];
        snapNext = false;
    }

    float grit (float x, float a, int type) const
    {
        switch (type)
        {
            case 0:  { const float g = 1 + 14 * a * a; return tanhA (x * g + 0.12f * a) * (1 - 0.35f * a); }
            case 1:  { const float g = 1 + 26 * a * a, y = clampv (x * g, -1.0f, 1.0f); return (1.5f * y - 0.5f * y * y * y) * (1 - 0.4f * a); }
            case 2:  { const float y = waves.sin01 (x * (0.16f + 1.15f * a * a) + 1); return (x * (1 - a) + y * (0.35f + 0.65f * a)) * 0.95f; }
            case 3:  { const float g = 1 + 20 * a * a, y = tanhA (x * g); return tanhA (y + a * 0.9f * waves.sin01 (y * 1.3f + 1) * (y > 0 ? 1.0f : 0.45f)) * (1 - 0.3f * a); }
            default: { const float g = 1 + 9 * a, y = tanhA (x * g); return (y * (1 - a) + a * (1.7f * fabs_ (y) - 0.75f)) * 0.9f; }
        }
    }
    void render (float* L, float* R, int n)
    {
        const float fd = 1 + 5 * val[P_FDrive] * val[P_FDrive], fdc = 1 / fsqrt (fd), noise = val[P_Noise] * val[P_Noise] * 0.6f, fm = val[P_Fm] * val[P_Fm] * 0.9f, na = val[P_NAmt];
        const int ft = (int) base[P_FType], nn = (int) base[P_NCnt], gt = (int) base[P_GrType], ua = (int) base[P_AUni], ub = (int) base[P_BUni];
        const float ka = warpKnee (val[P_AWarp]), kb = warpKnee (val[P_BWarp]);
        const float shp = val[P_SShape], sdr = 1 + 7 * val[P_SDrive] * val[P_SDrive], sdc = 1 / tanhA (minf (3.0f, sdr)), sl = val[P_SLev] * val[P_SLev] * 0.95f;
        const int wa = (int) base[P_AWave], wb = (int) base[P_BWave];
        for (int i = 0; i < n; ++i)
        {
            float l = 0, r = 0, sub = 0;
            for (int v = 0; v < MaxVoices; ++v)
            {
                auto& x = voice[v]; if (x.amp.stage == Env::Off) continue;
                const auto& c = vc[v];
                float e = x.amp.run (aAtk, aDec, aSus, aRel); x.ampNow = e; e *= 1 - val[P_VelAmt] * (1 - x.vel);
                float ol = 0, orr = 0, b0 = 0;
                const float* tb = waves.t[wb][c.mip[1]]; const float* ta = waves.t[wa][c.mip[0]];
                for (int u = 0; u < ub; ++u) { float& p = x.ph[1][u]; p += c.inc[1][u]; if (p >= 1) p -= 1; const float y = Waves::read (tb, kb == 0.5f ? p : warpPhase (p, kb)); if (u == 0) b0 = y; ol += y * c.gl[1][u]; orr += y * c.gr[1][u]; }
                const float pm = fm * b0;
                for (int u = 0; u < ua; ++u) { float& p = x.ph[0][u]; p += c.inc[0][u]; if (p >= 1) p -= 1; float q = ka == 0.5f ? p : warpPhase (p, ka); if (fm > 0.0001f) q = wrap01 (q + pm + 4); const float y = Waves::read (ta, q); ol += y * c.gl[0][u]; orr += y * c.gr[0][u]; }
                l += ol * e; r += orr * e;
                x.sub += c.subInc; if (x.sub >= 1) x.sub -= 1;
                float s = Waves::read (waves.sine, x.sub);
                if (shp > 0.001f) { const float tr = x.sub < 0.25f ? 4 * x.sub : (x.sub < 0.75f ? 2 - 4 * x.sub : 4 * x.sub - 4); s += shp * (tanhA (tr * (1.1f + 1.6f * shp)) - s); }
                sub += tanhA (s * sdr) * sdc * e;
            }
            if (noise > 0.00001f) { const float w = rng.next() * noise * src[S_Amp]; l += w; r += w * 0.6f + rng.next() * noise * src[S_Amp] * 0.4f; }
            // ---- filter and notches
            l = tanhA (l * 0.62f * fd) * fdc * 1.55f; r = tanhA (r * 0.62f * fd) * fdc * 1.55f;
            l = filt (0, l, ft); r = filt (1, r, ft);
            if (na > 0.001f) for (int k = 0; k < nn; ++k) { l -= na * nz[0][k].band (nc[k], l); r -= na * nz[1][k].band (nc[k], r); }
            l = spl[0].high (split, l); r = spl[1].high (split, r);
            // ---- effects
            if (fx.co > 0.001f) { l = comb (0, l); r = comb (1, r); combAt = (combAt + 1) & (CombN - 1); }
            if (fx.ph > 0.001f) { l = phaser (0, l); r = phaser (1, r); }
            if (fx.gr > 0.001f) { l = drive (0, l, gt); r = drive (1, r, gt); }
            if (fx.vo > 0.001f) { l = vowel (0, l); r = vowel (1, r); }
            if (fx.cr > 0.001f)
            {
                crPh += crInc; if (crPh >= 1) { crPh -= 1; const float q = exp2_ (11 - 8 * fx.cr); crH[0] = (float) (int) (l * q + (l < 0 ? -0.5f : 0.5f)) / q; crH[1] = (float) (int) (r * q + (r < 0 ? -0.5f : 0.5f)) / q; }
                const float m = minf (1.0f, fx.cr * 1.6f); l += m * (crH[0] - l); r += m * (crH[1] - r);
            }
            if (fx.sq > 0.001f) squash (l, r);
            l = post[0].high (split, l); r = post[1].high (split, r);
            // ---- width: everything wide stays out of the low end
            float mid = 0.5f * (l + r), side = 0.5f * (l - r);
            if (fx.wi > 0.001f)
            {
                wiB[wiAt] = mid; float t[2];
                for (int k = 0; k < 2; ++k) { const float d = (float) wiAt - wiD[k] + WideN; const int j = (int) d; const float f = d - (float) j; t[k] = wiB[j & (WideN - 1)] * (1 - f) + wiB[(j + 1) & (WideN - 1)] * f; }
                wiAt = (wiAt + 1) & (WideN - 1); side = side * (1 + 0.5f * fx.wi) + fx.wi * 0.62f * (t[0] - t[1]);
            }
            side = sh2.high (sideHp, sh1.high (sideHp, side));
            if (fx.sp > 0.001f) space (mid, side);
            const float s = sub * sl;
            float a = (mid * 0.9f + s) * outG, b = side * 0.9f * outG;
            l = a + b; r = a - b;
            l = clip (l); r = clip (r);
            L[i] = l; R[i] = r;
            const float m2 = fabs_ (l + r) * 0.5f; level += (m2 - level) * (m2 > level ? 0.02f : 0.0004f);
            if ((++scopeDiv & 1) == 0) { scope[scopeAt] = 0.5f * (l + r); scopeAt = (scopeAt + 1) & (ScopeN - 1); }
        }
    }
    static float clip (float x) { const float a = fabs_ (x); if (a < 0.7f) return x; const float y = 0.7f + 0.29f * tanhA ((a - 0.7f) / 0.29f); return x < 0 ? -y : y; }
    float filt (int c, float x, int t)
    {
        float lp, bp; f1[c].run (fc, x, lp, bp);
        if (t == 0) return f2[c].low (fc2, lp);
        if (t == 1) return lp;
        if (t == 2) return bp * fsqrt (fc.k) * 1.3f;
        return x - fc.k * bp - lp;
    }
    float comb (int c, float x)
    {
        const float d = (float) combAt - combLen + CombN; const int j = (int) d; const float f = d - (float) j;
        float y = combB[c][j & (CombN - 1)] * (1 - f) + combB[c][(j + 1) & (CombN - 1)] * f;
        combD[c] += (y - combD[c]) * 0.55f; y = combD[c];
        const float fb = 0.55f + 0.38f * fx.co; combB[c][combAt] = tanhA (x + y * fb);
        return x * (1 - 0.45f * fx.co) + y * fx.co * 0.85f;
    }
    float phaser (int c, float x)
    {
        const float a = phA[c]; float y = x + phFb[c] * 0.55f * fx.ph;
        for (int k = 0; k < 6; ++k) { const float o = a * y + phZ[c][k]; phZ[c][k] = y - a * o; y = o; }
        phFb[c] = tanhA (y);
        const float m = minf (1.0f, fx.ph * 1.2f); return x * (1 - 0.5f * m) + y * 0.5f * m * 1.1f;
    }
    float drive (int c, float x, int type)
    {
        float a, b; up_[c].up (x, a, b); a = grit (a, fx.gr, type); b = grit (b, fx.gr, type); const float y = dn_[c].down (a, b);
        const float o = y - dcX[c] + dcR * dcY[c]; dcX[c] = y; dcY[c] = o; return o;
    }
    float vowel (int c, float x)
    {
        const float y = 2.3f * vz[c][0].band (vcf[0], x) + 2.0f * vz[c][1].band (vcf[1], x) + 1.5f * vz[c][2].band (vcf[2], x);
        return x * (1 - 0.82f * fx.vo) + y * fx.vo * 1.25f;
    }
    void squash (float& l, float& r)
    {
        static const float want[3] = { 0.30f, 0.26f, 0.20f };
        float bl[3], br[3];
        bl[0] = sq[0][0].low (xLo, l); br[0] = sq[0][1].low (xLo, r);
        const float hl = sq[1][0].low (xHi, l), hr = sq[1][1].low (xHi, r);
        bl[1] = hl - bl[0]; br[1] = hr - br[0]; bl[2] = l - hl; br[2] = r - hr;
        l = r = 0; const float tilt = val[P_SqTilt];
        for (int b = 0; b < 3; ++b)
        {
            const float p = maxf (fabs_ (bl[b]), fabs_ (br[b])); sqE[b] += (p - sqE[b]) * (p > sqE[b] ? 0.02f : 0.0006f);
            if (++sqN[b] >= 8) { sqN[b] = 0; const float e = maxf (sqE[b], 0.004f); const float g = clampv (fpow (want[b] / e, e > want[b] ? 0.75f : 0.55f), 0.1f, 7.0f); sqT[b] = 1 + fx.sq * (g - 1); if (b == 2) sqT[b] *= 1 + 0.6f * tilt * fx.sq; if (b == 0) sqT[b] *= 1 - 0.6f * tilt * fx.sq; }
            sqG[b] += (sqT[b] - sqG[b]) * 0.01f;
            l += bl[b] * sqG[b]; r += br[b] * sqG[b];
        }
    }
    void space (float& m, float& s)
    {
        static const int len[4] = { 1559, 2113, 2633, 3187 };
        float d[4]; for (int k = 0; k < 4; ++k) { d[k] = spB[k][(spAt - len[k] + SpaceN) & (SpaceN - 1)]; spD[k] += (d[k] - spD[k]) * 0.42f; d[k] = spD[k]; }
        const float h = 0.5f * (d[0] + d[1] + d[2] + d[3]), in = spIn.high (sideHp, m) * 0.6f;
        for (int k = 0; k < 4; ++k) spB[k][spAt] = in * ((k & 1) ? -1.0f : 1.0f) + (d[k] - h) * spFb;
        spAt = (spAt + 1) & (SpaceN - 1);
        m += fx.sp * 0.55f * (d[0] + d[2]); s += fx.sp * 0.75f * (d[1] - d[3]);
    }

    static constexpr int CombN = 8192, WideN = 2048, SpaceN = 4096;
    struct VC { float inc[2][9] = {}, gl[2][9] = {}, gr[2][9] = {}, subInc = 0; int mip[2] = {}; } vc[MaxVoices];
    Voice voice[MaxVoices]; Waves waves; Rng rng; Env mod;
    float sr = 48000, isr = 1 / 48000.0f, bpm = 174, songBeats = 0, noteBeats = 0, bend = 0, wheel = 0, lastHz = 43.65f;
    float base[NumParams] = {}, norm[NumParams] = {}, exps[NumParams] = {}, lastN[NumParams]; signed char isStep[NumParams]; bool snapNext = true;
    float drawn[Lanes * LanePts] = {}, lanes[Lanes][LanePts] = {}; int pattern = -1;
    int heldNotes[32] = {}, heldN = 0, ctlLeft = 0, scopeDiv = 0;
    float lfo[2] = {}, r0[2] = {}, r1[2] = { 0.3f, -0.4f };
    float aAtk = 0.01f, aDec = 0.999f, aRel = 0.99f, aSus = 1, outG = 1, dcR = 0.998f;
    Svf::C fc, fc2, nc[6], split, fxHp, sideHp, xLo, xHi, vcf[3];
    Svf f1[2], f2[2], nz[2][6], spl[2], post[2], sh1, sh2, vz[2][3], sq[2][2], spIn;
    struct { float ph = 0, gr = 0, co = 0, vo = 0, cr = 0, sq = 0, wi = 0, sp = 0; } fx;
    float phLfo = 0, phA[2] = {}, phZ[2][6] = {}, phFb[2] = {};
    float combB[2][CombN] = {}, combD[2] = {}, combLen = 500; int combAt = 0;
    Half up_[2], dn_[2]; float dcX[2] = {}, dcY[2] = {};
    float crPh = 0, crInc = 0.2f, crH[2] = {};
    float sqE[3] = {}, sqT[3] = { 1, 1, 1 }, sqG[3] = { 1, 1, 1 }; int sqN[3] = { 0, 3, 5 };
    float wiB[WideN] = {}, wiD[2] = { 300, 500 }, wiPh = 0; int wiAt = 0;
    float spB[4][SpaceN] = {}, spD[4] = {}, spFb = 0.7f; int spAt = 0;
public:
    Engine() { for (auto& s : isStep) s = -1; for (auto& n : lastN) n = -9; }
};
} // namespace low
