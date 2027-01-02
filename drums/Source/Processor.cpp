#include "Processor.h"
#include "Editor.h"
#include "Render.h"

namespace drum
{
static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; using F = juce::AudioParameterFloat; using A = juce::AudioParameterFloatAttributes;
    auto f = [&] (const char* id, const char* n, float lo, float hi, float def, float mid, std::function<juce::String (float, int)> t) { juce::NormalisableRange<float> r (lo, hi); if (mid > 0) r.setSkewForCentre (mid); l.add (std::make_unique<F> (juce::ParameterID (id, 1), n, r, def, A().withStringFromValueFunction (std::move (t)))); };
    f ("tune", "Tune", -12, 12, 0, 0, [] (float v, int) { return juce::String (v, 1) + " st"; });
    f ("decay", "Decay", 0.03f, 1, 1, 0, [] (float v, int) { return v > 0.995f ? juce::String ("Full") : juce::String (juce::roundToInt (v * 100)) + "%"; });
    f ("tone", "Tone", 200, 20000, 20000, 3000, [] (float v, int) { return v > 19500 ? juce::String ("Open") : v >= 1000 ? juce::String (v / 1000, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; });
    f ("vel", "Velocity", 0, 1, 0.6f, 0, [] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + "%"; });
    f ("out", "Output", -24, 6, -3, 0, [] (float v, int) { return juce::String (v, 1) + " dB"; });
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("gate", 1), "Stop at note end", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("poly", 1), "Let hits overlap", false));
    return l;
}

Processor::Processor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread (JucePlugin_Name " sound"), params (*this, nullptr, "PARAMS", layout())
{
    pTune = params.getRawParameterValue ("tune"); pDecay = params.getRawParameterValue ("decay"); pTone = params.getRawParameterValue ("tone"); pVel = params.getRawParameterValue ("vel"); pOut = params.getRawParameterValue ("out"); pGate = params.getRawParameterValue ("gate"); pPoly = params.getRawParameterValue ("poly");
    patch = makePreset (kSnare, 0);
    startThread (juce::Thread::Priority::normal);
    edited (false);
}
Processor::~Processor() { signalThreadShouldExit(); notify(); stopThread (4000); }

void Processor::mark() { past.push_back (patch); if (past.size() > 60) past.erase (past.begin()); next.clear(); }
bool Processor::undo() { if (past.empty()) return false; next.push_back (patch); patch = past.back(); past.pop_back(); ++loads; edited (true); return true; }
bool Processor::redo() { if (next.empty()) return false; past.push_back (patch); patch = next.back(); next.pop_back(); ++loads; edited (true); return true; }
void Processor::edited (bool play)
{
    { const juce::ScopedLock l (jobLock); job = patch; ++jobNo; jobPlays = jobPlays || play; }
    notify();
}
bool Processor::waitUntilReady (int ms, bool all)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
    for (;;) { { const juce::ScopedLock l (jobLock); if ((all ? allNo : doneNo) == jobNo) return true; } if (juce::Time::getMillisecondCounter() > end) return false; ready.wait (10); }
}

void Processor::run()
{
    while (! threadShouldExit())
    {
        Patch p (kSnare); int no; bool play; bool have;
        { const juce::ScopedLock l (jobLock); have = jobNo != doneNo; p = job; no = jobNo; play = jobPlays; jobPlays = false; }
        if (! have) { wait (-1); continue; }
        auto stale = [&] { const juce::ScopedLock l (jobLock); return jobNo != no; };
        auto keep = [&] (juce::AudioBuffer<float>&& a, int semis) { Hit::Ptr h = new Hit(); h->audio = std::move (a); h->semis = semis; pool.add (h); return h; };
        try
        {
            auto r = renderPatch (p, 0, true); Hit::Ptr root = keep (std::move (r.mix), 0);
            {
                std::array<Hit::Ptr, 128> fill; for (auto& h : fill) h = root;       // until each key has its own, it plays the nearest one faster or slower
                const juce::SpinLock::ScopedLockType l (bankLock); bank.swap (fill); bankFollow = p.follow; bankHome = p.home;
            }
            auto q = std::make_shared<Picture>(); q->mix.makeCopyOf (root->audio); for (int i = 0; i <= kLayers; ++i) q->part[i] = std::move (r.part[i]);
            { const juce::ScopedLock l (pictureLock); pic = q; } ++version;
            if (play) ask = p.home;
            { const juce::ScopedLock l (jobLock); doneNo = no; } ready.signal();

            if (p.follow)
                for (int d = 1; d <= 30 && ! stale() && ! threadShouldExit(); ++d)
                    for (int s : { d, -d })
                    {
                        const int n = p.home + s; if (n < 0 || n > 127) continue;
                        Hit::Ptr h = keep (renderPatch (p, (float) s).mix, s);
                        if (stale()) break;
                        const juce::SpinLock::ScopedLockType l (bankLock); bank[(size_t) n] = h;
                        if (d == 30) for (int k = n; k >= 0 && k < 128; k += s > 0 ? 1 : -1) bank[(size_t) k] = h;
                    }
            if (! stale()) { const juce::ScopedLock l (jobLock); allNo = no; } ready.signal();
        }
        catch (const std::exception&) { const juce::ScopedLock l (jobLock); doneNo = allNo = no; }
        for (int i = pool.size(); --i >= 0;) if (pool.getObjectPointerUnchecked (i)->getReferenceCount() == 1) pool.remove (i);
    }
}

