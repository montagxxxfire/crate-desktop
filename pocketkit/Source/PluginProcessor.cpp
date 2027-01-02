#include <map>
#include <thread>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DrumRack.h"
#include "Kits.h"
#include "Render.h"

namespace pkit
{
static const char* const kPadParam[9] = { "level", "tune", "decay", "tone", "punch", "grit", "pan", "mute", "solo" };

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using R = juce::NormalisableRange<float>;
    auto pct = [] { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + "%"; })
                                                               .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; }); };
    auto unit = [] (const char* u, int dp) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([u, dp] (float v, int) { return juce::String (v, dp) + u; }); };
    for (int v = 0; v < kPads; ++v)
    {
        const juce::String n = juce::String (pk::voiceName (v)) + " ";
        auto id = [v] (int k) { return juce::ParameterID (padId (v, kPadParam[k]), 1); };
        auto g = std::make_unique<juce::AudioProcessorParameterGroup> ("pad" + juce::String (v + 1), pk::voiceName (v), "|");
        g->addChild (std::make_unique<F> (id (0), n + "Level", R (0, 1), 0.7f, pct()));
        g->addChild (std::make_unique<F> (id (1), n + "Tune", R (-24, 24), 0.0f, unit (" st", 1)));
        g->addChild (std::make_unique<F> (id (2), n + "Decay", R (0.1f, 4, 0, 0.5f), 1.0f, unit ("x", 2)));
        g->addChild (std::make_unique<F> (id (3), n + "Tone", R (0, 1), 0.5f, pct()));
        g->addChild (std::make_unique<F> (id (4), n + "Punch", R (0, 1), 0.5f, pct()));
        g->addChild (std::make_unique<F> (id (5), n + "Grit", R (0, 1), 0.0f, pct()));
        g->addChild (std::make_unique<F> (id (6), n + "Pan", R (-1, 1), 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float x, int) { const int p = juce::roundToInt (std::abs (x) * 100); return p == 0 ? juce::String ("C") : (x < 0 ? "L" : "R") + juce::String (p); })));
        g->addChild (std::make_unique<B> (id (7), n + "Mute", false));
        g->addChild (std::make_unique<B> (id (8), n + "Solo", false));
        l.add (std::move (g));
    }
    l.add (std::make_unique<F> (juce::ParameterID ("swing", 1), "Swing", R (0, 0.5f), 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float x, int) { return juce::String (juce::roundToInt (50 + x * 50)) + "%"; })));
    l.add (std::make_unique<F> (juce::ParameterID ("drive", 1), "Drive", R (0, 1), 0.1f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("room", 1), "Room", R (0, 1), 0.0f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("output", 1), "Output", R (-24, 6), -3.0f, unit (" dB", 1)));
    l.add (std::make_unique<B> (juce::ParameterID ("break_on", 1), "Break", false));
    l.add (std::make_unique<B> (juce::ParameterID ("ghost_on", 1), "Ghosts", true)); l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID ("ghost_level", 1), "Ghosts Level", juce::NormalisableRange<float> (0, 1), 0.6f));
    l.add (std::make_unique<F> (juce::ParameterID ("break_level", 1), "Break Level", R (0, 1.2f), 0.75f, pct()));
    l.add (std::make_unique<B> (juce::ParameterID ("loop_on", 1), "Perc Loop", false));
    l.add (std::make_unique<F> (juce::ParameterID ("loop_level", 1), "Perc Loop Level", R (0, 1.2f), 0.7f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("break_tune", 2), "Break Tune", R (-12, 12), 0.0f, unit (" st", 1)));
    l.add (std::make_unique<F> (juce::ParameterID ("break_len", 2), "Break Slice Length", R (0.05f, 1), 1.0f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("break_low", 2), "Break Low Cut", R (20, 2000, 0, 0.35f), 20.0f, unit (" Hz", 0)));
    l.add (std::make_unique<F> (juce::ParameterID ("break_high", 2), "Break High Cut", R (400, 20000, 0, 0.35f), 20000.0f, unit (" Hz", 0)));
    l.add (std::make_unique<F> (juce::ParameterID ("break_drive", 2), "Break Drive", R (0, 1), 0.0f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("break_crush", 2), "Break Crush", R (0, 1), 0.0f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("break_punch", 2), "Break Punch", R (0, 1), 0.5f, pct()));
    l.add (std::make_unique<F> (juce::ParameterID ("break_groove", 2), "Break Groove", R (0, 1), 1.0f, pct()));
    l.add (std::make_unique<B> (juce::ParameterID ("separate", 2), "Separate outputs", false));
    l.add (std::make_unique<B> (juce::ParameterID ("midi_out", 3), "Send the beat as MIDI", false));
    l.add (std::make_unique<B> (juce::ParameterID ("pads_on", 4), "Pads", true));
    l.add (std::make_unique<B> (juce::ParameterID ("sync", 1), "Beat plays with host", true));
    l.add (std::make_unique<F> (juce::ParameterID ("tempo", 1), "Tempo (without a host)", R (50, 200, 0.1f), 120.0f, unit (" BPM", 1)));
    return l;
}

juce::AudioProcessor::BusesProperties Processor::buses()
{
    auto b = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
    for (int v = 0; v < kPads; ++v) b = b.withOutput (pk::voiceName (v), juce::AudioChannelSet::stereo(), false);
    return b;
}

Processor::Processor() : AudioProcessor (buses()), apvts (*this, nullptr, "PARAMS", layout())
{
    for (int v = 0; v < kPads; ++v) for (int k = 0; k < 9; ++k) raw[v][k] = apvts.getRawParameterValue (padId (v, kPadParam[k]));
    rSwing = apvts.getRawParameterValue ("swing"); rDrive = apvts.getRawParameterValue ("drive"); rOut = apvts.getRawParameterValue ("output"); rRoom = apvts.getRawParameterValue ("room");
    rPads = apvts.getRawParameterValue ("pads_on"); rGhost = apvts.getRawParameterValue ("ghost_on"); rGhostLev = apvts.getRawParameterValue ("ghost_level");
    rBreak = apvts.getRawParameterValue ("break_on"); rBreakLev = apvts.getRawParameterValue ("break_level"); rLoop = apvts.getRawParameterValue ("loop_on"); rLoopLev = apvts.getRawParameterValue ("loop_level");
    rSync = apvts.getRawParameterValue ("sync"); rTempo = apvts.getRawParameterValue ("tempo");
    { int k = 0; for (auto* id : { "break_tune", "break_len", "break_low", "break_high", "break_drive", "break_crush", "break_punch", "break_groove" }) rBr[k++] = apvts.getRawParameterValue (id); }
    rSeparate = apvts.getRawParameterValue ("separate"); rMidi = apvts.getRawParameterValue ("midi_out");
    designs[0] = kickPresets()[0];
    designs[1] = snarePresets()[0];
    newKit (genre);
    startTimer (40);
}
Processor::~Processor() { stopTimer(); worker.quit(); }
void Processor::timerCallback() { pollStudio(); DrumResult d; if (worker.collect (d)) takeResult (d); if (++ticks % 6 == 0) { engine.tidy(); atTempo(); } }
void Processor::atTempo()
{
    // the loop is worked out for one tempo, so it keeps its pitch; do it again when the song's changes
    if (heldLoop != nullptr && std::abs (bpm() - loopBpm) > 0.05) refreshLoop();
    // the drummer's take is sped up from the tempo it was played at, so its pitch follows the song like a record
    if (drummerOn() && std::abs (bpm() - drummer.bpm) > 0.3) { drummer.bpm = bpm(); drummerChanged (true, false); }
}

// ---- audio ----------------------------------------------------------------------------------------------
void Processor::prepareToPlay (double sampleRate, int) { engine.prepare (sampleRate); }

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}

Controls Processor::controls() const
{
    Controls c;
    bool anySolo = false;
    for (int v = 0; v < kPads; ++v) anySolo = anySolo || raw[v][8]->load() > 0.5f;
    for (int v = 0; v < kPads; ++v)
    {
        c.pad[v] = padParams (v);
        c.audible[v] = raw[v][7]->load() < 0.5f && (! anySolo || raw[v][8]->load() > 0.5f);
    }
    // in the DAW everything that's on plays. From this window, Play can be just the page you're on
    const int only = wasFree && justPage ? pagePart.load() : -1;
    const bool padsToo = only < 0 ? rPads->load() > 0.5f : only == 0; c.padsOn = padsToo;
    c.swing = rSwing->load(); c.drive = rDrive->load(); c.outDb = rOut->load(); c.room = rRoom->load();
    c.ghostOn = rGhost->load() > 0.5f && padsToo; c.ghostLevel = rGhostLev->load();
    c.breakOn = only < 0 ? rBreak->load() > 0.5f && ! anySolo : only == 1; c.breakLevel = rBreakLev->load();
    c.loopOn = only < 0 ? rLoop->load() > 0.5f && ! anySolo : only == 2; c.loopLevel = rLoopLev->load();
    c.brTune = rBr[0]->load(); c.brLen = rBr[1]->load(); c.brLow = rBr[2]->load(); c.brHigh = rBr[3]->load(); c.brDrive = rBr[4]->load(); c.brCrush = rBr[5]->load(); c.brPunch = rBr[6]->load(); c.brGroove = rBr[7]->load();
    c.separate = rSeparate->load() > 0.5f;
    return c;
}

void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = b.getNumSamples();
    b.clear();
    if (n == 0 || b.getNumChannels() < 2) { midi.clear(); return; }

    Transport t;
    bool playing = false;
    double host = 0;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            playing = p->getIsPlaying();
            host = p->getBpm().orFallback (0.0);
            t.ppq = p->getPpqPosition().orFallback (0.0);
        }
    hostPlaying = playing; hostBpm = host;
    t.bpm = host > 0 ? host : (double) rTempo->load();
    t.playing = playing && rSync->load() > 0.5f;
    if (! playing && playButton)
    {
        // the window's own Play button, for when the DAW is stopped
        if (! wasFree) freePpq = 0;
        t.playing = true; t.ppq = freePpq; freePpq += n * t.bpm / 60.0 / getSampleRate(); wasFree = true;
    }
    else wasFree = false;

    float* pads2[kPads][2] {};
    for (int v = 0; v < kPads; ++v)
        if (v + 1 < getBusCount (false) && getBus (false, v + 1)->isEnabled())
        {
            const int ch = getChannelIndexInProcessBlockBuffer (false, v + 1, 0);
            if (ch + 1 < b.getNumChannels()) { pads2[v][0] = b.getWritePointer (ch); pads2[v][1] = b.getWritePointer (ch + 1); }
        }
    float* out[2] = { b.getWritePointer (0), b.getWritePointer (1) };
    // recording: a hit is written to the nearest step, but only once that step has gone by, so it isn't heard twice
    const double fs = getSampleRate() > 0 ? getSampleRate() : 44100.0, perStep = 15.0 / t.bpm * fs;
    if (t.playing && recording)
    {
        auto note = [&] (int v, float vel, int at) { if (v >= 0 && numRec < 64) rec[numRec++] = { std::floor (t.ppq * 4.0 + at / perStep + 0.5), v, vel }; };
        for (int v = 0; v < kPads; ++v) if (const float x = tapped[v].exchange (0.0f); x > 0) note (v, x, 0);
        for (const auto m : midi) if (m.getMessage().isNoteOn()) note (pk::voiceForNote (m.getMessage().getNoteNumber()), m.getMessage().getFloatVelocity(), m.samplePosition);
    }
    for (int i = 0; i < numRec;)
    {
        const double far = t.ppq * 4.0 - rec[i].at;
        if (t.playing && far < 0.6 && far > -4) { ++i; continue; }
        const int len = engine.pattern.bars * kSteps, s = (int) (((long long) rec[i].at % len + len) % len);
        engine.pattern.steps[s / kSteps][rec[i].v][s % kSteps] = juce::jlimit (0.2f, 1.0f, rec[i].vel); engine.pattern.rolls[s / kSteps][rec[i].v][s % kSteps] = 0;
        rec[i] = rec[--numRec]; recorded = true;
    }
    engine.process (out, pads2, n, controls(), t, &midi);
    playPos = t.playing ? std::fmod (std::max (0.0, t.ppq * 4.0), 64.0) : -1.0;
    midi.clear();
    for (int i = 0; i < numOffs;) { if (offs[i].in < n) { midi.addEvent (juce::MidiMessage::noteOff (1, offs[i].note), std::max (0, offs[i].in)); offs[i] = offs[--numOffs]; } else offs[i++].in -= n; }
    if (rMidi->load() > 0.5f)
        engine.eachHit ([&] (int at, int v, float vel)
        {
            const int note = padNote (v); if (numOffs >= 128) return;
            midi.addEvent (juce::MidiMessage::noteOn (1, note, juce::jlimit (0.02f, 1.0f, vel)), at);
            const int end = at + (int) (0.05 * fs); if (end < n) midi.addEvent (juce::MidiMessage::noteOff (1, note), end); else offs[numOffs++] = { end - n, note };
        });
}

// ---- parameters -----------------------------------------------------------------------------------------
void Processor::set (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}
pk::VoiceParams Processor::padParams (int v) const
{
    pk::VoiceParams p;
    p.level = raw[v][0]->load(); p.tune = raw[v][1]->load(); p.decay = raw[v][2]->load(); p.tone = raw[v][3]->load();
    p.punch = raw[v][4]->load(); p.grit = raw[v][5]->load(); p.pan = raw[v][6]->load();
    return p;
}
void Processor::setPadParams (int v, const pk::VoiceParams& p)
{
    const float x[7] = { p.level, p.tune, p.decay, p.tone, p.punch, p.grit, p.pan };
    for (int k = 0; k < 7; ++k) set (padId (v, kPadParam[k]), x[k]);
}

