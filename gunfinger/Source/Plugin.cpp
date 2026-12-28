#include "Plugin.h"
#include "Editor.h"

using namespace juce;

static String valueToText (const String& unit, float v)
{
    if (std::abs (v) < 0.05f && (unit == "dB" || unit == "st" || unit == "oct" || unit.isEmpty())) v = 0.0f;   // no "-0.0"
    if (unit == "%")     return String (roundToInt (v * 100.0f)) + "%";
    if (unit == "Hz")    return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 1) + " kHz";
    if (unit == "ms")    return v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s";
    if (unit == "x")     return String (v, 2) + "x";
    if (unit.isEmpty())  return String (v, 1);
    return String (v, 1) + " " + unit;
}

static float textToValue (const String& unit, const String& text)
{
    const float v = text.getFloatValue();
    if (unit == "%") return v / 100.0f;
    if (unit == "Hz" && text.containsIgnoreCase ("k")) return v * 1000.0f;
    if (unit == "ms" && text.containsIgnoreCase ("s") && ! text.containsIgnoreCase ("ms")) return v * 1000.0f;
    return v;
}

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    // the macros come first, so controllers that pick up a plugin's first eight controls get them
    for (int m = 1; m <= gun::NumMacros; ++m)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "macro" + String (m), 1 }, "Macro " + String (m),
            NormalisableRange<float> (0.0f, 1.0f), 0.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return valueToText ("%", v); })
                                           .withValueFromStringFunction ([] (const String& t) { return textToValue ("%", t); })));
    for (int p = 0; p < gun::NumParams; ++p)
    {
        const auto& d = gun::kParams[p];
        const ParameterID id { d.id, 1 };
        const String unit (d.unit), name = String (d.group) + " " + String (d.name);

        if (d.choices != nullptr)
            layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
        else if (gun::isStepped (p))
            layout.add (std::make_unique<AudioParameterInt> (id, name, (int) d.min, (int) d.max, (int) d.def));
        else
        {
            NormalisableRange<float> range (d.min, d.max);
            if (d.mid > d.min && d.mid != 0.0f) range.setSkewForCentre (d.mid);
            layout.add (std::make_unique<AudioParameterFloat> (id, name, range, d.def,
                AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([unit] (float v, int) { return valueToText (unit, v); })
                    .withValueFromStringFunction ([unit] (const String& t) { return textToValue (unit, t); })));
        }
    }
    return layout;
}

GunfingerProcessor::GunfingerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Gunfinger", makeLayout())
{
    for (int p = 0; p < gun::NumParams; ++p)
        raw[(size_t) p] = state.getRawParameterValue (gun::kParams[p].id);
    for (int m = 0; m < gun::NumMacros; ++m)
        rawMacro[(size_t) m] = state.getRawParameterValue ("macro" + String (m + 1));
    const auto ccs = StringArray::fromTokens (openSettings()->getValue ("macroCCs"), ",", "");   // your controller, once learned, works in every new instance
    for (int m = 0; m < jmin (gun::NumMacros, ccs.size()); ++m) macros[(size_t) m].cc = ccs[m].getIntValue();
    applyPreset (0);
    startTimerHz (30);
}

std::unique_ptr<PropertiesFile> GunfingerProcessor::openSettings()
{
    PropertiesFile::Options o;
    o.applicationName = "Gunfinger";
    o.folderName = "Crate";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    return std::make_unique<PropertiesFile> (o);
}

// ---------------------------------------------------------------- macros
float GunfingerProcessor::macroValue (int m) const
{
    const float midi = macros[(size_t) m].fromMidi.load (std::memory_order_relaxed);
    return midi >= 0.0f ? midi : rawMacro[(size_t) m]->load (std::memory_order_relaxed);
}

float GunfingerProcessor::macroAmount (int m, int param) const
{
    for (auto& s : macros[(size_t) m].slots) if (s.param.load() == param) return s.amount.load();
    return 0.0f;
}

