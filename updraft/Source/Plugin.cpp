#include "Plugin.h"
using namespace juce;

UpdraftProcessor::UpdraftProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), Thread ("Updraft")
{
    s = up::preset (0).s; for (int i = 0; i < up::Macros; ++i) { addParameter (macros[(size_t) i] = new AudioParameterFloat (ParameterID { "macro" + String (i + 1), 1 }, up::kMacro[i], NormalisableRange<float> (0, 1), s.m[i], AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; }))); macros[(size_t) i]->addListener (this); }
    addParameter (volume = new AudioParameterFloat (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (0, 1.5f), 1.0f, AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.001f ? String ("Off") : String (Decibels::gainToDecibels (v), 1) + " dB"; }))); rescan(); startThread (Thread::Priority::high); startTimer (100);
}
UpdraftProcessor::~UpdraftProcessor() { stopTimer(); for (auto* m : macros) m->removeListener (this); stopThread (6000); live = nullptr; for (auto& x : byNote) x = nullptr; }
void UpdraftProcessor::prepareToPlay (double r, int) { if (r != rate.load()) { rate = r; for (auto& v : voices) v.on = false; askRender(); } }

// ---- making the sound ----------------------------------------------------------------------------------------------------------
std::shared_ptr<Shot> UpdraftProcessor::make (int part, double r, double t, float shift) const
{
    up::State q; std::array<std::shared_ptr<const OwnSample>, up::Layers> o; int only; { const ScopedLock l (lock); q = s; o = own; only = solo; } q.shift = shift; if (only >= 0) for (int i = 0; i < up::Layers; ++i) if (i != only) q.l[i].on = false; up::Sample S[up::Layers]; for (int i = 0; i < up::Layers; ++i) if (auto& x = o[(size_t) i]) S[i] = { x->b.getReadPointer (0), x->b.getReadPointer (1), x->b.getNumSamples(), (float) x->rate };
    auto k = std::make_shared<Shot>(); const int n = jmax (64, up::lengthOf (q, (float) r, (float) t)); k->b.setSize (2, n); k->rate = r; k->bpm = t; HeapBlock<float> mem ((size_t) up::workFloats (n)); up::render (q, (float) r, (float) t, S, k->b.getWritePointer (0), k->b.getWritePointer (1), n, mem, k->info, part); return k;
}
void UpdraftProcessor::retire (std::shared_ptr<const Shot> x) { if (x != nullptr) old.push_back ({ std::move (x), blocks.load() }); }
void UpdraftProcessor::run()
{
    while (! threadShouldExit())
    {
        if (done.load() == wanted.load() && (! follow.load() || noteReady (lastNote.load()))) { wait (200); if (done.load() == wanted.load() && ! follow.load()) continue; }
        if (done.load() != wanted.load()) { const int v = wanted.load(); auto k = make (0, rate.load(), bpm.load()); k->version = v; madeBpm = k->bpm; { const ScopedLock l (shotLock); retire (newest); newest = k; live = k.get(); } done = v; sendChangeMessage(); }
        if (! follow.load()) continue;
        // the note you last played first, then its neighbours, outwards. A change starts it over
        const int v = done.load(), root = state().root, many = newest != nullptr ? jlimit (5, 25, (int) (90.0e6 / (8.0 * newest->b.getNumSamples()))) : 5; for (int d = 0; d < many && ! threadShouldExit() && wanted.load() == v && follow.load(); ++d)
        {
            const int mid = lastNote.load(), n = mid + (d & 1 ? (d + 1) / 2 : -d / 2); if (n < 0 || n > 127) continue; if (noteShots[(size_t) n] != nullptr && noteShots[(size_t) n]->version == v) continue;
            auto k = make (0, rate.load(), bpm.load(), shiftFor (n, root)); k->version = v; { const ScopedLock l (shotLock); retire (noteShots[(size_t) n]); noteShots[(size_t) n] = k; byNote[(size_t) n] = k.get(); } if (lastNote.load() != mid) d = -1;
        }
        // notes far from where you are now don't take up memory
        { const ScopedLock l (shotLock); for (int n = 0; n < 128; ++n) if (noteShots[(size_t) n] != nullptr && (std::abs (n - lastNote.load()) > many / 2 + 3 || noteShots[(size_t) n]->version != done.load())) { if (std::abs (n - lastNote.load()) <= 12 && wanted.load() != v) continue; byNote[(size_t) n] = nullptr; retire (noteShots[(size_t) n]); noteShots[(size_t) n] = nullptr; } }
    }
}
void UpdraftProcessor::timerCallback()
{
    { const ScopedLock l (shotLock); const auto b = blocks.load(); old.erase (std::remove_if (old.begin(), old.end(), [&] (auto& x) { return x.first.use_count() == 1 && b - x.second > 120; }), old.end()); while (old.size() > 48) old.erase (old.begin()); } if (std::abs (bpm.load() - madeBpm) > 0.01 && ! working()) askRender();
}
void UpdraftProcessor::parameterValueChanged (int i, float v) { if (quiet || i < 0 || i >= up::Macros) return; { const ScopedLock l (lock); if (s.m[i] == v) return; s.m[i] = v; } askRender(); sendChangeMessage(); }
void UpdraftProcessor::setState (const up::State& q) { { const ScopedLock l (lock); s = q; } follow = q.follow; gate = q.gate; plays = q.plays; quiet = true; for (int i = 0; i < up::Macros; ++i) if (std::abs (macros[(size_t) i]->get() - q.m[i]) > 1e-5f) macros[(size_t) i]->setValueNotifyingHost (q.m[i]); quiet = false; askRender(); }
void UpdraftProcessor::use (int i) { auto q = up::preset (i).s; const auto was = state(); q.root = was.root; q.major = was.major; up::Ui::keepKeys (was, q); current = i; mineAt = -1; title = up::preset (i).name; solo = -1; setState (q); updateHostDisplay (ChangeDetails().withProgramChanged (true)); sendChangeMessage(); }