// ---- playing ---------------------------------------------------------------------------------------------------
void Processor::prepareToPlay (double r, int) { sr = r; for (auto& v : voices) { v.on = false; v.hit = nullptr; } waitUntilReady (1500); }
void Processor::noteOn (int note, float vel)
{
    Hit::Ptr h; bool follow; int home; { const juce::SpinLock::ScopedLockType l (bankLock); h = bank[(size_t) note]; follow = bankFollow; home = bankHome; }
    if (h == nullptr) return;
    const bool poly = *pPoly > 0.5f; if (! poly) for (auto& v : voices) if (v.on && v.offStep == 0) v.offStep = 1.0f / (0.004f * (float) sr);
    int at = -1; for (int i = 0; i < 12 && at < 0; ++i) if (! voices[i].on) at = i; if (at < 0) { at = turn; turn = (turn + 1) % 12; }
    auto& v = voices[at]; v.hit = h; v.pos = 0; v.note = note; v.on = true; v.off = 1; v.offStep = 0; v.env = 1; std::fill (&v.z[0][0], &v.z[0][0] + 4, 0.0f);
    v.inc = kRate / sr * std::exp2 ((*pTune + (follow ? (float) (note - home - h->semis) : 0.0f)) / 12.0f);
    const float amt = *pVel; v.gain = 1.0f - amt + amt * vel * vel; 
    const float hz = *pTone * std::exp2 (-1.6f * amt * (1.0f - vel)); v.a = hz > 19000.0f ? 1.0f : 1.0f - std::exp (-juce::MathConstants<float>::twoPi * std::min (hz, (float) sr * 0.45f) / (float) sr);
    const float d = *pDecay; v.decay = d > 0.995f ? 1.0f : (float) std::exp (-5.0 * v.inc / std::max (64.0, (double) h->audio.getNumSamples() * d * d));
    lastNote = note;
}
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear(); const int n = b.getNumSamples(), ch = b.getNumChannels(); if (ch == 0) return;
    if (isNonRealtime()) waitUntilReady (20000, true);      // a bounce waits for the real thing on every key
    if (const int a = ask.exchange (-1); a >= 0) noteOn (juce::jlimit (0, 127, a), 0.95f);
    const float out = juce::Decibels::decibelsToGain (pOut->load()); float* L = b.getWritePointer (0); float* R = ch > 1 ? b.getWritePointer (1) : nullptr;
    auto play = [&] (int from, int to) {
        for (auto& v : voices)
        {
            if (! v.on) continue; const auto& a = v.hit->audio; const int len = a.getNumSamples(); const float* x[2] = { a.getReadPointer (0), a.getReadPointer (1) };
            for (int i = from; i < to; ++i)
            {
                const int k = (int) v.pos; if (k >= len) { v.on = false; break; } const float f = (float) (v.pos - k); float o[2];
                for (int c = 0; c < 2; ++c)
                {
                    const float* d = x[c]; const float p0 = k > 0 ? d[k - 1] : 0, p1 = d[k], p2 = k + 1 < len ? d[k + 1] : 0, p3 = k + 2 < len ? d[k + 2] : 0;
                    float s = ((((0.5f * (p3 - p0) + 1.5f * (p1 - p2)) * f + p0 - 2.5f * p1 + 2.0f * p2 - 0.5f * p3) * f + 0.5f * (p2 - p0)) * f + p1);
                    if (v.a < 1.0f) { v.z[c][0] += v.a * (s - v.z[c][0]); v.z[c][1] += v.a * (v.z[c][0] - v.z[c][1]); s = v.z[c][1]; }
                    o[c] = s * v.gain * v.env * v.off * out;
                }
                v.pos += v.inc; v.env *= v.decay; if (v.offStep > 0) { v.off -= v.offStep; if (v.off <= 0) { v.on = false; break; } }
                if (R != nullptr) { L[i] += o[0]; R[i] += o[1]; } else L[i] += 0.5f * (o[0] + o[1]);
            }
        }
    };
    int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); play (at, t); at = t; const auto& e = m.getMessage();
        if (e.isNoteOn()) noteOn (e.getNoteNumber(), e.getFloatVelocity());
        else if (e.isNoteOff() && *pGate > 0.5f) { for (auto& v : voices) if (v.on && v.note == e.getNoteNumber() && v.offStep == 0) v.offStep = 1.0f / (0.012f * (float) sr); }
        else if (e.isAllNotesOff() || e.isAllSoundOff()) for (auto& v : voices) if (v.on) v.offStep = 1.0f / (0.004f * (float) sr);
    }
    play (at, n); midi.clear();
    meter = std::max (meter.load() * 0.9f, b.getMagnitude (0, n));
}

