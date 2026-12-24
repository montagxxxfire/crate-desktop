#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <cmath>
#include <vector>

// Crate Bridge effects: a chain of up to 8 effects on everything the plugin plays,
// with 8 macros that are real (automatable) plugin parameters.
// The settings are plain atomics, so the window edits them while the audio thread reads them, no locks.
namespace bfx
{
    enum Type { None = 0, Filter, Drive, Crush, Delay, Reverb, Chorus, Comp, Width, Trem, EQ, NumTypes };
    inline const char* typeName (int t)
    {
        static const char* n[] = { "Empty", "Filter", "Drive", "Bitcrush", "Delay", "Reverb", "Chorus", "Compressor / OTT", "Width", "Tremolo", "EQ" };
        return t >= 0 && t < NumTypes ? n[t] : "Empty";
    }
    // the four controls of each effect (empty name: unused)
    inline const char* paramName (int t, int k)
    {
        static const char* n[NumTypes][4] = {
            { "", "", "", "" },
            { "Cutoff", "Resonance", "LP / BP / HP", "Drive" },
            { "Amount", "Soft / Hard / Fold", "Tone", "Output" },
            { "Bits", "Rate", "", "" },
            { "Time", "Feedback", "Ping-pong", "Tone" },
            { "Size", "Damping", "Width", "" },
            { "Rate", "Depth", "", "" },
            { "Amount", "Ratio", "Speed", "Upward (OTT)" },
            { "Width", "Mono bass", "", "" },
            { "Rate", "Depth", "Smooth / Hard", "" },
            { "Low", "Mid", "High", "Mid freq" } };
        return t >= 0 && t < NumTypes && k >= 0 && k < 4 ? n[t][k] : "";
    }
    inline bool usesMix (int t) { return t == Delay || t == Reverb || t == Chorus || t == Comp || t == Drive || t == Crush; }

    constexpr int NS = 8, NM = 8, NT = 4;

    struct Slot
    {
        std::atomic<int> type { None };
        std::atomic<bool> on { true };
        std::atomic<float> p[4] { { 0.5f }, { 0.5f }, { 0.5f }, { 0.5f } };
        std::atomic<float> mix { 1.0f };
    };
    struct Map { std::atomic<int> slot { -1 }, param { 0 }; std::atomic<float> lo { 0.0f }, hi { 1.0f }; };

    struct State
    {
        Slot slots[NS];
        Map maps[NM][NT];
        std::atomic<bool> bypass { false };
        juce::String macroName[NM], presetName { "Empty" };   // message thread only

        void clearSlot (int s) { slots[s].type = None; slots[s].on = true; for (auto& v : slots[s].p) v = 0.5f; slots[s].mix = 1.0f; for (auto& m : maps) for (auto& t : m) if (t.slot.load() == s) t.slot = -1; }
        void clearMacro (int m) { for (auto& t : maps[m]) t.slot = -1; macroName[m] = {}; }
        void clearAll() { for (int s = 0; s < NS; ++s) clearSlot (s); for (int m = 0; m < NM; ++m) clearMacro (m); presetName = "Empty"; }
        int firstFree() const { for (int s = 0; s < NS; ++s) if (slots[s].type.load() == None) return s; return -1; }
        bool mapTo (int m, int s, int k, float lo, float hi)
        {
            for (auto& t : maps[m]) if (t.slot.load() == s && t.param.load() == k) { t.lo = lo; t.hi = hi; return true; }
            for (auto& t : maps[m]) if (t.slot.load() < 0) { t.param = k; t.lo = lo; t.hi = hi; t.slot = s; return true; }
            return false;
        }

