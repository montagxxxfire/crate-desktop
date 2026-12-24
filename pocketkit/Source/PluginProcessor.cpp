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
    l.add (std::make_unique<F> (juce::ParameterID ("break_level", 1), "Break Level", R (0, 1.2f), 0.75f, pct()));
    l.add (std::make_unique<B> (juce::ParameterID ("loop_on", 1), "Perc Loop", false));
    l.add (std::make_unique<F> (juce::ParameterID ("loop_level", 1), "Perc Loop Level", R (0, 1.2f), 0.7f, pct()));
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
    rBreak = apvts.getRawParameterValue ("break_on"); rBreakLev = apvts.getRawParameterValue ("break_level"); rLoop = apvts.getRawParameterValue ("loop_on"); rLoopLev = apvts.getRawParameterValue ("loop_level");
    rSync = apvts.getRawParameterValue ("sync"); rTempo = apvts.getRawParameterValue ("tempo");
    designs[0] = kickPresets()[0];
    designs[1] = snarePresets()[0];
    newKit (genre);
    startTimer (1000);
}
Processor::~Processor() { stopTimer(); }
void Processor::timerCallback() { engine.tidy(); }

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
    c.swing = rSwing->load(); c.drive = rDrive->load(); c.outDb = rOut->load(); c.room = rRoom->load();
    c.breakOn = rBreak->load() > 0.5f && ! anySolo; c.breakLevel = rBreakLev->load();
    c.loopOn = rLoop->load() > 0.5f && ! anySolo; c.loopLevel = rLoopLev->load();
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
    engine.process (out, pads2, n, controls(), t, &midi);
    midi.clear();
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
    bool b[kPads][kSteps];
    const auto& g = pk::genreProfile (genre);
    pk::generateBeat (g, rng, b);
    const bool refill = hasFill;
    hasFill = false;
    auto& P = engine.pattern;
    for (int bar = 0; bar < kMaxBars; ++bar)
        for (int v = 0; v < kPads; ++v)
            for (int s = 0; s < kSteps; ++s)
            {
                float x = b[v][s] ? ((s % 4 == 0 || v <= pk::Clap) ? 1.0f : 0.75f) : 0.0f;
                // later bars vary a little: a ghost snare or a missing hat here and there
                if (bar > 0 && v == pk::Snare && s % 2 == 1 && x <= 0 && rng.below (10) == 0) x = 0.4f;
                if (bar > 0 && v == pk::ClosedHat && x > 0 && s % 4 != 0 && rng.below (12) == 0) x = 0.0f;
                P.steps[bar][v][s] = x;
            }
    set ("swing", rng.in (g.swing));
    genreBpm = std::round (rng.in (g.bpm));
    if (refill) makeFill (false);
    changedKit();
}
void Processor::newBreak()
{
    static const float amount[] = { 0.25f, 0.8f, 0.6f, 0.3f, 0.25f, 1.0f, 0.3f, 0.25f, 0.4f, 1.0f, 0.3f, 0.5f, 0.3f, 0.4f, 0.4f, 0.6f, 0.8f };
    pk::Rng rng ((juce::uint64) random.nextInt64());
    auto& P = engine.pattern;
    P.breakIndex = (P.breakIndex + 1 + rng.below (3)) % 4;
    P.breakSeed = rng.nextU32() | 1u;
    int sl[kSteps];
    pk::chopBreak (rng, amount[juce::jlimit (0, 16, genre)], sl);
    for (int s = 0; s < kSteps; ++s) P.slice[s] = sl[s];
    changedKit();
}
void Processor::newKit (int g) { genre = juce::jlimit (0, pk::kNumGenres - 1, g); newSounds(); newBeat(); newBreak(); }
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
    for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) engine.pattern.steps[b][v][s] = fillBackup[v][s];
    changedKit();
}
// a fill on the last bar: replaces its last beat, two beats or three beats
void Processor::makeFill (bool another)
{
    if (another) fillSeed = (juce::uint32) random.nextInt();
    removeFill();
    const int b = engine.pattern.bars - 1;
    auto& L = engine.pattern.steps[b];
    for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) fillBackup[v][s] = L[v][s];
    juce::Random R ((juce::int64) fillSeed);
    const int len = juce::jlimit (4, 12, fillLen), from = 16 - len;
    for (int s = from; s < 16; ++s)
    {
        const float ramp = 0.45f + 0.55f * (float) (s - from + 1) / (float) len;
        switch (fillType)
        {
            case 0:   // snare roll, getting louder
                L[pk::ClosedHat][s] = 0.0f; L[pk::OpenHat][s] = 0.0f; L[pk::Snare][s] = ramp;
                if (s == from) L[pk::Kick][s] = 1.0f;
                break;
            case 1:   // tom run, toms and snare taking turns
                for (int v : { (int) pk::ClosedHat, (int) pk::OpenHat, (int) pk::Clap }) L[v][s] = 0.0f;
                L[pk::Tom][s] = (s - from) % 2 == 0 ? ramp : 0.0f;
                L[pk::Snare][s] = (s - from) % 2 == 1 ? ramp : 0.0f;
                if (s == from) L[pk::Kick][s] = 1.0f;
                break;
            case 2:   // build: hats, then claps and snares stacking up
                L[pk::ClosedHat][s] = ramp;
                if (s >= 12) { L[pk::Clap][s] = ramp; L[pk::Snare][s] = ramp; }
                break;
            case 3:   // drop: everything out but a last kick
                for (int v = 0; v < kPads; ++v) L[v][s] = 0.0f;
                if (s == 15) L[pk::Kick][s] = 0.8f;
                break;
            case 4:   // stutter: the first beat again and again
                for (int v = 0; v < kPads; ++v) L[v][s] = fillBackup[v][(s - from) % 4];
                break;
            default:  // shuffle: the bar's own hits, moved round
            {
                const int src = R.nextInt (16);
                for (int v = 0; v < kPads; ++v) L[v][s] = fillBackup[v][src];
                if (R.nextFloat() < 0.35f) L[pk::Snare][s] = 0.6f + 0.4f * R.nextFloat();
            }
        }
    }
    hasFill = true;
    changedKit();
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
        "soul,motown,funk,vintage", "break,dnb,big beat,hip hop", "acoustic,live,studio,natural", "funk,soul,disco", "rock,indie,garage,punk", "jazz,brush,lofi", "afro,amapiano,percussion", "garage,2-step,2step,ukg,house", "footwork,juke,jersey,808" };
    int n = 0;
    for (auto& w : juce::StringArray::fromTokens (words[juce::jlimit (0, 16, genre)], ",", "")) if (s.find.contains (w)) ++n;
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
void Processor::refreshLoop()
{
    const juce::ScopedLock l (model);
    heldLoop = nullptr; loop.missing = false;
    if (loop.path.isNotEmpty())
    {
        heldLoop = readSound (juce::File::isAbsolutePath (loop.path) ? juce::File (loop.path) : juce::File(), 40.0);
        loop.missing = heldLoop == nullptr;
        if (heldLoop != nullptr)
        {
            heldLoop->beats = loop.beats;
            double e = 0; const auto& a = heldLoop->audio;
            for (int c = 0; c < a.getNumChannels(); ++c) { const float r = a.getRMSLevel (c, 0, a.getNumSamples()); e += r * r / a.getNumChannels(); }
            heldLoop->gain = juce::jlimit (0.15f, 8.0f, 0.11f / (float) std::sqrt (std::max (1.0e-8, e)));
        }
    }
    engine.setLoop (heldLoop);
}
void Processor::stepLoop (int dir)
{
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
    if (c.empty()) return;
    std::stable_sort (c.begin(), c.end());
    int at = -1;
    for (int i = 0; i < (int) c.size(); ++i) if (set->s[(size_t) c[(size_t) i].second].path == loop.path) at = i;
    at = at < 0 ? (dir > 0 ? 0 : (int) c.size() - 1) : (at + dir + (int) c.size()) % (int) c.size();
    mark();
    const auto& s = set->s[(size_t) c[(size_t) at].second];
    loop.path = s.path; loop.name = s.name;
    // how many beats it holds: from the tempo in its name, else whichever whole number of bars is nearest
    const double beats = s.seconds * (s.bpm > 0 ? s.bpm : b) / 60.0;
    loop.beats = beats < 3 ? 2 : beats < 6 ? 4 : beats < 12 ? 8 : beats < 24 ? 16 : 32;
    refreshLoop();
    this->set ("loop_on", 1.0f);
    changedKit();
}
void Processor::preview (const juce::String& path) { if (auto d = readSound (juce::File (path), 8.0)) engine.playPreview (d); }

