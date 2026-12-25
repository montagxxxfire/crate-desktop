// Renders every preset to raw float stereo and checks the engine's basic promises.
#include "../Source/Engine.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include <string>
#include <chrono>
using namespace sol;
static int fails = 0;
static void check (bool ok, const char* what, const char* who, float v = 0)
{ if (! ok) { ++fails; printf ("FAIL %-34s %s (%g)\n", what, who, v); } }

struct Ev { float beat; int note; float len; };
static std::vector<float> play (Engine& e, const std::vector<Ev>& ev, float beats, float sr, const std::vector<float>* in = nullptr, int block = 64)
{
    const float spb = 60.0f / 140 * sr; const int N = (int) (beats * spb);
    std::vector<float> out (N * 2), L (block), R (block);
    std::vector<int> st (ev.size(), 0);
    for (int i = 0; i < N; i += block)
    {
        for (size_t k = 0; k < ev.size(); ++k) if (st[k] == 1 && i >= (ev[k].beat + ev[k].len) * spb) { e.noteOff (ev[k].note); st[k] = 2; }
        for (size_t k = 0; k < ev.size(); ++k) if (st[k] == 0 && i >= ev[k].beat * spb) { e.noteOn (ev[k].note, .9f); st[k] = 1; }
        const int m = std::min (block, N - i);
        std::vector<float> ib (block, 0.0f);
        if (in) for (int j = 0; j < m; ++j) ib[j] = (*in)[(i + j) % in->size()];
        e.process (in ? ib.data() : nullptr, L.data(), R.data(), m);
        for (int j = 0; j < m; ++j) { out[2 * (i + j)] = L[j]; out[2 * (i + j) + 1] = R[j]; }
    }
    return out;
}
static void save (const std::string& f, const std::vector<float>& x) { FILE* h = fopen (f.c_str(), "wb"); fwrite (x.data(), 4, x.size(), h); fclose (h); }
static float rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (b - a)); }

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const std::vector<Ev> riff = { {0,29,1.4f},{1.5f,29,.45f},{2,32,.95f},{3,27,.9f},{4,29,1.4f},{5.5f,36,.45f},{6,34,.95f},{7,24,.9f} };
    for (int p = 0; p < NumPresets; ++p)
    {
        for (float sr : { 48000.0f, 44100.0f, 96000.0f })
        {
            const auto& group = kPresetGroups[kPresets[p].group];
            if (sr != 48000.0f && p != group.first) continue;      // other sample rates: one preset per category
            auto e = std::make_unique<Engine>(); e->prepare (sr);
            float v[NumParams]; loadPreset (p, v); for (int i = 0; i < NumParams; ++i) e->setParam (i, v[i]); e->snapParams();
            std::vector<float> voice ((size_t) sr); for (size_t i = 0; i < voice.size(); ++i) { float t = i / sr; voice[i] = .1f * std::sin (6.283f * 150 * t + 4 * std::sin (6.283f * 150 * t) * (1 + std::sin (6.283f * 4 * t))); }
            auto r = riff; if (v[P_Mode] == 2) r = { {0,29,7},{0,32,7},{0,36,7},{0,39,7} };
            for (auto& x : r) x.note += group.demoShift;
            auto t0 = std::chrono::steady_clock::now();
            auto x = play (*e, r, 10, sr, v[P_VocSource] == 2 ? &voice : nullptr);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            float pk = 0, dc = 0; bool nan = false, clickless = true; (void) clickless;
            for (float s : x) { pk = std::max (pk, std::fabs (s)); dc += s; if (! (std::fabs (s) < 10)) nan = true; }
            const size_t body = (size_t) (7.5f * 60 / 140 * sr) * 2;
            const char* nm = kPresets[p].name; const float lv = 20 * std::log10 (rms (x, 0, body) + 1e-9f);
            check (! nan, "finite output", nm); check (pk <= 1.0f, "peak below full scale", nm, pk);
            check (std::fabs (dc / x.size()) < .01f, "no DC offset", nm, dc / x.size());
            check (lv > -36 && lv < -5, "useful loudness (dBFS)", nm, lv);
            if (v[P_Release] <= 500 && v[P_Space] <= .5f && v[P_VocRel] <= 100) check (rms (x, x.size() - 2000, x.size()) < .02f, "goes quiet after release", nm, rms (x, x.size() - 2000, x.size()));
            if (sr == 48000.0f) { printf ("%-24s peak %.2f  rms %.1f dB  cpu %.1f%%\n", nm, pk, lv, 100 * secs / (10 * 60 / 140.0)); save (dir + "/preset" + std::to_string (p) + ".f32", x); }
        }
    }
    // block-size independence at multiples of the control chunk
    { std::vector<float> a, b; for (int blk : { 16, 512 }) { auto e = std::make_unique<Engine>(); e->prepare (48000); float v[NumParams]; loadPreset (0, v); for (int i = 0; i < NumParams; ++i) e->setParam (i, v[i]); e->snapParams();
        (blk == 16 ? a : b) = play (*e, { {0,29,2} }, 2, 48000, nullptr, blk); }
      float d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max (d, std::fabs (a[i] - b[i])); check (d < 1e-6f, "same at any block size", "First Drop", d); }
    // torture: random parameters, notes and odd block sizes
    { srand (7); auto e = std::make_unique<Engine>(); e->prepare (48000); float L[97], R[97], in[97]; bool ok = true; float pk = 0;
      for (int k = 0; k < 20000; ++k) { for (int j = 0; j < 3; ++j) { int p = rand() % NumParams; float t = rand() / (float) RAND_MAX; if (rand() % 4 == 0) t = (float) (rand() & 1); float v = kParams[p].min + t * (kParams[p].max - kParams[p].min); e->setParam (p, isStepped (p) ? std::round (v) : v); }
        if (rand() % 6 == 0) e->noteOn (rand() % 128, 1);
        if (rand() % 6 == 0) e->noteOff (rand() % 128);
        if (rand() % 200 == 0) e->allOff();
        for (float& s : in) s = 2.0f * rand() / RAND_MAX - 1;
        const int m = 1 + rand() % 97;
        e->process (in, L, R, m);
        for (int i = 0; i < m; ++i) { pk = std::max (pk, std::fabs (L[i])); if (! (std::fabs (L[i]) <= 1 && std::fabs (R[i]) <= 1)) ok = false; } }
      check (ok, "survives random settings", "torture", pk); }
    // tuning: additive sine at A3 with everything else off must sit on 220 Hz
    { auto e = std::make_unique<Engine>(); e->prepare (48000); for (int i : { P_VocMix, P_Fm, P_Feedback, P_LfoFm, P_ModFm, P_LfoVowel, P_Drive, P_Squash, P_Sub, P_Width, P_Space }) e->setParam (i, 0);
      e->snapParams(); auto x = play (*e, { {0,57,4} }, 4, 48000); int z = 0; double first = 0, last = 0;
      for (size_t i = 24000; i + 1 < 72000; ++i) if (x[2*i] < 0 && x[2*i+2] >= 0) { const double t = i + x[2*i] / (x[2*i] - x[2*i+2]); if (z++ == 0) first = t; last = t; }
      const double hz = (z - 1) * 48000.0 / (last - first), ct = 1200 * std::log2 (hz / 220); printf ("tuning: %.3f Hz (%.2f cents)\n", hz, ct); check (std::fabs (ct) < 1, "in tune", "A3", (float) ct); }
    printf (fails ? "%d checks failed\n" : "all checks passed\n", fails); return fails != 0;
}
