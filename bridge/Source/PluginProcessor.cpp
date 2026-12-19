#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DrumEngine.h"
#include "Music.h"

juce::File CrateBridgeProcessor::bridgeDir()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate").getChildFile (".bridge");
}

CrateBridgeProcessor::CrateBridgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter (gain = new juce::AudioParameterFloat (juce::ParameterID { "gain", 1 }, "Volume", 0.0f, 1.5f, 1.0f));
    addParameter (syncToHost = new juce::AudioParameterBool (juce::ParameterID { "sync", 1 }, "Sync loops to DAW", true));
    formats.registerBasicFormats();
    instanceId = juce::Uuid().toString().substring (0, 8);
    bridgeDir().createDirectory();
    startTimer (20);
}

CrateBridgeProcessor::~CrateBridgeProcessor() { stopTimer(); loader.removeAllJobs (true, 2000); }

bool CrateBridgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void CrateBridgeProcessor::prepareToPlay (double sampleRate, int)
{
    if (std::abs (sampleRate - sr) > 0.5)
        lastSeq = -1;   // reload the current sound at the new rate
    sr = sampleRate;
    lastNowMod = 0;
}

void CrateBridgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // what the DAW is doing
    double bpm = 0.0, ppq = 0.0;
    bool hostIsPlaying = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; havePpq = true; }
            hostIsPlaying = pos->getIsPlaying();
        }
    const bool wasPlaying = hostPlaying.load();
    hostBpm = bpm; hostPpq = ppq; hostPlaying = hostIsPlaying;

    // pick up a new sound, a stop or a new sampler, without blocking
    bool fresh = false, oldLoop = false, midiChanged = false;
    int oldN = 0;
    {
        const juce::SpinLock::ScopedTryLockType lock (swapLock);
        if (lock.isLocked())
        {
            if (pendingStop.exchange (false)) { playing = nullptr; freeRunning = false; }
            if (pendingStart.exchange (false))
            {
                if (playing != nullptr) { oldN = playing->audio.getNumSamples(); oldLoop = playing->loop; }
                playing = pending;
                fresh = true;
            }
            // the DAW started: bring back the last tool loop (stopped or not), when tools follow the DAW
            if (followDaw && hostIsPlaying && ! wasPlaying && armed != nullptr && (playing == nullptr || ! playing->loop)) { oldN = 0; oldLoop = false; playing = armed; fresh = true; }
            if (midiSwap.exchange (false)) { midiLoop = midiPending; midiChanged = true; }
            if (samplerSwap.exchange (false))
            {
                for (auto& v : voices) v.on = false;
                activeSampler = pendingSampler;
            }
        }
    }

    renderClip (buffer, bpm, ppq, havePpq, hostIsPlaying, wasPlaying, fresh, oldN, oldLoop);
    renderSampler (buffer, midi);
    midi.clear();
    if (midiChanged) for (int k = 0; k < 128; ++k) if (midiActive[k]) { midi.addEvent (juce::MidiMessage::noteOff (1, k), 0); midiActive[k] = false; }
    renderMidiOut (midi, buffer.getNumSamples(), bpm, ppq, havePpq, hostIsPlaying);
}

void CrateBridgeProcessor::renderMidiOut (juce::MidiBuffer& out, int numSamples, double bpm, double ppq, bool havePpq, bool hostIsPlaying)
{
    MidiLoop* m = midiLoop.get();
    const bool run = m != nullptr && hostIsPlaying && havePpq && bpm > 0.0 && m->beats > 0.0;
    if (! run)
    {   // stopped: nothing left hanging
        for (int k = 0; k < 128; ++k) if (midiActive[k]) { out.addEvent (juce::MidiMessage::noteOff (1, k), 0); midiActive[k] = false; }
        return;
    }
    const double spb = 60.0 / bpm * sr, p0 = ppq, p1 = ppq + numSamples / spb, L = m->beats;
    auto at = [&] (double t) { return juce::jlimit (0, numSamples - 1, (int) std::floor ((t - p0) * spb)); };
    const auto k0 = (juce::int64) std::floor (p0 / L) - 1, k1 = (juce::int64) std::floor (p1 / L);
    // note-offs first, so a note that ends where another starts retriggers cleanly
    for (auto k = k0; k <= k1; ++k)
        for (auto& n : m->notes)
        {
            const double off = (double) k * L + n.start + n.len;
            if (off >= p0 && off < p1 && midiActive[n.pitch]) { out.addEvent (juce::MidiMessage::noteOff (1, n.pitch), at (off)); midiActive[n.pitch] = false; }
        }
    for (auto k = k0; k <= k1; ++k)
        for (auto& n : m->notes)
        {
            const double on = (double) k * L + n.start;
            if (on >= p0 && on < p1)
            {
                if (midiActive[n.pitch]) out.addEvent (juce::MidiMessage::noteOff (1, n.pitch), at (on));
                out.addEvent (juce::MidiMessage::noteOn (1, n.pitch, juce::jlimit (0.05f, 1.0f, n.vel)), at (on));
                midiActive[n.pitch] = true;
            }
        }
}

