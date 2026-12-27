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
    for (int i = 0; i < bfx::NM; ++i)
        addParameter (macro[i] = new juce::AudioParameterFloat (juce::ParameterID { "macro" + juce::String (i + 1), 1 }, "Macro " + juce::String (i + 1), 0.0f, 1.0f, 0.0f));
    formats.registerBasicFormats();
    instanceId = juce::Uuid().toString().substring (0, 8);
    bridgeDir().createDirectory();
    // open with sounds straight away: Crate's list if it's there, otherwise the last good copy this plugin kept
    for (auto f : { bridgeDir().getChildFile ("library.json"), libCache() })
        if (f.existsAsFile())
        {
            auto v = juce::JSON::parse (f.loadFileAsString());
            if (auto* a = v.getProperty ("sounds", juce::var()).getArray())
                if (a->size() > 0) { library = v; ++libVersion; if (f == bridgeDir().getChildFile ("library.json")) lastLibMod = f.getLastModificationTime().toMilliseconds(); break; }
        }
    startTimer (20);
}

CrateBridgeProcessor::~CrateBridgeProcessor() { *alive = false; stopTimer(); auditioner.removeAllJobs (true, 2000); loader.removeAllJobs (true, 2000); }

bool CrateBridgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void CrateBridgeProcessor::prepareToPlay (double sampleRate, int block)
{
    fxEngine.prepare (sampleRate, juce::jmax (512, block));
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
            if (stopAllReq.exchange (false)) { playing = nullptr; freeRunning = false; for (auto& v : voices) v.on = false; heldN = 0; midiLoop = nullptr; midiChanged = true; fxEngine.reset(); }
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
    keyState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);   // clicks on the window's keyboard join the DAW's notes
    renderSampler (buffer, midi);
    {
        float mv[bfx::NM];
        for (int i = 0; i < bfx::NM; ++i) mv[i] = macro[i] != nullptr ? macro[i]->get() : 0.0f;
        fxEngine.process (buffer, fx, mv, bpm > 0.0 ? bpm : 120.0);
    }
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
    const double fadeN = juce::jmax (16.0, 0.003 * sr);   // 3 ms: a sample end that cuts mid-wave doesn't click
    for (int i = from; i < to; ++i)
    {
        if (v.loopOn && v.pos >= v.lb && v.lb > v.la + 32.0) v.pos = v.la + std::fmod (v.pos - v.la, v.lb - v.la);
        const int idx = (int) v.pos;
        if (idx >= n - 1 || (! v.loopOn && v.pos >= v.endPos)) { v.on = false; return; }
        if (v.rel) { v.env *= v.relCoef; if (v.env < 1.0e-4f) { v.on = false; return; } }
        else if (v.stage == 0) { v.env += v.attInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
        else if (v.stage == 1) { v.env -= v.decInc; if (v.env <= v.sus) { v.env = v.sus; v.stage = 2; } }
        float edge = 1.0f;
        if (! v.loopOn && v.endPos - v.pos < fadeN) edge = (float) juce::jmax (0.0, (v.endPos - v.pos) / fadeN);
        const float fr = (float) (v.pos - idx), amp = v.gain * v.env * g * edge;
        for (int c = 0; c < outCh; ++c)
        {
            const float* x = b.getReadPointer (juce::jmin (c, inCh - 1));
            out.addSample (c, i, (x[idx] + (x[idx + 1] - x[idx]) * fr) * amp);
        }
        if (v.glide > 0.0) v.rate = v.target + (v.rate - v.target) * v.glide;
        v.pos += v.rate;
    }
}