// ---- designers ------------------------------------------------------------------------------------------
juce::AudioBuffer<float> Processor::renderedDesign (int w) const
{
    const auto& d = designs[w];
    SampleData::Ptr c;
    if ((int) std::round (d.p[w == 0 ? (int) kClickType : (int) sSnapType]) == 4 && juce::File::isAbsolutePath (d.clickPath)) c = readSound (juce::File (d.clickPath), 1.0);
    return renderDesign (d, c != nullptr ? &c->audio : nullptr, c != nullptr ? c->rate : 48000.0);
}
void Processor::useDesign (int w) { setSource (designPad (w), srcDesign); }
void Processor::designChanged (int w, bool audition)
{
    const int v = designPad (w);
    if (pads[v].source != srcDesign) useDesign (w); else { refreshPad (v); changedKit(); }
    if (audition && engine.playStep < 0) engine.hit (v, 0.95f);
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

// ---- state ----------------------------------------------------------------------------------------------
static juce::String paramText (const pk::VoiceParams& p) { juce::StringArray a; for (float x : { p.level, p.tune, p.decay, p.tone, p.punch, p.grit, p.pan }) a.add (juce::String (x, 5)); return a.joinIntoString (","); }
static pk::VoiceParams textParam (const juce::String& s)
{
    const auto a = juce::StringArray::fromTokens (s, ",", "");
    pk::VoiceParams p;
    if (a.size() >= 7) { p.level = a[0].getFloatValue(); p.tune = a[1].getFloatValue(); p.decay = a[2].getFloatValue(); p.tone = a[3].getFloatValue(); p.punch = a[4].getFloatValue(); p.grit = a[5].getFloatValue(); p.pan = a[6].getFloatValue(); }
    return p;
}
juce::ValueTree Processor::toTree() const
{
    juce::ValueTree t ("POCKETKIT");
    t.setProperty ("version", 1, nullptr);
    t.setProperty ("genre", genre, nullptr); t.setProperty ("genreBpm", genreBpm, nullptr);
    t.setProperty ("selected", selected, nullptr);
    t.setProperty ("w", windowSize.x, nullptr); t.setProperty ("h", windowSize.y, nullptr);
    t.appendChild (const_cast<juce::AudioProcessorValueTreeState&> (apvts).copyState(), nullptr);
    for (int v = 0; v < kPads; ++v)
    {
        juce::ValueTree p ("PAD");
        const auto& s = pads[v];
        p.setProperty ("source", s.source, nullptr); p.setProperty ("path", s.path, nullptr); p.setProperty ("name", s.name, nullptr); p.setProperty ("locked", s.locked, nullptr);
        for (int k = 0; k < 3; ++k) if (s.has[k]) p.setProperty ("kept" + juce::String (k), paramText (s.kept[k]), nullptr);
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
    juce::String sl; for (int s = 0; s < kSteps; ++s) sl << P.slice[s].load() << (s < 15 ? "," : "");
    b.setProperty ("slices", sl, nullptr); b.setProperty ("break", P.breakIndex.load(), nullptr); b.setProperty ("breakSeed", (juce::int64) P.breakSeed.load(), nullptr);
    b.setProperty ("fill", hasFill, nullptr); b.setProperty ("fillType", fillType, nullptr); b.setProperty ("fillLen", fillLen, nullptr); b.setProperty ("fillSeed", (juce::int64) fillSeed, nullptr);
    if (hasFill) for (int v = 0; v < kPads; ++v) { juce::String row; for (int s = 0; s < kSteps; ++s) row << juce::String (juce::roundToInt (fillBackup[v][s] * 10000)) << (s < 15 ? "," : ""); b.setProperty ("under" + juce::String (v), row, nullptr); }
    t.appendChild (b, nullptr);
    juce::ValueTree lp ("LOOP");
    lp.setProperty ("path", loop.path, nullptr); lp.setProperty ("name", loop.name, nullptr); lp.setProperty ("beats", loop.beats, nullptr);
    t.appendChild (lp, nullptr);
    t.appendChild (designs[0].toTree(), nullptr); t.appendChild (designs[1].toTree(), nullptr);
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
                s.source = juce::jlimit (0, 2, (int) p.getProperty ("source")); s.path = p.getProperty ("path").toString(); s.name = p.getProperty ("name").toString();
                if (! soundsOnly) s.locked = (bool) p.getProperty ("locked");
                for (int k = 0; k < 3; ++k) { const auto x = p.getProperty ("kept" + juce::String (k)).toString(); s.has[k] = x.isNotEmpty(); if (s.has[k]) s.kept[k] = textParam (x); }
            }
        designs[0] = Design::fromTree (t.getChildWithName ("KICK"), kickPresets()[0]);
        designs[1] = Design::fromTree (t.getChildWithName ("SNARE"), snarePresets()[0]);
        if (! soundsOnly)
        {
            genre = juce::jlimit (0, pk::kNumGenres - 1, (int) t.getProperty ("genre", 1)); genreBpm = (double) t.getProperty ("genreBpm", 90.0);
            selected = juce::jlimit (0, kPads - 1, (int) t.getProperty ("selected", 0));
            windowSize = { juce::jlimit (1080, 2600, (int) t.getProperty ("w", 1240)), juce::jlimit (700, 1800, (int) t.getProperty ("h", 820)) };
            auto& P = engine.pattern;
            const auto b = t.getChildWithName ("BEAT");
            P.bars = juce::jlimit (1, kMaxBars, (int) b.getProperty ("bars", 1));
            for (int i = 0; i < kMaxBars; ++i) for (int q = 0; q < kPads; ++q) row (b.getProperty ("b" + juce::String (i) + "v" + juce::String (q)).toString(), [&] (int s, int x) { P.steps[i][q][s] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); });
            row (b.getProperty ("slices").toString(), [&] (int s, int x) { P.slice[s] = juce::jlimit (-1, 15, x); });
            P.breakIndex = juce::jlimit (0, 3, (int) b.getProperty ("break")); P.breakSeed = (juce::uint32) (juce::int64) b.getProperty ("breakSeed", 1);
            hasFill = (bool) b.getProperty ("fill"); fillType = juce::jlimit (0, 5, (int) b.getProperty ("fillType")); fillLen = juce::jlimit (4, 12, (int) b.getProperty ("fillLen", 8)); fillSeed = (juce::uint32) (juce::int64) b.getProperty ("fillSeed", 1);
            if (hasFill) for (int q = 0; q < kPads; ++q) row (b.getProperty ("under" + juce::String (q)).toString(), [&] (int s, int x) { fillBackup[q][s] = juce::jlimit (0.0f, 1.0f, (float) x / 10000.0f); });
            const auto lp = t.getChildWithName ("LOOP");
            loop.path = lp.getProperty ("path").toString(); loop.name = lp.getProperty ("name").toString(); loop.beats = juce::jlimit (1.0, 64.0, (double) lp.getProperty ("beats", 4.0));
        }
    }
    for (int v = 0; v < kPads; ++v) refreshPad (v);
    if (! soundsOnly) refreshLoop();
    changedKit();
}
void Processor::getStateInformation (juce::MemoryBlock& m) { juce::MemoryOutputStream o (m, false); toTree().writeToStream (o); }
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
    if (auto x = toTree().createXml()) return x->writeTo (kitDir().getChildFile (n + ".pocketkit"));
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
juce::AudioBuffer<float> Processor::renderLoop (double sr, double tempo, int only) const
{
    auto e = std::make_unique<Engine>();
    e->pattern.copyFrom (engine.pattern);
    e->prepare (sr);
    for (int v = 0; v < kPads; ++v) e->setPad (v, held[v]);
    e->setLoop (heldLoop);
    auto c = controls();
    const bool oneHit = only >= 0 && only < kPads;
    int bars = engine.pattern.bars;
    if (only >= kPads) { e->pattern.clear(); c.room = 0; if (only == 8) { c.loopOn = false; c.breakOn = true; bars = 1; } else { c.breakOn = false; c.loopOn = true; bars = juce::jmax (1, (int) loop.beats / 4); } }
    if (oneHit) { c.room = 0; c.audible[only] = true; c.breakOn = c.loopOn = false; }
    else if (only < 0 && c.loopOn && heldLoop != nullptr) { const int lb = juce::jmax (1, (int) loop.beats / 4); bars = std::max (bars, lb) % std::min (bars, lb) == 0 ? std::max (bars, lb) : bars * lb; }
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

void Processor::writeMidi (const juce::File& f, bool withLoops, int breakNote, int loopNote) const
{
    juce::MidiMessageSequence q;
    const int ppqn = 960;
    const auto c = controls();
    const int K = engine.pattern.bars, lb = juce::jmax (1, (int) loop.beats / 4);
    int bars = K;
    if (withLoops && c.loopOn && heldLoop != nullptr) bars = std::max (K, lb) % std::min (K, lb) == 0 ? std::max (K, lb) : K * lb;
    auto note = [&] (double beat, int n, float vel, double len) {
        q.addEvent (juce::MidiMessage::noteOn (10, n, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (vel * 127))).withTimeStamp (beat * ppqn));
        q.addEvent (juce::MidiMessage::noteOff (10, n).withTimeStamp ((beat + len) * ppqn - 1));
    };
    for (int b = 0; b < bars; ++b)
    {
        for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) { const float x = engine.pattern.steps[b % K][v][s]; if (x > 0) note (b * 4 + (s + ((s & 1) ? c.swing : 0.0f)) * 0.25, pk::voiceMidiNote (v), x, 0.12); }
        if (withLoops && c.breakOn) note (b * 4, breakNote, 1, 0.25);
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
    writeMidi (f, false, 48, 49);
    return f;
}
juce::File Processor::dragAudio() const
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    auto f = tempDir().getChildFile (legal ("PocketKit " + juce::String (pk::genreProfile (genre).name) + " " + juce::String (juce::roundToInt (bpm())) + " BPM") + "_" + juce::String (juce::Time::getMillisecondCounter() % 100000) + ".wav");
    writeWav (f, renderLoop (sr, bpm()), sr);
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
    auto add = [&] (const juce::String& file, const juce::String& name, int note, const juce::AudioBuffer<float>& b) {
        auto f = smp.getChildFile (legal (file) + ".wav");
        if (writeWav (f, b, sr)) ps.push_back ({ name, f, note, b.getNumSamples(), sr });
    };
    const auto c = controls();
    for (int v = 0; v < kPads; ++v)
        add (juce::String (v + 1).paddedLeft ('0', 2) + " " + g + " " + pk::voiceName (v), pads[v].source == srcSample && ! pads[v].missing ? pads[v].name : juce::String (pk::voiceName (v)), pk::voiceMidiNote (v), renderLoop (sr, bpm(), v));
    if (c.breakOn) add ("09 " + g + " Break " + pk::breakName (engine.pattern.breakIndex) + " " + tempo, juce::String ("Break ") + pk::breakName (engine.pattern.breakIndex), 48, renderLoop (sr, bpm(), 8));
    if (c.loopOn && heldLoop != nullptr) add ("10 " + loop.name + " " + tempo, loop.name, 49, renderLoop (sr, bpm(), 9));
    writeWav (x.dir.getChildFile (legal ("PocketKit " + g + " Loop " + tempo) + ".wav"), renderLoop (sr, bpm()), sr);
    x.midi = x.dir.getChildFile (legal ("PocketKit " + g) + ".mid");
    writeMidi (x.midi, true, 48, 49);
    x.rack = x.dir.getChildFile (legal ("PocketKit " + g) + ".adg");
    if (! adg::write (x.rack, ps, "PocketKit " + g)) x.rack = juce::File();
    return x;
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace pkit

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new pkit::Processor(); }