void CrateBridgeProcessor::setMidiOut (MidiLoop::Ptr m)
{
    if (m != nullptr) for (auto& n : m->notes) n.pitch = juce::jlimit (0, 127, n.pitch);
    midiShown = m;
    if (m != nullptr) midiKeep.add (m);
    while (midiKeep.size() > 16) midiKeep.remove (0);
    const juce::SpinLock::ScopedLockType lock (swapLock);
    midiPending = m;
    midiSwap = true;
}

void CrateBridgeProcessor::renderClip (juce::AudioBuffer<float>& buffer, double bpm, double ppq, bool havePpq, bool hostIsPlaying, bool wasPlaying, bool fresh, int oldN, bool oldLoop)
{
    const int numSamples = buffer.getNumSamples();
    BridgeClip* clip = playing.get();
    if (clip == nullptr || clip->audio.getNumSamples() == 0) { sounding = false; return; }

    const int n = clip->audio.getNumSamples();
    const bool sync = syncToHost->get() && clip->loop && hostIsPlaying && havePpq && clip->beats > 0.0 && bpm > 0.0;
    double rate = 1.0;

    if (sync)
    {
        double beatPos = std::fmod (ppq, clip->beats);
        if (beatPos < 0.0) beatPos += clip->beats;
        rate = (double) n / (clip->beats * 60.0 / bpm * sr);
        readPos = beatPos / clip->beats * (double) n;
        freeRunning = false;
    }
    else
    {
        if (fresh)
        {
            // a tool re-rendering its loop carries on from the same spot, so edits don't restart it
            if (clip->keepPhase && oldLoop && oldN > 0 && freeRunning)
                readPos = std::fmod (readPos, (double) oldN) / (double) oldN * (double) n;
            else
                readPos = 0.0;
            freeRunning = true;
        }
        if (clip->loop && wasPlaying && ! hostIsPlaying) freeRunning = false;   // the DAW stopped: stop the loop too
        if (clip->loop && clip->tag != 0 && followDaw && hostIsPlaying && ! wasPlaying)
        {   // the DAW started: the tool loop starts with it, from the bar
            freeRunning = true;
            readPos = (havePpq && clip->beats > 0.0) ? std::fmod (juce::jmax (0.0, ppq), clip->beats) / clip->beats * (double) n : 0.0;
        }
        if (! freeRunning) { sounding = false; return; }
        rate = clip->rate;
    }

    const float g = gain->get();
    const int outCh = buffer.getNumChannels(), inCh = clip->audio.getNumChannels();
    for (int i = 0; i < numSamples; ++i)
    {
        if (readPos >= (double) n)
        {
            if (clip->loop) readPos = std::fmod (readPos, (double) n);
            else { freeRunning = false; break; }
        }
        const int idx = (int) readPos;
        const float frac = (float) (readPos - idx);
        const int nxt = idx + 1 < n ? idx + 1 : (clip->loop ? 0 : idx);
        for (int c = 0; c < outCh; ++c)
        {
            const float* src = clip->audio.getReadPointer (juce::jmin (c, inCh - 1));
            buffer.addSample (c, i, (src[idx] + (src[nxt] - src[idx]) * frac) * g);
        }
        readPos += rate;
    }
    playFrac = (float) (readPos / (double) juce::jmax (1, n));
    sounding = true;
}

