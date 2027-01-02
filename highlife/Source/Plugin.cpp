#include "Plugin.h"
using namespace juce;
using namespace high;

static String idOf (int p) { return String (kParams[p].id); }
static String textFor (int p, float v)
{
    const auto& d = kParams[p]; const String u (d.unit);
    if (d.choices) return StringArray::fromTokens (d.choices, "|", "")[(int) v];
    if (u == "%") return String (roundToInt (v * 100)) + "%";
    if (u == "Hz") return v < 1000 ? String (roundToInt (v)) + " Hz" : String (v / 1000, 1) + " kHz";
    if (u == "Hz2") return String (v, 2) + " Hz";
    if (u == "ms") return v < 1000 ? String (roundToInt (v)) + " ms" : String (v / 1000, 2) + " s";
    if (isStepped (p)) return String (roundToInt (v));
    return String (v, 1) + (u == "ct" ? " cents" : u.isEmpty() ? "" : " " + u);
}
static float numberFrom (int p, const String& t)
{
    const auto& d = kParams[p]; const String u (d.unit); const float v = t.getFloatValue();
    if (d.choices) { const auto c = StringArray::fromTokens (d.choices, "|", ""); const int i = c.indexOf (t.trim(), true); return i >= 0 ? (float) i : v; }
    if (u == "%") return v / 100;
    if (u.startsWith ("Hz") && t.containsIgnoreCase ("k")) return v * 1000;
    if (u == "ms" && t.containsIgnoreCase ("s") && ! t.containsIgnoreCase ("ms")) return v * 1000;
    return v;
}

HighlifeProcessor::HighlifeProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    // the macros come first, so controllers that take a plug-in's first eight controls get them
    for (int m = 0; m < NumMacros; ++m)
        addParameter (macros[(size_t) m] = new AudioParameterFloat (ParameterID { "macro" + String (m + 1), 1 }, "Macro " + String (m + 1), NormalisableRange<float> (0, 1), 0,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; })));
    for (int p = 0; p < NumParams; ++p)
    {
        const auto& d = kParams[p];
        NormalisableRange<float> r (d.min, d.max, [p] (float, float, float n) { return fromNorm (p, n); }, [p] (float, float, float v) { return toNorm (p, v); }, [p] (float a, float b, float v) { v = jlimit (a, b, v); return isStepped (p) ? (float) roundToInt (v) : v; });
        const ParameterID id { idOf (p), 1 }; const String name = String (d.group) + " " + d.name;
        if (d.choices) controls[(size_t) p] = new AudioParameterChoice (id, name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def);
        else controls[(size_t) p] = new AudioParameterFloat (id, name, r, d.def, AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return textFor (p, v); }).withValueFromStringFunction ([p] (const String& t) { return numberFrom (p, t); }));
        addParameter (controls[(size_t) p]);
    }
    matcher.apply = [this] (const float* v, int i) { useMatch (v, i); }; matcher.keep = [this] (MemoryBlock& b) { getStateInformation (b); }; matcher.putBack = [this] (const MemoryBlock& b) { setStateInformation (b.getData(), (int) b.getSize()); };
    matcher.current = [this] (float* v) { for (int p = 0; p < NumParams; ++p) v[p] = controls[(size_t) p]->convertFrom0to1 (controls[(size_t) p]->getValue()); };
    rescan(); loadSound (0); maker.startThread (Thread::Priority::normal);
}