// ---- making kits and beats ------------------------------------------------------------------------------
void Processor::newSounds()
{
    pk::Rng rng ((juce::uint64) random.nextInt64());
    pk::VoiceParams p[kPads];
    pk::generateKit (pk::genreProfile (genre), rng, p);
    for (int v = 0; v < kPads; ++v)
    {
        if (pads[v].locked) continue;
        pads[v].kept[srcSynth] = p[v]; pads[v].has[srcSynth] = true;
        if (pads[v].source == srcSynth) setPadParams (v, p[v]);
    }
    if (flavourOf (styles()[(size_t) style]) != fvMachine) generateSamples();      // drum-machine voices don't suit acoustic kits or modern bass music
    changedKit();
}
void Processor::classicKitSounds (int i)
{
    mark();
    for (int v = 0; v < kPads; ++v)
    {
        if (pads[v].locked) continue;
        setSource (v, srcSynth);
        setPadParams (v, classicVoice (i, v));
    }
    set ("drive", classicKit (i).drive); set ("room", classicKit (i).room);
    changedKit();
}
void Processor::rollPad (int v)
{
    mark();
    pk::Rng rng ((juce::uint64) random.nextInt64());
    pk::VoiceParams p[kPads];
    pk::generateKit (pk::genreProfile (genre), rng, p);
    setSource (v, srcSynth);
    setPadParams (v, p[v]);
    engine.hit (v, 0.9f);
}
void Processor::newBeat()
{
    pk::Rng rng ((juce::uint64) random.nextInt64());
    const auto beat = makeBeat (styles()[(size_t) style], rng);
    const bool refill = hasFill;
    hasFill = false;
    auto& P = engine.pattern;
    for (int bar = 0; bar < kMaxBars; ++bar) for (int v = 0; v < kPads; ++v) for (int st = 0; st < kSteps; ++st) { P.steps[bar][v][st] = beat.v[bar][v][st]; P.rolls[bar][v][st] = beat.rep[bar][v][st]; P.tune[bar][v][st] = 0.0f; }
    for (int v = 0; v < kPads; ++v) P.nudge[v] = beat.nudge[v];
    if (P.bars < beat.bars) P.bars = beat.bars;       // two-bar grooves need two bars
    set ("swing", beat.swing);
    genreBpm = beat.bpm;
    {   // how much a style whispers between its hits
        static const float much[pk::kNumGenres + 24] = { 0.1f, 0.45f, 0.4f, 0.2f, 0.12f, 0.5f, 0, 0, 0.5f, 0.6f, 0.3f, 0.6f, 0.15f, 0.45f, 0.3f, 0.2f, 0.3f, 0.5f, 0.4f, 0.15f }; const float was = ghostAmount; ghostAmount = juce::isPositiveAndBelow (genre, (int) pk::kNumGenres) ? much[genre] : 0.2f; hasFill = false; makeGhosts(); ghostAmount = was;
    }
    if (refill) makeFill (false);
    if (! settingKit) setLevel (false);
    changedKit();
}
void Processor::newBreak()
{
    if (drummerOn()) { newTake(); return; }
    if (brk.builtin < 0 || brk.builtin == 4) { breakOriginal(); chop (0.5f); changedKit(); return; }      // your own break stays; only the chop is new
    brk.builtin = (brk.builtin + 1 + random.nextInt (3)) % 4; brk.seed = (juce::uint32) random.nextInt() | 1u;
    refreshBreak(); breakOriginal();
    static const float amount[] = { 0.25f, 0.8f, 0.6f, 0.3f, 0.25f, 1.0f, 0.3f, 0.25f, 0.4f, 1.0f, 0.3f, 0.5f, 0.3f, 0.4f, 0.4f, 0.6f, 0.8f, 0.5f, 0.6f };
    chop (amount[juce::jlimit (0, 18, genre)] * 0.6f);
    changedKit();
}
void Processor::newKit (int g, int newStyle)
{
    genre = juce::jlimit (0, pk::kNumGenres - 1, g);
    if (newStyle >= 0 && newStyle < (int) styles().size() && styles()[(size_t) newStyle].genre == genre) style = newStyle;
    else if (styles()[(size_t) style].genre != genre) { const auto o = stylesOf (genre); style = o[(size_t) random.nextInt ((int) o.size())]; }
    settingKit = true; newSounds(); newBeat(); newBreak(); settingKit = false;
    // once you use generated samples, a new kit brings new ones
    if (flavourOf (styles()[(size_t) style]) == fvMachine) for (int v = 0; v < kPads; ++v) if (isGenerated (v) && ! pads[v].locked) { if (pads[v].auto_) { setSource (v, srcSynth); pads[v].auto_ = false; } else generateSamples (v); }
    if (loop.made) newLoop();
    setLevel (true);
}
// Sets the Output so what's playing peaks around -6 dB. up: may turn it up as well as down.
void Processor::setLevel (bool up)
{
    const float was = rOut->load();
    set ("output", -18.0f);                                       // well under the ceiling, so the peak is a true one
    const auto a = renderLoop (44100.0, genreBpm > 0 ? genreBpm : 120.0); const float m = a.getMagnitude (0, a.getNumSamples());
    float to = was; if (m > 1.0e-4f) to = juce::jlimit (-24.0f, 3.0f, std::round ((-18.0f + 20.0f * std::log10 (0.5f / m)) * 2.0f) * 0.5f);
    set ("output", up || to < was - 2.0f ? to : was);              // small changes are left alone, so a new beat doesn't nudge your level
}
bool Processor::generateSamples (int only)
{
    const auto& st = styles()[(size_t) style]; const juce::String g (pk::genreProfile (genre).name), full = g + " " + st.name; bool ok = true;
    auto dir = Library::musicDir().getChildFile ("Generated").getChildFile (juce::File::createLegalFileName (g.replace ("&", "and"))); dir.createDirectory();
    // each takes a fraction of a second to work out, so they're made side by side. A pad playing a sample of yours keeps it
    auto wanted = [&] (int v) { return only >= 0 ? v == only : ! pads[v].locked && ! (settingKit && pads[v].source == srcSample && ! isGenerated (v)); };
    MadeSound made[kPads]; { std::vector<std::thread> w; for (int v = 0; v < kPads; ++v) if (wanted (v)) { const auto seed = (juce::uint64) random.nextInt64(); w.emplace_back ([&made, &st, v, seed] { try { made[v] = makeSample (st, v, seed); } catch (...) {} }); } for (auto& t : w) t.join(); }
    for (int v = 0; v < kPads; ++v)
    {
        if (! wanted (v) || made[v].audio.getNumSamples() == 0) continue;
        const bool wasSynth = pads[v].source == srcSynth; const auto& m = made[v];
        const auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (full.replace ("&", "and") + " " + m.what) + " " + juce::String (1 + random.nextInt (9999)).paddedLeft ('0', 4), ".wav", false);
        if (! writeWav (f, m.audio, kMakeRate)) { ok = false; continue; }
        pads[v].has[srcSample] = false; if (pads[v].source == srcSample) { pk::VoiceParams def; def.level = 0.8f; setPadParams (v, def); }      // a new sound starts with neutral knobs
        loadPad (v, f, only >= 0); if (only < 0) pads[v].auto_ = settingKit && (wasSynth || pads[v].auto_);
        static const float level[kPads] = { 0.92f, 0.8f, 0.62f, 0.42f, 0.42f, 0.66f, 0.5f, 0.48f }; set (padId (v, "level"), level[v]);
    }
    if (only < 0) { set ("drive", st.dirt * 0.25f); set ("room", 0.0f); }
    library->rescan();
    changedKit();
    return ok;
}
void Processor::clearBeat() { mark(); hasFill = false; engine.pattern.clear(); changedKit(); }

void Processor::setBars (int n)
{
    n = juce::jlimit (1, kMaxBars, n);
    mark();
    const bool fill = hasFill;
    removeFill();
    engine.pattern.bars = n;
    if (fill) makeFill (false);
    changedKit();
}
void Processor::removeFill()
{
    if (! hasFill) return;
    hasFill = false;
    const int b = engine.pattern.bars - 1;
    for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) { engine.pattern.steps[b][v][s] = fillBackup[v][s]; engine.pattern.rolls[b][v][s] = fillRolls[v][s]; engine.pattern.tune[b][v][s] = fillTune[v][s]; }
    for (int s = 0; s < kSteps; ++s) { engine.pattern.ghost[b][s] = fillGhosts[s]; engine.pattern.ghostPad[b][s] = fillGhostPad[s]; }
    changedKit();
}
// a fill on the last bar: replaces its last beat, two beats, three beats or all of it
void Processor::makeFill (bool another)
{
    if (another) fillSeed = (juce::uint32) random.nextInt();
    removeFill();
    auto& P = engine.pattern; const int b = P.bars - 1; auto& L = P.steps[b]; fillType = juce::jlimit (0, kNumFills - 1, fillType);
    const int len = juce::jlimit (4, 16, fillLen), from = 16 - len; juce::Random R ((juce::int64) fillSeed);
    for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) { fillBackup[v][s] = L[v][s]; fillRolls[v][s] = P.rolls[b][v][s]; fillTune[v][s] = P.tune[b][v][s]; if (s >= from) { P.rolls[b][v][s] = 0; P.tune[b][v][s] = 0.0f; } }
    for (int s = 0; s < kSteps; ++s) { fillGhosts[s] = P.ghost[b][s]; fillGhostPad[s] = P.ghostPad[b][s]; if (s >= from) P.ghost[b][s] = 0.0f; }
    if (const auto ph = fillPhrase (fillType, len, R); ph.len > 0)
    {
        // one tom pad plays them all, tuned up and down for the drums it stands in for
        const bool floor = pads[pk::Tom].source == srcAcoustic; const float high = floor ? 10.0f : 7.0f, mid = floor ? 6.0f : 3.0f, low = floor ? 3.0f : -2.0f, flr = floor ? 0.0f : -6.0f;
        for (int s = from; s < 16; ++s)
        {
            for (int v = 0; v < kPads; ++v) L[v][s] = 0.0f;
            for (auto& h : ph.step[s - from]) { const int v = h.what == 'S' ? pk::Snare : h.what == 'K' ? pk::Kick : h.what == 'c' ? pk::ClosedHat : pk::Tom; L[v][s] = h.vel; P.rolls[b][v][s] = h.rep > 1 ? h.rep : 0; if (v == pk::Tom) P.tune[b][v][s] = h.what == 'H' ? high : h.what == 'M' ? mid : h.what == 'L' ? low : flr; }
        }
    }
    else for (int s = from; s < 16; ++s)
    {
        const float ramp = 0.45f + 0.55f * (float) (s - from + 1) / (float) len;
        switch (fillType)
        {
            case fillRoll:   // snare roll, getting louder
                L[pk::ClosedHat][s] = 0.0f; L[pk::OpenHat][s] = 0.0f; L[pk::Snare][s] = ramp; L[pk::Kick][s] = s == from ? 1.0f : 0.0f; if (R.nextFloat() < 0.5f * (float) (s - from) / (float) len) P.rolls[b][pk::Snare][s] = 2;
                break;
            case fillBuild:   // hats, then claps and snares stacking up
                L[pk::ClosedHat][s] = ramp;
                if (s >= 12) { L[pk::Clap][s] = ramp; L[pk::Snare][s] = ramp; }
                break;
            case fillDrop:   // everything out but a last kick
                for (int v = 0; v < kPads; ++v) L[v][s] = 0.0f;
                if (s == 15) L[pk::Kick][s] = 0.8f;
                break;
            case fillStutter:   // the first beat again and again
                for (int v = 0; v < kPads; ++v) { L[v][s] = fillBackup[v][(s - from) % 4]; P.rolls[b][v][s] = fillRolls[v][(s - from) % 4]; }
                break;
            case fillGun:   // thirty-seconds, falling
                for (int v = 0; v < kPads; ++v) L[v][s] = 0.0f;
                L[pk::Snare][s] = 0.7f + 0.3f * ramp; P.rolls[b][pk::Snare][s] = s % 4 == 3 || s >= 14 ? 4 : 2; P.tune[b][pk::Snare][s] = std::round (5.0f - 14.0f * (float) (s - from) / (float) len); if (s % 4 == 0) L[pk::Kick][s] = 0.9f;
                break;
            default:  // shuffle: the bar's own hits, moved round
            {
                const int src = R.nextInt (16);
                for (int v = 0; v < kPads; ++v) { L[v][s] = fillBackup[v][src]; P.rolls[b][v][s] = fillRolls[v][src]; }
                if (R.nextFloat() < 0.35f) L[pk::Snare][s] = 0.6f + 0.4f * R.nextFloat();
            }
        }
    }
    hasFill = true;
    changedKit();
}

// ---- ghost hits -----------------------------------------------------------------------------------------
// quiet strokes where a player's free hand or foot would fall: round the backbeats, just ahead of the kicks, in the gaps between hats
void Processor::makeGhosts()
{
    const bool fill = hasFill; removeFill(); auto& P = engine.pattern; const int bars = P.bars; pk::Rng r ((juce::uint64) random.nextInt64()); P.clearGhosts(); float base[kSteps]; for (auto& x : base) x = r.next01();
    for (int b = 0; b < bars; ++b) for (int s = 0; s < kSteps; ++s)
    {
        auto at = [&] (int v, int k) { const int i = ((b * 16 + s + k) % (bars * 16) + bars * 16) % (bars * 16); return P.steps[i / 16][v][i % 16].load(); }; auto back = [&] (int k) { return std::max (at (pk::Snare, k), at (pk::Clap, k)) > 0.6f; };
        if (back (0) || at (pk::Snare, 0) > 0) continue;      // the main hit has this one
        const bool odd = s & 1, kick = at (pk::Kick, 0) > 0.5f; float want[kPads] {};
        want[pk::Snare] = (back (-1) ? 0.35f : 0) + (back (-3) ? 0.6f : 0) + (back (1) ? 0.45f : 0) + (back (2) ? 0.3f : 0) + (back (3) ? 0.35f : 0) + (odd ? 0.22f : 0.06f) - (kick ? 0.4f : 0);
        want[pk::Kick] = kick ? 0 : (at (pk::Kick, 1) > 0.5f ? 0.7f : 0) + (at (pk::Kick, -1) > 0.5f ? 0.25f : 0) + (odd ? 0.1f : 0);
        want[pk::Rim] = odd ? 0.45f : s % 4 == 2 ? 0.2f : 0.03f; want[pk::ClosedHat] = at (pk::ClosedHat, 0) > 0 || at (pk::OpenHat, 0) > 0 ? 0 : 0.75f; want[pk::OpenHat] = s % 4 == 2 && at (pk::OpenHat, 0) <= 0 ? 0.3f : 0;
        want[pk::Tom] = s >= 10 && odd ? 0.5f : s % 8 == 7 ? 0.35f : 0.05f; want[pk::Cowbell] = s % 3 == 2 ? 0.55f : 0.1f; want[pk::Clap] = back (1) || back (-1) ? 0.5f : 0.05f;
        int v = ghostDrum; if (v == kGhostMix) { const float q = r.next01(); v = q < 0.6f ? pk::Snare : q < 0.75f ? pk::Kick : q < 0.9f ? pk::Rim : pk::ClosedHat; }
        if (v < 0 || v >= kPads) continue;
        const float luck = b % 2 == 0 || r.next01() < 0.6f ? base[s] : r.next01();      // the bars mostly agree
        if (luck < want[v] * ghostAmount * 1.7f) { P.ghostPad[b][s] = v; P.ghost[b][s] = 0.17f + 0.2f * r.next01() + (v == pk::Kick ? 0.1f : 0.0f); }
    }
    if (fill) makeFill (false);
    changedKit();
}
void Processor::useGhost (int drum)
{
    ghostDrum = juce::jlimit (0, kGhostMix, drum); auto& P = engine.pattern; bool any = false; for (auto& b : P.ghost) for (auto& s : b) any = any || s > 0;
    // the ghosts already there move to the new drum; a mix needs writing afresh
    if (any) { if (ghostDrum == kGhostMix) { makeGhosts(); return; } for (auto& b : P.ghostPad) for (auto& s : b) s = ghostDrum; }
    changedKit();
}
int Processor::liftGhosts()
{
    auto& P = engine.pattern; int n = 0; for (int b = 0; b < P.bars; ++b) for (int s = 0; s < kSteps; ++s) for (int v : { (int) pk::Kick, (int) pk::Rim, (int) pk::Snare }) { auto& x = P.steps[b][v][s]; if (x > 0 && x < 0.42f && P.rolls[b][v][s] < 2) { P.ghost[b][s] = x.load(); P.ghostPad[b][s] = v; x = 0.0f; ++n; } }
    if (n > 0) changedKit(); return n;
}