/* ---------- the sampler: MIDI from the DAW ---------- */
void CrateBridgeProcessor::renderSampler (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int numSamples = buffer.getNumSamples();
    const float g = gain->get();
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        if (end > pos)
            for (auto& v : voices)
                if (v.on) renderVoice (v, buffer, pos, end, g);
        pos = juce::jmax (pos, end);
    };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
        if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            for (auto& v : voices) v.rel = true;
    }
    renderTo (numSamples);
}

void CrateBridgeProcessor::renderVoice (SVoice& v, juce::AudioBuffer<float>& out, int from, int to, float g)
{
    const auto& b = *v.buf;
    const int n = b.getNumSamples(), inCh = b.getNumChannels(), outCh = out.getNumChannels();
    for (int i = from; i < to; ++i)
    {
        const int idx = (int) v.pos;
        if (idx >= n - 1) { v.on = false; return; }
        if (v.rel) { v.env *= v.relCoef; if (v.env < 1.0e-4f) { v.on = false; return; } }
        else if (v.env < 1.0f) v.env = juce::jmin (1.0f, v.env + v.attInc);
        const float fr = (float) (v.pos - idx), amp = v.gain * v.env * g;
        for (int c = 0; c < outCh; ++c)
        {
            const float* x = b.getReadPointer (juce::jmin (c, inCh - 1));
            out.addSample (c, i, (x[idx] + (x[idx + 1] - x[idx]) * fr) * amp);
        }
        v.pos += v.rate;
    }
}

void CrateBridgeProcessor::noteOn (int note, float vel)
{
    auto* snd = activeSampler.get();
    if (snd == nullptr || snd->zones.isEmpty()) return;
    int zone = -1;
    double rate = 1.0;
    if (snd->mode == CrateSampler::Chromatic) { zone = 0; rate = std::pow (2.0, (note - snd->root) / 12.0); }
    else if (snd->mode == CrateSampler::Slices) zone = note - 60;
    else
    {
        zone = pk::voiceForNote (note);
        if (zone == pk::ClosedHat)   // a closed hat cuts an open one off
            for (auto& v : voices)
                if (v.on && v.zone == pk::OpenHat) { v.rel = true; v.relCoef = (float) std::exp (-6.9 / (0.015 * sr)); }
    }
    if (zone < 0 || zone >= snd->zones.size() || snd->zones[zone]->getNumSamples() < 2) return;

    SVoice* pick = nullptr;
    for (auto& v : voices) if (! v.on) { pick = &v; break; }
    if (pick == nullptr) { pick = &voices[0]; for (auto& v : voices) if (v.age < pick->age) pick = &v; }
    *pick = SVoice();
    pick->on = true;
    pick->buf = snd->zones[zone];
    pick->rate = rate;
    pick->gain = 0.25f + 0.75f * vel;
    pick->attInc = (float) (1.0 / (0.002 * sr));
    pick->relCoef = (float) std::exp (-6.9 / ((snd->mode == CrateSampler::Chromatic ? 0.12 : 0.05) * sr));
    pick->note = note;
    pick->zone = zone;
    pick->age = ++voiceAge;
    lastNote = note;
}

void CrateBridgeProcessor::noteOff (int note)
{
    auto* snd = activeSampler.get();
    if (snd == nullptr || snd->mode != CrateSampler::Chromatic) return;   // slices and drums play through, like an MPC
    for (auto& v : voices)
        if (v.on && v.note == note) v.rel = true;
}

void CrateBridgeProcessor::setSampler (CrateSampler::Ptr s, int owner)
{
    samplerOwner = owner;
    if (s == nullptr) return;
    samplerKeep.add (s);
    samplerShown = s;
    const juce::SpinLock::ScopedLockType lock (swapLock);
    pendingSampler = s;
    samplerSwap = true;
}

void CrateBridgeProcessor::samplerFromSound (const juce::var& sound)
{
    CrateSampler::Ptr s = new CrateSampler();
    auto* b = s->zones.add (new juce::AudioBuffer<float>());
    if (! readSound (juce::File (sound.getProperty ("p", "").toString()), *b)) return;
    s->name = sound.getProperty ("n", "").toString();
    s->mode = CrateSampler::Chromatic;
    // the sound plays at its own pitch on its key's note in octave 3 (C3 = 60), or on C3
    const auto k = sound.getProperty ("key", "").toString();
    const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    s->root = 60;
    for (int i = 0; i < 12; ++i) if (k == names[i]) s->root = 60 + i;
    setSampler (s, 0);
}

