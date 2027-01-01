// The Performer: four lanes of movement, up to 16 bars long, 32 points to a bar.
// Built-in patterns are written as one letter a bar; a drawn pattern holds its own points.
#pragma once
#include "Dsp.h"

namespace low
{
constexpr int Lanes = 4, BarPts = 32, MaxBars = 16, LanePts = BarPts * MaxBars, NumPats = 33;

constexpr int NumShapes = 23;
inline const char* const kShapeNames[NumShapes] = { "Off", "Full", "Fall", "Fast fall", "Rise", "Late rise", "Wave", "Wave x4", "Wave x8", "Chop x8", "Chop x16", "Dip", "Hill", "Stairs down", "Stairs up", "Late dive", "Gallop", "Off beats", "Triplets", "Pings", "Half", "Two hits", "Hold and fall" };
inline float shapeAt (int s, float x)     // x is 0..1 through the bar
{
    const auto fr = [] (float v) { return v - (float) (int) v; };
    switch (s)
    {
        case 0:  return 0;
        case 1:  return 1;
        case 2:  return fpow (1 - x, 1.8f);
        case 3:  return fpow (1 - x, 5.0f);
        case 4:  return x;
        case 5:  return x * x * x;
        case 6:  return 0.5f - 0.5f * fcos (x * kTau * 2);
        case 7:  return 0.5f - 0.5f * fcos (x * kTau * 4);
        case 8:  return 0.5f - 0.5f * fcos (x * kTau * 8);
        case 9:  return fr (x * 8) < 0.5f ? 1.0f : 0.0f;
        case 10: return fr (x * 16) < 0.5f ? 1.0f : 0.0f;
        case 11: return fabs_ (2 * x - 1);
        case 12: return 1 - fabs_ (2 * x - 1);
        case 13: return 1 - (float) (int) (x * 4) / 3.0f;
        case 14: return (float) (int) (x * 4) / 3.0f;
        case 15: return x < 0.62f ? 1.0f : fpow (1 - (x - 0.62f) / 0.38f, 1.6f);
        case 16: { const int k = (int) (x * 16); return (k % 4 == 0 || k % 4 == 2 || k % 4 == 3) ? 1 - 0.7f * fr (x * 16) : 0.1f; }
        case 17: { const int k = (int) (x * 8); return (k & 1) ? 1 - 0.6f * fr (x * 8) : 0.0f; }
        case 18: return 0.5f - 0.5f * fcos (x * kTau * 6);
        case 19: return fpow (1 - fr (x * 4), 3.0f);
        case 20: return x < 0.5f ? 1.0f : 0.0f;
        case 21: { const float y = x < 0.1875f ? x / 0.1875f : (x >= 0.375f && x < 0.75f ? (x - 0.375f) / 0.375f : 1); return fpow (1 - y, 1.3f); }
        default: { const float y = clampv ((x - 0.15f) / 0.22f, 0.0f, 1.0f); return 1 - y * y * (3 - 2 * y); }
    }
}
// lane 1 is meant for the filter, 2 for the notches, 3 for pitch, 4 for dirt. Any lane can go anywhere
inline const char* const kPatLanes[NumPats][Lanes] = {
    { "A", "A", "A", "A" },
    { "CGCQ", "EGMC", "WAWD", "CACE" },   { "CALA", "EAMA", "WAAA", "BACA" },   { "QQQG", "GGHG", "AAAD", "AAAC" },
    { "VVVQ", "LLLE", "AAAD", "VAVA" },   { "CACA", "GGGG", "DAPA", "ACAC" },   { "JJKJ", "GLGE", "AAAA", "JAJK" },
    { "SSSS", "EEMM", "AAAD", "SASA" },   { "QQQQ", "GMGM", "AAAA", "AAQQ" },   { "EFEF", "GGGG", "AAAA", "AAEE" },
    { "CCCC", "MMMM", "AAAA", "CACA" },   { "GGGG", "MMMM", "AAAA", "AGAG" },   { "GHIK", "EEEE", "AAAD", "AACE" },
    { "PPPP", "CCCC", "PAPA", "APAP" },   { "TTTT", "GGGG", "AAAA", "TATA" },   { "NNNN", "OOOO", "ANAN", "AANN" },
    { "OOOO", "NNNN", "AAAA", "OOAA" },   { "RRRR", "GGGG", "AAAA", "RARA" },   { "FFFF", "EEEE", "AAAF", "FAFA" },
    { "CECE", "ECEC", "DADA", "ECEC" },   { "KJKJ", "HIHI", "AAAA", "JKJK" },   { "KKKK", "GGGG", "AAAA", "AKAK" },
    { "HHHH", "GGGG", "AAAA", "AHAH" },   { "IIII", "GGGG", "AAAA", "AIAI" },   { "HISH", "GGEC", "AAAD", "HAIA" },
    { "CGCQHICSCGJQHKFA", "EEMMGGCCEMGCGHEA", "WAPAWAAAWAPADAPA", "AACAAACEAACAEEEA" }, { "EEFFGHIK", "GGGGHHII", "AAAAAAAA", "AACCEEFF" },
    { "DCPC", "CCCC", "DDPP", "BCBC" },   { "EAFA", "MAMA", "AADA", "EAFA" },   { "MLML", "GGGG", "ADAD", "LMLM" },
    { "QVQV", "GGLL", "AAAA", "VQVQ" },   { "GGCG", "GGGG", "AAAD", "AAAA" },   { "A", "A", "A", "A" }
};
inline int len_ (const char* s) { int n = 0; while (s[n]) ++n; return n; }
inline float patternAt (int pat, int lane, int pt)
{
    const char* s = kPatLanes[pat][lane]; const int b = pt / BarPts;
    return shapeAt (s[b % len_ (s)] - 'A', ((float) (pt % BarPts) + 0.0f) / BarPts);
}
} // namespace low