// ---- playing ----------------------------------------------------------------------------------------------------------------------
void UpdraftProcessor::play (int part) { ask = part; }
void UpdraftProcessor::start (int part, float gain, int note, const Shot* k, int from, float fadeIn)
{
    if (k == nullptr) return; Voice* v = &voices[0]; for (auto& x : voices) if (! x.on) { v = &x; break; } const int n = k->b.getNumSamples(), pk = k->info.peak; v->shot = k; v->part = part; v->note = note; v->at = from >= 0 ? from : part == 2 ? pk : 0; v->end = part == 1 && pk > 0 ? pk : n; v->gain = gain; v->fade = fadeIn > 0 ? 0.0f : 1.0f; v->step = fadeIn > 0 ? 1 / fadeIn : 0; v->held = true; v->on = true;
}
void UpdraftProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int N = b.getNumSamples(); b.clear(); if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto t = p->getBpm()) if (*t > 20 && *t < 400) bpm = *t; const Shot* k = live.load(); if (k != nullptr && k->rate != rate.load()) k = nullptr; const float down = (float) (-1 / (0.02 * rate.load())), quick = (float) (0.03 * rate.load());
    const int a = ask.exchange (-1); if (a >= 0) { for (auto& v : voices) if (v.on) v.step = down; if (a < 3) start (a, 1, -1, k, -1, 0); else if (a == 8) { const Shot* x = demo.load(); if (x != nullptr && x->rate == rate.load()) start (0, 0.9f, -2, x, -1, 0); } } if (isNonRealtime() && done.load() != wanted.load()) for (int i = 0; i < 400 && done.load() != wanted.load(); ++i) { notify(); Thread::sleep (5); } const bool keys = follow.load(); const auto shotOf = [&] (int note) -> const Shot* { if (note < 0 || ! keys) return k; const Shot* x = byNote[(size_t) note].load(); return x != nullptr && x->rate == rate.load() ? x : nullptr; };
    // a note whose sound wasn't finished yet starts the moment it is
    if (const int w = waitNote.load(); w >= 0) { if (! keys) waitNote = -1; else if (const Shot* x = shotOf (w)) { start (plays.load(), waitGain.load(), w, x, -1, 0); waitNote = -1; } }
    // a changed sound carries on from where the last one was
    for (auto& v : voices) if (v.on && v.note != -2 && v.step >= 0) if (const Shot* k2 = shotOf (v.note); k2 != nullptr && v.shot != k2) { const Shot* const k = k2; const double was = v.shot->info.peak > 0 ? (double) v.at / v.shot->info.peak : -1; const int n = k->b.getNumSamples(); int to = was >= 0 && was < 1 && k->info.peak > 0 ? (int) (was * k->info.peak) : k->info.peak + (v.at - v.shot->info.peak); const int part = v.part, note = v.note; const float g = v.gain; v.step = down; if (to >= 0 && to < n) start (part, g, note, k, to, quick); break; }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); auto run = [&] (int from, int to) { for (auto& v : voices) { if (! v.on) continue; const int m = jmin (to - from, v.end - v.at); const float *x = v.shot->b.getReadPointer (0) + v.at, *y = v.shot->b.getReadPointer (1) + v.at; for (int i = 0; i < m; ++i) { v.fade += v.step; if (v.fade > 1) { v.fade = 1; v.step = 0; } if (v.fade < 0) { v.on = false; break; } L[from + i] += x[i] * v.gain * v.fade; R[from + i] += y[i] * v.gain * v.fade; } v.at += m; if (v.at >= v.end) v.on = false; } };
    int at = 0; for (const auto q : midi) { const auto m = q.getMessage(); const int p = jlimit (at, N, q.samplePosition); run (at, p); at = p; if (m.isNoteOn()) { for (auto& v : voices) if (v.on) v.step = down; const int n = m.getNoteNumber(), c = n % 12; const float g = 0.35f + 0.65f * m.getFloatVelocity(); lastNote = n; if (! keys) start (c == 2 ? 1 : c == 4 ? 2 : 0, g, n, k, -1, 0); else { if (isNonRealtime()) for (int i = 0; i < 600 && shotOf (n) == nullptr; ++i) { notify(); Thread::sleep (5); } if (const Shot* x = shotOf (n)) { start (plays.load(), g, n, x, -1, 0); waitNote = -1; } else { waitGain = g; waitNote = n; } notify(); } } else if (m.isNoteOff()) { if (gate.load()) { for (auto& v : voices) if (v.on && v.note == m.getNoteNumber() && v.step >= 0) v.step = down * 0.25f; if (waitNote.load() == m.getNoteNumber()) waitNote = -1; } } else if (m.isAllNotesOff() || m.isAllSoundOff()) { waitNote = -1; for (auto& v : voices) if (v.on) v.step = down; } } run (at, N); midi.clear();
    const float g = volume->get(); b.applyGainRamp (0, N, vol, g); vol = g; float h = -1; for (auto& v : voices) if (v.on && v.step >= 0 && v.note != -2) h = (float) v.at / (float) v.shot->b.getNumSamples(); head = h; ++blocks;
}

