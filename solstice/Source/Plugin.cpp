#include "Plugin.h"
#include "Editor.h"

using namespace juce;

static const char* const vowelNames[] = { "oo", "oh", "ah", "eh", "ee" };

static String valueToText (const String& unit, float v)
{
    if (std::abs (v) < 0.05f && (unit == "dB" || unit == "st" || unit == "oct" || unit.isEmpty())) v = 0.0f;   // no "-0.0"
    if (unit == "%")     return String (roundToInt (v * 100.0f)) + "%";
    if (unit == "vowel") return String (vowelNames[jlimit (0, 4, roundToInt (v))]);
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
    if (unit == "vowel")
        for (int i = 0; i < 5; ++i)
            if (text.trim().equalsIgnoreCase (vowelNames[i])) return (float) i;
    if (unit == "Hz" && text.containsIgnoreCase ("k")) return v * 1000.0f;
    if (unit == "ms" && text.containsIgnoreCase ("s") && ! text.containsIgnoreCase ("ms")) return v * 1000.0f;
    return v;
}

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    // the macros come first, so controllers that pick up a plugin's first eight controls get them
    for (int m = 1; m <= sol::NumMacros; ++m)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "macro" + String (m), 1 }, "Macro " + String (m),
            NormalisableRange<float> (0.0f, 1.0f), 0.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return valueToText ("%", v); })
                                           .withValueFromStringFunction ([] (const String& t) { return textToValue ("%", t); })));
    for (int p = 0; p < sol::NumParams; ++p)
    {
        const auto& d = sol::kParams[p];
        const ParameterID id { d.id, 1 };
        const String unit (d.unit), name = String (d.group) + " " + String (d.name);

        if (d.choices != nullptr)
            layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
        else if (sol::isStepped (p))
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

SolsticeProcessor::SolsticeProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Voice",  AudioChannelSet::stereo(), false)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Solstice", makeLayout())
{
    for (int p = 0; p < sol::NumParams; ++p)
        raw[(size_t) p] = state.getRawParameterValue (sol::kParams[p].id);
    for (int m = 0; m < sol::NumMacros; ++m)
        rawMacro[(size_t) m] = state.getRawParameterValue ("macro" + String (m + 1));
    const auto ccs = StringArray::fromTokens (openSettings()->getValue ("macroCCs"), ",", "");   // your controller, once learned, works in every new instance
    for (int m = 0; m < jmin (sol::NumMacros, ccs.size()); ++m) macros[(size_t) m].cc = ccs[m].getIntValue();
    rescanSounds();
    applyPreset (0);
    startTimerHz (30);
}

std::unique_ptr<PropertiesFile> SolsticeProcessor::openSettings()
{
    PropertiesFile::Options o;
    o.applicationName = "Solstice";
    o.folderName = "Crate";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    return std::make_unique<PropertiesFile> (o);
}

// ---------------------------------------------------------------- macros
float SolsticeProcessor::macroValue (int m) const
{
    const float midi = macros[(size_t) m].fromMidi.load (std::memory_order_relaxed);
    return midi >= 0.0f ? midi : rawMacro[(size_t) m]->load (std::memory_order_relaxed);
}

float SolsticeProcessor::macroAmount (int m, int param) const
{
    for (auto& s : macros[(size_t) m].slots) if (s.param.load() == param) return s.amount.load();
    return 0.0f;
}

bool SolsticeProcessor::setMacroAmount (int m, int param, float amount)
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

void SolsticeProcessor::clearMacro (int m)
{
    for (auto& s : macros[(size_t) m].slots) { s.param = -1; s.amount = 0.0f; }
}

int SolsticeProcessor::macroTargets (int m) const
{
    int n = 0;
    for (auto& s : macros[(size_t) m].slots) n += s.param.load() >= 0 ? 1 : 0;
    return n;
}

void SolsticeProcessor::setMacroValue (int m, float v)
{
    auto* p = macroParam (m);
    p->beginChangeGesture();
    p->setValueNotifyingHost (jlimit (0.0f, 1.0f, v));
    p->endChangeGesture();
}

