#include <cstdio>
#include <vector>
#include <cmath>
#include <ctime>
#include <cstring>
#include "../engine/corners.h"
using namespace cor;
int main() {
    auto* e = new cor::Engine; float sr = 48000; int N = sr * 8, bad = 0; std::vector<float> s(N); double ph = 0, in = 0;
    for (int i = 0; i < N; i++) { double t = i / sr, f = 55 * (1 + ((int)(t * 2) % 4 == 3 ? .5 : 0)); ph += f / sr; s[i] = .35 * ((ph - floor(ph)) * 2 - 1) * exp(-fmod(t, .5) * 3) + ((fmod(t, .5) < .02) ? .3 * sin(t * 9000) : 0); in += s[i] * s[i]; } in = 10 * log10(in / N);
    auto go = [&](Patch& p, const char* nm, double lo, double hi) { e->prepare(sr); auto L = s, R = s; clock_t t0 = clock(); for (int o = 0; o < N; o += 480) e->process(p, &L[o], &R[o], 480, o / sr * 2.9, 174); double cpu = (double)(clock() - t0) / CLOCKS_PER_SEC / 8 * 100, en = 0, pk = 0, jump = 0, d = 0; for (int i = 0; i < N; i++) { en += L[i] * L[i]; pk = std::max(pk, (double)fabs(L[i])); d = std::max(d, (double)fabs(L[i] - s[i])); if (i) jump = std::max(jump, (double)fabs(L[i] - L[i - 1])); if (!std::isfinite(L[i])) { printf("NAN "); bad++; break; } } en = 10 * log10(en / N + 1e-12) - in; bool b = en < lo || en > hi || pk > 1.01; if (b) bad++; printf("%-26s %6.1f dB  peak %.2f  %4.1f%% cpu  diff %.3f%s\n", nm, en, pk, cpu, d, b ? "  !!" : ""); };
    // every effect, alone in the top right corner, three settings each
    for (int f = 0; f < NFX; f++) for (int k = 0; k < 3; k++) { Patch p; p.init(); p.v[FX0 + TR] = f / (float)(NFX - 1); p.v[A0 + TR] = k == 0 ? fx(f).a : k == 1 ? .05f : 1; p.v[B0 + TR] = k == 0 ? fx(f).b : k == 1 ? .05f : 1; p.v[X_] = p.v[Y_] = 1; char n[40]; snprintf(n, 40, "%s %d", fx(f).name, k); const bool cutty = f == cor::FILTER || f == cor::THIN; go(p, n, cutty ? -50 : -16, 9); }
    int n; auto* t = presets(n); for (int i = 0; i < n; i++) { Patch p, q; char a[300], b[300]; parse(t[i].text, p); write(p, a, 300); parse(a, q); write(q, b, 300); if (strcmp(a, b)) { bad++; printf("TEXT %s\n%s\n", a, b); } p.v[X_] = t[i].x; p.v[Y_] = t[i].y; go(p, t[i].name, -16, 9); for (int c = 0; c < 4; c++) { p.v[X_] = c & 1; p.v[Y_] = c < 2; char m[40]; snprintf(m, 40, "   corner %d", c); if (p.v[MA] < .1f) go(p, m, -40, 9); } }
    Patch p; parse(t[0].text, p); e->prepare(sr); auto L = s, R = s; for (int o = 0; o < N; o += 480) e->process(p, &L[o], &R[o], 480, o / sr * 2, 120); double d = 0; for (int i = 0; i < N; i++) d = std::max(d, (double)fabs(L[i] - s[i])); printf("middle diff %g\n", d); if (d > 1e-4) bad++;
    p.on = false; p.v[X_] = 1; e->prepare(sr); L = s; R = s; e->process(p, L.data(), R.data(), N, 0, 120); d = 0; for (int i = 0; i < N; i++) d = std::max(d, (double)fabs(L[i] - s[i])); printf("off diff %g\n", d); if (d > 1e-6) bad++;
    // changing everything while it plays
    unsigned z = 1; p.on = true; for (int o = 0; o + 480 <= N; o += 480) { for (int i = 0; i < NP; i++) { z = z * 1664525 + 1013904223; if (z >> 30 == 0) p.v[i] = (z >> 8 & 0xffff) / 65535.f; } p.v[MIX] = 1; p.v[OUT] = .5f; e->process(p, &L[o], &R[o], 480, o / sr * 2, 120); for (int i = 0; i < 480; i++) if (!std::isfinite(L[o + i]) || fabs(L[o + i]) > 1.02) { bad++; printf("loud %g at %d\n", L[o + i], o); break; } }
    float pic[2000]; int most = 0; for (int f = 0; f < NFX; f++) for (int a = 0; a <= 4; a++) for (int b = 0; b <= 4; b++) most = std::max(most, draw(f, a / 4.f, b / 4.f, 1, 3.3f, 180, 90, pic, 2000)); printf("most numbers in a picture %d\nbad %d\n", most, bad); return bad != 0; }
