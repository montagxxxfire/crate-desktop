// PocketKit - fills, written out the way a drummer would think of them. One token for each sixteenth:
//   H M L F  the toms, high to floor      S snare   K kick   c hat   .  nothing      small letters are quieter
//   2 3 4 6  that many strokes in the step     *  flam      a+b  both at once
#pragma once
#include <JuceHeader.h>
#include <vector>

namespace pkit
{
constexpr int kFlam = 9;      // in the grid: a grace note just ahead of the beat
struct FillStyle { const char* name; const char* group; const char* about; float from; std::vector<const char*> beat, half, bar; };      // from: how loud it starts, rising to full
enum FillKind { fillRoll, fillTomRun, fillBuild, fillDrop, fillStutter, fillShuffle, fillRound, fillTumble, fillRuffs, fillBig, fillClimb, fillMarch, fillLinear, fillGun, fillSpeed, fillChatter, fillTurn, kNumFills };
inline const std::vector<FillStyle>& fillStyles()
{
    static const std::vector<FillStyle> v = {
        { "Snare roll", "Snare", "Sixteenths getting louder", 0.45f, {}, {}, {} },
        { "Tom run", "Toms", "Toms and snare taking turns, high to low", 0.6f, { "H s M F", "S H s F", "H s F s" }, { "H s M s L s F s", "H s H M s M F F", "S H s M s L F F" }, { "H s H s M s M s L s L s F s F F", "S s H s S s M s H s M s L F F F" } },
        { "Build", "Electronic", "Hats, then claps and snares stacking up", 0.45f, {}, {}, {} },
        { "Drop", "Electronic", "Everything out but a last kick", 1, {}, {}, {} },
        { "Stutter", "Electronic", "The first beat again and again", 1, {}, {}, {} },
        { "Shuffle", "Electronic", "The bar's own hits, moved round", 1, {}, {}, {} },
        { "Round the toms", "Toms", "Snare, high, middle, low, floor", 0.72f, { "H2 M2 L2 F2", "H M L F+K", "S H M F", "H H2 M F+K" }, { "S s H h M m F f", "H h H M m M F F+K", "S2 s H2 h M2 m F2 F", "H H M M L L F F+K", "S S H H M M F F2" }, { "S s S s H h H h M m M m F f F f", "S S2 H h H2 H M m M2 M F f F2 F+K", "H . h H M . m M L . l L F f F2 F+K", "S s s S H h h H M m m M F f F F+K" } },
        { "Tom tumble", "Toms", "Two hands and a foot, in threes that fall across the beat", 0.8f, { "H M K F", "M F K F+K", "H K M F" }, { "H H K M M K F F", "S H K M M K F F+K", "H M K H M K F F", "H K M K L K F F" }, { "S S K H H K M M K L L K F F K F", "H M K H M K H M K H M K F F F2 F+K", "S H K H M K M L K L F K F F F2 F" } },
        { "Tom ruffs", "Toms", "Quick bursts that land on a drum", 0.8f, { "H3 . F3 F", "M3 M F3 F+K", "H3 M F3 F" }, { "H3 H M3 M L3 L F3 F", "H3 . h M3 . m F3 F+K", "S3 H . H3 M . F3 F" }, { "S3 S . s H3 H . h M3 M . m F3 F F2 F+K", "H3 H H3 H M3 M M3 M L3 L L3 L F3 F F3 F+K" } },
        { "Big toms", "Toms", "Slow and heavy, with the kick underneath", 0.9f, { "H*+K . F*+K .", "M+K . F*+K F" }, { "H*+K . M*+K . L*+K . F*+K .", "H+K . . M+K . . F*+K F", "H+K . H+K . F*+K . F+K F+K" }, { "S*+K . . S*+K . . H*+K . . M*+K . . F*+K . F+K F+K", "H+K . h H M+K . m M L+K . l L F+K . F*+K .", "H*+K . H+K . M*+K . M+K . L*+K . L+K . F*+K . F+K F+K" } },
        { "Climb", "Toms", "From the floor up", 0.6f, { "F L M H", "F M H H2" }, { "F f L l M m H H", "F F L M M L M H2", "F+K F L L M M H H2" }, { "F f F f L l L l M m M m H h H2 H2", "F F+K L F L L+K M L M M+K H M H H H2 S*" } },
        { "Flam march", "Snare", "Flams moving round the kit", 0.75f, { "S* s s2 S*", "S* H* M* F*" }, { "S* s s S* s s S2 S", "S* . H* . M* . F* .", "S* s H* h M* m F* F+K" }, { "S* s s S* s s S* s S* s H* h M* m F* F+K", "S* . s S* . s S* . H* . h M* . m F* F+K" } },
        { "Linear", "Whole kit", "One limb at a time: hat, snare, kick, never together", 0.85f, { "S K c F", "c K s2 S", "s K S F" }, { "c K s c K s K S", "S c K S c K F F+K", "c s K c s K S2 S", "S K H K M K F F" }, { "c K s c K s c K s c K s S K S2 S", "S c K c S c K K H M K H M K F F+K", "S K c s K c S K H K M K L K F F+K" } },
        { "Machine gun", "Electronic", "Thirty-seconds with the pitch falling", 0.8f, {}, {}, {} },
        { "Speed up", "Snare", "Each beat twice as fast as the last", 0.55f, { "S S2 S3 S4", "S S S2 S4" }, { "S . S S S2 S2 S4 S4", "S S S S2 S2 S3 S4 S6" }, { "S . . . S . S . S S S S S2 S2 S4 S4", "S . S . S S S S S2 S2 S2 S2 S3 S3 S4 S6" } },
        { "Ghost chatter", "Snare", "Mostly whispers, with a few that shout", 1, { "S s S2 s", "s s2 s S*" }, { "S s s S s s2 S s", "s s S s s2 s S* s", "S s2 s s S s s2 S" }, { "S s s2 s s s S s s2 s S s s s2 S* S", "s s S s s2 s s S s s S s S s2 S S*" } },
        { "Break turn", "Whole kit", "How old breaks trip into the next bar", 0.9f, { "K S S2 S*", "S K S S" }, { "K . S s K K S S*", "S . K S . K S2 S*", "s K S s K S K S" }, { "K . K . S . s S . s K K S . S2 S*", "K . K s S s K S s K S s K S S2 S", "K . S K . S s K . S K s S S S2 S*" } },
    };
    return v;
}
struct FillHit { char what = 0; float vel = 0; int rep = 1; };      // what: one of H M L F S K c
struct FillPhrase { std::vector<FillHit> step[16]; int len = 0; };
// a phrase of 4, 8, 12 or 16 steps; empty for the styles worked out in code
inline FillPhrase fillPhrase (int kind, int len, juce::Random& r)
{
    FillPhrase p; kind = juce::jlimit (0, kNumFills - 1, kind); const auto& f = fillStyles()[(size_t) kind]; if (f.beat.empty()) return p; len = juce::jlimit (1, 4, (len + 2) / 4) * 4;
    auto pick = [&] (const std::vector<const char*>& v) { return juce::String (v[(size_t) r.nextInt ((int) v.size())]); };
    const auto text = len == 4 ? pick (f.beat) : len == 8 ? pick (f.half) : len == 16 ? pick (f.bar) : juce::String();
    juce::StringArray t; if (len == 12) { t = juce::StringArray::fromTokens (pick (f.bar), " ", ""); t.removeRange (4, 4); } else t = juce::StringArray::fromTokens (text, " ", "");      // three beats: a bar with its second beat left out
    p.len = std::min (16, t.size());
    for (int s = 0; s < p.len; ++s) for (const auto& q : juce::StringArray::fromTokens (t[s], "+", ""))
    {
        char c = (char) q[0]; if (c == '.' || c == 0) continue; const bool loud = c >= 'A' && c <= 'Z'; if (c != 'c' && ! loud) c = (char) (c - 32); const char x = (char) q.getLastCharacter(); const int rep = x == '*' ? kFlam : x >= '2' && x <= '8' ? x - '0' : 1;
        const float up = f.from + (1 - f.from) * (float) (s + 1) / (float) p.len; p.step[s].push_back ({ c, juce::jlimit (0.08f, 1.0f, (c == 'c' ? 0.6f : loud ? 0.97f : 0.5f) * up * (0.94f + 0.06f * r.nextFloat())), rep });
    }
    return p;
}
} // namespace pkit