// ---- sounds on pads -------------------------------------------------------------------------------------
SampleData::Ptr Processor::readSound (const juce::File& f, double maxSeconds) const
{
    std::unique_ptr<juce::AudioFormatReader> r (Library::formats().createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 4 || r->sampleRate < 1000) return nullptr;
    const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (maxSeconds * r->sampleRate)), ch = juce::jlimit (1, 2, (int) r->numChannels);
    SampleData::Ptr d = new SampleData();
    d->audio.setSize (ch, n);
    if (! r->read (&d->audio, 0, n, 0, true, ch > 1)) return nullptr;
    d->rate = r->sampleRate; d->path = f.getFullPathName(); d->name = f.getFileNameWithoutExtension();
    if (n < r->lengthInSamples) { const int fd = std::min (n, (int) (0.01 * r->sampleRate)); d->audio.applyGainRamp (n - fd, fd, 1.0f, 0.0f); }
    return d;
}
void Processor::refreshPad (int v)
{
    const juce::ScopedLock l (model);
    auto& p = pads[v];
    held[v] = nullptr;
    p.missing = false;
    if (p.source == srcSample)
    {
        held[v] = readSound (juce::File::isAbsolutePath (p.path) ? juce::File (p.path) : juce::File(), 8.0);
        p.missing = held[v] == nullptr;       // plays the synth until the file is back
    }
    else if (p.source == srcAcoustic) held[v] = drumPads[v];      // the synth stands in until it has been worked out
    else if (p.source == srcDesign)
    {
        const int w = v == pk::Kick ? 0 : v == pk::Snare ? 1 : -1;
        if (w >= 0) { held[v] = new SampleData(); held[v]->audio = renderedDesign (w); held[v]->rate = kDesignRate; held[v]->name = designs[w].name; }
    }
    engine.setPad (v, held[v]);
}
void Processor::setSource (int v, int s)
{
    auto& p = pads[v];
    if (s == srcSample && p.path.isEmpty()) return;
    if (s == srcDesign && v != pk::Kick && v != pk::Snare) return;
    if (p.source != s)
    {
        p.kept[p.source] = padParams (v); p.has[p.source] = true;
        p.source = s;
        pk::VoiceParams def; def.level = 0.8f;       // samples and designs start untouched: neutral tone and punch, full length
        setPadParams (v, p.has[s] ? p.kept[s] : def);
    }
    if (s == srcAcoustic && drumPads[v] == nullptr) { if (! haveDrummer) { drummer = makeDrummer (familyFor (genre, styles()[(size_t) style].name), 4, bpm(), (juce::uint32) random.nextInt() | 1u); haveDrummer = true; } drummerChanged (false, true); }
    refreshPad (v);
    changedKit();
}
bool Processor::loadPad (int v, const juce::File& f, bool audition)
{
    if (v < 0 || v >= kPads || ! Library::isAudio (f)) return false;
    auto test = std::unique_ptr<juce::AudioFormatReader> (Library::formats().createReaderFor (f));
    if (test == nullptr) return false;
    auto& p = pads[v];
    p.path = f.getFullPathName(); p.name = f.getFileNameWithoutExtension();
    setSource (v, srcSample);
    if (audition && ! (engine.playStep >= 0)) engine.hit (v, 0.9f);
    return ! p.missing;
}

// how well a sound's folders and name suit the genre
int Processor::genreFit (const Sound& s) const
{
    static const char* const words[] = { "trap,drill,hip hop,hiphop,808", "boom bap,boombap,hip hop,hiphop,lofi,lo-fi,dusty,vinyl", "lofi,lo-fi,chill,dusty,vinyl,jazz", "house,disco,909", "techno,warehouse,industrial,909", "dnb,drum & bass,drum and bass,jungle,break", "reggaeton,dembow,dancehall,latin", "synthwave,retro,80s,linn",
        "soul,motown,funk,vintage", "break,dnb,big beat,hip hop", "acoustic,live,studio,natural", "funk,soul,disco", "rock,indie,garage,punk", "jazz,brush,lofi", "afro,amapiano,percussion", "garage,2-step,2step,ukg,house", "footwork,juke,jersey,808", "jump up,jumpup,jump-up,dnb,drum & bass,drum and bass", "neuro,techstep,dnb,drum & bass,drum and bass" };
    int n = 0;
    for (auto& w : juce::StringArray::fromTokens (words[juce::jlimit (0, 18, genre)], ",", "")) if (s.find.contains (w)) ++n;
    return n;
}
std::vector<int> Processor::candidates (const SoundSet& set, int pad) const
{
    std::vector<int> good, any;
    for (int i = 0; i < (int) set.s.size(); ++i)
    {
        const auto& s = set.s[(size_t) i];
        if (s.loop || ! typeSuitsPad (s.type, pad)) continue;
        any.push_back (i);
        if (genreFit (s) > 0) good.push_back (i);
    }
    return good.size() >= 3 ? good : any;
}
void Processor::shuffleFromLibrary (bool nearby)
{
    const auto set = library->sounds();
    mark();
    for (int v = 0; v < kPads; ++v)
    {
        if (pads[v].locked) continue;
        std::vector<int> c;
        const int cur = nearby && pads[v].source == srcSample ? set->find (pads[v].path) : -1;
        c = cur >= 0 ? Library::similar (*set, cur, 12, true) : candidates (*set, v);
        if (c.empty()) continue;
        walk[v] = {};
        loadPad (v, juce::File (set->s[(size_t) c[(size_t) random.nextInt ((int) c.size())]].path), false);
    }
    changedKit();
}
void Processor::stepPad (int v, int dir)
{
    const auto set = library->sounds();
    auto& w = walk[v];
    const auto cur = pads[v].source == srcSample ? pads[v].path : juce::String();
    if (w.paths.isEmpty() || w.paths[w.at] != cur)
    {
        // start a new walk: the sounds most like this one, or for a synth pad, ones that suit it
        w = {};
        const int at = cur.isNotEmpty() ? set->find (cur) : -1;
        w.paths.add (cur);
        if (at >= 0) for (int i : Library::similar (*set, at, 200, true)) w.paths.add (set->s[(size_t) i].path);
        else { auto c = candidates (*set, v); for (size_t i = c.size(); i > 1; --i) std::swap (c[i - 1], c[(size_t) random.nextInt ((int) i)]); for (int i : c) w.paths.add (set->s[(size_t) i].path); }
    }
    if (w.paths.size() < 2) return;
    mark();
    w.at = (w.at + dir + w.paths.size()) % w.paths.size();
    if (w.paths[w.at].isEmpty()) setSource (v, srcSynth); else loadPad (v, juce::File (w.paths[w.at]));
    if (engine.playStep < 0 && w.paths[w.at].isEmpty()) engine.hit (v, 0.9f);
}
juce::String Processor::canWalk (int v) const
{
    const auto& w = walk[v];
    const auto cur = pads[v].source == srcSample ? pads[v].path : juce::String();
    return w.paths.size() > 1 && w.paths[w.at] == cur && w.at > 0 ? juce::String (w.at) + "/" + juce::String (w.paths.size() - 1) : juce::String();
}
static double loopBeats (double seconds, double tempo) { const double b = seconds * tempo / 60.0; return b < 3 ? 2 : b < 6 ? 4 : b < 12 ? 8 : b < 24 ? 16 : 32; }

void Processor::refreshLoop()
{
    const juce::ScopedLock l (model);
    heldLoop = nullptr; loop.missing = false; peaksOfLoop.clear();
    loopBpm = bpm();
    if (loop.made)
    {
        const ReadSample read = [this] (const juce::String& path) -> Mono {
            auto it = layerCache.find (path); if (it != layerCache.end()) return it->second;
            Mono m; if (auto d = readSound (juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File(), 3.0))
            {
                const double k = d->rate / kMakeRate; const int n = (int) (d->audio.getNumSamples() / k) - 1; m.resize ((size_t) std::max (1, n));
                for (int i = 0; i < n; ++i) { const double p = i * k; const int j = (int) p; float q = 0; for (int c = 0; c < d->audio.getNumChannels(); ++c) { const float* x = d->audio.getReadPointer (c); q += (x[j] + (x[std::min (j + 1, d->audio.getNumSamples() - 1)] - x[j]) * (float) (p - j)) / (float) d->audio.getNumChannels(); } m[(size_t) i] = q; }
            }
            return layerCache[path] = m; };
        heldLoop = new SampleData(); heldLoop->audio = renderLoopSpec (spec, loopBpm, read, &strikes); heldLoop->rate = kMakeRate; heldLoop->name = spec.name; heldLoop->beats = loop.beats = spec.bars * 4; loop.name = spec.name;
    }
    else if (loop.path.isNotEmpty())
    {
        if (loopRaw == nullptr || loopRaw->path != loop.path) { loopRaw = readSound (juce::File::isAbsolutePath (loop.path) ? juce::File (loop.path) : juce::File(), 40.0); loopCuts = loopRaw != nullptr ? findHits (loopRaw->audio, loopRaw->rate, 0.6f) : std::vector<float>(); }
        loop.missing = loopRaw == nullptr;
        if (loopRaw != nullptr)
        {
            // hit by hit at the song's tempo, so its pitch stays put
            heldLoop = new SampleData(); heldLoop->rate = loopRaw->rate; heldLoop->name = loopRaw->name; heldLoop->path = loopRaw->path; heldLoop->beats = loop.beats;
            const int want = (int) std::round (loop.beats * 60.0 / loopBpm * loopRaw->rate), n = loopRaw->audio.getNumSamples();
            if (std::abs (want - n) < n / 500) heldLoop->audio.makeCopyOf (loopRaw->audio); else heldLoop->audio = stretchBySlices (loopRaw->audio, loopCuts, want);
        }
    }
    if (heldLoop != nullptr)
    {
        double e = 0; const auto& a = heldLoop->audio; const int n = a.getNumSamples();
        for (int c = 0; c < a.getNumChannels(); ++c) { const float q = a.getRMSLevel (c, 0, n); e += q * q / a.getNumChannels(); }
        heldLoop->gain = juce::jlimit (0.15f, 8.0f, 0.11f / (float) std::sqrt (std::max (1.0e-8, e)));
        const float top = std::max (1.0e-5f, a.getMagnitude (0, n)); for (int i = 0; i < 256; ++i) { const int p = (int) ((juce::int64) n * i / 256), q = (int) ((juce::int64) n * (i + 1) / 256); peaksOfLoop.push_back ((juce::uint8) juce::jlimit (0, 255, (int) (255 * a.getMagnitude (p, std::max (1, q - p)) / top))); }
    }
    engine.setLoop (heldLoop);
}
void Processor::newLoop()
{
    const int bars = spec.layers.empty() ? 2 : spec.bars; const float cx = spec.complexity;
    spec = makeLoop (style, bars, cx, (juce::uint32) random.nextInt() | 1u);
    loop.made = true; loop.path = {}; refreshLoop(); set ("loop_on", 1); changedKit();
}
void Processor::loopChanged() { loop.made = true; loop.path = {}; refreshLoop(); set ("loop_on", 1); changedKit(); }
void Processor::loadLoop (const juce::File& f)
{
    auto d = readSound (f, 40.0); if (d == nullptr) return;
    const auto set_ = library->sounds(); const int i = set_->find (f.getFullPathName()); const double t = i >= 0 && set_->s[(size_t) i].bpm > 0 ? set_->s[(size_t) i].bpm : bpm();
    loop.made = false; loop.path = f.getFullPathName(); loop.name = f.getFileNameWithoutExtension(); loop.beats = loopBeats (d->audio.getNumSamples() / d->rate, t);
    refreshLoop(); set ("loop_on", 1); changedKit();
}
juce::File Processor::saveLoop()
{
    if (heldLoop == nullptr) return {};
    atTempo(); auto dir = Library::musicDir().getChildFile ("Loops"); dir.createDirectory();
    auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName ((juce::String (pk::genreProfile (genre).name) + " " + loop.name).replace ("&", "and") + " loop " + juce::String (juce::roundToInt (loopBpm)) + "bpm"), ".wav", true);
    if (! adg::writeWav (f, heldLoop->audio, heldLoop->rate, loop.beats, loopBpm)) return {};
    library->rescan(); return f;
}