// ---- samples and files -----------------------------------------------------------------------------------------
bool Processor::read (const juce::File& f, juce::AudioBuffer<float>& b, double& rate)
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 16 || r->sampleRate < 8000) return false;
    const int n = (int) std::min (r->lengthInSamples, (juce::int64) (r->sampleRate * 8)); const int c = std::min (2, (int) r->numChannels); b.setSize (c, n); if (! r->read (&b, 0, n, 0, true, c > 1)) return false; rate = r->sampleRate;
    // silence in front of the hit would make it late
    const float top = b.getMagnitude (0, n); if (top < 1.0e-5f) return false; int s = 0; while (s < n && std::abs (b.getSample (0, s)) < top * 0.004f && std::abs (b.getSample (c - 1, s)) < top * 0.004f) ++s; s = std::max (0, s - (int) (rate * 0.0003));
    int e = n; while (e > s + 64 && std::abs (b.getSample (0, e - 1)) < top * 0.0006f && std::abs (b.getSample (c - 1, e - 1)) < top * 0.0006f) --e; e = std::min (e, s + (int) (rate * 6));
    juce::AudioBuffer<float> o (c, e - s); for (int i = 0; i < c; ++i) o.copyFrom (i, 0, b, i, s, e - s); b = std::move (o); return true;
}
bool Processor::loadInto (int k, const juce::File& f, bool keepShape)
{
    if (k < 0 || k >= kLayers) return false; auto b = std::make_shared<juce::AudioBuffer<float>>(); double r = 0; if (! read (f, *b, r)) return false;
    mark(); const bool had = patch.layer[k].used(); patch.layer[k].setAudio (b, r, f.getFileNameWithoutExtension(), f.getFullPathName(), keepShape);
    if (! had) lineUp (patch, k);      // a new layer arrives already in step with the rest
    edited (true); return true;
}
juce::File Processor::step (int k, int by)
{
    auto& l = patch.layer[k]; if (l.path.startsWith ("builtin:"))
    {
        juce::StringArray n; for (auto& e : extras()) if (kSnare ? e.snare : e.kick) n.add (e.name); const int i = (n.indexOf (l.path.fromFirstOccurrenceOf (":", false, false)) + by + n.size()) % n.size();
        mark(); l.setAudio (makeExtra (n[i]), kRate, n[i], "builtin:" + n[i], true); edited (true); return {};
    }
    const juce::File f (l.path); juce::Array<juce::File> a; if (! juce::File::isAbsolutePath (l.path) || ! f.getParentDirectory().isDirectory()) return {};
    for (auto& e : juce::RangedDirectoryIterator (f.getParentDirectory(), false, "*", juce::File::findFiles | juce::File::ignoreHiddenFiles)) if (e.getFile().hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a")) a.add (e.getFile());
    struct Cmp { static int compareElements (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()); } } c; a.sort (c); if (a.isEmpty()) return {};
    int i = a.indexOf (f); for (int t = 0; t < a.size(); ++t) { i = (i + by + a.size()) % a.size(); if (loadInto (k, a[i], true)) return a[i]; } return {};
}
bool Processor::matchFrom (const juce::File& f) { juce::AudioBuffer<float> b; double r; if (! read (f, b, r)) return false; mark(); patch.design = pkit::matchDesign (patch.design, b, r); patch.name = patch.design.name = f.getFileNameWithoutExtension(); patch.designOn = true; edited (true); return true; }
void Processor::matchLayer (int k) { auto& l = patch.layer[k]; if (! l.used()) return; mark(); patch.design = pkit::matchDesign (patch.design, *l.audio, l.rate); patch.designOn = true; edited (true); }

