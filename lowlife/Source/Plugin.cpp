#include "Plugin.h"
using namespace juce;
using namespace low;

static String idOf (int p) { return p >= P_Gun ? "g_" + String (kParams[p].id) : String (kParams[p].id); }      // the Stab layer shares some short names with the Reese
static String textFor (int p, float v)
{
    const auto& d = kParams[p]; const String u (d.unit);
    if (d.choices) return StringArray::fromTokens (d.choices, "|", "")[(int) v];
    if (u == "%") return String (roundToInt (v * 100)) + "%";
    if (u == "vowel") { static const char* const q[] = { "oo", "oh", "ah", "eh", "ee" }; return q[jlimit (0, 4, roundToInt (v))]; }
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
    if (u == "vowel") { static const char* const q[] = { "oo", "oh", "ah", "eh", "ee" }; for (int i = 0; i < 5; ++i) { if (t.trim().equalsIgnoreCase (q[i])) return (float) i; } return v; }
    if (u.startsWith ("Hz") && t.containsIgnoreCase ("k")) return v * 1000;
    if (u == "ms" && t.containsIgnoreCase ("s") && ! t.containsIgnoreCase ("ms")) return v * 1000;
    return v;
}

LowlifeProcessor::LowlifeProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    // the macros come first, so controllers that take a plug-in's first eight controls get them
    for (int m = 0; m < NumMacros; ++m)
        addParameter (macros[(size_t) m] = new AudioParameterFloat (ParameterID { "macro" + String (m + 1), 1 }, "Macro " + String (m + 1), NormalisableRange<float> (0, 1), 0,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; })));
    for (int p = 0; p < NumParams; ++p)
    {
        const auto& d = kParams[p];
        NormalisableRange<float> r (d.min, d.max, [p] (float, float, float n) { return fromNorm (p, n); }, [p] (float, float, float v) { return toNorm (p, v); }, [p] (float a, float b, float v) { v = jlimit (a, b, v); return isStepped (p) ? (float) roundToInt (v) : v; });
        const ParameterID id { idOf (p), 1 }; const String name = (p >= P_Gun ? "Stab " : "") + String (d.group) + " " + d.name;
        if (d.choices) controls[(size_t) p] = new AudioParameterChoice (id, name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def);
        else controls[(size_t) p] = new AudioParameterFloat (id, name, r, d.def, AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return textFor (p, v); }).withValueFromStringFunction ([p] (const String& t) { return numberFrom (p, t); }));
        addParameter (controls[(size_t) p]);
    }
    matcher.apply = [this] (const float* v, int i) { useMatch (v, i); }; matcher.keep = [this] (MemoryBlock& b) { getStateInformation (b); }; matcher.putBack = [this] (const MemoryBlock& b) { setStateInformation (b.getData(), (int) b.getSize()); };
    matcher.current = [this] (float* v) { for (int p = 0; p < NumParams; ++p) v[p] = controls[(size_t) p]->convertFrom0to1 (controls[(size_t) p]->getValue()); };
    zeromem (wiring.drawn, sizeof (wiring.drawn)); rescan(); loadSound (0);
}