        juce::var toVar() const
        {
            juce::DynamicObject::Ptr o = new juce::DynamicObject();
            juce::Array<juce::var> sl, mc;
            for (auto& s : slots)
            {
                juce::DynamicObject::Ptr x = new juce::DynamicObject();
                x->setProperty ("t", s.type.load()); x->setProperty ("on", s.on.load()); x->setProperty ("mix", s.mix.load());
                juce::Array<juce::var> p; for (auto& v : s.p) p.add (v.load()); x->setProperty ("p", p);
                sl.add (juce::var (x.get()));
            }
            for (int m = 0; m < NM; ++m)
            {
                juce::DynamicObject::Ptr x = new juce::DynamicObject();
                x->setProperty ("n", macroName[m]);
                juce::Array<juce::var> ts;
                for (auto& t : maps[m]) if (t.slot.load() >= 0) { juce::Array<juce::var> a; a.add (t.slot.load()); a.add (t.param.load()); a.add (t.lo.load()); a.add (t.hi.load()); ts.add (a); }
                x->setProperty ("t", ts);
                mc.add (juce::var (x.get()));
            }
            o->setProperty ("slots", sl); o->setProperty ("macros", mc); o->setProperty ("preset", presetName); o->setProperty ("bypass", bypass.load());
            return juce::var (o.get());
        }
        void fromVar (const juce::var& v)
        {
            if (! v.isObject()) return;
            clearAll();
            if (auto* sl = v.getProperty ("slots", juce::var()).getArray())
                for (int s = 0; s < juce::jmin (NS, sl->size()); ++s)
                {
                    const auto& x = sl->getReference (s);
                    slots[s].type = juce::jlimit (0, NumTypes - 1, (int) x.getProperty ("t", 0));
                    slots[s].on = (bool) x.getProperty ("on", true);
                    slots[s].mix = (float) (double) x.getProperty ("mix", 1.0);
                    if (auto* p = x.getProperty ("p", juce::var()).getArray()) for (int k = 0; k < juce::jmin (4, p->size()); ++k) slots[s].p[k] = (float) (double) p->getReference (k);
                }
            if (auto* mc = v.getProperty ("macros", juce::var()).getArray())
                for (int m = 0; m < juce::jmin (NM, mc->size()); ++m)
                {
                    const auto& x = mc->getReference (m);
                    macroName[m] = x.getProperty ("n", "").toString();
                    if (auto* ts = x.getProperty ("t", juce::var()).getArray())
                        for (auto& t : *ts)
                            if (auto* a = t.getArray()) if (a->size() >= 4) mapTo (m, (int) a->getReference (0), (int) a->getReference (1), (float) (double) a->getReference (2), (float) (double) a->getReference (3));
                }
            presetName = v.getProperty ("preset", "Custom").toString();
            bypass = (bool) v.getProperty ("bypass", false);
        }
    };