// ---------------------------------------------------------------- sounds
void HighlifeProcessor::setWiringFrom (int preset)
{
    for (int m = 0; m < NumMacros; ++m)
    {
        macroNames[(size_t) m] = String::fromUTF8 (kPresets[preset].macro[m].name); int s = macroOf (preset, m, wiring.to[m], wiring.amt[m]);
        for (; s < 6; ++s) { wiring.to[m][s] = -1; wiring.amt[m][s] = 0; }
    }
}
void HighlifeProcessor::loadSound (int i)
{
    if (! isPositiveAndBelow (i, (int) sounds.size())) return;
    if (i < NumPresets)
    {
        float v[NumParams]; loadPreset (i, v);
        for (auto* m : macros) m->setValueNotifyingHost (0);
        for (int p = 0; p < NumParams; ++p) { const float n = controls[(size_t) p]->convertTo0to1 (v[p]); if (std::abs (controls[(size_t) p]->getValue() - n) > 1.0e-6f) controls[(size_t) p]->setValueNotifyingHost (n); }
        setWiringFrom (i);
    }
    else if (auto x = parseXML (sounds[(size_t) i].file)) fromXml (*x, false);
    matcher.forget(); current = i; commit(); snapSoon = true; updateHostDisplay (ChangeDetails().withProgramChanged (true));
}
void HighlifeProcessor::useMatch (const float* v, int preset)
{
    for (auto* m : macros) m->setValueNotifyingHost (0);
    for (int p = 0; p < NumParams; ++p) { const float n = controls[(size_t) p]->convertTo0to1 (v[p]); if (std::abs (controls[(size_t) p]->getValue() - n) > 1.0e-6f) controls[(size_t) p]->setValueNotifyingHost (n); }
    setWiringFrom (jlimit (0, NumPresets - 1, preset)); current = -1; commit(); snapSoon = true; updateHostDisplay (ChangeDetails().withProgramChanged (true).withNonParameterStateChanged (true));
}
File HighlifeProcessor::folder()
{
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory);
   #if JUCE_MAC
    f = f.getChildFile ("Application Support");
   #endif
    return f.getChildFile ("Crate").getChildFile ("Highlife sounds");
}
void HighlifeProcessor::rescan()
{
    sounds.clear(); for (int i = 0; i < NumPresets; ++i) sounds.push_back ({ String::fromUTF8 (kPresets[i].name), String::fromUTF8 (kPresets[i].hint), kPresets[i].group, {} });
    auto f = folder().findChildFiles (File::findFiles, false, "*.highlife"); f.sort();
    for (auto& x : f) sounds.push_back ({ x.getFileNameWithoutExtension(), "Yours", NumGroups, x });
}
void HighlifeProcessor::saveSound (const String& name)
{
    const auto n = File::createLegalFileName (name).trim(); if (n.isEmpty()) return;
    folder().createDirectory(); const auto f = folder().getChildFile (n + ".highlife"); std::unique_ptr<XmlElement> x (toXml()); x->writeTo (f);
    rescan(); for (int i = NumPresets; i < (int) sounds.size(); ++i) if (sounds[(size_t) i].file == f) current = i;
}
void HighlifeProcessor::forgetSound (int i)
{
    if (! isPositiveAndBelow (i, (int) sounds.size()) || i < NumPresets) return;
    sounds[(size_t) i].file.moveToTrash(); rescan(); if (current == i) current = -1; else if (current > i) --current;
}

