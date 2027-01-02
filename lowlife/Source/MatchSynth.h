// Lowlife, as Match.h needs it: played offline, one patch at a time
#pragma once
#include "Engine.h"
#include "Macros.h"
#include "gun/Engine.h"
#include "Match.h"

namespace low
{
struct MatchSynth
{
    static constexpr int NumParams = low::NumParams, NumPresets = NumSounds, MaxVars = 64, Fallback = 36, Tries = 80, Polish = 320;
    Engine clean, e; gun::Engine g;
    MatchSynth() { clean.prepare ((float) match::SR); for (int w = 0; w < NumWaves; ++w) clean.warm (w); }
    void preset (int i, float* v) { loadPreset (i, v); v[P_PTrig] = v[P_L1Trig] = v[P_L2Trig] = 1; }      // what moves starts with the note, so it sounds the same wherever you play it
    float norm (int p, float v) const { return toNorm (p, v); } float real (int p, float n) const { return fromNorm (p, n); }
    int steps (int p) const { return (int) (kParams[p].max - kParams[p].min) + 1; }
    static int row (const float* v, int src, int dst) { const int d = destOf (dst); for (int m = 0; m < NumMods; ++m) if ((int) v[P_Mod1 + m * 3] == src && (int) v[P_Mod1 + m * 3 + 1] == d) return m; return -1; }
    static void addRow (float* v, int src, int dst) { if (row (v, src, dst) >= 0) return; for (int m = NumMods - 1; m >= 0; --m) if (v[P_Mod1 + m * 3] < 0.5f || v[P_Mod1 + m * 3 + 1] < 0.5f || v[P_Mod1 + m * 3 + 2] == 0) { v[P_Mod1 + m * 3] = (float) src; v[P_Mod1 + m * 3 + 1] = (float) destOf (dst); v[P_Mod1 + m * 3 + 2] = 0; return; } }
    void ready (float* v, bool decays, float gate, bool)
    {
        const float ms = gate * 1000;
        if (v[P_Layer] < 0.5f)
        {
            for (int p : A<int> { P_PhOn, P_GrOn, P_CoOn, P_VoOn, P_CrOn, P_SqOn, P_WiOn, P_SpOn }) v[p] = 1;
            addRow (v, S_Env, P_Cut); addRow (v, S_Env, P_Pitch); addRow (v, S_L2, P_Cut); if (decays) { v[P_ASus] = 0; v[P_ADec] = clampv (ms * 0.5f, 5.0f, 4000.0f); } v[P_ARel] = clampv (decays ? ms * 0.3f : 80, 5.0f, 3000.0f); v[P_Mode] = v[P_Mode] > 1.5f ? 2.0f : 1.0f;
        }
        else { float* q = v + P_Gun; if (decays) { q[gun::P_Sustain] = 0; q[gun::P_Decay] = clampv (ms * 0.5f, 5.0f, 4000.0f); } q[gun::P_Release] = clampv (decays ? ms * 0.3f : 80, 5.0f, 4000.0f); q[gun::P_Answer] = 0; }
    }
    template <class T> using A = T[];
    int vars (const float* v, match::Var* o)
    {
        int n = 0; const auto k = [&] (int p, float s) { o[n++] = { p, false, s }; }; const auto c = [&] (int p) { o[n++] = { p, true, 0 }; };
        if (v[P_Layer] < 0.5f)
        {
            for (int p : A<int> { P_AWave, P_BWave, P_AOct, P_BOct, P_SOct, P_FType, P_GrType }) c (p);
            for (int p : A<int> { P_Cut, P_Cut, P_Res, P_SLev, P_ALev, P_BLev, P_AAtk, P_ADec, P_ASus, P_ARel, P_EDec, P_Noise, P_AWarp, P_BWarp, P_GrAmt, P_SDrive, P_FDrive }) k (p, 0.14f);
            for (int p : A<int> { P_ADet, P_BDet, P_AUni, P_BUni, P_AWid, P_BWid, P_Slip, P_Fm, P_SShape, P_Split, P_NAmt, P_NPos, P_CoAmt, P_CoTune, P_VoAmt, P_VoPos, P_CrAmt, P_CrRate, P_SqAmt, P_SqTilt, P_WiAmt, P_SpAmt, P_SpSize, P_PhAmt }) k (p, 0.18f);
            for (int s : A<int> { S_Env, S_L2 }) { const int m = row (v, s, P_Cut); if (m >= 0) k (P_Mod1 + m * 3 + 2, 0.1f); } const int m = row (v, S_Env, P_Pitch); if (m >= 0) k (P_Mod1 + m * 3 + 2, 0.06f); k (P_L2Hz, 0.1f);
        }
        else
        {
            using namespace gun; const int G = P_Gun;
            for (int p : A<int> { gun::P_ATable, gun::P_BTable, gun::P_AWarp, gun::P_AOct, gun::P_BOct, gun::P_SubOct, gun::P_F1Type, gun::P_F2Type, gun::P_DriveType, gun::P_FmSrc }) c (G + p);
            for (int p : A<int> { gun::P_APos, gun::P_APos, gun::P_AAmt, gun::P_BPos, gun::P_BLev, gun::P_Decay, gun::P_Sustain, gun::P_Release, gun::P_Attack, gun::P_Hold, gun::P_F1Cut, gun::P_F1Cut, gun::P_F1Res, gun::P_F2Cut, gun::P_Drive, gun::P_Sub, gun::P_Punch, gun::P_Noise, gun::P_NoiseDec }) k (G + p, 0.14f);
            for (int p : A<int> { gun::P_ADet, gun::P_AUni, gun::P_FmRatio, gun::P_Fm, gun::P_HitDec, gun::P_HitPos, gun::P_HitFm, gun::P_HitCut, gun::P_Crush, gun::P_Squash, gun::P_Width, gun::P_Space, gun::P_Ring, gun::P_Tear, gun::P_Body, gun::P_PatAmp, gun::P_PatCut, gun::P_PatPos, gun::P_Slam, gun::P_Disp }) k (G + p, 0.16f); k (G + gun::P_HitPit, 0.05f);
        }
        return n;
    }
    void render (const float* v, int note, int gate, float* L, float* R, int n)
    {
        float w[low::NumParams]; for (int p = 0; p < NumParams; ++p) w[p] = v[p]; const bool stab = v[P_Layer] > 0.5f; if (stab) for (int m = 0; m < NumMods; ++m) { const int d = (int) v[P_Mod1 + m * 3 + 1]; if (d > 0 && kDest[d] >= P_Gun) w[P_Mod1 + m * 3] = 0; }
        if (stab)
        {
            constexpr int D = gun::Engine::LatencySamples; float sl[D + 64], sr_[D + 64]; g.prepare ((float) match::SR); for (int p = 0; p < gun::NumParams; ++p) g.setParam (p, w[P_Gun + p]); g.setTempo (Tempo); g.snapParams(); g.noteOn (note, 0.9f);
            int done = 0; while (done < D) { const int m = D - done < 64 ? D - done : 64; g.process (sl, sr_, m); done += m; }
            for (int i = 0; i < n;) { int m = n - i < 512 ? n - i : 512; if (i < gate && i + m > gate) m = gate - i; if (i == gate) g.noteOff (note); g.process (L + i, R + i, m); i += m; }
            return;
        }
        e = clean; for (int p = 0; p < NumLow; ++p) e.setParam (p, w[p]); e.setTempo (Tempo); e.seek (0); e.snap(); e.noteOn (note, 0.9f);
        for (int i = 0; i < n;) { int m = n - i < 512 ? n - i : 512; if (i < gate && i + m > gate) m = gate - i; if (i == gate) e.noteOff (note); e.process (L + i, R + i, m); i += m; }
    }
    void louder (float* v, float d) { const int p = v[P_Layer] > 0.5f ? P_Gun + (int) gun::P_Out : (int) P_Vol; v[p] = clampv (v[p] + d, kParams[p].min, kParams[p].max); }
    float Tempo = 120;
};
using MatchJob = match::Job<MatchSynth>;
} // namespace low