juce::String CrateBridgeProcessor::getSessionKey (juce::String* source) const
{
    if (manualKey.isNotEmpty())
    {
        if (source != nullptr) *source = "you";
        return manualKey;
    }
    if (liveKey.isNotEmpty() && juce::Time::currentTimeMillis() - liveT < 8000)
    {
        if (source != nullptr) *source = "Ableton Live";
        return liveKey;
    }
    if (projectKey.isNotEmpty())
    {
        if (source != nullptr) *source = "Crate";
        return projectKey;
    }
    return {};
}

BridgeClip::Ptr CrateBridgeProcessor::loadClip (const juce::var& cmd)
{
    juce::File f (cmd.getProperty ("file", "").toString());
    if (! f.existsAsFile()) return nullptr;
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples <= 0) return nullptr;

    const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60 * 12));
    const int ch = (int) juce::jlimit (1u, 2u, reader->numChannels);
    juce::AudioBuffer<float> raw (ch, len);
    reader->read (&raw, 0, len, 0, true, ch > 1);

    BridgeClip::Ptr clip = new BridgeClip();
    const double ratio = reader->sampleRate / sr;
    if (std::abs (ratio - 1.0) < 1.0e-6)
        clip->audio = std::move (raw);
    else
    {
        const int outLen = juce::jmax (1, (int) std::floor (len / ratio));
        clip->audio.setSize (ch, outLen);
        for (int c = 0; c < ch; ++c)
        {
            const float* x = raw.getReadPointer (c);
            float* y = clip->audio.getWritePointer (c);
            for (int i = 0; i < outLen; ++i)
            {
                const double t = i * ratio;
                const int j = (int) t;
                const float fr = (float) (t - j);
                const float a = x[juce::jmin (j, len - 1)], b = x[juce::jmin (j + 1, len - 1)];
                y[i] = a + (b - a) * fr;
            }
        }
    }
    clip->name = cmd.getProperty ("name", "").toString();
    clip->key = cmd.getProperty ("key", "").toString();
    clip->file = f.getFullPathName();
    clip->loop = (bool) cmd.getProperty ("loop", false);
    clip->beats = (double) cmd.getProperty ("beats", 0.0);
    clip->seq = (int) cmd.getProperty ("seq", 0);
    return clip;
}

void CrateBridgeProcessor::readCommand()
{
    auto nowFile = bridgeDir().getChildFile ("now.json");
    if (! nowFile.existsAsFile()) return;
    const auto mod = nowFile.getLastModificationTime().toMilliseconds();
    if (mod == lastNowMod) return;
    lastNowMod = mod;

    const auto cmd = juce::JSON::parse (nowFile.loadFileAsString());
    if (! cmd.isObject()) return;
    lastCommandTime = juce::Time::getCurrentTime();

    if (! (bool) cmd.getProperty ("play", true))
    {
        pendingStop = true;
        lastSeq = (int) cmd.getProperty ("seq", lastSeq);
        return;
    }
    const int seq = (int) cmd.getProperty ("seq", 0);
    if (seq == lastSeq) return;

    const auto file = cmd.getProperty ("file", "").toString();
    lastCommandFile = file.contains ("/.bridge/clip-") ? juce::String() : file;
    if (auto clip = loadClip (cmd))
    {
        lastSeq = seq;
        keepAlive.add (clip);
        shown = clip;
        const juce::SpinLock::ScopedLockType lock (swapLock);
        pending = clip;
        pendingStart = true;
    }
}

void CrateBridgeProcessor::writeHostState()
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    o->setProperty ("t", juce::Time::currentTimeMillis());
    o->setProperty ("bpm", hostBpm.load());
    o->setProperty ("playing", hostPlaying.load());
    o->setProperty ("ppq", hostPpq.load());
    o->setProperty ("sr", sr);
    o->setProperty ("id", instanceId);
    o->setProperty ("host", juce::PluginHostType().getHostDescription());
    o->setProperty ("version", 1);
    o->setProperty ("tm", timeMode.load());
    o->setProperty ("tmT", (double) timeModeT);
    bridgeDir().getChildFile ("host.json").replaceWithText (juce::JSON::toString (juce::var (o.get()), true));
}