// ---- break ----------------------------------------------------------------------------------------------
void Processor::refreshBreak()
{
    const juce::ScopedLock l (model);
    heldBreak = nullptr; brk.missing = false;
    if (drummerOn() && drumTake != nullptr)
    {
        heldBreak = new SampleData(); heldBreak->audio.makeCopyOf (drumTake->audio); heldBreak->rate = drumTake->rate; brk.beats = drummer.bars * 4; brk.name = families()[(size_t) drummer.family].name;
    }
    else if (brk.builtin < 0)
    {
        auto d = readSound (juce::File::isAbsolutePath (brk.path) ? juce::File (brk.path) : juce::File(), 45.0);
        brk.missing = d == nullptr;
        if (d != nullptr) heldBreak = d;
    }
    if (heldBreak == nullptr)
    {
        // the built-in breaks: one bar, played by the drum synth. (Also stands in for a recording that has gone missing.)
        const double sr = 48000, step = 15.0 / 100.0 * sr; const int n = (int) (step * 16), i = std::max (0, brk.builtin); const float g = 0.7f;
        heldBreak = new SampleData(); heldBreak->audio.setSize (2, n); heldBreak->audio.clear(); heldBreak->rate = sr; heldBreak->straight = true;
        pk::DrumEngine e; e.prepare ((float) sr); pk::breakKit (brk.seed, e.params);
        for (int k = 0; k < n * 2; ++k)
        {
            if (k % (int) step == 0) { int v[4]; float vl[4]; const int s = (k / (int) step) % 16; int h = 0; if (i == 4) { static const int row[4] = { pk::Kick, pk::Snare, pk::ClosedHat, pk::OpenHat }; for (int q = 0; q < 4; ++q) if (brk.own[q][s] != '.') { v[h] = row[q]; vl[h++] = brk.own[q][s] == 'g' ? 0.3f : 1.0f; } } else h = pk::breakHits (i, s, v, vl); for (int q = 0; q < h; ++q) e.trigger (v[q], vl[q] * (s % 4 == 0 ? 1.0f : 0.85f)); }
            float a = 0, b = 0; e.renderDry (a, b); if (k >= n) { heldBreak->audio.setSample (0, k - n, a * g); heldBreak->audio.setSample (1, k - n, b * g); }
        }
        if (! brk.missing && brk.builtin >= 0) { brk.beats = 4; brk.name = i == 4 ? "My break" : pk::breakName (i); if (brk.cuts.empty()) brk.cuts = evenCuts (16); }
    }
    if (brk.cuts.empty()) brk.cuts = { 0.0f };
    std::sort (brk.cuts.begin(), brk.cuts.end()); brk.cuts[0] = 0;
    const int n = heldBreak->audio.getNumSamples(); const double steps = breakSteps();
    for (size_t i = 0; i < brk.cuts.size(); ++i) { Cut c; c.from = (int) (brk.cuts[i] * (float) n); c.to = i + 1 < brk.cuts.size() ? (int) (brk.cuts[i + 1] * (float) n) : n; c.to = std::max (c.to, c.from + 32); const double p = brk.cuts[i] * steps; c.shift = juce::jlimit (-0.49f, 0.49f, (float) (p - std::round (p))); heldBreak->cuts.push_back (c); }
    engine.setBreak (heldBreak);
}
void Processor::breakChanged() { refreshBreak(); changedKit(); }
void Processor::setBuiltinBreak (int i) { brk = {}; brk.builtin = i & 3; brk.seed = (juce::uint32) random.nextInt() | 1u; refreshBreak(); breakOriginal(); set ("break_on", 1); changedKit(); }
void Processor::setOwnBreak() { BreakState b; for (int r = 0; r < 4; ++r) std::copy (std::begin (brk.own[r]), std::end (brk.own[r]), b.own[r]); b.builtin = 4; b.seed = 1994; const bool was = brk.builtin == 4; brk = b; refreshBreak(); if (! was) breakOriginal(); set ("break_on", 1); changedKit(); }
void Processor::ownChanged() { if (brk.builtin != 4) { setOwnBreak(); return; } refreshBreak(); set ("break_on", 1); changedKit(); }
const std::vector<int>& Processor::sliceKinds()
{
    if (heldBreak == nullptr) { kinds.clear(); kindsOf = nullptr; return kinds; }
    if (kindsOf == heldBreak.get() && kinds.size() == heldBreak->cuts.size()) return kinds;
    kindsOf = heldBreak.get(); kinds.clear();
    if (brk.builtin >= 0 && brk.cuts.size() == 16)      // written as steps, so the steps say
    {
        for (int s = 0; s < 16; ++s)
        {
            bool k = false, sn = false, gh = false, h = false;
            if (brk.builtin == 4) { k = brk.own[0][s] != '.'; sn = brk.own[1][s] == 'x'; gh = brk.own[1][s] == 'g'; h = brk.own[2][s] != '.' || brk.own[3][s] != '.'; }
            else { int v[4]; float vl[4]; const int n = pk::breakHits (brk.builtin, s, v, vl); for (int i = 0; i < n; ++i) { k = k || v[i] == pk::Kick; if (v[i] == pk::Snare) (vl[i] > 0.5f ? sn : gh) = true; h = h || v[i] == pk::ClosedHat || v[i] == pk::OpenHat; } }
            kinds.push_back (sn ? 1 : k ? 0 : gh ? 1 : h ? 2 : 3);
        }
        return kinds;
    }
    // listen: how much of each slice is low, middle and high
    const auto& a = heldBreak->audio; const float* x = a.getReadPointer (0); const float sr = (float) heldBreak->rate, lp = 1 - std::exp (-juce::MathConstants<float>::twoPi * 260 / sr), hp = 1 - std::exp (-juce::MathConstants<float>::twoPi * 4000 / sr);
    std::vector<std::array<float, 3>> e; float mx = 1e-9f, mu = 1e-9f;
    for (auto& c : heldBreak->cuts) { float lo = 0, md = 0, hi = 0, y = 0, z = 0; const int n = std::min ({ c.to - c.from, a.getNumSamples() - c.from, (int) (0.09f * sr) }); for (int i = 0; i < n; ++i) { const float v = x[c.from + i]; y += lp * (v - y); z += hp * (v - z); lo += y * y; md += (z - y) * (z - y); hi += (v - z) * (v - z); } e.push_back ({ lo, md, hi }); mx = std::max (mx, lo + md + hi); mu = std::max (mu, md + hi); }
    for (auto& q : e) { const float t = q[0] + q[1] + q[2]; kinds.push_back (t < mx * 0.004f ? 3 : q[0] > t * 0.6f && t > mx * 0.12f ? 0 : q[1] + q[2] > mu * 0.22f && q[2] > t * 0.05f ? 1 : q[0] > t * 0.5f && t > mx * 0.06f ? 0 : 2); }
    return kinds;
}
void Processor::breakBars (int n)
{
    auto& P = engine.pattern; const int was = P.brkBars; n = juce::jlimit (1, kMaxBars, n);
    for (int b = was; b < n; ++b) for (int s = 0; s < kSteps; ++s) P.brk[b][s].set (P.brk[b % was][s]);
    P.brkBars = n; changedKit();
}
void Processor::breakCut (int bar, int which)
{
    if (heldBreak == nullptr) return;
    // which slice was recorded at each step of the break's own bar
    const int src = juce::jlimit (1, kMaxBars, (int) std::ceil (brk.beats / 4 - 0.01)), from = (bar % src) * kSteps; int at[kSteps]; std::fill (std::begin (at), std::end (at), (int) kHold); int before = 0;
    for (int i = 0; i < (int) brk.cuts.size(); ++i) { const int s = (i == 0 ? 0 : (int) std::round (brk.cuts[(size_t) i] * breakSteps())) - from; if (s <= 0) before = i; if (s >= 0 && s < kSteps && at[s] == kHold) at[s] = i; }
    if (at[0] == kHold) at[0] = before;
    for (int s = 0, last = -9; s < kSteps; ++s)
    {
        const int p = pk::cuts()[(size_t) which].s[s]; int to = kRest;
        if (p >= 0) { to = at[p]; if (to == kHold && p != last + 1) for (int q = p; q >= 0; --q) if (at[q] >= 0) { to = at[q]; break; } }      // a jump into the middle of a slice plays the slice
        engine.pattern.brk[bar][s].plain (to); last = p;
    }
    set ("break_on", 1); changedKit();
}
void Processor::breakMove (int bar, int m)
{
    const auto& K = sliceKinds(); const int n = (int) K.size(); if (n < 1) return; auto* T = engine.pattern.brk[bar];
    auto first = [&] (int want, int d) { for (int i = 0; i < n; ++i) if (K[(size_t) i] == want) return i; return std::min (d, n - 1); }; const int sn = first (1, 4), kk = first (0, 0);
    if (m == pk::Rush) { static const float v[] = { 0.6f, 0.75f, 0.88f, 1.0f }; for (int i = 0; i < 4; ++i) { auto& t = T[12 + i]; t.plain (sn); t.rep = i + 1; t.level = v[i]; t.pitch = (float) i; } }
    else if (m == pk::Drop) { static const float p[] = { 0, -3, -7, -12 }; for (int i = 0; i < 4; ++i) { T[12 + i].plain ((sn + (i & 1)) % n); T[12 + i].pitch = p[i]; } }
    else if (m == pk::Stretch) { T[12].plain (sn); T[12].stretch = 4.0f; for (int i = 13; i < 16; ++i) T[i].plain (kHold); }
    else if (m == pk::Rewind) { for (int i = 0; i < 4; ++i) { T[12 + i].plain ((sn + 3 - i) % n); T[12 + i].rev = true; } }
    else if (m == pk::Ghosts) { for (int i : { 3, 7, 9, 11, 15 }) if (const int q = T[i].slice; q < 0 || (q < n && K[(size_t) q] > 1)) { T[i].plain (sn); T[i].level = 0.28f; } }
    else if (m == pk::Gap) { T[14].plain (kRest); T[15].plain (kRest); if (random.nextBool()) T[13].plain (kRest); }
    else if (m == pk::Stutter) { for (int i = 0; i < 3; ++i) { T[i].plain (kk); T[i].level = 1.0f - 0.12f * (float) i; } T[3].plain (kHold); }
    set ("break_on", 1); changedKit();
}
void Processor::breakOriginal()
{
    auto& P = engine.pattern; const int bars = juce::jlimit (1, kMaxBars, (int) std::ceil (brk.beats / 4.0 - 0.01)); P.brkBars = bars;
    for (auto& b : P.brk) for (auto& s : b) s.plain (kHold);
    for (int i = 0; i < (int) brk.cuts.size(); ++i) { const int at = i == 0 ? 0 : (int) std::round (brk.cuts[(size_t) i] * breakSteps()); if (at >= bars * kSteps) break; auto& s = P.brk[at / kSteps][at % kSteps]; if (s.slice == kHold) s.plain (i); }
}
// rearranges what's there: swaps, repeats, rolls, reverses, pitch drops. More of each as amount goes up
void Processor::chop (float amount)
{
    auto& P = engine.pattern; const int n = P.brkBars * kSteps; std::vector<int> at; for (int i = 0; i < n; ++i) if (P.brk[i / kSteps][i % kSteps].slice >= 0) at.push_back (i);
    auto S = [&] (int i) -> Pattern::Slice& { return P.brk[i / kSteps][i % kSteps]; };
    for (size_t k = 1; k < at.size(); ++k)
    {
        if (random.nextFloat() > amount * 0.55f) continue;
        auto& s = S (at[k]); const float w = random.nextFloat();
        if (w < 0.34f) { std::vector<int> same; for (int q : at) if (q != at[k] && q % 4 == at[k] % 4) same.push_back (S (q).slice); if (! same.empty()) s.slice = same[(size_t) random.nextInt ((int) same.size())]; }
        else if (w < 0.55f) s.slice = S (at[k - 1]).slice.load();
        else if (w < 0.72f) s.rep = 2 + random.nextInt (3);
        else if (w < 0.84f) s.rev = ! s.rev;
        else if (w < 0.93f) s.pitch = (float) (random.nextBool() ? -3 - random.nextInt (5) : 2 + random.nextInt (4));
        else s.len = 0.35f + 0.3f * random.nextFloat();
    }
}
// 0 pads, 1 ghosts, 2 break, 3 perc loop
static const char* partId (int i) { static const char* id[] = { "pads_on", "ghost_on", "break_on", "loop_on" }; return id[i & 3]; }
bool Processor::partOn (int i) const { return get (partId (i)) > 0.5f; }
void Processor::setPart (int i, bool on) { set (partId (i), on ? 1.0f : 0.0f); }
// A fast break often looks like half its tempo. Counted that way its snares land on the off-beats of every half bar instead of on 2 and 4
static bool snaresSayDouble (const juce::AudioBuffer<float>& a, double rate, double bpm)
{
    const int H = 256, n = std::min (a.getNumSamples(), (int) (rate * 30)), nf = n / H; if (nf < 16) return false;
    std::vector<float> e ((size_t) nf), o ((size_t) nf); const float k = 1 - std::exp (-2 * juce::MathConstants<float>::pi * 900 / (float) rate); float y = 0;
    for (int f = 0; f < nf; ++f) { float m = 0; for (int i = f * H; i < (f + 1) * H; ++i) { float v = 0; for (int c = 0; c < a.getNumChannels(); ++c) v += a.getSample (c, i); y += k * (v - y); m += (v - y) * (v - y); } e[(size_t) f] = std::sqrt (m / H); }
    for (int f = 1; f < nf; ++f) o[(size_t) f] = std::max (0.0f, e[(size_t) f] - std::max (e[(size_t) f - 1], f > 1 ? e[(size_t) f - 2] : 0.0f) * 0.9f);
    double A[32] {}, C[32] {}; const double st = 60 / bpm / 8 * rate / H, w = std::max (1.0, st * 0.3);
    for (int i = 0; i * st < nf - 1; ++i) { float m = 0; for (int f = std::max (0, (int) std::round (i * st - w)); f <= i * st + w && f < nf; ++f) m = std::max (m, o[(size_t) f]); A[i % 32] += m; C[i % 32] += 1; }
    double mx = 1e-9; for (int i = 0; i < 32; ++i) { A[i] /= std::max (1.0, C[i]); mx = std::max (mx, A[i]); } for (auto& v : A) v /= mx;
    const double two = (A[8] + A[24]) / 2, off = std::min ((A[4] + A[20]) / 2, (A[12] + A[28]) / 2); return two < 0.7 && off >= 0.24 && off > two * 0.6;
}
bool Processor::addBreak (const juce::File& f)
{
    auto d = readSound (f, 45.0); if (d == nullptr) return false;
    brk = {}; brk.builtin = -1; brk.path = f.getFullPathName(); brk.name = f.getFileNameWithoutExtension();
    double t = 0; const auto lower = brk.name.toLowerCase(); for (auto& w : words (brk.name.toStdString())) { const int v = juce::String (w).getIntValue(); if (v >= 60 && v <= 200) t = v; }
    const double secs = d->audio.getNumSamples() / d->rate;
    if (t > 0 && std::abs (secs * t / 60.0 - loopBeats (secs, t)) > 0.35) t = 0;       // that number wasn't its tempo
    if (t > 0) brk.beats = loopBeats (secs, t);
    else { double best = 1e9; for (double b : { 2.0, 4.0, 8.0, 16.0, 32.0 }) { const double q = b * 60.0 / secs, far = std::abs (std::log2 (q / 110.0)); if (far < best) { best = far; brk.beats = b; } }
        const double q = brk.beats * 60.0 / secs; if (q >= 64 && q <= 92 && brk.beats >= 3.9 && brk.beats <= 16 && snaresSayDouble (d->audio, d->rate, q)) brk.beats *= 2; }
    brk.cuts = findHits (d->audio, d->rate, brk.sense);
    if (brk.cuts.size() < 4) brk.cuts = evenCuts ((int) std::min (32.0, brk.beats * 4));
    refreshBreak(); breakOriginal(); set ("break_on", 1); changedKit(); return true;
}
bool Processor::makeNewBreak()
{
    const auto& st = styles()[(size_t) style]; const int bars = 2; const double t = juce::jlimit (70.0, 176.0, (double) std::round ((st.bpmLo + st.bpmHi) * 0.5f));
    const double tempo = t > 150 && st.genre != 5 ? t / 2 + 20 : t; const auto seed = (juce::uint32) random.nextInt() | 1u; auto a = makeBreak (style, tempo, bars, seed);
    auto dir = Library::musicDir().getChildFile ("Breaks"); dir.createDirectory();
    const auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName ((juce::String (pk::genreProfile (genre).name) + " " + st.name).replace ("&", "and").replace ("/", "") + " break " + juce::String (juce::roundToInt (tempo)) + "bpm"), ".wav", true);
    if (! adg::writeWav (f, a, kMakeRate, bars * 4, tempo)) return false;
    library->rescan(); return addBreak (f);
}
void Processor::sliceBreak (int even)
{
    if (heldBreak == nullptr) return;
    brk.cuts = even > 0 ? evenCuts (even) : findHits (heldBreak->audio, heldBreak->rate, brk.sense); refreshBreak(); breakOriginal(); changedKit();
}
static juce::AudioBuffer<float> cutOut (const SampleData& d, const Cut& c)
{
    const int n = juce::jlimit (32, d.audio.getNumSamples() - c.from, c.to - c.from); juce::AudioBuffer<float> b (d.audio.getNumChannels(), n);
    for (int ch = 0; ch < b.getNumChannels(); ++ch) b.copyFrom (ch, 0, d.audio, ch, c.from, n);
    b.applyGainRamp (0, std::min (24, n), 0, 1); const int f = std::min (n / 4, (int) (0.004 * d.rate)); b.applyGainRamp (n - f, f, 1, 0); return b;
}
void Processor::playSlice (int i)
{
    if (heldBreak == nullptr || i < 0 || i >= (int) heldBreak->cuts.size()) return;
    SampleData::Ptr p = new SampleData(); p->audio = cutOut (*heldBreak, heldBreak->cuts[(size_t) i]); p->rate = heldBreak->rate; engine.playPreview (p);
}
// the break's best kick, snare, hats... each onto its pad
int Processor::slicesToPads()
{
    if (heldBreak == nullptr) return 0;
    auto dir = Library::musicDir().getChildFile ("Generated").getChildFile ("From breaks"); dir.createDirectory(); Ear ear; struct Best { int i = -1; float score = 0; } best[kPads]; const auto src = heldBreak;
    for (int i = 0; i < (int) src->cuts.size(); ++i)
    {
        auto b = cutOut (*src, src->cuts[(size_t) i]); juce::AudioBuffer<float> m (1, b.getNumSamples()); m.copyFrom (0, 0, b, 0, 0, b.getNumSamples()); const auto l = ear.listen (m.getReadPointer (0), m.getNumSamples(), src->rate, -1); if (! l.ok) continue;
        for (int v = 0; v < kPads; ++v) if (typeSuitsPad (l.type, v) && b.getMagnitude (0, b.getNumSamples()) > best[v].score) best[v] = { i, b.getMagnitude (0, b.getNumSamples()) };
    }
    int n = 0;
    for (int v = 0; v < kPads; ++v) if (best[v].i >= 0 && ! pads[v].locked)
    {
        auto b = cutOut (*src, src->cuts[(size_t) best[v].i]); b.applyGain (0.9f / std::max (1.0e-4f, best[v].score));
        const auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (brk.name + " " + pk::voiceName (v)), ".wav", true); if (writeWav (f, b, src->rate) && loadPad (v, f, false)) ++n;
    }
    library->rescan(); changedKit(); return n;
}
juce::File Processor::saveBreak()
{
    auto dir = Library::musicDir().getChildFile ("Breaks"); dir.createDirectory(); const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0; const int bars = engine.pattern.brkBars;
    const auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (brk.name.upToFirstOccurrenceOf (" break", false, true) + " chopped break " + juce::String (juce::roundToInt (bpm())) + "bpm"), ".wav", true);
    if (! adg::writeWav (f, renderLoop (sr, bpm(), 8), sr, bars * 4, bpm())) return {}; library->rescan(); return f;
}
void Processor::stepLoop (int dir)
{
    if (loop.made) { mark(); newLoop(); return; }
    const auto set = library->sounds();
    std::vector<std::pair<double, int>> c;
    const double b = bpm();
    for (int i = 0; i < (int) set->s.size(); ++i)
    {
        const auto& s = set->s[(size_t) i];
        static const juce::StringArray drum { "top", "shaker", "hat", "perc", "conga", "bongo", "tamb", "drum", "beat", "break", "groove", "ride", "clap", "snare" };
        bool ok = false; for (auto& w : drum) ok = ok || s.find.contains (w);
        if (! s.loop || ! ok) continue;
        double score = std::min (2, genreFit (s));
        if (s.bpm > 0) score += std::max (0.0, 1.0 - std::abs (s.bpm - b) / 40.0);
        c.push_back ({ -score, i });
    }
    if (c.empty()) { mark(); newLoop(); return; }      // no loops of your own: make one
    std::stable_sort (c.begin(), c.end());
    int at = -1;
    for (int i = 0; i < (int) c.size(); ++i) if (set->s[(size_t) c[(size_t) i].second].path == loop.path) at = i;
    at = at < 0 ? (dir > 0 ? 0 : (int) c.size() - 1) : (at + dir + (int) c.size()) % (int) c.size();
    mark();
    loadLoop (juce::File (set->s[(size_t) c[(size_t) at].second].path));
}
void Processor::preview (const juce::String& path) { if (auto d = readSound (juce::File (path), 8.0)) engine.playPreview (d); }