void SolsticeProcessor::rollMacros()
{
    auto& r = Random::getSystemRandom();
    for (int m = 0; m < sol::NumMacros; ++m)
        setMacroValue (m, r.nextFloat() < 0.5f ? 0.0f : 0.15f + 0.8f * r.nextFloat());   // about half stay put, so it still sounds like the preset
}

void SolsticeProcessor::resetMacros() { for (int m = 0; m < sol::NumMacros; ++m) setMacroValue (m, 0.0f); }

float SolsticeProcessor::effectiveNorm (int param) const
{
    float n = sol::toNorm (param, raw[(size_t) param]->load());
    for (int m = 0; m < sol::NumMacros; ++m) n += macroValue (m) * macroAmount (m, param);
    return jlimit (0.0f, 1.0f, n);
}

void SolsticeProcessor::pushParams()
{
    float move[sol::NumParams] = {};
    for (int m = 0; m < sol::NumMacros; ++m)
    {
        const float v = macroValue (m);
        if (v <= 0.0f) continue;
        for (auto& s : macros[(size_t) m].slots)
        {
            const int p = s.param.load (std::memory_order_relaxed);
            if (p >= 0) move[p] += v * s.amount.load (std::memory_order_relaxed);
        }
    }
    sol::Engine::Mod list[sol::Engine::MaxMods];
    int count = 0;
    for (int m = 0; m < sol::Engine::NumMovers; ++m)
        for (auto& s : movers[(size_t) m])
        {
            const int p = s.param.load (std::memory_order_relaxed);
            if (p >= 0) list[count++] = { m, p, s.amount.load (std::memory_order_relaxed) };
        }
    engine->setMods (list, count);

    for (int p = 0; p < sol::NumParams; ++p)
    {
        const float v = raw[(size_t) p]->load (std::memory_order_relaxed);
        engine->setParam (p, move[p] == 0.0f ? v : sol::fromNorm (p, sol::toNorm (p, v) + move[p]));
    }
}

void SolsticeProcessor::timerCallback()
{
    // tell the host about macros moved by a MIDI controller, off the audio thread
    for (int m = 0; m < sol::NumMacros; ++m)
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

void SolsticeProcessor::prepareToPlay (double rate, int block)
{
    voiceIn.setSize (1, jmax (block, 32));
    engine->prepare ((float) rate);
    pushParams();
    engine->snapParams();
    setLatencySamples (sol::Engine::LatencySamples);
}

bool SolsticeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo()
        && (in.isDisabled() || in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
}

const String SolsticeProcessor::getProgramName (int i)
{
    return isPositiveAndBelow (i, sol::NumPresets) ? String (sol::kPresetGroups[sol::kPresets[i].group].name) + ": " + sol::kPresets[i].name : String();
}

void SolsticeProcessor::handleMidi (const MidiMessage& m)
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
        if (cc == 1 && ! used) engine->setWheel (v);      // the matrix says what the wheel moves
    }
}

void SolsticeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), cap = voiceIn.getNumSamples();
    if (cap == 0 || buffer.getNumChannels() < 2) { buffer.clear(); return; }

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) engine->setTempo ((float) *bpm);

    pushParams();

    const int inCh = getMainBusNumInputChannels();
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    auto it = midi.cbegin();
    for (int start = 0; start < total; start += cap)
    {
        // the voice input shares channels with the output, so copy it before writing
        const int n = jmin (cap, total - start), end = start + n;
        voiceIn.clear();
        for (int c = 0; c < inCh; ++c) voiceIn.addFrom (0, 0, buffer, c, start, n, 1.0f / (float) inCh);

        for (int pos = start; pos < end;)
        {
            while (it != midi.cend() && (*it).samplePosition <= pos) { handleMidi ((*it).getMessage()); ++it; }
            const int next = it != midi.cend() ? jmin (end, (*it).samplePosition) : end;
            engine->process (voiceIn.getReadPointer (0, pos - start), left + pos, right + pos, next - pos);
            pos = next;
        }
    }
    while (it != midi.cend()) { handleMidi ((*it).getMessage()); ++it; }

    showVowel = engine->vowelNow;
    showLevel = engine->level;
    showBands = engine->bandCount;
    showPhase = engine->phaseNow;
    showWobble = engine->lfoNow;
    showBite = engine->biteNow();
    for (int b = 0; b < sol::Engine::MaxBands; ++b) showGain[(size_t) b] = engine->gain[b];
}