void CrateBridgeProcessor::readLibrary()
{
    auto lib = bridgeDir().getChildFile ("library.json");
    if (lib.existsAsFile())
    {
        const auto mod = lib.getLastModificationTime().toMilliseconds();
        if (mod != lastLibMod)
        {
            lastLibMod = mod;
            auto v = juce::JSON::parse (lib.loadFileAsString());
            if (v.isObject()) { library = v; ++libVersion; }
        }
    }
    auto beat = bridgeDir().getChildFile ("crate.json");
    if (beat.existsAsFile())
    {
        const auto mod = beat.getLastModificationTime().toMilliseconds();
        if (mod != lastCrateMod)
        {
            lastCrateMod = mod;
            auto v = juce::JSON::parse (beat.loadFileAsString());
            if (v.isObject())
            {
                projectKey = v.getProperty ("key", "").toString();
                const auto t = (juce::int64) (double) v.getProperty ("tmT", 0.0);
                if (t > timeModeT) { timeModeT = t; timeMode = juce::jlimit (0, 2, (int) v.getProperty ("tm", 0)); }
            }
        }
    }
    // Crate's answer to a clip dropped on the window
    auto mres = bridgeDir().getChildFile ("match-res.json");
    if (matchSeq >= 0 && mres.existsAsFile())
    {
        auto v = juce::JSON::parse (mres.loadFileAsString());
        if (v.isObject() && (int) v.getProperty ("seq", -1) == matchSeq && (int) v.getProperty ("seen", 0) == 0)
        {
            const auto stamp = juce::String ((int) v.getProperty ("seq", -1)) + v.getProperty ("mode", "").toString();
            if (stamp != lastMatchStamp)
            {
                lastMatchStamp = stamp;
                matchPaths.clearQuick();
                if (auto* a = v.getProperty ("paths", juce::var()).getArray()) for (auto& p : *a) matchPaths.add (p.toString());
                matchName = v.getProperty ("name", "").toString();
                ++matchVersion;
            }
        }
    }
    // the key Live's Crate Key device reports
    auto live = bridgeDir().getChildFile ("live.json");
    if (live.existsAsFile())
    {
        const auto mod = live.getLastModificationTime().toMilliseconds();
        if (mod != lastLiveMod)
        {
            lastLiveMod = mod;
            auto v = juce::JSON::parse (live.loadFileAsString());
            if (v.isObject() && v.getProperty ("key", "").toString().isNotEmpty())
            {
                liveKey = v.getProperty ("key", "").toString() + ((int) v.getProperty ("minor", 0) ? " minor" : " major");
                liveT = (juce::int64) (double) v.getProperty ("t", 0.0);
            }
        }
    }
}

void CrateBridgeProcessor::requestMatch (const juce::File& clip)
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    matchSeq = (int) (juce::Time::getMillisecondCounter() % 1000000000u);
    o->setProperty ("seq", matchSeq);
    o->setProperty ("file", clip.getFullPathName());
    o->setProperty ("mode", "fits");
    bridgeDir().getChildFile ("match.json").replaceWithText (juce::JSON::toString (juce::var (o.get()), true));
}

void CrateBridgeProcessor::noteUsed (const juce::StringArray& files)
{
    auto f = bridgeDir().getChildFile ("used.json");
    juce::StringArray paths;
    auto v = juce::JSON::parse (f.existsAsFile() ? f.loadFileAsString() : juce::String());
    if (auto* a = v.getProperty ("paths", juce::var()).getArray()) for (auto& p : *a) paths.add (p.toString());
    for (auto& p : files) { paths.removeString (p); paths.add (p); }
    while (paths.size() > 3000) paths.remove (0);
    juce::Array<juce::var> arr;
    for (auto& p : paths) arr.add (p);
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    o->setProperty ("t", (double) juce::Time::currentTimeMillis());
    o->setProperty ("paths", juce::var (arr));
    f.replaceWithText (juce::JSON::toString (juce::var (o.get()), true));
}