void CrateBridgeProcessor::noteOn (int note, float vel)
{
    // learn the key from what's played: recent notes weigh more
    for (auto& w : pcWeight) w = w.load() * 0.985f;
    pcWeight[note % 12] = pcWeight[note % 12].load() + vel;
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
    const bool chrom = snd->mode == CrateSampler::Chromatic;
    const int maxV = juce::jlimit (1, 16, smpVoices.load());
    const double glideT = smpGlide.load();
    const double gcoef = glideT > 0.0005 ? std::exp (-1.0 / (glideT * sr / 4.6)) : 0.0;
    if (chrom) { if (heldN < 16) heldStack[heldN++] = note; }

    // mono: one voice; with legato a held note slides to the new pitch without restarting
    if (chrom && maxV == 1)
        for (auto& v : voices)
            if (v.on && ! v.rel && v.zone == zone)
            {
                if (smpLegato.load() && gcoef > 0.0) { v.target = rate; v.glide = gcoef; v.note = note; lastNote = note; return; }
                if (smpLegato.load()) { v.rate = v.target = rate; v.note = note; lastNote = note; return; }
            }
    double fromRate = -1.0;
    if (chrom && maxV == 1) for (auto& v : voices) if (v.on) { fromRate = v.rate; v.rel = true; v.relCoef = (float) std::exp (-6.9 / (0.004 * sr)); }

    int active = 0;
    for (auto& v : voices) if (v.on && ! v.rel) ++active;
    while (active >= maxV)
    {   // too many voices: the oldest one fades out fast
        SVoice* old = nullptr;
        for (auto& v : voices) if (v.on && ! v.rel && (old == nullptr || v.age < old->age)) old = &v;
        if (old == nullptr) break;
        old->rel = true; old->relCoef = (float) std::exp (-6.9 / (0.004 * sr)); --active;
    }
    SVoice* pick = nullptr;
    for (auto& v : voices) if (! v.on) { pick = &v; break; }
    if (pick == nullptr) { pick = &voices[0]; for (auto& v : voices) if (v.age < pick->age) pick = &v; }
    *pick = SVoice();
    const int len = snd->zones[zone]->getNumSamples();
    pick->on = true;
    pick->buf = snd->zones[zone];
    pick->target = rate;
    pick->rate = (fromRate > 0.0 && gcoef > 0.0) ? fromRate : rate;
    pick->glide = gcoef;
    pick->gain = 0.25f + 0.75f * vel;
    pick->mode = chrom ? smpPlay.load() : 0;
    pick->pos = chrom ? juce::jlimit (0.0, (double) len - 2.0, smpStart.load() * (double) len) : 0.0;
    pick->endPos = (double) len - 1.0;
    pick->loopOn = chrom && pick->mode == 2;
    pick->la = juce::jlimit (0.0, (double) len - 2.0, smpLoopA.load() * (double) len);
    pick->lb = juce::jlimit (pick->la + 1.0, (double) len - 1.0, smpLoopB.load() * (double) len);
    const double A = chrom ? juce::jmax (0.001, (double) smpA.load()) : 0.001;
    pick->attInc = (float) (1.0 / (A * sr));
    pick->sus = chrom ? juce::jlimit (0.0f, 1.0f, smpS.load()) : 1.0f;
    pick->decInc = (float) ((1.0 - pick->sus) / (juce::jmax (0.005, (double) smpD.load()) * sr));
    pick->relCoef = (float) std::exp (-6.9 / ((chrom ? juce::jmax (0.01, (double) smpR.load()) : 0.05) * sr));
    pick->note = note;
    pick->zone = zone;
    pick->age = ++voiceAge;
    lastNote = note;
}