// ---------------------------------------------------------------- matrix
int SolsticeProcessor::dedicatedControl (int mover, int param)
{
    using namespace sol;
    if (mover == Engine::Wobble) return param == P_Fm ? (int) P_LfoFm : (param == P_Vowel ? (int) P_LfoVowel : (param == P_Cutoff ? (int) P_LfoCut : -1));
    if (mover == Engine::Hit)    return param == P_Fm ? (int) P_ModFm : (param == P_Vowel ? (int) P_ModVowel : (param == P_Tune ? (int) P_ModPitch : -1));
    return -1;
}

float SolsticeProcessor::matrixAmount (int row, int param) const
{
    if (row >= sol::Engine::NumMovers) return macroAmount (row - sol::Engine::NumMovers, param);
    const int own = dedicatedControl (row, param);
    if (own >= 0) return raw[(size_t) own]->load() / sol::kParams[own].max;
    for (auto& s : movers[(size_t) row]) if (s.param.load() == param) return s.amount.load();
    return 0.0f;
}

bool SolsticeProcessor::setMatrixAmount (int row, int param, float amount)
{
    amount = jlimit (-1.0f, 1.0f, amount);
    if (row >= sol::Engine::NumMovers) return setMacroAmount (row - sol::Engine::NumMovers, param, amount);
    const int own = dedicatedControl (row, param);
    if (own >= 0)
    {
        auto* p = state.getParameter (sol::kParams[own].id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (amount * sol::kParams[own].max));
        p->endChangeGesture();
        return true;
    }
    MacroSlot* slot = nullptr;
    for (auto& s : movers[(size_t) row]) if (s.param.load() == param) slot = &s;
    if (std::abs (amount) < 0.005f)
    {
        if (slot != nullptr) { slot->param = -1; slot->amount = 0.0f; }
        return true;
    }
    if (slot == nullptr)
        for (auto& s : movers[(size_t) row]) if (s.param.load() < 0) { slot = &s; break; }
    if (slot == nullptr) return false;
    slot->amount = amount;
    slot->param = param;
    return true;
}

void SolsticeProcessor::resetMovers()
{
    for (auto& row : movers) for (auto& s : row) { s.param = -1; s.amount = 0.0f; }
    setMatrixAmount (sol::Engine::Wheel, sol::P_Vowel, 1.0f);      // the mod wheel opens the vowel
}

// ---------------------------------------------------------------- sounds
void SolsticeProcessor::setValues (const float* v, int macrosFrom)
{
    for (int m = 0; m < sol::NumMacros; ++m)
    {
        const auto& src = sol::kPresets[macrosFrom].macro[m];
        clearMacro (m);
        macros[(size_t) m].name = src.name;
        macros[(size_t) m].fromMidi = -1.0f;
        for (const auto* t = src.to; t->p >= 0; ++t) setMacroAmount (m, t->p, t->v);
        setMacroValue (m, 0.0f);
    }
    for (int p = 0; p < sol::NumParams; ++p)
        if (auto* param = state.getParameter (sol::kParams[p].id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v[p]));
            param->endChangeGesture();
        }
    resetMovers();
}

void SolsticeProcessor::applyPreset (int index)
{
    float v[sol::NumParams];
    sol::loadPreset (index, v);
    program = current = index;
    setValues (v, index);
}

