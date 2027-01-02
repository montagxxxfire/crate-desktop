// Makes a patch that sounds like a sound you drop in. It measures the sample (pitch, loudness over time, brightness over time, noise, width),
// plays every preset at the same note and measures those the same way, then takes the nearest few and turns their controls until they get
// nearer. It works by listening to the real engine, so what it finds is what you'll hear. Lowlife and Highlife share this file.
// No framework and no allocation: the browser version runs it too, one step() at a time.
#pragma once
#if defined (LOW_WASM) || defined (HIGH_WASM)
extern "C" { double sin(double); double cos(double); double exp(double); double pow(double,double); double log2(double); }
#else
 #include <cmath>
#endif

namespace match
{
constexpr int SR = 32000, MaxLen = SR * 5 / 2, FftN = 4096, NF = 12, NB = 34, NE = 100;
inline float absf (float x) { return __builtin_fabsf (x); }
inline float lim (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float db (float power) { return power > 1.0e-14f ? 3.01029996f * (float) ::log2 ((double) power) : -140.0f; }

// what a sound is like, in numbers
struct Print { float band[NF][NB], peaky[NF][NB], env[3][NE], width, loud; };

struct Ear
{
    float win[FftN], cs[FftN / 2], sn[FftN / 2], re[FftN], im[FftN]; int edge[NB + 1];
    Ear()
    {
        for (int i = 0; i < FftN; ++i) win[i] = 0.5f - 0.5f * (float) ::cos (6.283185307 * i / FftN);
        for (int i = 0; i < FftN / 2; ++i) { cs[i] = (float) ::cos (6.283185307 * i / FftN); sn[i] = (float) -::sin (6.283185307 * i / FftN); }
        for (int b = 0; b <= NB; ++b) { const double f = 30 * ::pow (15000.0 / 30, (double) b / NB); edge[b] = (int) (f * FftN / SR + 0.5); if (b && edge[b] <= edge[b - 1]) edge[b] = edge[b - 1] + 1; }
    }
    void fft()
    {
        for (int i = 1, j = 0; i < FftN; ++i) { int b = FftN >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float q = re[i]; re[i] = re[j]; re[j] = q; q = im[i]; im[i] = im[j]; im[j] = q; } }
        for (int len = 2; len <= FftN; len <<= 1) { const int h = len / 2, st = FftN / len; for (int i = 0; i < FftN; i += len) for (int k = 0; k < h; ++k) { const float cr = cs[k * st], ci = sn[k * st]; const int a = i + k, b = a + h; const float xr = re[b] * cr - im[b] * ci, xi = re[b] * ci + im[b] * cr; re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi; } }
    }
    // len is how long the sound being matched is; both are measured at the same moments
    void listen (const float* L, const float* R, int len, Print& o)
    {
        for (int f = 0; f < NF; ++f)
        {
            const int at = (int) ((float) (len > FftN / 2 ? len - FftN / 4 : 0) * (float) ::pow ((double) f / (NF - 1), 1.7));
            // the window's middle sits a little after the moment, so the first one hears the attack
            for (int i = 0; i < FftN; ++i) { const int k = at + i - FftN / 4; re[i] = k >= 0 && k < len ? (L[k] + R[k]) * 0.5f * win[i] : 0; im[i] = 0; }
            fft();
            for (int b = 0; b < NB; ++b)
            {
                double s = 0, lg = 0; float top = 0; const int n = edge[b + 1] - edge[b]; for (int k = edge[b]; k < edge[b + 1]; ++k) { const float e = re[k] * re[k] + im[k] * im[k] + 1.0e-12f; s += (double) e; top = top > e ? top : e; } (void) lg;
                o.band[f][b] = db ((float) s); o.peaky[f][b] = n < 6 ? 0 : db (top / (float) (s / n)) / db ((float) n);      // 1: one clean partial. near 0: noise
            }
        }
        float lo = 0, lo2 = 0, hi = 0, hi2 = 0; const float al = 1 - (float) ::exp (-6.2832 * 180 / SR), ah = 1 - (float) ::exp (-6.2832 * 2200 / SR); double mm = 0, ss = 0; float loud = 0, run = 0;
        for (int e = 0, i = 0; e < NE; ++e)
        {
            const int to = (int) ((double) len * (e + 1) / NE); double a = 0, b = 0, c = 0; const int n = to - i;
            for (; i < to; ++i) { const float m = (L[i] + R[i]) * 0.5f, s = (L[i] - R[i]) * 0.5f; lo += (m - lo) * al; lo2 += (lo - lo2) * al; hi += (m - hi) * ah; hi2 += (hi - hi2) * ah; const float h = m - hi2, d = hi2 - lo2; a += (double) (lo2 * lo2); b += (double) (d * d); c += (double) (h * h); mm += (double) (m * m); ss += (double) (s * s); const float y = d + h * 1.4f + lo2 * 0.6f; run += (y * y - run) * (1.0f / 2000); loud = loud > run ? loud : run; }
            const double k = n > 0 ? 1.0 / n : 0; o.env[0][e] = db ((float) (a * k)); o.env[1][e] = db ((float) (b * k)); o.env[2][e] = db ((float) (c * k));
        }
        o.width = (float) (ss / (mm + ss + 1e-12)); o.loud = db (loud + 1.0e-12f);
    }
    // how far apart two sounds are, in something like decibels. Level doesn't count
    static float apart (const Print& a, const Print& b)
    {
        float ta = -200, tb = -200; for (int f = 0; f < NF; ++f) for (int k = 0; k < NB; ++k) { ta = ta > a.band[f][k] ? ta : a.band[f][k]; tb = tb > b.band[f][k] ? tb : b.band[f][k]; }
        float s = 0, w = 0, p = 0, pw = 0; const float floor_ = -62;
        for (int f = 0; f < NF; ++f) for (int k = 0; k < NB; ++k)
        {
            float x = a.band[f][k] - ta, y = b.band[f][k] - tb; x = x < floor_ ? floor_ : x; y = y < floor_ ? floor_ : y; const float m = ((x > y ? x : y) - floor_) / -floor_, q = m * m + 0.02f; float d = absf (x - y); d = d > 30 ? 30 : d; s += q * d; w += q;
            if (m > 0.45f) { p += m * absf (a.peaky[f][k] - b.peaky[f][k]); pw += m; }
        }
        float ea = -200, eb = -200; for (auto& l : a.env) for (float x : l) ea = ea > x ? ea : x; for (auto& l : b.env) for (float x : l) eb = eb > x ? eb : x;
        float es = 0, ew = 0; for (int l = 0; l < 3; ++l) for (int e = 0; e < NE; ++e) { float x = a.env[l][e] - ea, y = b.env[l][e] - eb; x = x < -50 ? -50 : x; y = y < -50 ? -50 : y; const float m = ((x > y ? x : y) + 50) / 50, q = m * m + 0.02f; float d = absf (x - y); d = d > 30 ? 30 : d; es += q * d; ew += q; }
        return s / w + 0.7f * es / ew + 9 * (pw > 0 ? p / pw : 0) + 5 * absf (a.width - b.width);
    }
};

struct Pitch { int note = 48; float cents = 0; bool sure = false; };

// the note a sound plays, from the parts of it that repeat most exactly
inline Pitch pitchOf (const float* x, int len, int fallback)
{
    static float d[1400]; Pitch r; r.note = fallback; float best[12], sure[12]; int n = 0; const int W = 1900;
    for (int k = 0; k < 10; ++k)
    {
        const int at = (int) ((float) len * (0.02f + 0.085f * (float) k)) + 300; if (at + W + 1400 >= len) { if (n > 0 || len < W + 1500) break; }
        const int base = at + W + 1400 < len ? at : (len > W + 1400 ? len - W - 1401 : 0); double e = 0; for (int i = 0; i < W; ++i) e += (double) (x[base + i] * x[base + i]); if (e < 1.0e-6) continue;
        double run = 0; int tau = -1; float low = 9; int lowAt = 0; d[0] = 1;
        for (int t = 1; t < 1400; ++t) { float s = 0; for (int i = 0; i < W; i += 2) { const int j = base + i + t; const float q = x[base + i] - (j < len ? x[j] : 0); s += q * q; } run += (double) s; d[t] = run > 0 ? (float) ((double) s * t / run) : 1; }
        for (int t = 10; t < 1398; ++t) { if (d[t] < low) { low = d[t]; lowAt = t; } if (tau < 0 && d[t] < 0.16f && d[t] <= d[t + 1]) tau = t; }
        if (tau < 0) tau = lowAt; if (tau < 2) continue; const float a = d[tau - 1], b = d[tau], c = d[tau + 1], q = a - 2 * b + c, off = absf (q) > 1.0e-9f ? lim (0.5f * (a - c) / q, -0.5f, 0.5f) : 0;
        best[n] = 69 + 12 * (float) ::log2 ((double) SR / ((double) tau + (double) off) / 440); sure[n++] = 1 - lim (b, 0.0f, 1.0f);
    }
    // the note most of it agrees on
    float top = 0, pick = 0; for (int i = 0; i < n; ++i) { float s = 0, m = 0; for (int j = 0; j < n; ++j) if (absf (best[j] - best[i]) < 0.6f) { const float w = sure[j] * sure[j]; s += w; m += w * best[j]; } if (s > top) { top = s; pick = m / s; } }
    if (n == 0) return r; float all = 0; for (int i = 0; i < n; ++i) all += sure[i] * sure[i]; (void) all;
    if (top > 0.45f * (float) (n < 2 ? 1 : n) * 0.8f) { int m = (int) (pick + 0.5f); r.cents = (pick - (float) m) * 100; r.sure = true; while (m > 96) m -= 12; r.note = m < 21 ? m + 12 : m; if (m < 21) r.sure = false; }
    return r;
}

struct Var { int p; bool choice; float step; };          // a control it may turn, and by how much to begin with

// Syn supplies: NumParams, NumPresets, MaxVars, Fallback (the note for sounds with no pitch), preset(i, v), ready(v, decays), vars(v, out) -> count,
// norm(p, v), real(p, n), steps(p) (choices of a stepped control), render(v, note, gate, L, R, n), volume (a control in dB)
template <class Syn> class Job
{
public:
    static constexpr int P = Syn::NumParams, Keep = 4;
    Syn syn; Ear ear; Pitch pitch; float aim = 0, gate = 0; bool decays = false;
    float best[P]; float gap = 999, firstGap = 999, presetGap = 999; int from = -1;            // the answer: every control, how far off it is, and the preset it grew from

    // rate: of the sample. Returns false when there's nothing in it
    bool start (const float* L, const float* R, int n, double rate)
    {
        stage = 0; float pk = 0; for (int i = 0; i < n; ++i) { const float a = absf (L[i]), b = absf (R[i]); pk = pk > a ? pk : a; pk = pk > b ? pk : b; } if (n < 200 || pk < 1.0e-4f) return false;
        int a = 0; while (a < n && absf (L[a]) < pk * 0.012f && absf (R[a]) < pk * 0.012f) ++a; a = a > 32 ? a - 32 : 0;
        bring (L, R, n, a, rate, 1, pk); pitch = pitchOf (mono(), len, Syn::Fallback); if (pitch.sure && absf (pitch.cents) > 2) bring (L, R, n, a, rate, ::pow (2.0, -(double) pitch.cents / 1200), pk);
        // silence at the end isn't part of it
        int z = len; while (z > SR / 12 && absf (tl[z - 1]) < 0.0025f && absf (tr[z - 1]) < 0.0025f) --z; len = z;
        float e[50], top = 0; int peakAt = 0; for (int k = 0; k < 50; ++k) { double s = 0; const int p0 = len / 50 * k, p1 = len / 50 * (k + 1); for (int i = p0; i < p1; ++i) s += (double) (tl[i] * tl[i] + tr[i] * tr[i]); e[k] = db ((float) (s / (p1 - p0 + 1)) + 1.0e-10f); if (k == 0 || e[k] > top) { top = e[k]; peakAt = k; } }
        int last = 49; while (last > 2 && e[last] < top - 12) --last; const float early = (e[last / 4] + e[last / 4 + 1]) / 2, late = (e[last * 3 / 4] + e[last * 3 / 4 + 1]) / 2; (void) peakAt;
        decays = early - late > 5 || last < 12; gate = decays ? (float) len / SR : (float) len / SR * (float) (last + 1) / 50; if (gate > (float) len / SR - 0.01f) gate = (float) len / SR;
        ear.listen (tl, tr, len, want); brief = len < SR * 9 / 10 ? len : SR * 9 / 10; ear.listen (tl, tr, brief, wantBrief); gap = firstGap = 999; from = -1; seed = 12345; begin (true); return true;
    }
    // a different answer to the same sound: grows from other presets
    void another() { for (int k = 0; k < Keep; ++k) if (top_[k].i >= 0 && nUsed < 200) used[nUsed++] = top_[k].i; if (nUsed > Syn::NumPresets / 2) nUsed = 0; gap = firstGap = 999; from = -1; seed += 977; begin (false); }
    // keeps going with the one it has
    void closer (const float* v = nullptr) { if (v) { for (int p = 0; p < P; ++p) best[p] = v[p]; gap = look (best); } stage = 3; cur = 0; again = true; load (0, best, gap); left = total = 260; plan (0, 0.5f); }

    bool working() const { return stage > 0; }
    float progress() const { return stage == 0 ? 1.0f : stage == 1 ? 0.2f * (float) at / Syn::NumPresets : stage == 2 ? 0.2f + 0.4f * ((float) cur + 1 - (float) left / (float) total) / Keep : again ? 1 - (float) left / (float) total : 0.6f + 0.4f * (1 - (float) left / (float) total); }
    // one look. false when it's finished
    bool step()
    {
        if (stage == 1)
        {
            // every preset, as it comes
            bool skip = false; for (int i = 0; i < nUsed; ++i) if (used[i] == at) skip = true;
            if (! skip) { float v[P]; syn.preset (at, v); const float g = look (v, true); loud[nLoud++] = got.loud; for (int k = 0; k < Keep; ++k) if (g < top_[k].g) { for (int j = Keep - 1; j > k; --j) top_[j] = top_[j - 1]; top_[k].i = at; top_[k].g = g; break; } }
            if (++at >= Syn::NumPresets) { stage = 2; cur = 0; again = false; presetGap = top_[0].g; middle(); openOne(); } return true;
        }
        if (stage == 2)
        {
            if (left > 0) { turn(); return true; }
            bank (cur); if (++cur < Keep && top_[cur].i >= 0) { openOne(); return true; }
            int b = 0; for (int k = 1; k < Keep; ++k) if (top_[k].i >= 0 && top_[k].g < top_[b].g) b = k; from = top_[b].i; firstGap = top_[b].g; load (b, slot[b], top_[b].g); stage = 3; again = false; left = total = Syn::Polish; plan (b, 0.8f); return true;
        }
        if (stage == 3)
        {
            if (left > 0) { turn(); return true; }
            for (int p = 0; p < P; ++p) best[p] = now[p]; gap = nowGap; level(); again = true; stage = 0;
        }
        return false;
    }
    int length() const { return len; } const float* left_() const { return tl; } const float* right_() const { return tr; }
    // 0..100, for people. Identical sounds score about 1, sounds with nothing in common about 30
    int likeness() const { return (int) lim (104 - gap * 5.2f, 5, 99); }

private:
    struct Top { int i; float g; }; Top top_[Keep]; float slot[Keep][P]; int used[260], nUsed = 0;
    int stage = 0, at = 0, cur = 0, left = 0, total = 1, len = 0, nLoud = 0; bool again = false; unsigned seed = 1;
    float tl[MaxLen], tr[MaxLen], ol[MaxLen], or_[MaxLen], loud[Syn::NumPresets + 4], now[P], nowGap = 999; Print want, wantBrief, got; int brief = 0; Var var[Syn::MaxVars]; float size[Syn::MaxVars]; signed char way[Syn::MaxVars]; int order[Syn::MaxVars], nVar = 0, turnAt = 0;

    const float* mono() { for (int i = 0; i < len; ++i) ol[i] = (tl[i] + tr[i]) * 0.5f; return ol; }
    unsigned rnd() { seed = seed * 196314165u + 907633515u; return seed >> 8; }
    void begin (bool clean) { if (clean) nUsed = 0; stage = 1; at = 0; nLoud = 0; for (auto& t : top_) { t.i = -1; t.g = 999; } }
    // the sample at the rate it's compared at, in tune, as loud as the rest
    void bring (const float* L, const float* R, int n, int a, double rate, double bend, float pk)
    {
        const double st = rate / SR / bend; len = (int) ((double) (n - a) / st); if (len > MaxLen) len = MaxLen; const float k = 0.8f / pk; float z[2][4] = {}; const float c = rate > SR * 1.05 ? (float) (1 - ::exp (-6.2832 * 15000 / rate)) : 1; (void) z; (void) c;
        const int w = st > 1 ? (int) (st * 2 + 0.999) : 1;      // a short average in place of every other sample keeps the top from folding over
        for (int i = 0; i < len; ++i) { const double x = (double) a + i * st; const int j = (int) x; const float f = (float) (x - j); float l = 0, r = 0, s = 0; for (int q = -w + 1; q <= w; ++q) { const int u = j + q; if (u < 0 || u >= n) continue; const float h = 1 - absf ((float) q - f) / (float) w; if (h <= 0) continue; l += L[u] * h; r += R[u] * h; s += h; } if (s > 0) { l /= s; r /= s; } tl[i] = l * k; tr[i] = r * k; }
    }
    float look (const float* v, bool quick = false)
    {
        const int full = len, len = quick ? brief : full; int g = (int) (gate * SR); g = g > len ? len : g; syn.render (v, pitch.note, g, ol, or_, len); for (int i = 0; i < len; ++i) if (! (absf (ol[i]) < 50) || ! (absf (or_[i]) < 50)) return 900;
        ear.listen (ol, or_, len, got); return got.loud < -95 ? 800 : Ear::apart (quick ? wantBrief : want, got);
    }
    void openOne() { float v[P]; syn.preset (top_[cur].i, v); const float g0 = look (v); float w[P]; for (int p = 0; p < P; ++p) w[p] = v[p]; syn.ready (w, decays, gate, pitch.sure); const float g = look (w); if (g < g0 * 1.12f) load (cur, w, g); else load (cur, v, g0); left = total = Syn::Tries; plan (cur, 1); }
    void load (int, const float* v, float g) { for (int p = 0; p < P; ++p) now[p] = v[p]; nowGap = g; }
    void bank (int k) { for (int p = 0; p < P; ++p) slot[k][p] = now[p]; top_[k].g = nowGap; }
    void plan (int, float scale) { nVar = syn.vars (now, var); for (int i = 0; i < nVar; ++i) { size[i] = var[i].step * scale; way[i] = rnd() & 1 ? 1 : -1; } turnAt = 0; shuffle(); }
    void shuffle() { for (int i = 0; i < nVar; ++i) order[i] = i; for (int i = nVar - 1; i > 0; --i) { const int j = (int) (rnd() % (unsigned) (i + 1)), q = order[i]; order[i] = order[j]; order[j] = q; } }
    // turns one control one way; keeps it if that's nearer
    void turn()
    {
        for (int guard = 0; guard < nVar * 3; ++guard)
        {
            if (turnAt >= nVar) { turnAt = 0; shuffle(); } const int i = order[turnAt++]; const Var& q = var[i]; if (! q.choice && size[i] < 0.012f) continue;
            const float was = now[q.p]; float v;
            if (q.choice) { const int n = syn.steps (q.p); if (n < 2) continue; v = syn.real (q.p, (float) (rnd() % (unsigned) n) / (float) (n - 1)); if (v == was) continue; }
            else { const float n0 = syn.norm (q.p, was), jit = 0.7f + 0.6f * (float) (rnd() & 1023) / 1023; float n1 = lim (n0 + (float) way[i] * size[i] * jit, 0, 1); if (absf (n1 - n0) < 0.004f) { way[i] = (signed char) -way[i]; n1 = lim (n0 + (float) way[i] * size[i] * jit, 0, 1); } v = syn.real (q.p, n1); if (v == was) { size[i] *= 0.5f; continue; } }
            --left; now[q.p] = v; const float g = look (now);
            if (g < nowGap - 0.002f) { nowGap = g; if (! q.choice) size[i] *= 1.35f; } else { now[q.p] = was; if (! q.choice) { way[i] = (signed char) -way[i]; size[i] *= 0.62f; } }
            return;
        }
        left = 0;
    }
    // as loud as the built-in sounds are at this note
    void middle() { for (int i = 1; i < nLoud; ++i) { const float x = loud[i]; int j = i; for (; j > 0 && loud[j - 1] > x; --j) loud[j] = loud[j - 1]; loud[j] = x; } aim = nLoud > 0 ? loud[nLoud / 2] : -20; }
    void level() { look (best); float pk = 0; for (int i = 0; i < len; ++i) { const float a = absf (ol[i]), b = absf (or_[i]); pk = pk > a ? pk : a; pk = pk > b ? pk : b; } float d = lim (aim - got.loud, -24, 24); const float room = -db (pk * pk + 1.0e-9f) - 0.5f; d = d > room ? room : d; syn.louder (best, d); }
};
} // namespace match