// ---- your own sounds ------------------------------------------------------------------------------------------------------------------
bool UpdraftProcessor::loadSample (int i, const File& f)
{
    AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 100) return false; auto o = std::make_shared<OwnSample>(); const int n = (int) jmin<int64> (r->lengthInSamples, (int64) (r->sampleRate * 30)); o->b.setSize (2, n); r->read (&o->b, 0, n, 0, true, true); if (r->numChannels == 1) o->b.copyFrom (1, 0, o->b, 0, 0, n); o->rate = r->sampleRate; o->name = f.getFileNameWithoutExtension(); const float p = o->b.getMagnitude (0, n); if (p > 0.001f) o->b.applyGain (0.9f / p);
    { MemoryBlock mb; FlacAudioFormat F; if (auto* w = F.createWriterFor (new MemoryOutputStream (mb, false), o->rate, 2, 16, {}, 5)) { w->writeFromAudioSampleBuffer (o->b, 0, n); delete w; o->flac = mb; } } { const ScopedLock l (lock); own[(size_t) i] = o; s.l[i].on = true; s.l[i].type = i < up::Rises ? (int) up::OwnRise : (int) up::OwnHit; } askRender(); sendChangeMessage(); return true;
}
bool UpdraftProcessor::audition (const File& f)
{
    AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 64) return false; const int n = (int) jmin<int64> (r->lengthInSamples, (int64) (r->sampleRate * 12)); AudioBuffer<float> a (2, n); r->read (&a, 0, n, 0, true, true); if (r->numChannels == 1) a.copyFrom (1, 0, a, 0, 0, n); auto k = std::make_shared<Shot>(); const double ratio = r->sampleRate / rate.load(); const int out = jmax (64, (int) (n / ratio) - 2); k->b.setSize (2, out); k->rate = rate.load(); for (int c = 0; c < 2; ++c) { LinearInterpolator I; I.process (ratio, a.getReadPointer (c), k->b.getWritePointer (c), out, n, 0); } const float p = k->b.getMagnitude (0, out); if (p > 0.9f) k->b.applyGain (0.9f / p); k->b.applyGainRamp (jmax (0, out - 400), jmin (400, out), 1, 0);
    { const ScopedLock l (shotLock); demo = nullptr; if (demoShot != nullptr) retire (demoShot); demoShot = k; demo = k.get(); } ask = 8; return true;
}
File UpdraftProcessor::exportDir() const { auto d = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Crate Exports/Updraft"); d.createDirectory(); return d; }
// 24 bit, exactly as you hear it. The name says how far before the bar line it has to start
File UpdraftProcessor::write (int part)
{
    const auto q = state(); auto k = make (part, rate.load(), bpm.load()); int a = 0, z = k->b.getNumSamples(); if (part == 1 && k->info.peak > 0) z = jmin (z, k->info.peak + (int) (q.tail * 0.4 * k->rate)); if (part == 2) a = jmin (z - 1, k->info.peak); if (part == 1) { const int f = jmin (z / 4, (int) (0.3 * k->rate)); if (z > k->info.peak) k->b.applyGainRamp (z - f, f, 1, 0); } while (z > a + 2000 && k->b.getMagnitude (z - 1000, 1000) < 2e-4f) z -= 1000;
    String nm = title + (part == 1 ? " lift" : part == 2 ? " impact" : ""); if (part != 2 && q.mode != up::HitOnly) nm << " " << (q.beats % 4 ? String (q.beats) + (q.beats == 1 ? " beat" : " beats") : String (q.beats / 4) + (q.beats == 4 ? " bar" : " bars")); nm << " " << roundToInt (k->bpm) << " BPM"; nm = nm.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").trim(); auto f = exportDir().getNonexistentChildFile (nm, ".wav", false); WavAudioFormat w; auto* os = new FileOutputStream (f); if (! os->openedOk()) { delete os; return {}; } if (auto* x = w.createWriterFor (os, k->rate, 2, 24, {}, 0)) { x->writeFromAudioSampleBuffer (k->b, a, z - a); delete x; return f; } delete os; return {};
}
File UpdraftProcessor::folder() { auto f = File::getSpecialLocation (File::userApplicationDataDirectory);
   #if JUCE_MAC
    f = f.getChildFile ("Application Support");
   #endif
    return f.getChildFile ("Crate/Updraft sounds"); }
void UpdraftProcessor::rescan() { mine.clear(); auto L = folder().findChildFiles (File::findFiles, false, "*.updraft"); L.sort(); for (auto& f : L) mine.add ({ f.getFileNameWithoutExtension(), f }); }
void UpdraftProcessor::saveMine (const String& name) { const auto n = File::createLegalFileName (name.trim()); if (n.isEmpty()) return; folder().createDirectory(); title = name.trim(); if (auto x = toXml (true)) x->writeTo (folder().getChildFile (n + ".updraft")); rescan(); for (int i = 0; i < mine.size(); ++i) if (mine[i].name == n) mineAt = i; sendChangeMessage(); }
void UpdraftProcessor::loadMine (int i) { if (! isPositiveAndBelow (i, mine.size())) return; if (auto x = parseXML (mine[i].file)) { const auto k = state(); fromXml (*x); auto q = state(); q.root = k.root; q.major = k.major; up::Ui::keepKeys (k, q); title = mine[i].name; mineAt = i; setState (q); } sendChangeMessage(); }
void UpdraftProcessor::forgetMine (int i) { if (isPositiveAndBelow (i, mine.size())) { mine[i].file.moveToTrash(); mineAt = -1; rescan(); sendChangeMessage(); } }
std::unique_ptr<XmlElement> UpdraftProcessor::toXml (bool samples) const
{
    const ScopedLock l (lock); auto x = std::make_unique<XmlElement> ("Updraft"); x->setAttribute ("version", 1); x->setAttribute ("title", title); x->setAttribute ("preset", current); x->setAttribute ("mine", mineAt); x->setAttribute ("zoom", zoom.load()); x->setAttribute ("mode", s.mode); x->setAttribute ("beats", s.beats); x->setAttribute ("root", s.root); x->setAttribute ("major", s.major); x->setAttribute ("tail", s.tail); x->setAttribute ("gap", s.gap); x->setAttribute ("seed", String ((int64) s.seed)); x->setAttribute ("follow", s.follow); x->setAttribute ("gate", s.gate); x->setAttribute ("plays", s.plays); String m; for (float v : s.m) m << String (v, 5) << " "; x->setAttribute ("macros", m.trim());
    for (int i = 0; i < up::Layers; ++i) { const auto& q = s.l[i]; auto* e = x->createNewChildElement ("layer"); e->setAttribute ("type", (i < up::Rises ? up::kRise : up::kHit)[q.type].name); e->setAttribute ("on", q.on); e->setAttribute ("level", q.level); e->setAttribute ("pan", q.pan); e->setAttribute ("a", q.a); e->setAttribute ("b", q.b); e->setAttribute ("start", q.start); e->setAttribute ("curve", q.curve); e->setAttribute ("oct", q.oct); if (! q.keys) e->setAttribute ("keys", false); if (q.mute) e->setAttribute ("mute", true); for (int c = 0; c < 3; ++c) if ((q.drawn >> c) & 1) { String t; for (float v : q.c[c]) t << String (v, 4) << " "; e->setAttribute ("curve" + String (c), t.trim()); } if (samples && own[(size_t) i] != nullptr && own[(size_t) i]->flac.getSize() > 0) { e->setAttribute ("file", own[(size_t) i]->name); e->addTextElement (own[(size_t) i]->flac.toBase64Encoding()); } } return x;
}
void UpdraftProcessor::fromXml (const XmlElement& x)
{
    up::State q; q.mode = jlimit (0, (int) up::NumModes - 1, x.getIntAttribute ("mode")); q.beats = jlimit (1, 64, x.getIntAttribute ("beats", 16)); q.root = jlimit (33, 56, x.getIntAttribute ("root", 45)); q.major = x.getBoolAttribute ("major"); q.tail = jlimit (0.2f, 12.0f, (float) x.getDoubleAttribute ("tail", 3)); q.gap = jlimit (0.0f, 8.0f, (float) x.getDoubleAttribute ("gap")); q.seed = (unsigned) x.getStringAttribute ("seed", "1").getLargeIntValue(); q.follow = x.getBoolAttribute ("follow"); q.gate = x.getBoolAttribute ("gate"); q.plays = jlimit (0, 2, x.getIntAttribute ("plays")); auto M = StringArray::fromTokens (x.getStringAttribute ("macros"), " ", ""); for (int i = 0; i < up::Macros && i < M.size(); ++i) q.m[i] = jlimit (0.0f, 1.0f, M[i].getFloatValue()); std::array<std::shared_ptr<const OwnSample>, up::Layers> o; int i = 0;
    for (auto* e : x.getChildWithTagNameIterator ("layer")) { if (i >= up::Layers) break; auto& w = q.l[i]; const auto* K = i < up::Rises ? up::kRise : up::kHit; const int n = i < up::Rises ? (int) up::NumRise : (int) up::NumHit; for (int k = 0; k < n; ++k) if (e->getStringAttribute ("type") == K[k].name) w.type = k; auto f = [&] (const char* id, float d, float lo, float hi) { return jlimit (lo, hi, (float) e->getDoubleAttribute (id, d)); }; w.on = e->getBoolAttribute ("on"); w.level = f ("level", 0.7f, 0, 1); w.pan = f ("pan", 0, -1, 1); w.a = f ("a", 0.5f, 0, 1); w.b = f ("b", 0.4f, 0, 1); w.start = f ("start", 0, 0, 0.9f); w.curve = f ("curve", 0.5f, 0, 1); w.oct = jlimit (-2, 2, e->getIntAttribute ("oct")); w.keys = e->getBoolAttribute ("keys", true); w.mute = e->getBoolAttribute ("mute"); for (int c = 0; c < 3; ++c) { auto T = StringArray::fromTokens (e->getStringAttribute ("curve" + String (c)), " ", ""); if (T.size() == up::Pts) { w.drawn |= 1 << c; for (int z = 0; z < up::Pts; ++z) w.c[c][z] = jlimit (0.0f, 1.0f, T[z].getFloatValue()); } }
        const auto t = e->getAllSubText().trim(); if (t.isNotEmpty()) { auto z = std::make_shared<OwnSample>(); z->flac.fromBase64Encoding (t); FlacAudioFormat F; std::unique_ptr<AudioFormatReader> r (F.createReaderFor (new MemoryInputStream (z->flac, false), true)); if (r != nullptr && r->lengthInSamples > 100) { z->b.setSize (2, (int) r->lengthInSamples); r->read (&z->b, 0, z->b.getNumSamples(), 0, true, true); z->rate = r->sampleRate; z->name = e->getStringAttribute ("file"); o[(size_t) i] = z; } } ++i; }
    title = x.getStringAttribute ("title", "Updraft"); current = jlimit (0, up::NumPresets - 1, x.getIntAttribute ("preset")); mineAt = x.getIntAttribute ("mine", -1); zoom = jlimit (0.6f, 2.0f, (float) x.getDoubleAttribute ("zoom", 0.95)); { const ScopedLock l (lock); own = o; } solo = -1; setState (q);
}
void UpdraftProcessor::getStateInformation (MemoryBlock& m) { auto x = toXml (true); x->setAttribute ("volume", volume->get()); copyXmlToBinary (*x, m); }
void UpdraftProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName ("Updraft")) { fromXml (*x); volume->setValueNotifyingHost (volume->convertTo0to1 ((float) x->getDoubleAttribute ("volume", 1))); sendChangeMessage(); } }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UpdraftProcessor(); }
