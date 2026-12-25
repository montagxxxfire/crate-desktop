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
    applyPreset (0);
}

void SolsticeProcessor::prepareToPlay (double rate, int block)
{
    voiceIn.setSize (1, jmax (block, 32));
    engine->prepare ((float) rate);
    for (int p = 0; p < sol::NumParams; ++p) engine->setParam (p, raw[(size_t) p]->load());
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
    else if (m.isController() && m.getControllerNumber() == 1) engine->setWheel ((float) m.getControllerValue() / 127.0f);
}

void SolsticeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), cap = voiceIn.getNumSamples();
    if (cap == 0 || buffer.getNumChannels() < 2) { buffer.clear(); return; }

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) engine->setTempo ((float) *bpm);

    for (int p = 0; p < sol::NumParams; ++p)
        engine->setParam (p, raw[(size_t) p]->load (std::memory_order_relaxed));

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
    for (int b = 0; b < sol::Engine::MaxBands; ++b) showGain[(size_t) b] = engine->gain[b];
}

void SolsticeProcessor::applyPreset (int index)
{
    float v[sol::NumParams];
    sol::loadPreset (index, v);
    program = index;
    for (int p = 0; p < sol::NumParams; ++p)
        if (auto* param = state.getParameter (sol::kParams[p].id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v[p]));
            param->endChangeGesture();
        }
}

void SolsticeProcessor::setCurrentProgram (int i)
{
    // some hosts re-send the current program after loading a session; that must not undo edits
    if (i != program && isPositiveAndBelow (i, sol::NumPresets)) applyPreset (i);
}

void SolsticeProcessor::getStateInformation (MemoryBlock& dest)
{
    auto tree = state.copyState();
    tree.setProperty ("program", program, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, dest);
}

void SolsticeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            program = jlimit (0, sol::NumPresets - 1, (int) tree.getProperty ("program", 0));
            state.replaceState (tree);
        }
}

AudioProcessorEditor* SolsticeProcessor::createEditor() { return new SolsticeEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter()      { return new SolsticeProcessor(); }