// ---------------------------------------------------------------- saving with the song
XmlElement* HighlifeProcessor::toXml() const
{
    auto* x = new XmlElement ("Highlife"); x->setAttribute ("version", 1); x->setAttribute ("zoom", zoom.load());
    if (isPositiveAndBelow (current, (int) sounds.size())) { x->setAttribute ("sound", sounds[(size_t) current].name); x->setAttribute ("mine", current >= NumPresets); }
    auto* c = x->createNewChildElement ("controls"); for (int p = 0; p < NumParams; ++p) c->setAttribute (idOf (p), controls[(size_t) p]->convertFrom0to1 (controls[(size_t) p]->getValue()));
    for (int m = 0; m < NumMacros; ++m)
    {
        auto* q = x->createNewChildElement ("macro"); q->setAttribute ("name", macroNames[(size_t) m]); q->setAttribute ("value", macros[(size_t) m]->getValue());
        for (int s = 0; s < 6; ++s) if (wiring.to[m][s] >= 0) { auto* t = q->createNewChildElement ("moves"); t->setAttribute ("control", idOf (wiring.to[m][s])); t->setAttribute ("by", wiring.amt[m][s]); }
    }
    return x;
}
void HighlifeProcessor::fromXml (const XmlElement& x, bool withName)
{
    if (auto* c = x.getChildByName ("controls"))
        for (int p = 0; p < NumParams; ++p) controls[(size_t) p]->setValueNotifyingHost (controls[(size_t) p]->convertTo0to1 ((float) c->getDoubleAttribute (idOf (p), kParams[p].def)));
    int m = 0;
    for (auto* q : x.getChildWithTagNameIterator ("macro"))
    {
        if (m >= NumMacros) break;
        macroNames[(size_t) m] = q->getStringAttribute ("name"); macros[(size_t) m]->setValueNotifyingHost ((float) q->getDoubleAttribute ("value"));
        for (int s = 0; s < 6; ++s) { wiring.to[m][s] = -1; wiring.amt[m][s] = 0; }
        int s = 0; for (auto* t : q->getChildWithTagNameIterator ("moves")) { if (s >= 6) break; const auto id = t->getStringAttribute ("control"); for (int p = 0; p < NumParams; ++p) if (id == idOf (p)) { wiring.to[m][s] = p; wiring.amt[m][s++] = (float) t->getDoubleAttribute ("by"); break; } }
        ++m;
    }
    if (withName)
    {
        current = -1; const auto n = x.getStringAttribute ("sound"); const bool mine = x.getBoolAttribute ("mine");
        for (int i = mine ? NumPresets : 0; i < (mine ? (int) sounds.size() : NumPresets); ++i) if (sounds[(size_t) i].name == n) { current = i; break; }
        zoom = jlimit (0.5f, 2.0f, (float) x.getDoubleAttribute ("zoom", 1));
    }
    commit(); snapSoon = true;
}
void HighlifeProcessor::getStateInformation (MemoryBlock& b) { std::unique_ptr<XmlElement> x (toXml()); copyXmlToBinary (*x, b); }
void HighlifeProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName ("Highlife")) fromXml (*x, true); }

// ---------------------------------------------------------------- sound
void HighlifeProcessor::prepareToPlay (double rate, int)
{
    maker.stopThread (4000); auto e = std::make_unique<Engine>(); e->prepare ((float) rate);
    for (int p = 0; p < NumParams; ++p) e->setNorm (p, controls[(size_t) p]->getValue());
    if (banks[0] == nullptr) for (auto& b : banks) b = std::make_unique<Bank>();
    const auto want = e->recipe(); if (! (want == made) || madeRate != (float) rate) { inUse ^= 1; banks[inUse]->start (want, (float) rate); banks[inUse]->makeAll(); made = want; madeRate = (float) rate; }
    wantA = want.a; wantB = want.b; wantBlur = want.blur; wantStretch = want.stretch; e->bank = banks[inUse].get(); e->snap();
    { const ScopedLock l (engineLock); engine.swap (e); live = wiring; snapSoon = true; wiringDirty = true; }
    maker.startThread (Thread::Priority::normal);
}
// makes the next set of tables whenever the sound's recipe changes, then lets the engine change over in its own time
void HighlifeProcessor::Maker::run()
{
    while (! threadShouldExit())
    {
        p.ask.wait (60); if (threadShouldExit() || p.banks[0] == nullptr || p.madeRate <= 0) continue; Recipe r; r.a = p.wantA; r.b = p.wantB; r.blur = p.wantBlur; r.stretch = p.wantStretch; if (r == p.made) { p.making = false; continue; } p.making = true;
        { const ScopedLock l (p.engineLock); if (! p.engine->settled()) continue; } auto& b = *p.banks[p.inUse ^ 1]; b.start (r, p.madeRate); bool whole = true;
        for (int s = 0; s < Bank::Steps && whole; ++s) for (int z = 0; z < Bank::Zones && whole; ++z) { b.make (s, z); whole = ! threadShouldExit() && p.wantA.load() == r.a && p.wantB.load() == r.b && std::abs (p.wantBlur.load() - r.blur) < 0.1f; } if (! whole) continue;
        const ScopedLock l (p.engineLock); p.engine->offer (&b); p.inUse ^= 1; p.made = r;
    }
}