// ---- designers ------------------------------------------------------------------------------------------
juce::AudioBuffer<float> Processor::renderedDesign (int w) const
{
    if (studioOn[w] && studioHit[w].getNumSamples() > 0) return studioHit[w];
    const auto& d = designs[w];
    SampleData::Ptr c;
    if ((int) std::round (d.p[w == 0 ? (int) kClickType : (int) sSnapType]) == 4 && juce::File::isAbsolutePath (d.clickPath)) c = readSound (juce::File (d.clickPath), 1.0);
    return renderDesign (d, c != nullptr ? &c->audio : nullptr, c != nullptr ? c->rate : 48000.0);
}
void Processor::useDesign (int w) { setSource (designPad (w), srcDesign); }
void Processor::designChanged (int w, bool audition)
{
    const int v = designPad (w);
    if (studioOn[w] && studio[w] != nullptr) { studio[w]->setDesign (designs[w], audition); if (pads[v].source != srcDesign) useDesign (w); changedKit(); return; }
    if (pads[v].source != srcDesign) useDesign (w); else { refreshPad (v); changedKit(); }
    if (audition && engine.playStep < 0) engine.hit (v, 0.95f);
}
DrumStudio& Processor::openStudio (int w)
{
    if (studio[w] == nullptr) studio[w] = w == 0 ? makeKickStudio() : makeSnareStudio();
    if (! studioOn[w]) { studio[w]->begin (designs[w]); studioHit[w] = studio[w]->hit(); studioOn[w] = true; if (pads[designPad (w)].source == srcDesign) refreshPad (designPad (w)); }
    return *studio[w];
}
void Processor::pollStudio()
{
    for (int w = 0; w < 2; ++w)
    {
        if (! studioOn[w] || studio[w] == nullptr) continue; const int note = studio[w]->takeAsk(), v = designPad (w);
        if (studio[w]->changed()) { studioHit[w] = studio[w]->hit(); designs[w] = studio[w]->design(); designs[w].name = studio[w]->name(); if (pads[v].source != srcDesign) useDesign (w); else refreshPad (v); changedKit(); }
        if (note < 0 || engine.playStep >= 0) continue; if (studio[w]->isHome (note) && pads[v].source == srcDesign) engine.hit (v, 0.95f); else { SampleData::Ptr s = new SampleData(); s->rate = kDesignRate; s->audio = studio[w]->hit (note); engine.playPreview (s); }
    }
}
bool Processor::matchPad (int w)
{
    const auto& p = pads[designPad (w)];
    if (p.path.isEmpty()) return false;
    auto d = readSound (juce::File (p.path), 3.0);
    if (d == nullptr) return false;
    mark();
    designs[w] = matchDesign (designs[w], d->audio, d->rate);
    designChanged (w, true);
    return true;
}
juce::File Processor::saveDesign (int w)
{
    auto dir = Library::musicDir().getChildFile ("Designed");
    dir.createDirectory();
    auto base = designs[w].name.isEmpty() ? juce::String ("My") : designs[w].name;
    auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (base + (w == 0 ? " kick" : " snare")), ".wav", false);
    if (! writeWav (f, renderedDesign (w), kDesignRate)) return {};
    library->rescan();
    return f;
}

// ---- acoustic drummer -----------------------------------------------------------------------------------
Processor::DrumResult Processor::Worker::work (const DrumSpec& d, bool take, bool pads, HitCache& cache, const std::function<bool()>& stop)
{
    DrumResult r;
    if (take) { r.take = play (d, cache, stop); r.hasTake = r.take.audio.getNumSamples() > 0; }
    for (int v = 0; pads && v < kPads; ++v)
    {
        // four strengths, three takes of each; cymbals two and two
        const int piece = padPiece (v); const bool cym = piece == pcRide; const int levels = cym ? 2 : 4, takes = cym ? 2 : 3; SampleData::Ptr all = new SampleData(); all->takes = takes; all->rate = kMakeRate; all->name = padPieceName (v);
        for (int l = 0; l < levels; ++l) for (int t = 0; t < takes; ++t) { if (stop && stop()) return r; SampleData::Ptr s = new SampleData(); s->rate = kMakeRate; s->audio = padHit (d, cache, piece == pcSnare && l == levels - 1 && d.p[dSRim] > 0.3f ? pcRimshot : piece == pcRimshot && l < levels - 1 ? pcSnare : piece, ((float) l + 0.75f) / (float) levels, t); s->audio.applyGain (std::sqrt (((float) l + 0.75f) / ((float) levels - 0.25f))); all->alts.push_back (s); }
        all->audio.makeCopyOf (all->alts.back()->audio); r.pad[v] = all;
    }
    r.hasPads = pads; return r;
}
void Processor::Worker::ask (const DrumSpec& d, bool take, bool pads)
{
    { const juce::ScopedLock l (lock); spec = d; wantTake = wantTake || take; wantPads = wantPads || pads; busy = true; }
    if (! isThreadRunning()) startThread (juce::Thread::Priority::normal); else notify();
}
bool Processor::Worker::collect (DrumResult& r) { const juce::ScopedLock l (lock); if (! ready) return false; ready = false; r = std::move (done); done = {}; return true; }
Processor::DrumResult Processor::Worker::now (const DrumSpec& d, bool take, bool pads) { { const juce::ScopedLock l (lock); wantTake = wantPads = ready = false; done = {}; ++round; } const juce::ScopedLock c (cacheLock); return work (d, take, pads, cache, {}); }
void Processor::Worker::run()
{
    while (! threadShouldExit())
    {
        DrumSpec d; bool take, pads; int mine; { const juce::ScopedLock l (lock); d = spec; mine = round; take = wantTake; pads = wantPads; wantTake = wantPads = false; }
        if (! take && ! pads) { busy = false; wait (-1); continue; }
        busy = true; DrumResult r; { const juce::ScopedLock c (cacheLock); if (take) r = work (d, true, false, cache, [this] { return stop.load(); }); }
        auto post = [&] (DrumResult& q) { const juce::ScopedLock l (lock); if (mine != round) return; if (q.hasTake) { done.take = std::move (q.take); done.hasTake = true; ready = true; } if (q.hasPads) { for (int v = 0; v < kPads; ++v) done.pad[v] = q.pad[v]; done.hasPads = true; ready = true; } };
        post (r); if (! pads || threadShouldExit()) continue;
        // pads take longer; a newer request starts them over
        { const juce::ScopedLock c (cacheLock); r = work (d, false, true, cache, [this, mine] { const juce::ScopedLock l (lock); return stop.load() || wantTake || wantPads || mine != round; }); }
        if (r.hasPads) post (r); else { const juce::ScopedLock l (lock); if (mine == round) wantPads = true; }
    }
}
void Processor::takeResult (DrumResult& r)
{
    if (r.hasPads) { for (int v = 0; v < kPads; ++v) { drumPads[v] = r.pad[v]; if (pads[v].source == srcAcoustic) refreshPad (v); } }
    if (r.hasTake)
    {
        drumTake = new SampleData(); drumTake->audio = std::move (r.take.audio); drumTake->rate = kMakeRate;
        if (drummerOn())
        {
            // sound changes leave your slicing alone; a different performance starts it afresh
            bool same = takeCuts.size() == r.take.cuts.size(); for (size_t i = 0; same && i < takeCuts.size(); ++i) same = std::abs (takeCuts[i] - r.take.cuts[i]) < 0.012f;
            if (! keepCuts && (! same || brk.cuts.empty())) { brk.cuts = r.take.cuts; refreshBreak(); breakOriginal(); } else refreshBreak();
        }
        takeCuts = r.take.cuts;
    }
    changedKit();
}
void Processor::drummerChanged (bool parts, bool sound) { haveDrummer = true; worker.ask (drummer, parts && drummerOn(), sound && acousticPads()); }
void Processor::drummerNow() { auto r = worker.now (drummer, drummerOn(), acousticPads()); takeResult (r); }
static void goDrummer (BreakState& b, const DrumSpec& d) { if (b.builtin != -2) { b = {}; b.builtin = -2; b.beats = d.bars * 4; b.name = families()[(size_t) d.family].name; } }
void Processor::newTake (int family)
{
    const bool first = ! haveDrummer; const int bars = first ? 4 : drummer.bars; const auto seed = (juce::uint32) random.nextInt() | 1u; family = family >= 0 ? family : first ? familyFor (genre, styles()[(size_t) style].name) : drummer.family;
    const DrumSpec was = drummer; drummer.groove = {};
    if (first || family != drummer.family) { drummer = makeDrummer (family, bars, bpm(), seed); if (! first && was.keep) { drummer.keep = was.keep; for (int p = 0; p < 4; ++p) if ((was.keep >> p) & 1) takePart (drummer, was, p); } }
    else { drummer.seed = seed; drummer.bpm = bpm(); compose (drummer); }       // another take on the same kit, with your settings
    haveDrummer = true; takeCuts.clear(); goDrummer (brk, drummer); brk.cuts.clear(); set ("break_on", 1); drummerChanged(); refreshBreak(); changedKit();
}
// what you've chosen to keep stays; the rest becomes the new groove
void Processor::useGroove (const DrumSpec& q)
{
    const DrumSpec was = drummer; const bool had = haveDrummer; drummer = q; drummer.bpm = bpm(); drummer.keep = had ? was.keep : 0; if (had) for (int p = 0; p < 4; ++p) if ((was.keep >> p) & 1) takePart (drummer, was, p);
    haveDrummer = true; takeCuts.clear(); brk.builtin = 0; goDrummer (brk, drummer); brk.cuts.clear(); set ("break_on", 1); drummerChanged(); refreshBreak(); changedKit();
}
juce::Array<Processor::MyGroove> Processor::myGrooves() const { juce::Array<MyGroove> o; auto f = grooveDir().findChildFiles (juce::File::findFiles, false, "*.groove"); f.sort(); for (auto& x : f) o.add ({ x.getFileNameWithoutExtension(), x }); return o; }
juce::File Processor::saveGroove (const juce::String& name) { const auto n = juce::File::createLegalFileName (name.trim()); if (n.isEmpty() || ! haveDrummer) return {}; grooveDir().createDirectory(); drummer.groove = name.trim(); auto f = grooveDir().getChildFile (n + ".groove"); auto x = drummer.toTree().createXml(); return x != nullptr && x->writeTo (f) ? f : juce::File(); }
bool Processor::loadGroove (const juce::File& f) { auto x = juce::parseXML (f); if (x == nullptr) return false; auto t = juce::ValueTree::fromXml (*x); if (! t.hasType ("DRUMMER")) return false; auto d = DrumSpec::fromTree (t); d.groove = f.getFileNameWithoutExtension(); d.keep = 0; useGroove (d); return true; }
void Processor::retake() { compose (drummer); goDrummer (brk, drummer); set ("break_on", 1); drummerChanged (true, false); }
void Processor::kitToPads() { if (! haveDrummer) { drummer = makeDrummer (familyFor (genre, styles()[(size_t) style].name), 4, bpm(), (juce::uint32) random.nextInt() | 1u); haveDrummer = true; } for (int v = 0; v < kPads; ++v) if (! pads[v].locked) setSource (v, srcAcoustic); drummerChanged (false, true); changedKit(); }
juce::File Processor::drummerMidi() const
{
    juce::MidiMessageSequence q; const int ppqn = 960; const double beat = 60.0 / drummer.p[dRTempo] * kMakeRate, len = drummer.bars * 4.0;
    for (auto& s : strokes (drummer)) { const double at = std::max (0.0, s.at / beat); const int n = s.piece == pcBell ? 53 : s.piece == pcRimshot ? 40 : laneNote (s.lane); if (at >= len) continue; q.addEvent (juce::MidiMessage::noteOn (10, n, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (s.vel * 127))).withTimeStamp (at * ppqn)); q.addEvent (juce::MidiMessage::noteOff (10, n).withTimeStamp ((at + 0.1) * ppqn)); }
    q.sort(); q.updateMatchedPairs(); juce::MidiMessageSequence head; head.addEvent (juce::MidiMessage::textMetaEvent (3, "PocketKit drummer")); head.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4)); head.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (60.0e6 / bpm()))); auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp (len * ppqn); q.addEvent (end);
    juce::MidiFile m; m.setTicksPerQuarterNote (ppqn); m.addTrack (head); m.addTrack (q); auto f = tempDir().getChildFile (juce::File::createLegalFileName ("PocketKit " + juce::String (families()[(size_t) drummer.family].name)) + ".mid"); f.deleteFile(); juce::FileOutputStream o (f); if (o.openedOk()) m.writeTo (o); return f;
}
void Processor::jungleEdit()
{
    if (heldBreak == nullptr || heldBreak->cuts.size() < 4) return;
    auto& P = engine.pattern; const int src = juce::jlimit (1, kMaxBars, (int) std::ceil (brk.beats / 4 - 0.01)); std::vector<int> K, S, small; Ear ear; std::vector<int> at (64, kHold); auto R = [&] (int n) { return random.nextInt (std::max (1, n)); }; auto chance = [&] (float x) { return random.nextFloat() < x; };
    // listen to each slice: which are the kicks, which the snares
    float loud = 0; std::vector<float> top; for (auto& c : heldBreak->cuts) { top.push_back (heldBreak->audio.getMagnitude (c.from, std::max (1, std::min (c.to, heldBreak->audio.getNumSamples()) - c.from))); loud = std::max (loud, top.back()); }
    for (int i = 0; i < (int) heldBreak->cuts.size(); ++i)
    {
        const int s = i == 0 ? 0 : (int) std::round (brk.cuts[(size_t) i] * breakSteps()); if (s < 64 && at[(size_t) s] == kHold) at[(size_t) s] = i;
        auto b = cutOut (*heldBreak, heldBreak->cuts[(size_t) i]); juce::AudioBuffer<float> m (1, b.getNumSamples()); m.copyFrom (0, 0, b, 0, 0, b.getNumSamples()); const auto l = ear.listen (m.getReadPointer (0), m.getNumSamples(), heldBreak->rate, -1); const bool strong = top[(size_t) i] > loud * 0.5f;
        if (strong && (l.type == tKick || (l.type == tTom && s % 4 != 0) || s % 16 == 0)) K.push_back (i); else if (strong && (l.type == tSnare || l.type == tClap || s % 8 == 4)) S.push_back (i); else small.push_back (i);
    }
    if (K.empty()) K.push_back (0); if (S.empty()) S.push_back ((int) heldBreak->cuts.size() / 4); if (small.empty()) small = S; P.brkBars = kMaxBars;
    auto st = [&] (int bar, int s) -> Pattern::Slice& { return P.brk[bar][s]; }; auto pick = [&] (const std::vector<int>& v) { return v[(size_t) R ((int) v.size())]; };
    for (int bar = 0; bar < kMaxBars; ++bar)
    {
        const int from = bar % src; for (int s = 0; s < 16; ++s) st (bar, s).plain (at[(size_t) (from * 16 + s)]); if (st (bar, 0).slice < 0) st (bar, 0).plain (pick (K));
        if (bar == 0 && chance (0.6f)) continue;       // say it straight once, so the edits have something to break
        const int edits = bar == 3 ? 4 : 2 + R (2);
        for (int e = 0; e < edits; ++e) switch (R (9))
        {
            case 0: { const int half = R (2) * 8, b2 = R (src), h2 = R (2) * 8; for (int s = 0; s < 8; ++s) st (bar, half + s).plain (at[(size_t) (b2 * 16 + h2 + s)]); if (half == 0 && st (bar, 0).slice < 0) st (bar, 0).plain (pick (K)); break; }
            case 1: { const int s = chance (0.5f) ? 10 : chance (0.5f) ? 2 : 11; st (bar, s).plain (pick (K)); if (chance (0.4f)) st (bar, s - 1).plain (pick (K)); break; }
            case 2: { const int s = 12; st (bar, s).plain (chance (0.5f) ? pick (small) : pick (K)); st (bar, 14).plain (pick (S)); if (chance (0.4f)) st (bar, 11).plain (pick (S)); break; }                  // the backbeat arrives late
            case 3: { const int s = chance (0.5f) ? 3 : 11; auto& q = st (bar, s); q.plain (pick (S)); q.rev = true; q.level = 0.8f; break; }                                                         // sucked in to the snare
            case 4: { for (int s = 4; s < 16; ++s) if (std::find (S.begin(), S.end(), st (bar, s).slice.load()) != S.end() && chance (0.6f)) { static const float up[5] = { -5, -3, 2, 4, 7 }; st (bar, s).pitch = up[R (5)]; break; } break; }
            case 5: { const int s = 4 + 2 * R (5); auto& q = st (bar, s); q.plain (pick (S)); q.stretch = (float) (2 + R (3)); if (chance (0.5f)) q.slide = -(float) (3 + R (7)); for (int k = 1; k < 2 + R (3) && s + k < 16; ++k) st (bar, s + k).plain (kHold); break; }      // ground out like a sampler
            case 6: { const int s = 7 + 2 * R (5); auto& q = st (bar, std::min (15, s)); q.plain (chance (0.5f) ? pick (S) : pick (small)); q.rep = 2 + R (2); q.level = 0.8f; break; }
            case 7: { const int a = 4 * R (4), b2 = 4 * R (4); int t[4]; for (int s = 0; s < 4; ++s) t[s] = st (bar, a + s).slice; for (int s = 0; s < 4; ++s) { st (bar, a + s).plain (st (bar, b2 + s).slice); st (bar, b2 + s).plain (t[s]); } if (st (bar, 0).slice < 0) st (bar, 0).plain (pick (K)); break; }
            default: { const int s = 5 + R (9); if (st (bar, s).slice >= 0) st (bar, s).slide = (float) (chance (0.5f) ? -4 - R (6) : 3 + R (5)); break; }
        }
        if (bar == 3)
        {
            // the rush back to the top
            const int kind = R (4), len = 4 + 2 * R (3), a = 16 - len, sn = pick (S);
            if (kind == 0) for (int k = 0; k < len; ++k) { auto& q = st (3, a + k); q.plain (sn); static const int rp[8] = { 1, 1, 2, 2, 3, 3, 4, 6 }; q.rep = rp[std::min (7, k * 8 / len)]; q.level = 0.65f + 0.4f * (float) k / (float) len; q.pitch = (float) k * 0.7f; }
            else if (kind == 1) for (int k = 0; k < len; ++k) { auto& q = st (3, a + k); q.plain (k % 3 == 0 ? pick (K) : k % 3 == 1 ? sn : pick (small)); }
            else if (kind == 2) { auto& q = st (3, a); q.plain (sn); q.stretch = 4; q.slide = -9; for (int k = 1; k < len; ++k) st (3, a + k).plain (kHold); }
            else { for (int k = 0; k < len - 2; ++k) st (3, a + k).plain (k & 1 ? pick (K) : sn); st (3, 14).plain (kRest); st (3, 15).plain (kRest); }
        }
    }
}