void SolsticeProcessor::newSound (int kind, int dirty, int moves, int talks)
{
    float v[sol::NumParams];
    const int from = sol::makeStarter (kind, dirty, moves, talks, v);
    current = -1;
    newName = "New " + String (sol::kStarters[kind].name).toLowerCase();
    setValues (v, from);
}

File SolsticeProcessor::soundFolder()
{
    return openSettings()->getFile().getParentDirectory().getChildFile ("Solstice sounds");
}

static unsigned tagsFromState (const ValueTree& tree)
{
    float v[sol::NumParams];
    for (int p = 0; p < sol::NumParams; ++p)
    {
        const auto t = tree.getChildWithProperty ("id", String (sol::kParams[p].id));
        v[p] = t.isValid() ? (float) t.getProperty ("value", sol::kParams[p].def) : sol::kParams[p].def;
    }
    return sol::presetTags (v);
}

void SolsticeProcessor::rescanSounds()
{
    const String keep = current >= sol::NumPresets && current < (int) sounds.size() ? sounds[(size_t) current].name : String();
    sounds.clear();
    float v[sol::NumParams];
    for (int i = 0; i < sol::NumPresets; ++i)
    {
        sol::loadPreset (i, v);
        const auto& p = sol::kPresets[i];
        sounds.push_back ({ p.name, p.hint, sol::kPresetGroups[p.group].name, p.group, sol::presetTags (v), {} });
    }
    auto files = soundFolder().findChildFiles (File::findFiles, false, "*.solstice");
    files.sort();
    for (auto& f : files)
        if (auto xml = parseXML (f))
            if (xml->hasTagName (state.state.getType()))
                sounds.push_back ({ f.getFileNameWithoutExtension(), "Made by you", "My sounds", -1, tagsFromState (ValueTree::fromXml (*xml)), f });
    if (keep.isNotEmpty())
    {
        current = -1;
        for (int i = sol::NumPresets; i < (int) sounds.size(); ++i) if (sounds[(size_t) i].name == keep) current = i;
    }
}

String SolsticeProcessor::soundName() const     { return isPositiveAndBelow (current, (int) sounds.size()) ? sounds[(size_t) current].name : newName; }
String SolsticeProcessor::soundCategory() const { return isPositiveAndBelow (current, (int) sounds.size()) ? sounds[(size_t) current].category : String ("Not saved yet"); }

void SolsticeProcessor::loadSound (int i)
{
    if (! isPositiveAndBelow (i, (int) sounds.size())) return;
    if (i < sol::NumPresets) { applyPreset (i); return; }
    if (auto xml = parseXML (sounds[(size_t) i].file)) readState (ValueTree::fromXml (*xml), true);
    current = i;
}

bool SolsticeProcessor::saveSound (const String& wanted)
{
    const String name = File::createLegalFileName (wanted.trim()).substring (0, 40);
    if (name.isEmpty()) return false;
    soundFolder().createDirectory();
    const auto file = soundFolder().getChildFile (name + ".solstice");
    const auto xml = makeState().createXml();
    if (xml == nullptr || ! xml->writeTo (file)) return false;
    rescanSounds();
    for (int i = sol::NumPresets; i < (int) sounds.size(); ++i) if (sounds[(size_t) i].file == file) current = i;
    return true;
}

void SolsticeProcessor::deleteSound (int i)
{
    if (i < sol::NumPresets || i >= (int) sounds.size()) return;
    newName = sounds[(size_t) i].name;
    const bool wasCurrent = i == current;
    sounds[(size_t) i].file.moveToTrash();
    if (wasCurrent) current = -1;
    rescanSounds();
}

void SolsticeProcessor::setCurrentProgram (int i)
{
    // some hosts re-send the current program after loading a session; that must not undo edits
    if (i != program && isPositiveAndBelow (i, sol::NumPresets)) applyPreset (i);
}

static String slotsToText (const SolsticeProcessor::MacroSlot* slots, int n)
{
    StringArray map;
    for (int i = 0; i < n; ++i)
        if (slots[i].param.load() >= 0) map.add (String (sol::kParams[slots[i].param.load()].id) + ":" + String (slots[i].amount.load(), 4));
    return map.joinIntoString (",");
}