    /* ---------- presets: chains in the spirit of Crate's (tape, dub, lo-fi, bass resampling, DnB...) ---------- */
    struct PSlot { int t; float p0, p1, p2, p3, mix; };
    struct PMap { int macro, slot, param; float lo, hi; };
    struct Preset { const char* cat; const char* name; PSlot s[6]; PMap m[8]; const char* macros[8]; };
    inline const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> P = {
            { "Clean", "Empty", {}, {}, {} },
            { "Lo-fi", "Dusty sampler", { { Filter, .62f, .25f, 0, .1f, 1 }, { Crush, .55f, .35f, .5f, .5f, .7f }, { Drive, .25f, 0, .4f, .5f, 1 }, { Width, .35f, .5f, .5f, .5f, 1 } },
              { { 0, 0, 0, .25f, 1 }, { 1, 1, 0, 1, .2f }, { 1, 1, 1, .6f, .05f } }, { "Tone", "Grit" } },
            { "Lo-fi", "Cassette", { { Filter, .7f, .15f, 0, .2f, 1 }, { Chorus, .15f, .25f, .5f, .5f, .35f }, { Drive, .3f, 0, .5f, .5f, 1 } }, { { 0, 0, 0, .3f, 1 }, { 1, 1, 1, .05f, .8f } }, { "Tone", "Wobble" } },
            { "Lo-fi", "Telephone", { { EQ, .1f, .8f, .2f, .55f, 1 }, { Filter, .55f, .35f, .5f, .3f, 1 }, { Drive, .45f, 1, .45f, .45f, 1 } }, { { 0, 2, 0, 0, .6f } }, { "Squeeze" } },
            { "Lo-fi", "8-bit", { { Crush, .9f, .65f, .5f, .5f, 1 }, { Filter, .8f, .1f, 0, 0, 1 } }, { { 0, 0, 0, .3f, 1 }, { 0, 0, 1, .2f, .9f } }, { "Crunch" } },
            { "Tape", "Warm tape", { { Drive, .3f, 0, .55f, .5f, 1 }, { EQ, .6f, .5f, .4f, .5f, 1 }, { Comp, .35f, .35f, .4f, 0, 1 } }, { { 0, 0, 0, 0, .8f } }, { "Saturate" } },
            { "Tape", "Tape stop wash", { { Filter, .85f, .2f, 0, 0, 1 }, { Delay, .6f, .6f, .3f, .4f, .4f }, { Reverb, .7f, .5f, 1, 0, .3f } }, { { 0, 0, 0, .1f, .9f }, { 1, 1, 4, 0, .7f } }, { "Close", "Wash" } },
            { "Dub", "Dub delay", { { Filter, .8f, .2f, 0, .1f, 1 }, { Delay, .6f, .62f, .7f, .35f, .45f }, { Reverb, .55f, .6f, .8f, 0, .2f } }, { { 0, 1, 1, .3f, .9f }, { 1, 1, 5, 0, .8f }, { 2, 0, 0, .3f, 1 } }, { "Feedback", "Throw", "Tone" } },
            { "Dub", "Space echo", { { Drive, .2f, 0, .5f, .5f, 1 }, { Delay, .75f, .55f, .2f, .3f, .4f }, { Chorus, .2f, .3f, 0, 0, .3f }, { Reverb, .6f, .5f, .8f, 0, .25f } }, { { 0, 1, 1, .3f, .92f }, { 1, 3, 5, 0, .7f } }, { "Feedback", "Space" } },
            { "Space", "Big room", { { Reverb, .75f, .45f, 1, 0, .35f }, { EQ, .45f, .5f, .6f, .5f, 1 } }, { { 0, 0, 5, 0, .8f }, { 1, 0, 0, .3f, 1 } }, { "Wet", "Size" } },
            { "Space", "Shimmer pad", { { Chorus, .3f, .6f, 0, 0, .5f }, { Delay, .7f, .5f, .8f, .7f, .35f }, { Reverb, .95f, .2f, 1, 0, .55f }, { Width, .85f, .3f, 0, 0, 1 } }, { { 0, 2, 5, .2f, .9f }, { 1, 1, 5, 0, .7f } }, { "Bloom", "Echo" } },
            { "Space", "Wide stereo", { { Chorus, .2f, .4f, 0, 0, .4f }, { Width, .9f, .4f, 0, 0, 1 } }, { { 0, 1, 0, .5f, 1 } }, { "Width" } },
            { "Filter", "Sweep LP", { { Filter, .95f, .55f, 0, .15f, 1 } }, { { 0, 0, 0, .05f, 1 }, { 1, 0, 1, .1f, .9f } }, { "Cutoff", "Reso" } },
            { "Filter", "Sweep HP", { { Filter, .0f, .45f, 1, 0, 1 } }, { { 0, 0, 0, 0, .8f }, { 1, 0, 1, .1f, .9f } }, { "Cutoff", "Reso" } },
            { "Filter", "Wah", { { Filter, .55f, .8f, .5f, .2f, 1 }, { Drive, .25f, 0, .6f, .5f, 1 } }, { { 0, 0, 0, .3f, .85f } }, { "Wah" } },
            { "Bass music", "Resample grit", { { Drive, .55f, .5f, .5f, .5f, 1 }, { Filter, .75f, .45f, 0, .3f, 1 }, { Comp, .6f, .6f, .6f, .6f, 1 }, { Crush, .4f, .3f, 0, 0, .3f } },
              { { 0, 0, 0, .2f, 1 }, { 1, 1, 0, .25f, 1 }, { 1, 1, 1, .1f, .85f }, { 2, 2, 3, 0, 1 }, { 3, 3, 5, 0, .8f } }, { "Drive", "Growl", "OTT", "Crush" } },
            { "Bass music", "Neuro wobble", { { Filter, .5f, .7f, 0, .4f, 1 }, { Drive, .6f, 1, .55f, .45f, 1 }, { Comp, .7f, .7f, .7f, .8f, 1 }, { Width, .3f, .7f, 0, 0, 1 } },
              { { 0, 0, 0, .15f, .95f }, { 1, 1, 0, .2f, 1 }, { 2, 2, 3, 0, 1 } }, { "Wobble", "Bite", "OTT" } },
            { "Bass music", "Fold & smash", { { Drive, .7f, 1, .6f, .4f, 1 }, { Comp, .75f, .8f, .6f, .9f, 1 }, { Filter, .9f, .2f, 0, 0, 1 } }, { { 0, 0, 0, .2f, 1 }, { 1, 2, 0, .45f, 1 } }, { "Fold", "Close" } },
            { "Bass music", "Sub focus", { { EQ, .7f, .45f, .4f, .4f, 1 }, { Width, .5f, .8f, 0, 0, 1 }, { Comp, .5f, .5f, .5f, .2f, 1 } }, { { 0, 0, 0, .5f, .9f } }, { "Sub" } },
            { "Drum & bass", "Amen crunch", { { Comp, .65f, .7f, .8f, .5f, 1 }, { Drive, .35f, .5f, .6f, .5f, 1 }, { EQ, .55f, .45f, .65f, .6f, 1 } }, { { 0, 0, 0, .2f, .95f }, { 1, 1, 0, .1f, .7f } }, { "Punch", "Dirt" } },
            { "Drum & bass", "Reese movement", { { Chorus, .25f, .7f, 0, 0, .6f }, { Filter, .6f, .4f, 0, .3f, 1 }, { Drive, .45f, 0, .5f, .5f, 1 }, { Width, .6f, .8f, 0, 0, 1 } },
              { { 0, 0, 1, .2f, 1 }, { 1, 1, 0, .25f, .95f }, { 2, 2, 0, .1f, .8f } }, { "Motion", "Filter", "Drive" } },
            { "Drum & bass", "Roller space", { { Comp, .5f, .5f, .7f, .3f, 1 }, { Delay, .25f, .35f, .6f, .6f, .2f }, { Reverb, .45f, .5f, .9f, 0, .18f } }, { { 0, 2, 5, 0, .5f }, { 1, 1, 5, 0, .5f } }, { "Room", "Echo" } },
            { "Dynamics", "OTT smash", { { Comp, .75f, .7f, .7f, 1, 1 } }, { { 0, 0, 3, 0, 1 }, { 0, 0, 0, .3f, .85f } }, { "Depth" } },
            { "Dynamics", "Glue", { { Comp, .4f, .3f, .3f, 0, 1 } }, { { 0, 0, 0, .1f, .7f } }, { "Glue" } },
            { "Dynamics", "Parallel punch", { { Comp, .8f, .9f, .9f, .2f, .5f }, { EQ, .6f, .5f, .6f, .5f, 1 } }, { { 0, 0, 5, 0, 1 } }, { "Punch" } },
            { "Movement", "Trance gate", { { Trem, .75f, .9f, 1, 0, 1 }, { Delay, .3f, .3f, .7f, .6f, .2f } }, { { 0, 0, 1, 0, 1 } }, { "Gate" } },
            { "Movement", "Sidechain pump", { { Trem, .25f, .6f, .3f, 0, 1 } }, { { 0, 0, 1, 0, .9f } }, { "Pump" } },
            { "Movement", "Vibrato chorus", { { Chorus, .55f, .45f, 0, 0, .7f } }, { { 0, 0, 0, .1f, .9f }, { 1, 0, 1, .1f, 1 } }, { "Rate", "Depth" } },
            { "Vocal", "Radio vox", { { EQ, .2f, .75f, .55f, .6f, 1 }, { Drive, .3f, 0, .6f, .5f, 1 }, { Delay, .4f, .25f, .5f, .6f, .15f } }, { { 0, 2, 5, 0, .6f } }, { "Slap" } },
            { "Vocal", "Air & plate", { { EQ, .45f, .5f, .7f, .5f, 1 }, { Comp, .45f, .4f, .5f, .1f, 1 }, { Reverb, .55f, .35f, 1, 0, .25f } }, { { 0, 2, 5, 0, .6f } }, { "Plate" } },
            { "Build-up", "Riser filter", { { Filter, .2f, .6f, 1, 0, 1 }, { Reverb, .7f, .4f, 1, 0, .2f }, { Trem, .9f, 0, 1, 0, 1 } }, { { 0, 0, 0, 0, .85f }, { 0, 1, 5, .1f, .6f }, { 0, 2, 1, 0, .8f } }, { "Build" } },
            { "Build-up", "Wash out", { { Filter, .9f, .3f, 0, 0, 1 }, { Reverb, .9f, .3f, 1, 0, .15f } }, { { 0, 0, 0, 1, .25f }, { 0, 1, 5, .15f, .8f } }, { "Wash" } },
        };
        return P;
    }
    inline void loadPreset (State& st, const Preset& p)
    {
        st.clearAll();
        for (int i = 0; i < 6; ++i)
        {
            const auto& s = p.s[i];
            if (s.t == None) continue;
            st.slots[i].type = s.t; st.slots[i].on = true;
            st.slots[i].p[0] = s.p0; st.slots[i].p[1] = s.p1; st.slots[i].p[2] = s.p2; st.slots[i].p[3] = s.p3;
            st.slots[i].mix = s.mix > 0.0f ? s.mix : 1.0f;
        }
        for (const auto& m : p.m) if (m.hi != m.lo || m.hi > 0.0f) st.mapTo (m.macro, m.slot, m.param, m.lo, m.hi);
        for (int i = 0; i < NM; ++i) st.macroName[i] = p.macros[i] != nullptr ? juce::String (p.macros[i]) : juce::String();
        st.presetName = p.name;
    }

    /* ---------- DSP ---------- */
    struct SVF   // Chamberlin/Simper state-variable filter
    {
        float ic1 = 0, ic2 = 0;
        inline void tick (float x, float g, float k, float& lp, float& bp, float& hp)
        {
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
            lp = v2; bp = v1; hp = x - k * v1 - v2;
        }
    };
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        inline float tick (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void shelf (bool high, double sr, double f, double db)
        {
            const double A = std::pow (10.0, db / 40.0), w = 2.0 * juce::MathConstants<double>::pi * f / sr, c = std::cos (w), s = std::sin (w), al = s / 2.0 * std::sqrt (2.0), sa = 2.0 * std::sqrt (A) * al;
            double B0, B1, B2, A0, A1, A2;
            if (! high) { B0 = A * ((A + 1) - (A - 1) * c + sa); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - sa); A0 = (A + 1) + (A - 1) * c + sa; A1 = -2 * ((A - 1) + (A + 1) * c); A2 = (A + 1) + (A - 1) * c - sa; }
            else { B0 = A * ((A + 1) + (A - 1) * c + sa); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - sa); A0 = (A + 1) - (A - 1) * c + sa; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - sa; }
            set (B0, B1, B2, A0, A1, A2);
        }
        void peak (double sr, double f, double q, double db)
        {
            const double A = std::pow (10.0, db / 40.0), w = 2.0 * juce::MathConstants<double>::pi * f / sr, al = std::sin (w) / (2.0 * q), c = std::cos (w);
            set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }
        void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    };

    struct SlotDsp
    {
        SVF f[2];
        float lp1[2] = {}, hold[2] = {}; int holdN = 0;
        std::vector<float> dl[2]; int dw = 0;           // delay / chorus line
        float fbLp[2] = {};
        juce::Reverb rv;
        float env = 0.0f, envU = 0.0f;
        double ph = 0.0;
        Biquad lo[2], mid[2], hi[2];
        float bassLp[2] = {};
        float last[4] = { -1, -1, -1, -1 };
        juce::AudioBuffer<float> dry;
        void reset() { for (auto& x : f) x = SVF(); for (int c = 0; c < 2; ++c) { std::fill (dl[c].begin(), dl[c].end(), 0.0f); lp1[c] = hold[c] = fbLp[c] = bassLp[c] = 0.0f; lo[c].z1 = lo[c].z2 = mid[c].z1 = mid[c].z2 = hi[c].z1 = hi[c].z2 = 0.0f; } rv.reset(); env = envU = 0.0f; ph = 0.0; }
    };

    class Engine
    {
    public:
        void prepare (double sampleRate, int block)
        {
            sr = sampleRate;
            for (auto& d : dsp)
            {
                for (auto& l : d.dl) l.assign ((size_t) (sr * 2.2) + 8, 0.0f);
                d.rv.setSampleRate (sr);
                d.dry.setSize (2, juce::jmax (16, block), false, false, true);
                d.reset();
            }
            ready = true;
        }
        void reset() { for (auto& d : dsp) d.reset(); }

        // values: the 8 macros, 0..1
        void process (juce::AudioBuffer<float>& b, const State& st, const float* macros, double bpm)
        {
            if (! ready || st.bypass.load()) return;
            const int n = b.getNumSamples();
            if (n <= 0 || b.getNumChannels() < 1) return;
            if (bpm <= 0.0) bpm = 120.0;
            float* L = b.getWritePointer (0);
            float* R = b.getWritePointer (b.getNumChannels() > 1 ? 1 : 0);
            const bool stereo = b.getNumChannels() > 1;
            for (int s = 0; s < NS; ++s)
            {
                const auto& sl = st.slots[s];
                const int t = sl.type.load();
                if (t == None || ! sl.on.load()) continue;
                float p[4];
                for (int k = 0; k < 4; ++k) p[k] = sl.p[k].load();
                float mix = sl.mix.load();
                for (int m = 0; m < NM; ++m)
                    for (const auto& mp : st.maps[m])
                        if (mp.slot.load() == s)
                        {
                            const float v = mp.lo.load() + (mp.hi.load() - mp.lo.load()) * juce::jlimit (0.0f, 1.0f, macros[m]);
                            const int k = mp.param.load();
                            if (k >= 0 && k < 4) p[k] = v; else if (k == 5) mix = v;
                        }
                auto& d = dsp[s];
                if (d.dry.getNumSamples() < n) d.dry.setSize (2, n, false, false, true);
                const bool wetDry = usesMix (t) && mix < 0.999f;
                if (wetDry) { d.dry.copyFrom (0, 0, L, n); d.dry.copyFrom (1, 0, R, n); }
                run (t, d, p, L, R, n, bpm, stereo);
                if (wetDry)
                {
                    const float* dl = d.dry.getReadPointer (0); const float* dr = d.dry.getReadPointer (1);
                    for (int i = 0; i < n; ++i) { L[i] = dl[i] + (L[i] - dl[i]) * mix; if (stereo) R[i] = dr[i] + (R[i] - dr[i]) * mix; }
                }
            }
            // never let the chain clip the DAW: a soft ceiling
            for (int i = 0; i < n; ++i) { L[i] = soft (L[i]); if (stereo) R[i] = soft (R[i]); }
        }

    private:
        static inline float soft (float x) { const float a = std::abs (x); return a < 0.95f ? x : (x > 0 ? 1.0f : -1.0f) * (0.95f + 0.05f * std::tanh ((a - 0.95f) / 0.05f)); }
        void run (int t, SlotDsp& d, const float* p, float* L, float* R, int n, double bpm, bool stereo)
        {
            const float pi = juce::MathConstants<float>::pi;
            float* ch[2] = { L, R };
            const int nc = stereo ? 2 : 1;
            switch (t)
            {
                case Filter:
                {
                    const float fc = (float) juce::jlimit (20.0, sr * 0.45, 20.0 * std::pow (1000.0, (double) p[0]));
                    const float g = std::tan (pi * fc / (float) sr), k = 2.0f - 1.9f * juce::jlimit (0.0f, 1.0f, p[1]), dr = 1.0f + p[3] * 4.0f, dn = 1.0f / std::tanh (dr);
                    const float mode = p[2];
                    for (int c = 0; c < nc; ++c)
                        for (int i = 0; i < n; ++i)
                        {
                            float lp, bp, hp, x = ch[c][i];
                            if (p[3] > 0.01f) x = std::tanh (x * dr) * dn;
                            d.f[c].tick (x, g, k, lp, bp, hp);
                            ch[c][i] = mode < 0.34f ? lp : mode < 0.67f ? bp : hp;
                        }
                    break;
                }
                case Drive:
                {
                    const float amt = 1.0f + p[0] * 14.0f, shape = p[1], out = 0.3f + 1.4f * p[3];
                    const float a = 1.0f - std::exp (-2.0f * pi * (float) (300.0 * std::pow (60.0, (double) p[2])) / (float) sr);
                    for (int c = 0; c < nc; ++c)
                        for (int i = 0; i < n; ++i)
                        {
                            float x = ch[c][i] * amt;
                            x = shape < 0.34f ? std::tanh (x) : shape < 0.67f ? juce::jlimit (-0.8f, 0.8f, x) * 1.25f : std::sin (x * 0.5f * pi) ;
                            d.lp1[c] += a * (x - d.lp1[c]);
                            ch[c][i] = d.lp1[c] * out / (1.0f + p[0] * 0.6f);
                        }
                    break;
                }
                case Crush:
                {
                    const float levels = std::pow (2.0f, 15.0f - 13.0f * p[0]);
                    const int hold = 1 + (int) (p[1] * p[1] * 30.0f);
                    for (int i = 0; i < n; ++i)
                    {
                        if (d.holdN <= 0) { for (int c = 0; c < nc; ++c) d.hold[c] = std::round (ch[c][i] * levels) / levels; d.holdN = hold; }
                        --d.holdN;
                        for (int c = 0; c < nc; ++c) ch[c][i] = d.hold[c];
                    }
                    break;
                }
                case Delay:
                {
                    static const double beatsOf[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
                    const int idx = juce::jlimit (0, 5, (int) (p[0] * 5.99f));
                    const int len = (int) d.dl[0].size();
                    const int dsmp = juce::jlimit (1, len - 2, (int) std::round (beatsOf[idx] * 60.0 / bpm * sr));
                    const float fb = juce::jlimit (0.0f, 0.95f, p[1] * 0.95f), pp = p[2];
                    const float a = 1.0f - std::exp (-2.0f * pi * (float) (500.0 * std::pow (30.0, (double) p[3])) / (float) sr);
                    for (int i = 0; i < n; ++i)
                    {
                        int r = d.dw - dsmp; if (r < 0) r += len;
                        const float yl = d.dl[0][(size_t) r], yr = d.dl[1][(size_t) r];
                        d.fbLp[0] += a * (yl - d.fbLp[0]); d.fbLp[1] += a * (yr - d.fbLp[1]);
                        const float inL = L[i], inR = stereo ? R[i] : L[i];
                        // ping-pong: blend straight feedback with crossed feedback
                        d.dl[0][(size_t) d.dw] = inL + (d.fbLp[0] * (1 - pp) + d.fbLp[1] * pp) * fb;
                        d.dl[1][(size_t) d.dw] = inR * (1 - pp) + (d.fbLp[1] * (1 - pp) + d.fbLp[0] * pp) * fb;
                        if (++d.dw >= len) d.dw = 0;
                        L[i] = inL + yl; if (stereo) R[i] = inR + yr;
                    }
                    break;
                }
                case Reverb:
                {
                    juce::Reverb::Parameters rp;
                    rp.roomSize = 0.3f + 0.69f * p[0]; rp.damping = p[1]; rp.width = p[2]; rp.wetLevel = 0.6f; rp.dryLevel = 1.0f; rp.freezeMode = 0.0f;
                    d.rv.setParameters (rp);
                    if (stereo) d.rv.processStereo (L, R, n); else d.rv.processMono (L, n);
                    break;
                }
                case Chorus:
                {
                    const int len = (int) d.dl[0].size();
                    const double rate = 0.05 + 6.0 * p[0] * p[0], depth = (0.5 + 9.0 * p[1]) * 0.001 * sr, base = 0.012 * sr;
                    for (int i = 0; i < n; ++i)
                    {
                        d.dl[0][(size_t) d.dw] = L[i]; d.dl[1][(size_t) d.dw] = stereo ? R[i] : L[i];
                        d.ph += rate / sr; if (d.ph >= 1.0) d.ph -= 1.0;
                        for (int c = 0; c < nc; ++c)
                        {
                            const double lfo = std::sin (2.0 * juce::MathConstants<double>::pi * (d.ph + c * 0.25));
                            double rp = d.dw - (base + depth * (0.5 + 0.5 * lfo)); while (rp < 0) rp += len;
                            const int i0 = (int) rp, i1 = (i0 + 1) % len; const float fr = (float) (rp - i0);
                            const float y = d.dl[c][(size_t) i0] + (d.dl[c][(size_t) i1] - d.dl[c][(size_t) i0]) * fr;
                            ch[c][i] = 0.5f * (ch[c][i] + y) * 1.4f;
                        }
                        if (++d.dw >= len) d.dw = 0;
                    }
                    break;
                }
                case Comp:
                {
                    const float thr = std::pow (10.0f, (-4.0f - 36.0f * p[0]) / 20.0f), ratio = 1.5f + 18.0f * p[1];
                    const float att = std::exp (-1.0f / (float) ((0.03 - 0.028 * p[2]) * sr)), rel = std::exp (-1.0f / (float) ((0.4 - 0.33 * p[2]) * sr));
                    const float up = p[3], makeup = std::pow (10.0f, (36.0f * p[0] * (1.0f - 1.0f / ratio) * 0.5f) / 20.0f);
                    for (int i = 0; i < n; ++i)
                    {
                        const float lv = juce::jmax (std::abs (L[i]), stereo ? std::abs (R[i]) : 0.0f);
                        d.env = lv > d.env ? att * d.env + (1 - att) * lv : rel * d.env + (1 - rel) * lv;
                        float g = 1.0f;
                        if (d.env > thr) g = std::pow (d.env / thr, 1.0f / ratio - 1.0f);
                        // OTT-style upward compression: quiet detail is lifted toward the threshold
                        if (up > 0.001f && d.env < thr * 0.5f && d.env > 1.0e-5f) g *= juce::jmin (1.0f + 7.0f * up, std::pow ((thr * 0.5f) / d.env, up * 0.6f));
                        g *= makeup;
                        L[i] *= g; if (stereo) R[i] *= g;
                    }
                    break;
                }
                case Width:
                {
                    if (! stereo) break;
                    const float w = p[0] * 2.0f;
                    const float a = 1.0f - std::exp (-2.0f * pi * (float) (40.0 + 260.0 * p[1]) / (float) sr);
                    for (int i = 0; i < n; ++i)
                    {
                        float m = 0.5f * (L[i] + R[i]), s2 = 0.5f * (L[i] - R[i]);
                        d.bassLp[0] += a * (s2 - d.bassLp[0]);
                        if (p[1] > 0.02f) s2 -= d.bassLp[0];   // the side signal loses its lows: mono bass
                        s2 *= w;
                        L[i] = m + s2; R[i] = m - s2;
                    }
                    break;
                }
                case Trem:
                {
                    static const double div[] = { 1.0, 0.5, 0.25, 0.125 };
                    const double per = div[juce::jlimit (0, 3, (int) (p[0] * 3.99f))] * 60.0 / bpm;
                    const float depth = p[1], hard = p[2];
                    for (int i = 0; i < n; ++i)
                    {
                        d.ph += 1.0 / (per * sr); if (d.ph >= 1.0) d.ph -= 1.0;
                        float lfo = (float) (0.5 + 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * d.ph));
                        if (hard > 0.5f) lfo = d.ph < 0.5 ? 1.0f : 0.0f;
                        if (hard > 0.2f && hard <= 0.5f) lfo = (float) juce::jmin (1.0, d.ph * 4.0);   // a pump: duck then swell
                        const float g = 1.0f - depth * (1.0f - lfo);
                        L[i] *= g; if (stereo) R[i] *= g;
                    }
                    break;
                }
                case EQ:
                {
                    if (p[0] != d.last[0] || p[1] != d.last[1] || p[2] != d.last[2] || p[3] != d.last[3])
                    {
                        for (int c = 0; c < 2; ++c)
                        {
                            d.lo[c].shelf (false, sr, 120.0, (p[0] - 0.5f) * 30.0);
                            d.mid[c].peak (sr, 200.0 * std::pow (25.0, (double) p[3]), 0.9, (p[1] - 0.5f) * 30.0);
                            d.hi[c].shelf (true, sr, 7000.0, (p[2] - 0.5f) * 30.0);
                        }
                        for (int k = 0; k < 4; ++k) d.last[k] = p[k];
                    }
                    for (int c = 0; c < nc; ++c)
                        for (int i = 0; i < n; ++i) ch[c][i] = d.hi[c].tick (d.mid[c].tick (d.lo[c].tick (ch[c][i])));
                    break;
                }
                default: break;
            }
        }
        double sr = 44100.0;
        bool ready = false;
        SlotDsp dsp[NS];
    };
}