void HighlifeProcessor::playRiff (int n)
{
    struct N { double b; int n; double l; }; static const N r[] = { { 0, 53, 7.6 }, { 0, 60, 7.6 }, { 0, 63, 7.6 }, { 0, 68, 7.6 }, { 8, 49, 7.6 }, { 8, 60, 7.6 }, { 8, 65, 7.6 }, { 8, 68, 7.6 } };
    const int up = isPositiveAndBelow (current, NumPresets) ? kGroups[kPresets[current].group].shift : 0; const double a = riffBeat, b = a + n * (double) bpm / 60 / getSampleRate();
    const auto in = [&] (double q) { return (q >= a && q < b) || (q + 16 >= a && q + 16 < b); };
    for (auto& x : r) { if (in (x.b + x.l)) engine->noteOff (x.n + up); }
    for (auto& x : r) { if (in (x.b)) engine->noteOn (x.n + up, 0.8f); }
    riffBeat = b >= 16 ? b - 16 : b;
}
void HighlifeProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int total = buf.getNumSamples(); if (buf.getNumChannels() < 2 || total == 0) { buf.clear(); return; }
    const ScopedTryLock held (engineLock); if (! held.isLocked()) { buf.clear(); return; }
    bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto t = pos->getBpm()) bpm = (float) *t; playing = pos->getIsPlaying(); if (playing) if (auto q = pos->getPpqPosition()) engine->seek ((float) std::fmod (jmax (0.0, *q), 4096.0)); }
    engine->setTempo (bpm);
    if (wiringDirty.load()) { const SpinLock::ScopedTryLockType l (wiringLock); if (l.isLocked()) { live = staged; wiringDirty = false; } }
    float add[NumParams] = {}; for (int m = 0; m < NumMacros; ++m) { const float v = macros[(size_t) m]->getValue(); if (v > 0) for (int s = 0; s < 6; ++s) if (live.to[m][s] >= 0) add[live.to[m][s]] += v * live.amt[m][s]; }
    for (int p = 0; p < NumParams; ++p) engine->setNorm (p, controls[(size_t) p]->getValue() + add[p]);
    { const auto r = engine->recipe(); if (wantA.load() != r.a || wantB.load() != r.b || wantBlur.load() != r.blur || wantStretch.load() != r.stretch) { wantA = r.a; wantB = r.b; wantBlur = r.blur; wantStretch = r.stretch; making = true; } }
    if (snapSoon.exchange (false)) engine->snap();
    const bool want = riff.load() && ! playing; if (want != riffing) { riffing = want; riffBeat = 0; engine->allOff(); if (want) engine->seek (0); }
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); auto it = midi.cbegin();
    matcher.audio (L, R, total, getSampleRate(), [this] (int k) { engine->noteOn (k, 0.9f); }, [this] (int k) { engine->noteOff (k); });
    for (int pos = 0; pos < total;)
    {
        while (it != midi.cend() && (*it).samplePosition <= pos)
        {
            const auto m = (*it).getMessage(); ++it;
            if (m.isNoteOn()) engine->noteOn (m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) engine->noteOff (m.getNoteNumber());
            else if (m.isPitchWheel()) engine->setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f); else if (m.isControllerOfType (1)) engine->setWheel ((float) m.getControllerValue() / 127.0f); else if (m.isAllNotesOff() || m.isAllSoundOff()) engine->allOff();
        }
        int next = it != midi.cend() ? jmin (total, (*it).samplePosition) : total; if (riffing) { next = jmin (next, pos + 32); playRiff (next - pos); }
        engine->process (L + pos, R + pos, next - pos); pos = next;
    }
    matcher.mix (L, R, total, getSampleRate());
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, total);
    const SpinLock::ScopedTryLockType l (readLock); if (l.isLocked()) { std::memcpy (shown.val, engine->val, sizeof (shown.val)); std::memcpy (shown.src, engine->src, sizeof (shown.src)); shown.pos = engine->journeyAt; shown.lfo[0] = engine->lfoPh[0]; shown.lfo[1] = engine->lfoPh[1]; shown.level = engine->level; }
}
bool HighlifeProcessor::read (Reading& r) { const SpinLock::ScopedLockType l (readLock); r = shown; return true; }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HighlifeProcessor(); }