// ---- faces ----------------------------------------------------------------------------------------------
void Processor::pull (int bar)
{
    bar = juce::jlimit (0, engine.pattern.bars - 1, bar); faces.genre = genre; faces.swing = get ("swing");
    for (int v = 0; v < kPads; ++v) { faces.lock[v] = pads[v].locked; for (int s = 0; s < kSteps; ++s) faces.row[v][(size_t) s] = engine.pattern.steps[bar][v][s] > 0; pulled[(size_t) v] = faces.row[v]; }
}
void Processor::push (int bar)
{
    auto& P = engine.pattern; const int bars = P.bars; bar = juce::jlimit (0, bars - 1, bar); static const float quiet[kPads] = { 1.0f, 1.0f, 1.0f, 0.75f, 0.75f, 0.8f, 0.7f, 0.7f };
    for (int v = 0; v < kPads; ++v)
    {
        if (faces.row[v] == pulled[(size_t) v]) continue;
        for (int b = allBars ? 0 : bar; b < (allBars ? bars : bar + 1); ++b) for (int s = 0; s < kSteps; ++s)
        {
            auto& x = P.steps[b][v][s]; const bool on = faces.row[v][(size_t) s];
            if (! on) { x = 0.0f; P.rolls[b][v][s] = 0; P.tune[b][v][s] = 0.0f; } else if (x <= 0) { x = s % 4 == 0 ? 1.0f : quiet[v]; P.rolls[b][v][s] = 0; P.tune[b][v][s] = 0.0f; }
        }
        pulled[(size_t) v] = faces.row[v];
    }
    if (std::abs (faces.swing - get ("swing")) > 0.002f) set ("swing", juce::jlimit (0.0f, 0.5f, faces.swing));
    changedKit();
}
void Processor::inspire (int bar)
{
    mark(); pk::Rng r ((juce::uint64) random.nextInt64());
    if (face == pk::JungleFace)
    {
        auto& P = engine.pattern; const int bars = P.brkBars;
        for (int b = 0; b < bars; ++b)
        {
            const bool straight = b == 0 && r.next01() < 0.5f; static const int calm[] = { 0, 1, 6 }; breakCut (b, straight ? calm[r.below (3)] : 1 + r.below (7));
            if (! straight) for (int s = 1; s < 16; ++s) if (s % 8 != 4 && P.brk[b][s].slice >= 0 && r.next01() < 0.08f) P.brk[b][s].rep = 2 + r.below (3);
            if (r.next01() < 0.4f) breakMove (b, pk::Ghosts);
        }
        static const int last[] = { pk::Rush, pk::Drop, pk::Stretch, pk::Rewind, pk::Gap, pk::Rush, pk::Stretch }; breakMove (bars - 1, last[r.below (7)]); return;
    }
    pull (bar); if (face == pk::GenreMap) hasFill = false; pk::inspire (faces, face, r); push (bar);
}

// ---- finding and growing sounds -------------------------------------------------------------------------
juce::String Processor::findFromLibrary()
{
    if (library->folders().isEmpty())
    {
        const auto c = Library::crateFolders(); if (c.isEmpty()) return "Add a folder of sounds first: Folders, above the map";
        library->addFolders (c); return "Reading the " + juce::String (c.size()) + " folders Crate knows. Press again when it's done";
    }
    if (library->busy() && library->sounds()->s.size() < 60) return "Still reading your folders. Press again in a moment";
    // your own sounds first; PocketKit's only fill rows nothing of yours suits
    const auto all = library->sounds(); auto mine = std::make_shared<SoundSet>(); for (auto& s : all->s) if (! s.factory) mine->s.push_back (s);
    mark(); int n = 0, had = 0;
    for (int v = 0; v < kPads; ++v)
    {
        if (pads[v].locked) continue; ++had;
        auto c = candidates (*mine, v); const auto& from = c.empty() ? *all : *mine; if (c.empty()) c = candidates (*all, v); if (c.empty()) continue;
        // not the one it already plays
        int k = 0, i = 0; do i = c[(size_t) random.nextInt ((int) c.size())]; while (from.s[(size_t) i].path == pads[v].path && ++k < 8);
        walk[v] = {}; if (loadPad (v, juce::File (from.s[(size_t) i].path), false)) ++n;
    }
    changedKit();
    return n == 0 ? (had == 0 ? "Every pad is locked" : "No drum sounds in your library fit yet") : juce::String (n) + " new sounds from your library, picked for " + pk::genreProfile (genre).name + ". Press again for others";
}
pk::Gene Processor::geneOf (int v)
{
    pk::Gene g; g.voice = v;
    if (pads[v].source == srcSynth || held[v] == nullptr) { g.synth = padParams (v); return g; }
    const auto& a = held[v]->audio; std::vector<float> m ((size_t) std::min (a.getNumSamples(), (int) (3.0 * held[v]->rate)));
    for (size_t i = 0; i < m.size(); ++i) { for (int c = 0; c < a.getNumChannels(); ++c) m[i] += a.getSample (c, (int) i) / (float) a.getNumChannels(); }
    g.sampled = true; g.model = pk::analyseDrum (m, (float) held[v]->rate); return g;
}
void Processor::useGrown (int v, const pk::Gene& g, const std::vector<float>& x, double rate)
{
    if (! g.sampled) { auto q = g.synth; const auto was = padParams (v); q.level = was.level; q.pan = was.pan; setSource (v, srcSynth); setPadParams (v, q); changedKit(); return; }
    auto dir = Library::musicDir().getChildFile ("Grown"); dir.createDirectory();
    juce::AudioBuffer<float> b (1, (int) x.size()); b.copyFrom (0, 0, x.data(), (int) x.size());
    const auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (juce::String (pk::voiceName (v)) + " grown"), ".wav", true);
    if (! writeWav (f, b, rate)) return;
    const auto was = padParams (v); const bool sampled = pads[v].source == srcSample; loadPad (v, f, false); if (sampled) setPadParams (v, was); library->rescan(); changedKit();
}
int Processor::growKit (float amount)
{
    mark(); pk::GrowRandom r ((uint32_t) random.nextInt()); int n = 0; const double rate = 44100;
    for (int v = 0; v < kPads; ++v) if (! pads[v].locked) { const auto k = pk::mutateGene (geneOf (v), amount, r, {}); useGrown (v, k, k.sampled ? pk::renderGene (k, (float) rate) : std::vector<float>(), rate); ++n; }
    return n;
}