void Processor::usePreset (int i) { const int n = (int) presets (kSnare).size(); i = ((i % n) + n) % n; mark(); const int home = patch.home; patch = makePreset (kSnare, i); patch.home = home; presetIndex = i; userPreset = {}; ++loads; edited (true); }
juce::File Processor::userFolder() const { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (JucePlugin_Name).getChildFile ("Presets"); }
juce::File Processor::hitFolder() const { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (JucePlugin_Name).getChildFile ("Hits"); }
juce::Array<juce::File> Processor::userPresets() const { juce::Array<juce::File> a; if (userFolder().isDirectory()) a = userFolder().findChildFiles (juce::File::findFiles, false, "*.cratedrum"); a.sort(); return a; }
juce::File Processor::savePreset (const juce::String& n)
{
    const auto name = juce::File::createLegalFileName (n.trim()).substring (0, 60); if (name.isEmpty()) return {}; patch.name = name; const auto f = userFolder().getChildFile (name + ".cratedrum"); userFolder().createDirectory();
    juce::TemporaryFile t (f); { juce::FileOutputStream o (t.getFile()); if (! o.openedOk()) return {}; patch.toTree().writeToStream (o); } if (! t.overwriteTargetFileWithTemporary()) return {}; userPreset = name; presetIndex = -1; return f;
}
bool Processor::openPreset (const juce::File& f)
{
    juce::FileInputStream in (f); if (! in.openedOk()) return false; const auto t = juce::ValueTree::readFromStream (in); if (! t.hasType ("DRUM")) return false;
    mark(); patch = Patch::fromTree (t, kSnare); patch.name = userPreset = f.getFileNameWithoutExtension(); presetIndex = -1; ++loads; edited (true); return true;
}
juce::File Processor::writeHit (bool keep)
{
    waitUntilReady (3000); const auto p = picture(); if (p == nullptr) return {}; const auto base = juce::File::createLegalFileName (patch.name.isEmpty() ? juce::String (JucePlugin_Name) : patch.name);
    auto dir = keep ? hitFolder() : juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (JucePlugin_Name); dir.createDirectory(); const auto f = dir.getNonexistentChildFile (base, ".wav", true);
    juce::AudioBuffer<float> a (p->mix); return pkit::writeWav (f, a, kRate) ? f : juce::File();
}

void Processor::getStateInformation (juce::MemoryBlock& m)
{
    Patch p (kSnare); if (juce::MessageManager::existsAndIsCurrentThread()) p = patch; else { const juce::ScopedLock l (jobLock); p = job; }
    juce::ValueTree t (kSnare ? "CRATESNARE" : "CRATEKICK"); t.appendChild (p.toTree(), nullptr); t.appendChild (params.copyState(), nullptr); t.setProperty ("preset", presetIndex, nullptr); t.setProperty ("user", userPreset, nullptr);
    juce::MemoryOutputStream o (m, false); t.writeToStream (o);
}
void Processor::setStateInformation (const void* d, int n)
{
    const auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.hasType (kSnare ? "CRATESNARE" : "CRATEKICK")) return;
    if (const auto s = t.getChildWithName (params.state.getType()); s.isValid()) params.replaceState (s.createCopy());
    const auto p = Patch::fromTree (t.getChildWithName ("DRUM"), kSnare); const int pi = t.getProperty ("preset", -1); const auto us = t.getProperty ("user").toString();
    auto set = [this, p, pi, us] { patch = p; presetIndex = pi; userPreset = us; past.clear(); next.clear(); ++loads; };
    if (juce::MessageManager::existsAndIsCurrentThread()) set(); else juce::MessageManager::callAsync ([w = juce::WeakReference<Processor> (this), set] { if (w != nullptr) set(); });
    { const juce::ScopedLock l (jobLock); job = p; ++jobNo; } notify();
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace drum

#ifndef CRATE_EMBEDDED
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new drum::Processor(); }
#endif