template <class Set> static void textToSlots (const String& text, Set set)
{
    for (auto& item : StringArray::fromTokens (text, ",", ""))
        for (int p = 0; p < sol::NumParams; ++p)
            if (item.upToFirstOccurrenceOf (":", false, false) == sol::kParams[p].id)
                set (p, item.fromFirstOccurrenceOf (":", false, false).getFloatValue());
}

ValueTree SolsticeProcessor::makeState()
{
    auto tree = state.copyState();
    tree.setProperty ("program", program, nullptr);
    tree.setProperty ("sound", soundName(), nullptr);
    tree.setProperty ("factory", current >= 0 && current < sol::NumPresets, nullptr);
    for (auto* name : { "MACROS", "MOVERS" }) tree.removeChild (tree.getChildWithName (name), nullptr);
    ValueTree all ("MACROS"), rows ("MOVERS");
    for (auto& m : macros)
    {
        ValueTree t ("MACRO");
        t.setProperty ("name", m.name, nullptr);
        t.setProperty ("cc", m.cc.load(), nullptr);
        t.setProperty ("map", slotsToText (m.slots.data(), MacroSlots), nullptr);
        all.appendChild (t, nullptr);
    }
    for (auto& row : movers)
    {
        ValueTree t ("MOVER");
        t.setProperty ("map", slotsToText (row.data(), MoverSlots), nullptr);
        rows.appendChild (t, nullptr);
    }
    tree.appendChild (all, nullptr);
    tree.appendChild (rows, nullptr);
    return tree;
}

void SolsticeProcessor::readState (ValueTree tree, bool keepControllers)
{
    program = jlimit (0, sol::NumPresets - 1, (int) tree.getProperty ("program", 0));
    const String name = tree.getProperty ("sound").toString();
    current = program;
    if (name.isNotEmpty() && ! (bool) tree.getProperty ("factory", true))
    {
        current = -1;
        newName = name;
        for (int i = sol::NumPresets; i < (int) sounds.size(); ++i) if (sounds[(size_t) i].name == name) current = i;
    }

    const auto all = tree.getChildWithName ("MACROS"), rows = tree.getChildWithName ("MOVERS");
    tree.removeChild (all, nullptr);
    tree.removeChild (rows, nullptr);
    for (int i = 0; i < jmin (sol::NumMacros, all.getNumChildren()); ++i)
    {
        const auto t = all.getChild (i);
        auto& m = macros[(size_t) i];
        clearMacro (i);
        m.fromMidi = -1.0f;
        m.name = t.getProperty ("name").toString();
        if (! keepControllers) m.cc = (int) t.getProperty ("cc", -1);
        textToSlots (t.getProperty ("map").toString(), [this, i] (int p, float v) { setMacroAmount (i, p, v); });
    }
    // a control added since this was saved starts at its default
    for (auto& d : sol::kParams)
        if (! tree.getChildWithProperty ("id", String (d.id)).isValid())
        {
            ValueTree t ("PARAM");
            t.setProperty ("id", String (d.id), nullptr);
            t.setProperty ("value", d.def, nullptr);
            tree.appendChild (t, nullptr);
        }
    state.replaceState (tree);
    resetMovers();
    if (rows.isValid())
        for (int i = 0; i < jmin ((int) sol::Engine::NumMovers, rows.getNumChildren()); ++i)
        {
            for (auto& s : movers[(size_t) i]) { s.param = -1; s.amount = 0.0f; }
            textToSlots (rows.getChild (i).getProperty ("map").toString(), [this, i] (int p, float v) { setMatrixAmount (i, p, v); });
        }
}

void SolsticeProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = makeState().createXml()) copyXmlToBinary (*xml, dest);
}

void SolsticeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            readState (ValueTree::fromXml (*xml), false);
}

AudioProcessorEditor* SolsticeProcessor::createEditor() { return new SolsticeEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter()      { return new SolsticeProcessor(); }