bool GunfingerProcessor::setMacroAmount (int m, int param, float amount)
{
    auto& slots = macros[(size_t) m].slots;
    MacroSlot* slot = nullptr;
    for (auto& s : slots) if (s.param.load() == param) slot = &s;
    if (std::abs (amount) < 0.005f)
    {
        if (slot != nullptr) { slot->param = -1; slot->amount = 0.0f; }
        return true;
    }
    if (slot == nullptr)
        for (auto& s : slots) if (s.param.load() < 0) { slot = &s; break; }
    if (slot == nullptr) return false;
    slot->amount = jlimit (-1.0f, 1.0f, amount);
    slot->param = param;
    return true;
}

void GunfingerProcessor::clearMacro (int m)
{
    for (auto& s : macros[(size_t) m].slots) { s.param = -1; s.amount = 0.0f; }
}

int GunfingerProcessor::macroTargets (int m) const
{
    int n = 0;
    for (auto& s : macros[(size_t) m].slots) n += s.param.load() >= 0 ? 1 : 0;
    return n;
}

void GunfingerProcessor::setMacroValue (int m, float v)
{
    auto* p = macroParam (m);
    p->beginChangeGesture();
    p->setValueNotifyingHost (jlimit (0.0f, 1.0f, v));
    p->endChangeGesture();
}

void GunfingerProcessor::rollMacros()
{
    auto& r = Random::getSystemRandom();
    for (int m = 0; m < gun::NumMacros; ++m)
        setMacroValue (m, r.nextFloat() < 0.5f ? 0.0f : 0.15f + 0.8f * r.nextFloat());   // about half stay put, so it still sounds like the preset
}

void GunfingerProcessor::resetMacros() { for (int m = 0; m < gun::NumMacros; ++m) setMacroValue (m, 0.0f); }

float GunfingerProcessor::effectiveNorm (int param) const
{
    float n = gun::toNorm (param, raw[(size_t) param]->load());
    for (int m = 0; m < gun::NumMacros; ++m) n += macroValue (m) * macroAmount (m, param);
    return jlimit (0.0f, 1.0f, n);
}

void GunfingerProcessor::pushParams()
{
    float move[gun::NumParams] = {};
    for (int m = 0; m < gun::NumMacros; ++m)
    {
        const float v = macroValue (m);
        if (v <= 0.0f) continue;
        for (auto& s : macros[(size_t) m].slots)
        {
            const int p = s.param.load (std::memory_order_relaxed);
            if (p >= 0) move[p] += v * s.amount.load (std::memory_order_relaxed);
        }
    }
    for (int p = 0; p < gun::NumParams; ++p)
    {
        const float v = raw[(size_t) p]->load (std::memory_order_relaxed);
        engine->setParam (p, move[p] == 0.0f ? v : gun::fromNorm (p, gun::toNorm (p, v) + move[p]));
    }
}

void GunfingerProcessor::timerCallback()
{
    // tell the host about macros moved by a MIDI controller, off the audio thread
    for (int m = 0; m < gun::NumMacros; ++m)
    {
        float v = macros[(size_t) m].fromMidi.load();
        if (v < 0.0f) continue;
        setMacroValue (m, v);
        macros[(size_t) m].fromMidi.compare_exchange_strong (v, -1.0f);
    }
    if (learned.exchange (false))
    {
        StringArray ccs;
        for (auto& m : macros) ccs.add (String (m.cc.load()));
        auto settings = openSettings();
        settings->setValue ("macroCCs", ccs.joinIntoString (","));
        settings->saveIfNeeded();
    }
}

void GunfingerProcessor::prepareToPlay (double rate, int)
{
    engine->prepare ((float) rate);
    pushParams();
    engine->snapParams();
    setLatencySamples (gun::Engine::LatencySamples);
}

bool GunfingerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

const String GunfingerProcessor::getProgramName (int i)
{
    return isPositiveAndBelow (i, gun::NumPresets) ? String (gun::kPresetGroups[gun::kPresets[i].group].name) + ": " + gun::kPresets[i].name : String();
}

void GunfingerProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())            engine->noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())      engine->noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())   engine->setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 12.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine->allOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), wait = learning.load();
        const float v = (float) m.getControllerValue() / 127.0f;
        if (wait >= 0)
        {
            for (auto& x : macros) if (x.cc.load() == cc) x.cc = -1;
            macros[(size_t) wait].cc = cc;
            learning = -1;
            learned = true;
        }
        bool used = false;
        for (auto& x : macros) if (x.cc.load() == cc) { x.fromMidi = v; used = true; }
        if (cc == 1 && ! used) engine->setWheel (v);      // the mod wheel opens the sound up unless a macro has it
    }
}

void GunfingerProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) { buffer.clear(); return; }

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) engine->setTempo ((float) *bpm);

    pushParams();

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    auto it = midi.cbegin();
    for (int pos = 0; pos < total;)
    {
        while (it != midi.cend() && (*it).samplePosition <= pos) { handleMidi ((*it).getMessage()); ++it; }
        const int next = it != midi.cend() ? jmin (total, (*it).samplePosition) : total;
        engine->process (left + pos, right + pos, next - pos);
        pos = next;
    }
    while (it != midi.cend()) { handleMidi ((*it).getMessage()); ++it; }

    for (int o = 0; o < 2; ++o) { showPos[o] = engine->posNow[o]; showCut[o] = engine->cutNow[o]; }
    showHit = engine->hitEnv; showPhase = engine->patPhase; showLevel = engine->level;
}

void GunfingerProcessor::applyPreset (int index)
{
    float v[gun::NumParams];
    gun::loadPreset (index, v);
    program = index;
    for (int m = 0; m < gun::NumMacros; ++m)
    {
        const auto& src = gun::kPresets[index].macro[m];
        clearMacro (m);
        macros[(size_t) m].name = src.name;
        macros[(size_t) m].fromMidi = -1.0f;
        for (const auto* t = src.to; t->p >= 0; ++t) setMacroAmount (m, t->p, t->v);
        setMacroValue (m, 0.0f);
    }
    for (int p = 0; p < gun::NumParams; ++p)
        if (auto* param = state.getParameter (gun::kParams[p].id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v[p]));
            param->endChangeGesture();
        }
}

void GunfingerProcessor::setCurrentProgram (int i)
{
    // some hosts re-send the current program after loading a session; that must not undo edits
    if (i != program && isPositiveAndBelow (i, gun::NumPresets)) applyPreset (i);
}

void GunfingerProcessor::getStateInformation (MemoryBlock& dest)
{
    auto tree = state.copyState();
    tree.setProperty ("program", program, nullptr);
    tree.removeChild (tree.getChildWithName ("MACROS"), nullptr);
    ValueTree all ("MACROS");
    for (auto& m : macros)
    {
        ValueTree t ("MACRO");
        StringArray map;
        for (auto& s : m.slots) if (s.param.load() >= 0) map.add (String (gun::kParams[s.param.load()].id) + ":" + String (s.amount.load(), 4));
        t.setProperty ("name", m.name, nullptr);
        t.setProperty ("cc", m.cc.load(), nullptr);
        t.setProperty ("map", map.joinIntoString (","), nullptr);
        all.appendChild (t, nullptr);
    }
    tree.appendChild (all, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, dest);
}

void GunfingerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            program = jlimit (0, gun::NumPresets - 1, (int) tree.getProperty ("program", 0));
            const auto all = tree.getChildWithName ("MACROS");
            tree.removeChild (all, nullptr);
            for (int i = 0; i < jmin (gun::NumMacros, all.getNumChildren()); ++i)
            {
                const auto t = all.getChild (i);
                auto& m = macros[(size_t) i];
                clearMacro (i);
                m.fromMidi = -1.0f;
                m.name = t.getProperty ("name").toString();
                m.cc = (int) t.getProperty ("cc", -1);
                for (auto& item : StringArray::fromTokens (t.getProperty ("map").toString(), ",", ""))
                    for (int p = 0; p < gun::NumParams; ++p)
                        if (item.upToFirstOccurrenceOf (":", false, false) == gun::kParams[p].id)
                            setMacroAmount (i, p, item.fromFirstOccurrenceOf (":", false, false).getFloatValue());
            }
            state.replaceState (tree);
        }
}

AudioProcessorEditor* GunfingerProcessor::createEditor() { return new GunfingerEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter()      { return new GunfingerProcessor(); }