BridgeClip::Ptr CrateBridgeProcessor::makeAudition (const juce::var& sound, double semis)
{
    const auto path = sound.getProperty ("p", "").toString();
    const int st = (int) std::round (semis);
    const int tm = sound.getProperty ("k", "") == juce::var ("loop") ? timeMode.load() : 0;
    const auto key = path + "|" + juce::String (st) + "|" + juce::String ((int) sr) + "|t" + juce::String (tm);
    {
        const juce::ScopedLock sl (cacheLock);
        if (cache.contains (key)) { cacheOrder.removeString (key); cacheOrder.add (key); return cache[key]; }
    }
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    const bool loop = sound.getProperty ("k", "") == juce::var ("loop");
    const double bpm = (double) sound.getProperty ("b", 0.0), dur = (double) sound.getProperty ("d", 0.0);
    double beats = (double) sound.getProperty ("bt", 0.0);
    if (beats <= 0.0 && loop && bpm > 0.0 && dur > 0.0) beats = juce::jmax (1.0, std::round (dur * bpm / 60.0));
    o->setProperty ("file", path);
    o->setProperty ("name", sound.getProperty ("n", ""));
    o->setProperty ("key", sound.getProperty ("key", ""));
    o->setProperty ("loop", loop && beats > 0.0);
    o->setProperty ("beats", beats);
    o->setProperty ("seq", -2);
    auto clip = loadClip (juce::var (o.get()));
    if (clip == nullptr) return nullptr;
    if (tm != 0 && clip->loop)
    {   // half or double time: stretch the loop without changing its pitch, so it spans twice (or half) the beats
        const double f = timeFactorOf (tm);
        const int n = clip->audio.getNumSamples(), outLen = juce::jmax (1, (int) std::round (n * f));
        juce::AudioBuffer<float> t (clip->audio.getNumChannels(), outLen);
        for (int c = 0; c < clip->audio.getNumChannels(); ++c)
        {
            auto y = mus::timeStretch (clip->audio.getReadPointer (c), n, outLen, sr);
            t.copyFrom (c, 0, y.data(), juce::jmin (outLen, (int) y.size()));
        }
        clip->audio = std::move (t);
        clip->beats *= f;
    }
    if (st != 0)
    {
        if (clip->loop)
        {   // loops keep their length (and so their groove) and move in pitch only
            for (int c = 0; c < clip->audio.getNumChannels(); ++c)
            {
                auto y = mus::pitchShift (clip->audio.getReadPointer (c), clip->audio.getNumSamples(), st, sr);
                clip->audio.copyFrom (c, 0, y.data(), (int) y.size());
            }
        }
        else clip->rate = std::pow (2.0, st / 12.0);
    }
    const juce::ScopedLock sl (cacheLock);
    cache.set (key, clip);
    cacheOrder.add (key);
    while (cacheOrder.size() > 40) { cache.remove (cacheOrder[0]); cacheOrder.remove (0); }
    return clip;
}

void CrateBridgeProcessor::auditionFile (const juce::var& sound, double semis)
{
    if (auto clip = makeAudition (sound, semis))
    {
        keepAlive.add (clip);
        shown = clip;
        const juce::SpinLock::ScopedLockType lock (swapLock);
        pending = clip;
        pendingStart = true;
    }
}

void CrateBridgeProcessor::prefetch (const juce::var& sound, double semis)
{
    if ((double) sound.getProperty ("d", 0.0) > 40.0) return;   // long files: don't hold them in memory
    juce::var s = sound;
    loader.addJob ([this, s, semis] { makeAudition (s, semis); });
}

bool CrateBridgeProcessor::sessionKey (int& root, bool& major) const
{
    const auto k = getSessionKey();
    root = mus::keyIndex (k.upToFirstOccurrenceOf (" ", false, false).toRawUTF8());
    major = k.containsIgnoreCase ("major");
    return root >= 0;
}

void CrateBridgeProcessor::timerCallback()
{
    readCommand();
    if (tick % 12 == 0) readLibrary();

    if (++tick % 9 == 0) writeHostState();

    // free sounds nobody plays any more (only the keep-alive list still holds them)
    for (int i = keepAlive.size(); --i >= 0;)
        if (keepAlive.getReference (i)->getReferenceCount() <= 1 && keepAlive.size() > 1)
            keepAlive.remove (i);
    for (int i = samplerKeep.size(); --i >= 0;)
        if (samplerKeep.getReference (i)->getReferenceCount() <= 1 && samplerKeep.size() > 1)
            samplerKeep.remove (i);
}