// ---- state ----------------------------------------------------------------------------------------------
static juce::String paramText (const pk::VoiceParams& p) { juce::StringArray a; for (float x : { p.level, p.tune, p.decay, p.tone, p.punch, p.grit, p.pan }) a.add (juce::String (x, 5)); return a.joinIntoString (","); }
static pk::VoiceParams textParam (const juce::String& s)
{
    const auto a = juce::StringArray::fromTokens (s, ",", "");
    pk::VoiceParams p;
    if (a.size() >= 7) { p.level = a[0].getFloatValue(); p.tune = a[1].getFloatValue(); p.decay = a[2].getFloatValue(); p.tone = a[3].getFloatValue(); p.punch = a[4].getFloatValue(); p.grit = a[5].getFloatValue(); p.pan = a[6].getFloatValue(); }
    return p;
}
juce::ValueTree Processor::toTree (bool whole) const
{
    juce::ValueTree t ("POCKETKIT");
    t.setProperty ("version", 3, nullptr); t.setProperty ("style", style, nullptr);
    t.setProperty ("genre", genre, nullptr); t.setProperty ("genreBpm", genreBpm, nullptr); t.setProperty ("logicNotes", logicNotes.load(), nullptr);
    t.setProperty ("selected", selected, nullptr);
    t.setProperty ("w", windowSize.x, nullptr); t.setProperty ("h", windowSize.y, nullptr);
    t.appendChild (const_cast<juce::AudioProcessorValueTreeState&> (apvts).copyState(), nullptr);
    for (int v = 0; v < kPads; ++v)
    {
        juce::ValueTree p ("PAD");
        const auto& s = pads[v];
        p.setProperty ("source", s.source, nullptr); p.setProperty ("path", s.path, nullptr); p.setProperty ("name", s.name, nullptr); p.setProperty ("locked", s.locked, nullptr);
        for (int k = 0; k < kNumSources; ++k) if (s.has[k]) p.setProperty ("kept" + juce::String (k), paramText (s.kept[k]), nullptr);
        t.appendChild (p, nullptr);
    }
    juce::ValueTree b ("BEAT");
    const auto& P = engine.pattern;
    b.setProperty ("bars", P.bars.load(), nullptr);
    for (int i = 0; i < kMaxBars; ++i)
        for (int v = 0; v < kPads; ++v)
        {
            juce::String row; for (int s = 0; s < kSteps; ++s) row << juce::String (juce::roundToInt (P.steps[i][v][s].load() * 10000)) << (s < 15 ? "," : "");
            b.setProperty ("b" + juce::String (i) + "v" + juce::String (v), row, nullptr);
        }
    for (int i = 0; i < kMaxBars; ++i) for (int v = 0; v < kPads; ++v)
    {
        juce::String row; bool any = false; for (int s = 0; s < kSteps; ++s) { const int q = P.rolls[i][v][s]; any = any || q > 1; row << q << (s < 15 ? "," : ""); }
        if (any) b.setProperty ("r" + juce::String (i) + "v" + juce::String (v), row, nullptr);
        row = {}; any = false; for (int s = 0; s < kSteps; ++s) { const float q = P.tune[i][v][s]; any = any || std::abs (q) > 0.01f; row << juce::roundToInt (q * 100) << (s < 15 ? "," : ""); } if (any) b.setProperty ("t" + juce::String (i) + "v" + juce::String (v), row, nullptr);
    }
    { juce::String row; for (int v = 0; v < kPads; ++v) row << juce::String (P.nudge[v].load(), 2) << (v < 7 ? "," : ""); b.setProperty ("nudge", row, nullptr); }
    for (int i = 0; i < kMaxBars; ++i) { juce::String row, who; bool any = false; for (int s = 0; s < kSteps; ++s) { const float q = P.ghost[i][s]; any = any || q > 0; row << juce::roundToInt (q * 10000) << (s < 15 ? "," : ""); who << P.ghostPad[i][s].load() << (s < 15 ? "," : ""); } if (any) { b.setProperty ("ghost" + juce::String (i), row, nullptr); b.setProperty ("ghostOn" + juce::String (i), who, nullptr); } }
    b.setProperty ("ghostDrum", ghostDrum, nullptr); b.setProperty ("ghostAmount", ghostAmount, nullptr);
    juce::ValueTree bk ("BREAK");
    bk.setProperty ("builtin", brk.builtin, nullptr); bk.setProperty ("seed", (juce::int64) brk.seed, nullptr); bk.setProperty ("path", brk.path, nullptr); bk.setProperty ("name", brk.name, nullptr); bk.setProperty ("beats", brk.beats, nullptr); bk.setProperty ("sense", brk.sense, nullptr); bk.setProperty ("bars", P.brkBars.load(), nullptr);
    { juce::StringArray a; for (float x : brk.cuts) a.add (juce::String (x, 6)); bk.setProperty ("cuts", a.joinIntoString (","), nullptr); }
    for (int i = 0; i < kMaxBars; ++i) { juce::StringArray a; for (auto& s : P.brk[i]) a.add (juce::String (s.slice.load()) + "," + juce::String (s.rep.load()) + "," + juce::String (s.level.load(), 3) + "," + juce::String (s.pitch.load(), 2) + "," + juce::String (s.pan.load(), 3) + "," + juce::String (s.len.load(), 3) + "," + (s.rev ? "1" : "0") + "," + juce::String (s.stretch.load(), 2) + "," + juce::String (s.slide.load(), 1)); bk.setProperty ("s" + juce::String (i), a.joinIntoString (";"), nullptr); }
    if (brk.builtin == 4) for (int r = 0; r < 4; ++r) bk.setProperty ("own" + juce::String (r), juce::String (brk.own[r]), nullptr);
    t.appendChild (bk, nullptr);
    { juce::ValueTree f ("FACES"); f.setProperty ("face", face, nullptr); f.setProperty ("allBars", allBars, nullptr); f.setProperty ("mapX", faces.mapX, nullptr); f.setProperty ("mapY", faces.mapY, nullptr); f.setProperty ("busy", faces.busy, nullptr); f.setProperty ("take", faces.take, nullptr); f.setProperty ("word", juce::String::fromUTF8 (faces.word.c_str()), nullptr);
      juce::String s; for (auto& o : faces.bo) s << o.s << "," << o.h << "," << juce::String (o.b, 3) << ";"; f.setProperty ("balls", s, nullptr); t.appendChild (f, nullptr); }
    b.setProperty ("fill", hasFill, nullptr); b.setProperty ("fillType", fillType, nullptr); b.setProperty ("fillLen", fillLen, nullptr); b.setProperty ("fillSeed", (juce::int64) fillSeed, nullptr);
    if (hasFill) for (int v = 0; v < kPads; ++v) { juce::String row; for (int s = 0; s < kSteps; ++s) row << juce::String (juce::roundToInt (fillBackup[v][s] * 10000)) << (s < 15 ? "," : ""); b.setProperty ("under" + juce::String (v), row, nullptr); juce::String rr, tt; for (int s = 0; s < kSteps; ++s) { rr << fillRolls[v][s] << (s < 15 ? "," : ""); tt << juce::roundToInt (fillTune[v][s] * 100) << (s < 15 ? "," : ""); } b.setProperty ("underR" + juce::String (v), rr, nullptr); b.setProperty ("underT" + juce::String (v), tt, nullptr); }
    if (hasFill) { juce::String g, w; for (int s = 0; s < kSteps; ++s) { g << juce::roundToInt (fillGhosts[s] * 10000) << (s < 15 ? "," : ""); w << fillGhostPad[s] << (s < 15 ? "," : ""); } b.setProperty ("underG", g, nullptr); b.setProperty ("underW", w, nullptr); }
    t.appendChild (b, nullptr);
    juce::ValueTree lp ("LOOP");
    lp.setProperty ("path", loop.path, nullptr); lp.setProperty ("name", loop.name, nullptr); lp.setProperty ("beats", loop.beats, nullptr); lp.setProperty ("made", loop.made, nullptr);
    t.appendChild (lp, nullptr);
    if (loop.made) t.appendChild (spec.toTree(), nullptr);
    if (haveDrummer) t.appendChild (drummer.toTree(), nullptr);
    t.appendChild (designs[0].toTree(), nullptr); t.appendChild (designs[1].toTree(), nullptr);
    for (int w = 0; w < 2; ++w) if (studioOn[w] && studio[w] != nullptr) { juce::ValueTree q ("STUDIO"); q.setProperty ("which", w, nullptr); if (whole) { juce::MemoryBlock m; studio[w]->save (m); q.setProperty ("data", juce::var (m), nullptr); } t.appendChild (q, nullptr); }
    return t;
}
void Processor::fromTree (const juce::ValueTree& t, bool soundsOnly)
{
    if (! t.hasType ("POCKETKIT")) return;
    auto row = [] (const juce::String& s, auto&& f) { const auto a = juce::StringArray::fromTokens (s, ",", ""); for (int i = 0; i < std::min (kSteps, a.size()); ++i) f (i, a[i].getIntValue()); };
    {
        const juce::ScopedLock l (model);
        const auto params = t.getChildWithName ("PARAMS");
        if (params.isValid())
        {
            if (soundsOnly)
            {
                // a saved kit brings its sounds, not the mutes, tempo or groove
                for (const auto p : params)
                {
                    const auto id = p.getProperty ("id").toString();
                    if ((id.startsWith ("p") && ! id.endsWith ("mute") && ! id.endsWith ("solo")) || id == "drive" || id == "room") set (id, (float) p.getProperty ("value"));
                }
            }
            else apvts.replaceState (params.createCopy());
        }
        int v = 0;
        for (const auto p : t)
            if (p.hasType ("PAD") && v < kPads)
            {
                auto& s = pads[v++];
                s.source = juce::jlimit (0, kNumSources - 1, (int) p.getProperty ("source")); s.path = p.getProperty ("path").toString(); s.name = p.getProperty ("name").toString();
                if (! soundsOnly) s.locked = (bool) p.getProperty ("locked");
                for (int k = 0; k < kNumSources; ++k) { const auto x = p.getProperty ("kept" + juce::String (k)).toString(); s.has[k] = x.isNotEmpty(); if (s.has[k]) s.kept[k] = textParam (x); }
            }
        if (const auto dt = t.getChildWithName ("DRUMMER"); dt.isValid()) { const auto was = drummer.toTree(); drummer = DrumSpec::fromTree (dt); haveDrummer = true; if (! was.isEquivalentTo (drummer.toTree())) { drumTake = nullptr; for (auto& q : drumPads) q = nullptr; } } else if (! soundsOnly) haveDrummer = false;
        designs[0] = Design::fromTree (t.getChildWithName ("KICK"), kickPresets()[0]);
        designs[1] = Design::fromTree (t.getChildWithName ("SNARE"), snarePresets()[0]);
        // an undo step only says that a full designer was on; its own Undo looks after what's inside it
        for (int w = 0; w < 2; ++w)
        {
            juce::ValueTree q; for (auto x : t) if (x.hasType ("STUDIO") && (int) x.getProperty ("which") == w) q = x; if (! q.isValid()) { studioOn[w] = false; continue; }
            if (studio[w] == nullptr) studio[w] = w == 0 ? makeKickStudio() : makeSnareStudio(); studioOn[w] = true; if (auto* m = q.getProperty ("data").getBinaryData()) studio[w]->load (*m); else studio[w]->setDesign (designs[w], false); studioHit[w] = studio[w]->hit();
        }
        if (! soundsOnly)
        {
            genre = juce::jlimit (0, pk::kNumGenres - 1, (int) t.getProperty ("genre", 1)); genreBpm = (double) t.getProperty ("genreBpm", 90.0); logicNotes = (bool) t.getProperty ("logicNotes", false);
            selected = juce::jlimit (0, kPads - 1, (int) t.getProperty ("selected", 0));
            windowSize = { juce::jlimit (1160, 2600, (int) t.getProperty ("w", 1260)), juce::jlimit (760, 1800, (int) t.getProperty ("h", 860)) };
            auto& P = engine.pattern;
            const auto b = t.getChildWithName ("BEAT");
            P.bars = juce::jlimit (1, kMaxBars, (int) b.getProperty ("bars", 1));
            for (int i = 0; i < kMaxBars; ++i) for (int q = 0; q < kPads; ++q) row (b.getProperty ("b" + juce::String (i) + "v" + juce::String (q)).toString(), [&] (int s, int x) { P.steps[i][q][s] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); });
            for (int i = 0; i < kMaxBars; ++i) for (int q = 0; q < kPads; ++q) { for (int k = 0; k < kSteps; ++k) P.rolls[i][q][k] = 0; row (b.getProperty ("r" + juce::String (i) + "v" + juce::String (q)).toString(), [&] (int k, int x) { P.rolls[i][q][k] = juce::jlimit (0, (int) kFlam, x); });
                for (int k = 0; k < kSteps; ++k) P.tune[i][q][k] = 0.0f; row (b.getProperty ("t" + juce::String (i) + "v" + juce::String (q)).toString(), [&] (int k, int x) { P.tune[i][q][k] = juce::jlimit (-24.0f, 24.0f, (float) x / 100.0f); }); }
            P.clearGhosts(); for (int i = 0; i < kMaxBars; ++i) { row (b.getProperty ("ghost" + juce::String (i)).toString(), [&] (int k, int x) { P.ghost[i][k] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); }); row (b.getProperty ("ghostOn" + juce::String (i)).toString(), [&] (int k, int x) { P.ghostPad[i][k] = juce::jlimit (0, kPads - 1, x); }); }
            ghostDrum = juce::jlimit (0, kGhostMix, (int) b.getProperty ("ghostDrum", kGhostMix)); ghostAmount = juce::jlimit (0.0f, 1.0f, (float) b.getProperty ("ghostAmount", 0.5f));
            { const auto a = juce::StringArray::fromTokens (b.getProperty ("nudge").toString(), ",", ""); for (int q = 0; q < kPads; ++q) P.nudge[q] = q < a.size() ? juce::jlimit (-40.0f, 40.0f, a[q].getFloatValue()) : 0.0f; }
            style = juce::jlimit (0, (int) styles().size() - 1, (int) t.getProperty ("style", stylesOf (genre)[0])); if (styles()[(size_t) style].genre != genre) style = stylesOf (genre)[0];
            const auto bk = t.getChildWithName ("BREAK"); brk = {};
            if (bk.isValid())
            {
                brk.builtin = juce::jlimit (-2, 4, (int) bk.getProperty ("builtin")); if (brk.builtin == 4) for (int r = 0; r < 4; ++r) { const auto o = bk.getProperty ("own" + juce::String (r)).toString(); for (int k = 0; k < 16; ++k) brk.own[r][k] = o[k] == 'x' ? 'x' : o[k] == 'g' ? 'g' : '.'; } brk.seed = (juce::uint32) (juce::int64) bk.getProperty ("seed", 1); brk.path = bk.getProperty ("path").toString(); brk.name = bk.getProperty ("name").toString(); brk.beats = juce::jlimit (1.0, 64.0, (double) bk.getProperty ("beats", 4.0)); brk.sense = juce::jlimit (0.0f, 1.0f, (float) bk.getProperty ("sense", 0.55f)); P.brkBars = juce::jlimit (1, kMaxBars, (int) bk.getProperty ("bars", 1));
                for (auto& x : juce::StringArray::fromTokens (bk.getProperty ("cuts").toString(), ",", "")) if (brk.cuts.size() < 64) brk.cuts.push_back (juce::jlimit (0.0f, 0.999f, x.getFloatValue()));
                for (int i = 0; i < kMaxBars; ++i) { const auto a = juce::StringArray::fromTokens (bk.getProperty ("s" + juce::String (i)).toString(), ";", ""); for (int k = 0; k < kSteps; ++k) { auto& s = P.brk[i][k]; s.plain (kHold); if (k >= a.size()) continue; const auto q = juce::StringArray::fromTokens (a[k], ",", ""); if (q.size() < 7) continue; s.slice = juce::jlimit (-2, 63, q[0].getIntValue()); s.rep = juce::jlimit (1, 8, q[1].getIntValue()); s.level = juce::jlimit (0.0f, 1.5f, q[2].getFloatValue()); s.pitch = juce::jlimit (-24.0f, 24.0f, q[3].getFloatValue()); s.pan = juce::jlimit (-1.0f, 1.0f, q[4].getFloatValue()); s.len = juce::jlimit (0.05f, 1.0f, q[5].getFloatValue()); s.rev = q[6].getIntValue() != 0; if (q.size() > 8) { s.stretch = juce::jlimit (1.0f, 8.0f, q[7].getFloatValue()); s.slide = juce::jlimit (-24.0f, 24.0f, q[8].getFloatValue()); } } }
            }
            else
            {
                // a project from the first PocketKit
                brk.builtin = juce::jlimit (0, 3, (int) b.getProperty ("break")); brk.seed = (juce::uint32) (juce::int64) b.getProperty ("breakSeed", 1); P.brkBars = 1;
                row (b.getProperty ("slices").toString(), [&] (int k, int x) { P.brk[0][k].plain (juce::jlimit (-1, 15, x)); });
            }
            hasFill = (bool) b.getProperty ("fill"); fillType = juce::jlimit (0, kNumFills - 1, (int) b.getProperty ("fillType")); fillLen = juce::jlimit (4, 16, (int) b.getProperty ("fillLen", 8)); fillSeed = (juce::uint32) (juce::int64) b.getProperty ("fillSeed", 1);
            if (hasFill) for (int q = 0; q < kPads; ++q) row (b.getProperty ("under" + juce::String (q)).toString(), [&] (int s, int x) { fillBackup[q][s] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); });
            for (int q = 0; q < kPads; ++q) { for (int s = 0; s < kSteps; ++s) { fillRolls[q][s] = 0; fillTune[q][s] = 0; } row (b.getProperty ("underR" + juce::String (q)).toString(), [&] (int s, int x) { fillRolls[q][s] = juce::jlimit (0, (int) kFlam, x); }); row (b.getProperty ("underT" + juce::String (q)).toString(), [&] (int s, int x) { fillTune[q][s] = juce::jlimit (-24.0f, 24.0f, (float) x / 100.0f); }); }
            for (int s = 0; s < kSteps; ++s) { fillGhosts[s] = 0; fillGhostPad[s] = pk::Snare; } row (b.getProperty ("underG").toString(), [&] (int s, int x) { fillGhosts[s] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); }); row (b.getProperty ("underW").toString(), [&] (int s, int x) { fillGhostPad[s] = juce::jlimit (0, kPads - 1, x); });
            if (const auto f = t.getChildWithName ("FACES"); f.isValid())
            {
                face = juce::jlimit (0, (int) pk::kNumFaces - 1, (int) f.getProperty ("face")); allBars = (bool) f.getProperty ("allBars", true); faces.mapX = juce::jlimit (0.0f, 1.0f, (float) f.getProperty ("mapX", 0.5f)); faces.mapY = juce::jlimit (0.0f, 1.0f, (float) f.getProperty ("mapY", 0.5f)); faces.busy = juce::jlimit (0.0f, 1.0f, (float) f.getProperty ("busy", 0.5f)); faces.take = juce::jlimit (0, 2, (int) f.getProperty ("take")); faces.word = f.getProperty ("word").toString().substring (0, 200).toStdString();
                const auto a = juce::StringArray::fromTokens (f.getProperty ("balls").toString(), ";", ""); for (int q = 0; q < kPads && q < a.size(); ++q) { const auto x = juce::StringArray::fromTokens (a[q], ",", ""); if (x.size() > 2) faces.bo[q] = { juce::jlimit (0, 15, x[0].getIntValue()), juce::jlimit (1, 8, x[1].getIntValue()), juce::jlimit (0.5f, 1.0f, x[2].getFloatValue()) }; }
            }
            const auto lp = t.getChildWithName ("LOOP");
            loop.path = lp.getProperty ("path").toString(); loop.name = lp.getProperty ("name").toString(); loop.beats = juce::jlimit (1.0, 64.0, (double) lp.getProperty ("beats", 4.0)); loop.made = (bool) lp.getProperty ("made"); if (loop.made) spec = LoopSpec::fromTree (t.getChildWithName ("LOOPSPEC")); loopRaw = nullptr;
        }
    }
    // done before returning, so a project that opens straight into a bounce has its drums
    if (haveDrummer && ((acousticPads() && drumPads[0] == nullptr) || (! soundsOnly && drummerOn() && drumTake == nullptr))) { keepCuts = ! brk.cuts.empty(); drummerNow(); keepCuts = false; }
    else if (soundsOnly && drummerOn() && drumTake == nullptr) drummerChanged();
    for (int v = 0; v < kPads; ++v) refreshPad (v);
    if (! soundsOnly) { refreshLoop(); refreshBreak(); }
    changedKit();
}
void Processor::getStateInformation (juce::MemoryBlock& m) { juce::MemoryOutputStream o (m, false); toTree (true).writeToStream (o); }
void Processor::setStateInformation (const void* d, int n) { if (n > 0) fromTree (juce::ValueTree::readFromData (d, (size_t) n), false); }

void Processor::mark() { undoStack.push_back (toTree()); if (undoStack.size() > 40) undoStack.erase (undoStack.begin()); }
void Processor::undo()
{
    if (undoStack.empty()) return;
    auto t = undoStack.back(); undoStack.pop_back();
    const auto size = windowSize; const int sel = selected;
    fromTree (t, false);
    windowSize = size; selected = sel;
}

bool Processor::saveKit (const juce::String& name)
{
    auto n = juce::File::createLegalFileName (name.trim());
    if (n.isEmpty()) return false;
    kitDir().createDirectory();
    if (auto x = toTree (true).createXml()) return x->writeTo (kitDir().getChildFile (n + ".pocketkit"));
    return false;
}
bool Processor::loadKit (const juce::File& f)
{
    auto x = juce::parseXML (f);
    if (x == nullptr) return false;
    auto t = juce::ValueTree::fromXml (*x);
    if (! t.hasType ("POCKETKIT")) return false;
    mark();
    fromTree (t, true);
    return true;
}