// ---------------------------------------------------------------- sounds
void LowlifeProcessor::setWiringFrom (int preset)
{
    for (int m = 0; m < NumMacros; ++m)
    {
        macroNames[(size_t) m] = String::fromUTF8 (macroNameOf (preset, m)); int s = macroOf (preset, m, wiring.to[m], wiring.amt[m]);
        for (; s < 6; ++s) { wiring.to[m][s] = -1; wiring.amt[m][s] = 0; }
    }
}
void LowlifeProcessor::loadSound (int i)
{
    if (! isPositiveAndBelow (i, (int) sounds.size())) return;
    if (i < NumSounds)
    {
        float v[NumParams]; loadPreset (i, v);
        for (auto* m : macros) m->setValueNotifyingHost (0);
        for (int p = 0; p < NumParams; ++p) { const float n = controls[(size_t) p]->convertTo0to1 (v[p]); if (std::abs (controls[(size_t) p]->getValue() - n) > 1.0e-6f) controls[(size_t) p]->setValueNotifyingHost (n); }
        setWiringFrom (i);
    }
    else if (auto x = parseXML (sounds[(size_t) i].file)) fromXml (*x, false);
    matcher.forget(); current = i; commit(); snapSoon = true; updateHostDisplay (ChangeDetails().withProgramChanged (true));
}
void LowlifeProcessor::useMatch (const float* v, int preset)
{
    for (auto* m : macros) m->setValueNotifyingHost (0);
    for (int p = 0; p < NumParams; ++p) { const float n = controls[(size_t) p]->convertTo0to1 (v[p]); if (std::abs (controls[(size_t) p]->getValue() - n) > 1.0e-6f) controls[(size_t) p]->setValueNotifyingHost (n); }
    setWiringFrom (jlimit (0, NumSounds - 1, preset)); current = -1; commit(); snapSoon = true; updateHostDisplay (ChangeDetails().withProgramChanged (true).withNonParameterStateChanged (true));
}
File LowlifeProcessor::folder()
{
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory);
   #if JUCE_MAC
    f = f.getChildFile ("Application Support");
   #endif
    return f.getChildFile ("Crate").getChildFile ("Lowlife sounds");
}
void LowlifeProcessor::rescan()
{
    sounds.clear(); for (int i = 0; i < NumSounds; ++i) sounds.push_back ({ String::fromUTF8 (soundNameOf (i)), String::fromUTF8 (soundHintOf (i)), soundGroupOf (i), {} });
    auto f = folder().findChildFiles (File::findFiles, false, "*.lowlife"); f.sort();
    for (auto& x : f) sounds.push_back ({ x.getFileNameWithoutExtension(), "Yours", AllGroups, x });
}
void LowlifeProcessor::saveSound (const String& name)
{
    const auto n = File::createLegalFileName (name).trim(); if (n.isEmpty()) return;
    folder().createDirectory(); const auto f = folder().getChildFile (n + ".lowlife"); std::unique_ptr<XmlElement> x (toXml()); x->writeTo (f);
    rescan(); for (int i = NumSounds; i < (int) sounds.size(); ++i) if (sounds[(size_t) i].file == f) current = i;
}
void LowlifeProcessor::forgetSound (int i)
{
    if (! isPositiveAndBelow (i, (int) sounds.size()) || i < NumSounds) return;
    sounds[(size_t) i].file.moveToTrash(); rescan(); if (current == i) current = -1; else if (current > i) --current;
}

// ---------------------------------------------------------------- saving with the song
XmlElement* LowlifeProcessor::toXml() const
{
    auto* x = new XmlElement ("Lowlife"); x->setAttribute ("version", 1); x->setAttribute ("zoom", zoom.load());
    if (isPositiveAndBelow (current, (int) sounds.size())) { x->setAttribute ("sound", sounds[(size_t) current].name); x->setAttribute ("mine", current >= NumSounds); }
    auto* c = x->createNewChildElement ("controls"); for (int p = 0; p < NumParams; ++p) c->setAttribute (idOf (p), controls[(size_t) p]->convertFrom0to1 (controls[(size_t) p]->getValue()));
    for (int m = 0; m < NumMacros; ++m)
    {
        auto* q = x->createNewChildElement ("macro"); q->setAttribute ("name", macroNames[(size_t) m]); q->setAttribute ("value", macros[(size_t) m]->getValue());
        for (int s = 0; s < 6; ++s) if (wiring.to[m][s] >= 0) { auto* t = q->createNewChildElement ("moves"); t->setAttribute ("control", idOf (wiring.to[m][s])); t->setAttribute ("by", wiring.amt[m][s]); }
    }
    MemoryBlock b (Lanes * LanePts); for (int i = 0; i < Lanes * LanePts; ++i) b[i] = (char) (uint8) roundToInt (jlimit (0.0f, 1.0f, wiring.drawn[i]) * 255);
    x->createNewChildElement ("drawn")->addTextElement (b.toBase64Encoding());
    return x;
}
void LowlifeProcessor::fromXml (const XmlElement& x, bool withName)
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
    if (auto* d = x.getChildByName ("drawn")) { MemoryBlock b; if (b.fromBase64Encoding (d->getAllSubText()) && b.getSize() == (size_t) (Lanes * LanePts)) for (int i = 0; i < Lanes * LanePts; ++i) wiring.drawn[i] = (float) (uint8) b[i] / 255.0f; }
    if (withName)
    {
        current = -1; const auto n = x.getStringAttribute ("sound"); const bool mine = x.getBoolAttribute ("mine");
        for (int i = mine ? NumSounds : 0; i < (mine ? (int) sounds.size() : NumSounds); ++i) if (sounds[(size_t) i].name == n) { current = i; break; }
        zoom = jlimit (0.5f, 2.0f, (float) x.getDoubleAttribute ("zoom", 1));
    }
    commit(); snapSoon = true;
}
void LowlifeProcessor::getStateInformation (MemoryBlock& b) { std::unique_ptr<XmlElement> x (toXml()); copyXmlToBinary (*x, b); }
void LowlifeProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName ("Lowlife")) fromXml (*x, true); }