bool CrateBridgeProcessor::isCrateConnected() const
{
    auto beat = bridgeDir().getChildFile ("crate.json");
    return beat.existsAsFile() && (juce::Time::getCurrentTime() - beat.getLastModificationTime()).inSeconds() < 4.0;
}

void CrateBridgeProcessor::stopSound()
{
    pendingStop = true;
    // a stop while the DAW plays means "not this loop": it won't come back on the next play
    if (hostPlaying.load()) { const juce::SpinLock::ScopedLockType lock (swapLock); armed = nullptr; }
}

juce::File CrateBridgeProcessor::exportForDrag()
{
    auto clip = shown;
    if (clip == nullptr) return {};
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports").getChildFile ("Bridge");
    dir.createDirectory();
    auto safe = juce::File::createLegalFileName (clip->name.isNotEmpty() ? clip->name : juce::String ("Crate sound"));
    auto dest = dir.getNonexistentChildFile (safe, ".wav", false);
    juce::File src (clip->file);
    if (src.existsAsFile())
        return src.copyFileTo (dest) ? dest : juce::File();
    // made in the plugin: write what is playing
    if (clip->audio.getNumSamples() == 0) return {};
    std::unique_ptr<juce::FileOutputStream> stream (dest.createOutputStream());
    if (stream == nullptr) return {};
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer (wavFormat.createWriterFor (stream.get(), sr, (unsigned int) clip->audio.getNumChannels(), 24, {}, 0));
    if (writer == nullptr) return {};
    stream.release();   // the writer owns it now
    writer->writeFromAudioSampleBuffer (clip->audio, 0, clip->audio.getNumSamples());
    writer.reset();
    return dest;
}

bool CrateBridgeProcessor::readSound (const juce::File& f, juce::AudioBuffer<float>& out)
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    o->setProperty ("file", f.getFullPathName());
    auto clip = loadClip (juce::var (o.get()));
    if (clip == nullptr) return false;
    out.setSize (2, clip->audio.getNumSamples());
    for (int c = 0; c < 2; ++c)
        out.copyFrom (c, 0, clip->audio, juce::jmin (c, clip->audio.getNumChannels() - 1), 0, clip->audio.getNumSamples());
    return true;
}

double CrateBridgeProcessor::renderBpm() const
{
    if (hostBpm.load() > 0.0) return hostBpm.load();
    const double b = (double) library.getProperty ("bpm", 0.0);
    return b > 0.0 ? b : 120.0;
}

int CrateBridgeProcessor::currentTag() const
{
    auto c = shown;
    return (c != nullptr && sounding.load()) ? c->tag : 0;
}

void CrateBridgeProcessor::playRendered (juce::AudioBuffer<float>&& audio, const juce::String& name, bool loop, double beats, int tag)
{
    BridgeClip::Ptr clip = new BridgeClip();
    clip->tag = tag;
    clip->keepPhase = loop && tag != 0 && currentTag() == tag;
    clip->audio = std::move (audio);
    clip->name = name;
    clip->loop = loop;
    clip->beats = beats;
    clip->seq = -3;
    keepAlive.add (clip);
    shown = clip;
    const juce::SpinLock::ScopedLockType lock (swapLock);
    if (loop && tag != 0) armed = clip;
    pending = clip;
    pendingStart = true;
}

void CrateBridgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream s (destData, false);
    s.writeFloat (gain->get());
    s.writeBool (syncToHost->get());
    s.writeBool (matchKey);
    s.writeString (dismissedKey);
    s.writeString (manualKey);
    s.writeBool (followDaw);
}

void CrateBridgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream s (data, (size_t) sizeInBytes, false);
    if (sizeInBytes >= 5)
    {
        *gain = s.readFloat();
        *syncToHost = s.readBool();
        if (! s.isExhausted()) matchKey = s.readBool();
        if (! s.isExhausted()) dismissedKey = s.readString();
        if (! s.isExhausted()) manualKey = s.readString();
        if (! s.isExhausted()) followDaw = s.readBool();
    }
}

juce::AudioProcessorEditor* CrateBridgeProcessor::createEditor() { return new CrateBridgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrateBridgeProcessor(); }
