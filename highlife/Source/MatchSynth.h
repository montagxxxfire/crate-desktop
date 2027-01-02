// Highlife, as Match.h needs it: played offline, one patch at a time
#pragma once
#include "Engine.h"
#include "Presets.h"
#include "Match.h"

namespace high
{
struct MatchSynth
{
    static constexpr int NumParams = high::NumParams, NumPresets = high::NumPresets, MaxVars = 64, Fallback = 48, Tries = 80, Polish = 320;
    Engine clean, e; Bank bank[3]; bool made[3] = {}; unsigned last[3] = {}, clock = 0; float Tempo = 120;
    MatchSynth() { clean.prepare ((float) match::SR); clean.lazy = true; }
    void preset (int i, float* v) { loadPreset (i, v); v[P_JTrig] = 1; }
    float norm (int p, float v) const { return toNorm (p, v); } float real (int p, float n) const { return fromNorm (p, n); }
    int steps (int p) const { return (int) (kParams[p].max - kParams[p].min) + 1; }
    static int row (const float* v, int src, int dst) { const int d = destOf (dst); for (int m = 0; m < NumMods; ++m) if ((int) v[P_Mod1 + m * 3] == src && (int) v[P_Mod1 + m * 3 + 1] == d) return m; return -1; }
    static void addRow (float* v, int src, int dst) { if (row (v, src, dst) >= 0) return; for (int m = NumMods - 1; m >= 0; --m) if (v[P_Mod1 + m * 3] < 0.5f || v[P_Mod1 + m * 3 + 1] < 0.5f || v[P_Mod1 + m * 3 + 2] == 0) { v[P_Mod1 + m * 3] = (float) src; v[P_Mod1 + m * 3 + 1] = (float) destOf (dst); v[P_Mod1 + m * 3 + 2] = 0; return; } }
    void ready (float* v, bool decays, float gate, bool)
    {
        const float ms = gate * 1000, beats = gate * Tempo / 60; static const float len[7] = { 128, 64, 32, 16, 8, 4, 2 }; addRow (v, S_Env, P_Pitch); if (decays) { v[P_Sus] = 0; v[P_Dec] = clampv (ms * 0.5f, 10.0f, 12000.0f); } v[P_Rel] = clampv (decays ? ms * 0.35f : 200, 10.0f, 16000.0f); v[P_Hall] *= 0.5f; v[P_Atk] = minf (v[P_Atk], ms * 0.15f);
        // the journey covers the sound once, from the moment you play
        int k = 6; while (k > 0 && len[k] < beats * 0.9f) --k; v[P_JLen] = (float) k; v[P_JMode] = 0; v[P_JTrig] = 1;
    }
    template <class T> using A = T[];
    int vars (const float* v, match::Var* o)
    {
        int n = 0; const auto k = [&] (int p, float s) { o[n++] = { p, false, s }; };
        for (int p : A<int> { P_MatA, P_MatA, P_MatB, P_AirT, P_FType }) o[n++] = { p, true, 0 };
        for (int p : A<int> { P_Cut, P_Cut, P_Atk, P_Atk, P_Dec, P_Sus, P_Rel, P_FEnv, P_Blur, P_Blur, P_Hall, P_AirL, P_Sub, P_Morph, P_Res }) k (p, 0.14f);
        for (int p : A<int> { P_Strch, P_Layers, P_Spread, P_Width, P_AirC, P_AirD, P_Tape, P_Ens, P_Str, P_StrD, P_Echo, P_Shim, P_HallS, P_HallD, P_LoCut, P_JAmt, P_J1, P_J2, P_J3, P_J4, P_J6, P_J8 }) k (p, 0.2f);
        const int m = row (v, S_Env, P_Pitch); if (m >= 0) k (P_Mod1 + m * 3 + 2, 0.05f);
        return n;
    }
    void render (const float* v, int note, int gate, float* L, float* R, int n)
    {
        e = clean; for (int p = 0; p < NumParams; ++p) e.setParam (p, v[p]); const Recipe r = e.recipe(); int b = -1; for (int i = 0; i < 3; ++i) if (made[i] && bank[i].r == r) b = i;
        if (b < 0) { b = 0; for (int i = 1; i < 3; ++i) if (last[i] < last[b]) b = i; bank[b].start (r, (float) match::SR); made[b] = true; } last[b] = ++clock; e.bank = &bank[b];
        e.setTempo (Tempo); e.seek (0); e.snap(); e.noteOn (note, 0.9f);
        for (int i = 0; i < n;) { int m = n - i < 512 ? n - i : 512; if (i < gate && i + m > gate) m = gate - i; if (i == gate) e.noteOff (note); e.process (L + i, R + i, m); i += m; }
    }
    void louder (float* v, float d) { v[P_Vol] = clampv (v[P_Vol] + d, kParams[P_Vol].min, kParams[P_Vol].max); }
};
using MatchJob = match::Job<MatchSynth>;
} // namespace high
