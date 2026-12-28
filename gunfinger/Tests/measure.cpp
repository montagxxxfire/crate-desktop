// Measures every preset, and every macro at full, so gen.py can match their loudness.
#include "../Source/Engine.h"
#include "../Source/Macros.h"
#include <cstdio>
#include <algorithm>
#include <memory>
#include <vector>
using namespace gun;
// loudest quarter second, with the low end counted less, the way ears do
static void measure (const float* v, int shift, float& lu, float& pk)
{
    static auto e = std::make_unique<Engine>(); const float sr = 48000; const int N = 72000;
    e->prepare (sr); e->setTempo (174); for (int i = 0; i < NumParams; ++i) e->setParam (i, v[i]); e->snapParams();
    const int notes[2] = { 29 + shift, 34 + shift }; double best = 0; pk = 0; float L[240], R[240];
    std::vector<double> pw;
    Biquad hp; hp.highpass (180, .6f, sr); BqState s[2];
    e->noteOn (notes[0], .9f);
    for (int i = 0; i < N; i += 240)
    {
        if (i == 48000) e->noteOff (notes[0]);
        e->process (L, R, 240); double p = 0;
        for (int j = 0; j < 240; ++j) { const float a = s[0].run (hp, L[j]), b = s[1].run (hp, R[j]); p += a * a + b * b + .22 * (L[j] * L[j] + R[j] * R[j]); pk = std::max (pk, std::max (std::fabs (L[j]), std::fabs (R[j]))); }
        pw.push_back (p / 480);
    }
    for (size_t i = 0; i + 40 <= pw.size(); ++i) { double x = 0; for (int j = 0; j < 40; ++j) x += pw[i + j]; best = std::max (best, x / 40); }
    lu = (float) (10 * std::log10 (best + 1e-12));
}
int main()
{
    printf ("[");
    for (int p = 0; p < NumPresets; ++p)
    {
        float v[NumParams], lu, pk; loadPreset (p, v); const int sh = kPresetGroups[kPresets[p].group].demoShift; measure (v, sh, lu, pk);
        printf ("%s{\"name\":\"%s\",\"out\":%g,\"lu\":%.2f,\"pk\":%.3f,\"mc\":[", p ? ",\n" : "", kPresets[p].name, v[P_Out], lu, pk);
        for (int m = 0; m < 8; ++m)
        {
            float w[NumParams], l2, p2, o = 0; for (int i = 0; i < NumParams; ++i) w[i] = v[i];
            for (const PV* t = kPresets[p].macro[m].to; t->p >= 0; ++t) { if (t->p == P_Out) o = t->v; w[t->p] = fromNorm (t->p, toNorm (t->p, v[t->p]) + t->v); }
            measure (w, sh, l2, p2); printf ("%s[%.2f,%g,%g]", m ? "," : "", l2 - lu, o, w[P_Out]);
        }
        printf ("]}");
    }
    printf ("]\n");
}