// ---------------------------------------------------------------- sound
void LowlifeProcessor::prepareToPlay (double rate, int block)
{
    auto e = std::make_unique<Engine>(); e->prepare ((float) rate); for (int w = 0; w < NumWaves; ++w) e->warm (w); auto g = std::make_unique<gun::Engine>(); g->prepare ((float) rate);
    { const ScopedLock l (engineLock); engine.swap (e); stab.swap (g); const auto n = (size_t) jmax (64, block); stabL.assign (n, 0.0f); stabR.assign (n, 0.0f); lateL.assign ((size_t) gun::Engine::LatencySamples + 1, 0.0f); lateR = lateL; lateAt = 0; live = wiring; snapSoon = true; stabSnap = true; wiringDirty = true; }
    setLatencySamples (gun::Engine::LatencySamples);
}

void LowlifeProcessor::playRiff (int n)
{
    struct N { double b; int n; double l; }; static const N r[] = { { 0, 29, 1.4 }, { 1.5, 29, .45 }, { 2, 32, .95 }, { 3, 27, .9 }, { 4, 29, 1.4 }, { 5.5, 36, .45 }, { 6, 34, .95 }, { 7, 24, .9 } };
    const int up = isPositiveAndBelow (current, NumSounds) ? groupShift (soundGroupOf (current)) : 0;
    const auto on = [this] (int k, float v) { if (layerNow != 1) engine->noteOn (k, v); else engine->touch (k, v); if (layerNow != 0) stab->noteOn (k, v); }; const auto off = [this] (int k) { engine->noteOff (k); stab->noteOff (k); };
    const double a = riffBeat, b = a + n * (double) bpm / 60 / getSampleRate();
    const auto in = [&] (double q) { return (q >= a && q < b) || (q + 8 >= a && q + 8 < b); };
    for (auto& x : r) { if (in (x.b + x.l)) off (x.n + up); }
    for (auto& x : r) { if (in (x.b)) on (x.n + up, 0.9f); }
    riffBeat = b >= 8 ? b - 8 : b;
}
void LowlifeProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int total = buf.getNumSamples(); if (buf.getNumChannels() < 2 || total == 0) { buf.clear(); return; }
    const ScopedTryLock held (engineLock); if (! held.isLocked()) { buf.clear(); return; }      // the sound engine is being swapped for one at another sample rate
    bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto t = pos->getBpm()) bpm = (float) *t; playing = pos->getIsPlaying(); if (playing) if (auto q = pos->getPpqPosition()) engine->seek ((float) std::fmod (jmax (0.0, *q), 1024.0)); }
    engine->setTempo (bpm); stab->setTempo (bpm);
    if (wiringDirty.load()) { const SpinLock::ScopedTryLockType l (wiringLock); if (l.isLocked()) { live = staged; wiringDirty = false; std::memcpy (engine->drawnPoints(), live.drawn, sizeof (live.drawn)); engine->drawnChanged(); } }
    float add[NumParams] = {}, gunVal[gun::NumParams];
    for (int m = 0; m < NumMacros; ++m) { const float v = macros[(size_t) m]->getValue(); if (v > 0) for (int s = 0; s < 6; ++s) if (live.to[m][s] >= 0) add[live.to[m][s]] += v * live.amt[m][s]; }
    // the Performer, LFOs and envelopes can move the Stab layer too
    for (int r = 0; r < NumMods; ++r) { const int q = P_Mod1 + r * 3, s = (int) fromNorm (q, controls[(size_t) q]->getValue()), d = (int) fromNorm (q + 1, controls[(size_t) q + 1]->getValue()); if (s > 0 && d > 0 && kDest[d] >= P_Gun) add[kDest[d]] += engine->src[s] * fromNorm (q + 2, controls[(size_t) q + 2]->getValue()); }
    for (int p = 0; p < NumLow; ++p) engine->setNorm (p, controls[(size_t) p]->getValue() + add[p]);
    for (int p = P_Gun; p < NumParams; ++p) { const float v = fromNorm (p, controls[(size_t) p]->getValue() + add[p]); stab->setParam (p - P_Gun, v); gunVal[p - P_Gun] = v; }
    const int layer = jlimit (0, 2, (int) fromNorm (P_Layer, controls[(size_t) P_Layer]->getValue())); if (layer != layerNow) { if (layer == 0) stab->allOff(); if (layer == 1) engine->allOff(); layerNow = layer; stabSnap = true; }
    const float blend = jlimit (0.0f, 1.0f, controls[(size_t) P_Blend]->getValue() + add[P_Blend]), wantLow = layer == 1 ? 0.0f : layer == 0 ? 1.0f : jmin (1.0f, 2 * (1 - blend)), wantStab = layer == 0 ? 0.0f : layer == 1 ? 1.0f : jmin (1.0f, 2 * blend);
    if (snapSoon.exchange (false)) { engine->snap(); stabSnap = true; } if (stabSnap) { stab->snapParams(); stabSnap = false; }

    const bool want = riff.load() && ! playing; if (want != riffing) { riffing = want; riffBeat = 0; engine->allOff(); stab->allOff(); if (want) engine->seek (0); }
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); auto it = midi.cbegin();
    matcher.audio (L, R, total, getSampleRate(), [this] (int k) { if (layerNow != 1) engine->noteOn (k, 0.9f); else engine->touch (k, 0.9f); if (layerNow != 0) stab->noteOn (k, 0.9f); }, [this] (int k) { engine->noteOff (k); stab->noteOff (k); });
    for (int pos = 0; pos < total;)
    {
        while (it != midi.cend() && (*it).samplePosition <= pos)
        {
            const auto m = (*it).getMessage(); ++it;
            if (m.isNoteOn()) { if (layerNow != 1) engine->noteOn (m.getNoteNumber(), m.getFloatVelocity()); else engine->touch (m.getNoteNumber(), m.getFloatVelocity()); if (layerNow != 0) stab->noteOn (m.getNoteNumber(), m.getFloatVelocity()); } else if (m.isNoteOff()) { engine->noteOff (m.getNoteNumber()); stab->noteOff (m.getNoteNumber()); if (layerNow == 1) engine->untouch(); }
            else if (m.isPitchWheel()) { const float b = (float) (m.getPitchWheelValue() - 8192) / 8192.0f; engine->setBend (b); stab->setBend (b * 12); } else if (m.isControllerOfType (1)) { engine->setWheel ((float) m.getControllerValue() / 127.0f); stab->setWheel ((float) m.getControllerValue() / 127.0f); }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine->allOff(); stab->allOff(); }
        }
        int next = it != midi.cend() ? jmin (total, (*it).samplePosition) : total; if (riffing) next = jmin (next, pos + 32);
        if (riffing) playRiff (next - pos);
        next = jmin (next, pos + (int) stabL.size()); const int n = next - pos; float *l = L + pos, *r = R + pos;
        if (wantLow > 0 || lowGain > 0.0005f) engine->process (l, r, n); else { engine->movers (n); FloatVectorOperations::clear (l, n); FloatVectorOperations::clear (r, n); }
        const bool stabOn = wantStab > 0 || stabGain > 0.0005f; if (stabOn) stab->process (stabL.data(), stabR.data(), n);
        // the Stab layer arrives a moment late, so the Reese waits for it and the two hit together
        const int D = (int) lateL.size(); for (int i = 0; i < n; ++i) { lowGain += (wantLow - lowGain) * 0.004f; stabGain += (wantStab - stabGain) * 0.004f; lateL[(size_t) lateAt] = l[i]; lateR[(size_t) lateAt] = r[i]; lateAt = lateAt + 1 == D ? 0 : lateAt + 1; l[i] = lateL[(size_t) lateAt] * lowGain; r[i] = lateR[(size_t) lateAt] * lowGain; if (stabOn) { l[i] += stabL[(size_t) i] * stabGain; r[i] += stabR[(size_t) i] * stabGain; } }
        if (layer != 1 && layer != 0) for (int i = 0; i < n; ++i) { l[i] = std::abs (l[i]) < 0.8f ? l[i] : std::copysign (0.8f + 0.2f * std::tanh ((std::abs (l[i]) - 0.8f) * 5), l[i]); r[i] = std::abs (r[i]) < 0.8f ? r[i] : std::copysign (0.8f + 0.2f * std::tanh ((std::abs (r[i]) - 0.8f) * 5), r[i]); }
        pos = next;
    }
    matcher.mix (L, R, total, getSampleRate());
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, total);
    const SpinLock::ScopedTryLockType l (readLock);
    if (l.isLocked()) { std::memcpy (shown.val, engine->val, sizeof (float) * NumLow); shown.val[P_Layer] = (float) layer; shown.val[P_Blend] = blend; std::memcpy (shown.val + P_Gun, gunVal, sizeof (gunVal)); std::memcpy (shown.src, engine->src, sizeof (shown.src)); shown.pos = engine->perfPos; shown.lfo[0] = engine->lfoPh[0]; shown.lfo[1] = engine->lfoPh[1]; shown.level = engine->level; for (int i = 0; i < 512; ++i) shown.scope[i] = engine->scope[(engine->scopeAt + i) & 511];  if (layer != 0) { shown.level = jmax (layer == 1 ? 0.0f : shown.level, stab->level); if (layer == 1) { shown.src[S_Amp] = jlimit (0.0f, 1.0f, stab->level * 3); for (int q = 0; q < 512; ++q) shown.scope[q] = stab->scope[(stab->scopeAt + 512 + q) & (gun::Engine::ScopeSize - 1)]; } } }
}
bool LowlifeProcessor::read (Reading& r) { const SpinLock::ScopedLockType l (readLock); r = shown; return true; }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowlifeProcessor(); }