void CrateBridgeProcessor::noteOff (int note)
{
    auto* snd = activeSampler.get();
    if (snd == nullptr || snd->mode != CrateSampler::Chromatic) return;   // slices and drums play through, like an MPC
    for (int k = 0; k < heldN; ++k) if (heldStack[k] == note) { for (int j = k; j < heldN - 1; ++j) heldStack[j] = heldStack[j + 1]; --heldN; break; }
    if (smpVoices.load() == 1 && smpLegato.load() && heldN > 0)
    {   // mono legato: let go of the top note and it slides back to the one still held
        const int back = heldStack[heldN - 1];
        for (auto& v : voices)
            if (v.on && ! v.rel && v.note == note)
            {
                v.target = std::pow (2.0, (back - snd->root) / 12.0);
                if (v.glide <= 0.0) v.rate = v.target;
                v.note = back;
            }
        return;
    }
    for (auto& v : voices)
        if (v.on && v.note == note && v.mode != 0) v.rel = true;   // one-shot notes play to the end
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
    if (keyFromMidi.load() && midiKey.isNotEmpty())
    {
        if (source != nullptr) *source = "your MIDI";
        return midiKey;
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

void CrateBridgeProcessor::takeLibrary (const juce::var& v, juce::int64 mod)
{
    auto* a = v.getProperty ("sounds", juce::var()).getArray();
    if (! v.isObject() || a == nullptr) return;   // caught Crate mid-write: try again next time (lastLibMod stays put)
    lastLibMod = mod;
    // an empty list while we already have sounds is Crate still starting up: keep what we have
    auto* had = library.getProperty ("sounds", juce::var()).getArray();
    if (a->isEmpty() && had != nullptr && ! had->isEmpty()) return;
    library = v;
    ++libVersion;
    if (! a->isEmpty())
    {
        libCache().getParentDirectory().createDirectory();
        juce::File src = bridgeDir().getChildFile ("library.json");
        src.copyFileTo (libCache());
    }
}

void CrateBridgeProcessor::readLibrary()
{
    auto lib = bridgeDir().getChildFile ("library.json");
    if (lib.existsAsFile())
    {
        const auto mod = lib.getLastModificationTime().toMilliseconds();
        if (mod != lastLibMod && ! libParsing.load())
        {   // a big library is parsed off the UI thread, so the window never stalls
            libParsing = true;
            loader.addJob ([this, lib, mod, live = alive]
            {
                auto v = juce::JSON::parse (lib.loadFileAsString());
                juce::MessageManager::callAsync ([this, v, mod, live]
                {
                    if (! live->load()) return;
                    takeLibrary (v, mod);
                    libParsing = false;
                });
            });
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

// how many beats a loop from the library lasts, counted at half or double when that is nearer the session's tempo
double CrateBridgeProcessor::loopBeats (const juce::var& sound) const
{
    if (sound.getProperty ("k", "") != juce::var ("loop")) return 0.0;
    const double nat = (double) sound.getProperty ("b", 0.0), dur = (double) sound.getProperty ("d", 0.0);
    double beats = (double) sound.getProperty ("bt", 0.0);
    if (beats <= 0.0 && nat > 0.0 && dur > 0.0) beats = juce::jmax (1.0, std::round (dur * nat / 60.0));
    return (int) sound.getProperty ("ex", 0) != 0 ? beats : mus::foldBeats (beats, nat, renderBpm());
}

BridgeClip::Ptr CrateBridgeProcessor::makeAudition (const juce::var& sound, double semis)
{
    const auto path = sound.getProperty ("p", "").toString();
    const int st = (int) std::round (semis);
    const int tm = sound.getProperty ("k", "") == juce::var ("loop") ? timeMode.load() : 0;
    const auto key = path + "|" + juce::String (st) + "|" + juce::String ((int) sr) + "|t" + juce::String (tm) + "|b" + juce::String (loopBeats (sound));
    {
        const juce::ScopedLock sl (cacheLock);
        if (cache.contains (key)) { cacheOrder.removeString (key); cacheOrder.add (key); return cache[key]; }
    }
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    const bool loop = sound.getProperty ("k", "") == juce::var ("loop");
    const double beats = loopBeats (sound);
    o->setProperty ("file", path);
    o->setProperty ("name", sound.getProperty ("n", ""));
    o->setProperty ("key", sound.getProperty ("key", ""));
    o->setProperty ("loop", loop && beats > 0.0);
    o->setProperty ("beats", beats);
    o->setProperty ("seq", -2);
    auto clip = loadClip (juce::var (o.get()));
    if (clip == nullptr) return nullptr;
    const auto inst = sound.getProperty ("i", "").toString();
    const bool drums = inst == "Drums" || inst == "Percussion";
    if (tm != 0 && clip->loop)
    {   // half or double time: stretch the loop without changing its pitch, so it spans twice (or half) the beats
        const double f = timeFactorOf (tm);
        const int n = clip->audio.getNumSamples(), outLen = juce::jmax (1, (int) std::round (n * f));
        mus::stretchBuffer (clip->audio, outLen, sr, drums);
        clip->beats *= f;
    }
    if (st != 0)
    {
        if (clip->loop)
        {   // loops keep their length (and so their groove) and move in pitch only
            mus::pitchBuffer (clip->audio, st, sr, drums);   // left and right stay locked together
        }
        else clip->rate = std::pow (2.0, st / 12.0);
    }
    const juce::ScopedLock sl (cacheLock);
    cache.set (key, clip);
    cacheOrder.add (key);
    while (cacheOrder.size() > 40) { cache.remove (cacheOrder[0]); cacheOrder.remove (0); }
    return clip;
}

void CrateBridgeProcessor::startClip (BridgeClip::Ptr clip)
{
    keepAlive.add (clip);
    shown = clip;
    const juce::SpinLock::ScopedLockType lock (swapLock);
    pending = clip;
    pendingStart = true;
}

void CrateBridgeProcessor::auditionFile (const juce::var& sound, double semis)
{
    // already loaded: play now. Otherwise load on a worker thread so the window keeps moving, and only the last click plays
    const int my = ++auditionSeq;
    {
        const auto path = sound.getProperty ("p", "").toString();
        const int tm = sound.getProperty ("k", "") == juce::var ("loop") ? timeMode.load() : 0;
        const auto key = path + "|" + juce::String ((int) std::round (semis)) + "|" + juce::String ((int) sr) + "|t" + juce::String (tm) + "|b" + juce::String (loopBeats (sound));
        BridgeClip::Ptr hit;
        { const juce::ScopedLock sl (cacheLock); if (cache.contains (key)) hit = cache[key]; }
        if (hit != nullptr) { startClip (hit); return; }
    }
    juce::var s = sound;
    auditioner.addJob ([this, s, semis, my, live = alive]
    {
        if (auditionSeq.load() != my) return;   // a newer click already
        auto clip = makeAudition (s, semis);
        if (clip == nullptr) return;
        juce::MessageManager::callAsync ([this, clip, my, live] { if (live->load() && auditionSeq.load() == my) startClip (clip); });
    });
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
    if (++tick % 50 == 0) updateMidiKey();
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

void CrateBridgeProcessor::stopAll()
{
    stopAllReq = true;
    pendingStop = true;
    const juce::SpinLock::ScopedLockType lock (swapLock);
    armed = nullptr;
    midiShown = nullptr;
}

void CrateBridgeProcessor::updateMidiKey()
{   // Krumhansl-Schmuckler: the key whose profile best matches the notes played
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float mi[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    float w[12], tot = 0.0f;
    for (int i = 0; i < 12; ++i) { w[i] = pcWeight[i].load(); tot += w[i]; }
    if (tot < 6.0f) return;   // not enough played yet
    auto corr = [&] (const float* prof, int root)
    {
        float mx = 0, my = 0; for (int i = 0; i < 12; ++i) { mx += w[i]; my += prof[i]; } mx /= 12; my /= 12;
        float sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; ++i) { const float x = w[(i + root) % 12] - mx, y = prof[i] - my; sxy += x * y; sxx += x * x; syy += y * y; }
        return sxy / std::sqrt (sxx * syy + 1.0e-9f);
    };
    const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    float best = -2.0f; juce::String k;
    for (int r = 0; r < 12; ++r)
    {
        const float a1 = corr (maj, r), a2 = corr (mi, r);
        if (a1 > best) { best = a1; k = juce::String (names[r]) + " major"; }
        if (a2 > best) { best = a2; k = juce::String (names[r]) + " minor"; }
    }
    if (best > 0.55f) midiKey = k;
}

void CrateBridgeProcessor::printAudio (juce::AudioBuffer<float>& b, bool loop)
{
    const int n = b.getNumSamples();
    if (n <= 0) return;
    if (b.getNumChannels() < 2) { juce::AudioBuffer<float> t (2, n); t.copyFrom (0, 0, b, 0, 0, n); t.copyFrom (1, 0, b, 0, 0, n); b = std::move (t); }
    b.applyGain (gain->get());
    bool anyFx = false;
    for (auto& s : fx.slots) if (s.type.load() != bfx::None && s.on.load()) anyFx = true;
    if (anyFx && ! fx.bypass.load())
    {   // run the chain offline; a loop goes round twice so its tail wraps into the start
        bfx::Engine e;
        e.prepare (sr, 4096);
        float mv[bfx::NM];
        for (int i = 0; i < bfx::NM; ++i) mv[i] = macro[i] != nullptr ? macro[i]->get() : 0.0f;
        const double bpm = hostBpm.load() > 0.0 ? hostBpm.load() : 120.0;
        const int passes = loop ? 2 : 1, tail = loop ? 0 : (int) (sr * 2.0);
        juce::AudioBuffer<float> w (2, n * passes + tail);
        w.clear();
        for (int p = 0; p < passes; ++p) for (int c = 0; c < 2; ++c) w.copyFrom (c, p * n, b, c, 0, n);
        for (int at = 0; at < w.getNumSamples(); at += 4096)
        {
            const int len = juce::jmin (4096, w.getNumSamples() - at);
            juce::AudioBuffer<float> blk (w.getArrayOfWritePointers(), 2, at, len);
            e.process (blk, fx, mv, bpm);
        }
        if (loop) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, w, c, n, n); }
        else
        {   // keep the effect tail, trimmed where it falls silent
            int end = w.getNumSamples();
            while (end > n && w.getMagnitude (end - 1, 1) < 1.0e-4f) --end;
            b.setSize (2, end, false, false, true);
            for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, w, c, 0, end);
        }
    }
    const float m = b.getMagnitude (0, b.getNumSamples());
    if (m > 0.999f) b.applyGain (0.999f / m);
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
    bool anyFx = false;
    for (auto& s : fx.slots) if (s.type.load() != bfx::None && s.on.load()) anyFx = true;
    // untouched files go out as they are; with the plugin's volume or effects in play, what you hear is printed
    if (src.existsAsFile() && ! anyFx && std::abs (gain->get() - 1.0f) < 0.01f)
        return src.copyFileTo (dest) ? dest : juce::File();
    if (clip->audio.getNumSamples() == 0) return {};
    juce::AudioBuffer<float> printed;
    printed.makeCopyOf (clip->audio);
    printAudio (printed, clip->loop);
    std::unique_ptr<juce::FileOutputStream> stream (dest.createOutputStream());
    if (stream == nullptr) return {};
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer (wavFormat.createWriterFor (stream.get(), sr, (unsigned int) printed.getNumChannels(), 32, {}, 0));
    if (writer == nullptr) return {};
    stream.release();   // the writer owns it now
    writer->writeFromAudioSampleBuffer (printed, 0, printed.getNumSamples());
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
    // v2: effects, macros and the sampler's settings
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    o->setProperty ("fx", fx.toVar());
    o->setProperty ("smp", juce::Array<juce::var> { smpPlay.load(), smpVoices.load(), smpA.load(), smpD.load(), smpS.load(), smpR.load(), smpGlide.load(), smpStart.load(), smpLoopA.load(), smpLoopB.load(), smpLegato.load() });
    { juce::Array<juce::var> mc; for (auto* m : macro) mc.add (m != nullptr ? m->get() : 0.0f); o->setProperty ("mac", mc); }
    o->setProperty ("kmidi", keyFromMidi.load());
    o->setProperty ("flt", showFilters);
    o->setProperty ("ui", juce::Array<juce::var> { uiTab, uiW, uiH, uiToolW, uiSplit });
    s.writeString (juce::JSON::toString (juce::var (o.get()), true));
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
        if (! s.isExhausted())
        {
            const auto v = juce::JSON::parse (s.readString());
            fx.fromVar (v.getProperty ("fx", juce::var()));
            if (auto* a = v.getProperty ("smp", juce::var()).getArray())
                if (a->size() >= 11)
                {
                    smpPlay = (int) a->getReference (0); smpVoices = (int) a->getReference (1); smpA = (float) (double) a->getReference (2); smpD = (float) (double) a->getReference (3);
                    smpS = (float) (double) a->getReference (4); smpR = (float) (double) a->getReference (5); smpGlide = (float) (double) a->getReference (6); smpStart = (float) (double) a->getReference (7);
                    smpLoopA = (float) (double) a->getReference (8); smpLoopB = (float) (double) a->getReference (9); smpLegato = (bool) a->getReference (10);
                }
            if (auto* mc = v.getProperty ("mac", juce::var()).getArray()) for (int i = 0; i < bfx::NM && i < mc->size(); ++i) if (macro[i] != nullptr) *macro[i] = juce::jlimit (0.0f, 1.0f, (float) (double) mc->getReference (i));
            keyFromMidi = (bool) v.getProperty ("kmidi", false);
            showFilters = (bool) v.getProperty ("flt", true);
            if (auto* u = v.getProperty ("ui", juce::var()).getArray()) if (u->size() >= 5) { uiTab = juce::jlimit (0, 6, (int) u->getReference (0)); uiW = juce::jlimit (560, 2200, (int) u->getReference (1)); uiH = juce::jlimit (560, 1800, (int) u->getReference (2)); uiToolW = juce::jlimit (0, 1600, (int) u->getReference (3)); uiSplit = (bool) u->getReference (4); }
        }
    }
}

juce::AudioProcessorEditor* CrateBridgeProcessor::createEditor() { return new CrateBridgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrateBridgeProcessor(); }