// ---- export ---------------------------------------------------------------------------------------------
// the beat exactly as it plays, through a second copy of the engine; tails wrap round to the start.
// onlyPad: 0-7 one hit of that pad, 8 the break alone, 9 the perc loop alone
// bars until everything that's switched on comes round together
int Processor::songBars (int bars, const Controls& c) const
{
    auto fit = [&] (int b) { b = juce::jmax (1, b); int m = bars; while (m % b != 0) m += bars; bars = std::min (m, 16); };
    if (c.loopOn && heldLoop != nullptr) fit ((int) loop.beats / 4);
    if (c.breakOn) fit (engine.pattern.brkBars);
    return bars;
}
juce::AudioBuffer<float> Processor::renderLoop (double sr, double tempo, int only) const
{
    auto e = std::make_unique<Engine>();
    e->pattern.copyFrom (engine.pattern);
    e->prepare (sr);
    for (int v = 0; v < kPads; ++v) e->setPad (v, held[v]);
    e->setLoop (heldLoop); e->setBreak (heldBreak);
    auto c = controls();
    const bool oneHit = only >= 0 && only < kPads;
    int bars = engine.pattern.bars;
    if (only >= kPads) { e->pattern.clear(); c.room = 0; if (only == 8) { c.loopOn = false; c.breakOn = true; bars = engine.pattern.brkBars; } else { c.breakOn = false; c.loopOn = true; bars = juce::jmax (1, (int) loop.beats / 4); } }
    if (oneHit) { c.audible[only] = true; c.breakOn = c.loopOn = false; }        // through the kit's room, drive and output, as you hear it
    else if (only < 0) bars = songBars (bars, c);
    const int span = oneHit ? (int) (4.0 * sr) : (int) std::round (bars * 4 * 60.0 / tempo * sr), passes = oneHit ? 1 : 2;
    juce::AudioBuffer<float> all (2, span * passes);
    all.clear();
    Transport t; t.playing = ! oneHit; t.bpm = tempo;
    if (oneHit) e->hit (only, 1.0f);
    for (int at = 0; at < all.getNumSamples(); at += 512)
    {
        const int n = std::min (512, all.getNumSamples() - at);
        float* o[2] = { all.getWritePointer (0, at), all.getWritePointer (1, at) };
        t.ppq = at * tempo / 60.0 / sr;
        e->process (o, nullptr, n, c, t, nullptr);
    }
    juce::AudioBuffer<float> b;
    int len = span;
    if (oneHit) { while (len > 256 && all.getMagnitude (len - 128, 128) < 1.0e-4f) len -= 128; }
    b.setSize (2, len);
    for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, all, ch, span * (passes - 1), len);
    if (oneHit) { const int f = std::min (len, (int) (0.005 * sr)); b.applyGainRamp (len - f, f, 1.0f, 0.0f); }
    return b;
}
juce::File Processor::tempDir() const { auto d = Library::dataDir().getChildFile ("Dragged"); d.createDirectory(); return d; }

std::vector<int> Processor::spareNotes (int n)
{
    std::vector<int> r; for (int k = 48; (int) r.size() < n && k < 128; ++k) if (pk::voiceForNote (k) < 0) r.push_back (k);
    for (int k = 35; (int) r.size() < n && k >= 0; --k) if (pk::voiceForNote (k) < 0) r.push_back (k);
    return r;
}
Processor::BreakHits Processor::breakHits() const
{
    BreakHits x; const auto c = controls(); const auto& P = engine.pattern; x.bars = juce::jlimit (1, kMaxBars, P.brkBars.load()); if (! c.breakOn || heldBreak == nullptr) return x;
    const int len = x.bars * kSteps; std::map<juce::String, int> seen;
    for (int i = 0; i < len; ++i)
    {
        const auto& b = P.brk[i / kSteps][i % kSteps]; const int sl = b.slice; if (sl < 0 || sl >= (int) heldBreak->cuts.size()) continue;
        int steps = 1; while (steps < len && P.brk[((i + steps) % len) / kSteps][((i + steps) % len) % kSteps].slice == kHold) ++steps;
        const int reps = juce::jlimit (1, 8, b.rep.load());
        juce::String key; key << sl << "," << b.pitch.load() << "," << b.pan.load() << "," << b.len.load() << "," << b.stretch.load() << "," << b.slide.load() << "," << (int) b.rev << "," << (reps > 1 ? 1 : steps) << "," << reps;
        int id; if (auto f = seen.find (key); f != seen.end()) id = f->second; else { id = (int) x.sounds.size(); seen[key] = id; x.sounds.push_back ({ i, steps, reps, "Slice " + juce::String (sl + 1) }); }
        const double sw = (i & 1) ? c.swing : 0.0, shift = heldBreak->straight ? sw : (double) heldBreak->cuts[(size_t) sl].shift * c.brGroove + sw * (1.0 - c.brGroove);
        for (int q = 0; q < reps; ++q) x.hits.push_back ({ std::max (0.0, (i + shift + (double) q / reps) * 0.25), id, b.level, 0.24 * (reps > 1 ? 1.0 / reps : steps) });
    }
    return x;
}
// one slice of the break, alone, through the break's own settings and the kit's room, drive and output
juce::AudioBuffer<float> Processor::renderSlice (double sr, double tempo, const BreakHits::Sound& s) const
{
    auto e = std::make_unique<Engine>(); e->pattern.copyFrom (engine.pattern); e->prepare (sr); e->setBreak (heldBreak);
    const auto& from = engine.pattern.brk[s.step / kSteps][s.step % kSteps]; e->pattern.clear(); e->pattern.brkBars = kMaxBars;
    for (int i = 0; i < kMaxBars * kSteps; ++i) { auto& q = e->pattern.brk[i / kSteps][i % kSteps]; q.slice = i > 0 && i < s.steps ? kHold : 1 << 20; }       // past the last slice: nothing happens there, so a tail rings on
    { auto& q = e->pattern.brk[0][0]; q.slice = from.slice.load(); q.rep = from.rep.load(); q.level = 1.0f; q.pitch = from.pitch.load(); q.pan = from.pan.load(); q.len = from.len.load(); q.stretch = from.stretch.load(); q.slide = from.slide.load(); q.rev = (bool) from.rev; }
    auto c = controls(); c.swing = 0; c.brGroove = 0; c.loopOn = false; c.breakOn = true;
    const double stepS = 15.0 / tempo * sr; int len = (int) std::min (6.0 * sr, stepS * (s.reps > 1 ? 1.0 / s.reps : s.steps + 1.0) + (c.room > 0.005f ? 2.0 * sr : 0.0));
    juce::AudioBuffer<float> b (2, len); b.clear(); Transport t; t.playing = true; t.bpm = tempo;
    for (int at = 0; at < len; at += 512) { const int n = std::min (512, len - at); float* o[2] = { b.getWritePointer (0, at), b.getWritePointer (1, at) }; t.ppq = at * tempo / 60.0 / sr; e->process (o, nullptr, n, c, t, nullptr); }
    while (len > 256 && b.getMagnitude (len - 128, 128) < 1.0e-4f) len -= 128;
    b.setSize (2, len, true); const int f = std::min (len, (int) (0.003 * sr)); b.applyGainRamp (len - f, f, 1.0f, 0.0f); return b;
}
void Processor::writeMidi (const juce::File& f, bool withLoops, int breakNote, int loopNote) const
{
    // breakNote below 0: the break goes out as its own hits, one note for each different slice, to match the Drum Rack
    const bool sliced = breakNote < 0; const auto bh = sliced ? breakHits() : BreakHits(); const auto spare = spareNotes ((int) bh.sounds.size() + 1); if (sliced) loopNote = spare.empty() ? 49 : spare[std::min (spare.size() - 1, bh.sounds.size())];
    juce::MidiMessageSequence q;
    const int ppqn = 960;
    const auto c = controls();
    const int K = engine.pattern.bars, lb = juce::jmax (1, (int) loop.beats / 4);
    const int bars = withLoops ? songBars (K, c) : K, bb = engine.pattern.brkBars;
    auto note = [&] (double beat, int n, float vel, double len) {
        q.addEvent (juce::MidiMessage::noteOn (10, n, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (vel * 127))).withTimeStamp (beat * ppqn));
        q.addEvent (juce::MidiMessage::noteOff (10, n).withTimeStamp ((beat + len) * ppqn - 1));
    };
    for (int b = 0; b < bars; ++b)
    {
        for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) { const float x = engine.pattern.steps[b % K][v][s]; if (x <= 0) continue;
            const int rl = engine.pattern.rolls[b % K][v][s], reps = rl == kFlam ? 1 : juce::jlimit (1, 8, rl); const double at = b * 4 + (s + ((s & 1) ? c.swing : 0.0f)) * 0.25 + engine.pattern.nudge[v] * bpm() / 60000.0;
            for (int q = 0; q < reps; ++q) note (std::max (0.0, at + 0.25 * q / reps), padNote (v), reps == 1 ? x : x * (0.7f + 0.3f * (float) (q + 1) / (float) reps), 0.12 / reps);
            if (rl == kFlam && at > 0.06) note (at - 27.0 * bpm() / 60000.0, padNote (v), x * 0.4f, 0.04); }
        if (c.ghostOn) for (int s = 0; s < kSteps; ++s) if (const float x = engine.pattern.ghost[b % K][s]; x > 0) { const int v = engine.pattern.ghostPad[b % K][s]; note (std::max (0.0, b * 4 + (s + ((s & 1) ? c.swing : 0.0f)) * 0.25 + engine.pattern.nudge[v] * bpm() / 60000.0), padNote (v), x * c.ghostLevel / 0.6f, 0.1); }
        if (sliced && withLoops && b % bh.bars == 0) for (auto& h : bh.hits) if (h.sound < (int) spare.size()) note (b * 4 + h.beat, spare[(size_t) h.sound], h.vel, h.len);
        if (! sliced && withLoops && c.breakOn && b % bb == 0) note (b * 4, breakNote, 1, 0.25);
        if (withLoops && c.loopOn && heldLoop != nullptr && b % lb == 0) note (b * 4, loopNote, 1, 0.25);
    }
    q.sort(); q.updateMatchedPairs();
    juce::MidiMessageSequence head;
    head.addEvent (juce::MidiMessage::textMetaEvent (3, "PocketKit " + juce::String (pk::genreProfile (genre).name)));
    head.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4));
    head.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (60.0e6 / bpm())));
    auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp (bars * 4 * ppqn);
    q.addEvent (end);
    juce::MidiFile m; m.setTicksPerQuarterNote (ppqn); m.addTrack (head); m.addTrack (q);
    f.deleteFile();
    juce::FileOutputStream o (f);
    if (o.openedOk()) m.writeTo (o);
}
static juce::String legal (const juce::String& s) { return juce::File::createLegalFileName (s.replace ("&", "and")); }

juce::File Processor::dragMidi() const
{
    auto f = tempDir().getChildFile (legal ("PocketKit " + juce::String (pk::genreProfile (genre).name)) + ".mid");
    writeMidi (f, true, -1, -1);        // the same notes the Drum Rack answers to, break and loop included
    return f;
}
juce::File Processor::dragAudio() const
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    auto f = tempDir().getChildFile (legal ("PocketKit " + juce::String (pk::genreProfile (genre).name) + " " + juce::String (juce::roundToInt (bpm())) + " BPM") + "_" + juce::String (juce::Time::getMillisecondCounter() % 100000) + ".wav");
    const auto a = renderLoop (sr, bpm()); adg::writeWav (f, a, sr, std::round (a.getNumSamples() / sr * bpm() / 60.0), bpm());      // tagged with its tempo, so Live warps it right
    return f;
}
// the kit as a folder: every sound, the loops, the MIDI and (with Ableton Live installed) a Drum Rack
Processor::Exported Processor::exportKit() const
{
    Exported x;
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const auto g = juce::String (pk::genreProfile (genre).name), tempo = juce::String (juce::roundToInt (bpm())) + " BPM";
    auto root = Library::musicDir().getChildFile ("Exports");
    root.createDirectory();
    x.dir = root.getNonexistentChildFile (legal ("PocketKit " + g + " Kit"), {}, true);
    auto smp = x.dir.getChildFile ("Samples");
    smp.createDirectory();
    std::vector<adg::Pad> ps;
    auto add = [&] (const juce::String& file, const juce::String& name, int note, const juce::AudioBuffer<float>& b, bool isLoop = false, int choke = 0) {
        auto f = smp.getChildFile (legal (file) + ".wav");
        if (isLoop ? adg::writeWav (f, b, sr, std::round (b.getNumSamples() / sr * bpm() / 60.0), bpm()) : adg::writeWav (f, b, sr, 0, 0, true)) ps.push_back ({ name, f, note, b.getNumSamples(), sr, choke });
    };
    const auto c = controls();
    for (int v = 0; v < kPads; ++v)
        add (juce::String (v + 1).paddedLeft ('0', 2) + " " + g + " " + pk::voiceName (v), pads[v].source == srcSample && ! pads[v].missing ? pads[v].name : juce::String (pk::voiceName (v)), pk::voiceMidiNote (v), renderLoop (sr, bpm(), v), false, v == pk::ClosedHat || v == pk::OpenHat ? 1 : 0);
    const auto bh = breakHits(); const auto spare = spareNotes ((int) bh.sounds.size() + 1);
    for (size_t i = 0; i < bh.sounds.size() && i < spare.size(); ++i) add ("Break " + juce::String ((int) i + 1).paddedLeft ('0', 2) + " " + brk.name + " " + bh.sounds[i].name, brk.name + " " + juce::String ((int) i + 1), spare[i], renderSlice (sr, bpm(), bh.sounds[i]), false, 2);
    if (c.breakOn && heldBreak != nullptr) adg::writeWav (smp.getChildFile (legal ("Break loop " + brk.name + " " + tempo) + ".wav"), renderLoop (sr, bpm(), 8), sr, engine.pattern.brkBars * 4, bpm());
    if (c.loopOn && heldLoop != nullptr && bh.sounds.size() < spare.size()) add ("Loop " + loop.name + " " + tempo, loop.name, spare[bh.sounds.size()], renderLoop (sr, bpm(), 9), true);
    { const auto a = renderLoop (sr, bpm()); adg::writeWav (x.dir.getChildFile (legal ("PocketKit " + g + " Loop " + tempo) + ".wav"), a, sr, std::round (a.getNumSamples() / sr * bpm() / 60.0), bpm()); }
    x.midi = x.dir.getChildFile (legal ("PocketKit " + g) + ".mid");
    writeMidi (x.midi, true, -1, -1);
    x.rack = x.dir.getChildFile (legal ("PocketKit " + g) + ".adg");
    if (! adg::write (x.rack, ps, "PocketKit " + g)) x.rack = juce::File();
    return x;
}
// Logic makes a Drum Machine Designer kit from sounds dropped on it: one pad each, in order from C1 (note 36)
Processor::LogicKit Processor::exportLogic() const
{
    LogicKit x;
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const auto g = juce::String (pk::genreProfile (genre).name), tempo = juce::String (juce::roundToInt (bpm())) + " BPM";
    auto root = Library::musicDir().getChildFile ("Exports"); root.createDirectory();
    x.dir = root.getNonexistentChildFile (legal ("PocketKit " + g + " Logic kit"), {}, true); x.dir.createDirectory();
    int n = 0;
    auto add = [&] (const juce::String& name, const juce::AudioBuffer<float>& b) {
        const auto f = x.dir.getChildFile (legal (juce::String (++n).paddedLeft ('0', 2) + " " + name) + ".wav");
        if (adg::writeWav (f, b, sr, 0, 0, true)) x.sounds.add (f.getFullPathName());
    };
    const auto c = controls();
    for (int v = 0; v < kPads; ++v) add (pk::voiceName (v), renderLoop (sr, bpm(), v));      // all eight, so the pads always line up with the beat
    if (c.breakOn) add (brk.name + " " + tempo, renderLoop (sr, bpm(), 8));
    if (c.loopOn && heldLoop != nullptr) add (loop.name + " " + tempo, renderLoop (sr, bpm(), 9));
    x.midi = x.dir.getChildFile (legal ("PocketKit " + g + " for Logic") + ".mid");
    const bool was = logicNotes; auto& ln = const_cast<std::atomic<bool>&> (logicNotes); ln = true; writeMidi (x.midi, true, 36 + kPads, 36 + kPads + (c.breakOn ? 1 : 0)); ln = was;
    return x;
}
juce::File Processor::dragRack() const { const auto x = exportKit(); return x.rack; }
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace pkit

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new pkit::Processor(); }
