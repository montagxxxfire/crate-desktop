#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "LiveSet.h"
#include <thread>

namespace cs
{
Shared::Shared() : lib (juce::String::fromUTF8 (BinaryData::scores_json, BinaryData::scores_jsonSize), BinaryData::classical_json_gz, (size_t) BinaryData::classical_json_gzSize),
                   file (juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate/Crate Score/saved.json")) {}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using C = juce::AudioParameterChoice; using R = juce::NormalisableRange<float>;
    auto pct = [] { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + "%"; }).withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; }); };
    juce::StringArray keys; for (int i = 0; i < 12; ++i) keys.add (keyName (i));
    l.add (std::make_unique<F> (juce::ParameterID ("dyn", 1), "Dynamics", R (0, 1), 0.7f, pct()));
    l.add (std::make_unique<C> (juce::ParameterID ("sec", 1), "Section", juce::StringArray { "Intro", "Main A", "Main B", "Outro" }, 1));
    l.add (std::make_unique<C> (juce::ParameterID ("key", 1), "Key", keys, 9)); l.add (std::make_unique<C> (juce::ParameterID ("mode", 1), "Mode", juce::StringArray { "Minor", "Major" }, 0));
    l.add (std::make_unique<C> (juce::ParameterID ("room", 1), "Room", juce::StringArray { "Close", "Stage", "Hall", "Vast" }, 2)); l.add (std::make_unique<F> (juce::ParameterID ("vol", 1), "Volume", R (0, 1), 0.8f, pct()));
    l.add (std::make_unique<B> (juce::ParameterID ("follow", 1), "Follow the DAW", true)); l.add (std::make_unique<F> (juce::ParameterID ("bpm", 1), "Tempo on its own", R (40, 240, 0.1f), 120.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " BPM"; })));
    l.add (std::make_unique<B> (juce::ParameterID ("latch", 1), "Keep the chord when keys come up", true)); l.add (std::make_unique<B> (juce::ParameterID ("midi", 1), "Send the parts as MIDI", false));
    return l;
}

Processor::Processor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), params (*this, nullptr, "CrateScore", layout()), model (std::make_unique<Model> (shared->lib))
{
    for (auto& h : hitAt) h = -100; for (auto& h : hitV) h = 0; for (auto& h : hitL) h = 0;
    for (auto* id : { "key", "mode", "room", "dyn", "sec" }) params.addParameterListener (id, this);
    perf::usePack (perfE.s, 0); model->pads(); loadShared(); push(); startTimerHz (30);
}
Processor::~Processor() { stopTimer(); for (auto* id : { "key", "mode", "room", "dyn", "sec" }) params.removeParameterListener (id, this); }

void Processor::setParam (const char* id, float v) { if (auto* p = params.getParameter (id)) { const float n = p->convertTo0to1 (v); if (std::abs (n - p->getValue()) < 1e-6f) return; p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture(); } }
void Processor::parameterChanged (const juce::String& id, float v) { if (id == "dyn") dynNow = v; else if (id == "key" || id == "mode") dirty = true; }

// ---- Perform ----------------------------------------------------------------------------------------------------------------
void Processor::performChanged()
{
    int N[perf::MaxP][3] = {}; perf::State s; { const juce::SpinLock::ScopedLockType l (perfLock); s = perfE.s; } for (int i = 0; i < s.players; ++i) { const auto& p = s.p[i]; const char* id[3] = { p.id, p.brief, p.odd }; for (int k = 0; k < 3; ++k) N[i][k] = sounds().number (juce::String::fromUTF8 (id[k][0] ? id[k] : p.id), Str); }
    { const juce::SpinLock::ScopedLockType l (perfLock); std::memcpy (perfIns, N, sizeof (N)); }
    for (int i = 0; i < s.players; ++i) { const auto& p = s.p[i]; bool uses[3] = {}; for (auto& q : s.ph) for (int k = 0; k < q.n; ++k) { const auto& z = q.c[i][k]; if (z.on == 1) uses[z.art == perf::Special ? 2 : z.art == perf::Long ? 0 : 1] = true; if (z.on == 1 && z.art == perf::Auto) uses[0] = true; } for (int k = 0; k < 3; ++k) if (uses[k]) for (int d = -9; d <= 15; d += 3) for (float v : { 0.45f, 0.75f, 0.95f }) sounds().ask (N[i][k], p.role == perf::Perc ? (float) perf::drumNote (p, (d + 9) / 3) : (float) (p.mid + p.oct * 12 + d), k == 1 ? 0.15 : 2.0, v); }
    if (stripOn) push();
}
void Processor::performPress (const perf::Chord& c) { const juce::SpinLock::ScopedLockType l (perfLock); perfPad = c; perfPadAsk = 1; }
void Processor::performLift() { const juce::SpinLock::ScopedLockType l (perfLock); if (perfPadAsk == 1) perfPadAsk = 3; else perfPadAsk = 2; }
void Processor::performRecord (bool b) { if (stripOn) performPlayStrip (false); const juce::SpinLock::ScopedLockType l (perfLock); if (b) { perfE.startRecording (perfE.playing ? perfE.pos : std::ceil (perfE.pos)); perfE.waiting = true; } else perfE.recording = false; }
void Processor::performUseChords()
{
    const juce::ScopedLock ml (modelLock); auto& m = *model; const auto L = m.line (m.prog); const juce::SpinLock::ScopedLockType l (perfLock); auto& e = perfE; e.recording = false; e.stripN = 0;
    for (auto& c : L) for (int k = 0; k < 4 && e.stripN < perf::MaxBeats; ++k) { auto& b = e.strip[e.stripN++]; const auto t = chordTones (c, m.col); b.c = {}; b.c.root = (m.key + c.d) % 12; bool has[12] = {}; for (int i = 0; i < t.n; ++i) has[((t.v[i] % 12) + 12) % 12] = true; for (int i = 0; i < 12 && b.c.n < 7; ++i) if (has[i]) b.c.iv[b.c.n++] = i; b.slot = (signed char) e.s.slot; b.dyn = (unsigned char) (dynNow.load() * 255); }
}
void Processor::performPlayStrip (bool b) { stripOn = b; if (b) { { const juce::SpinLock::ScopedLockType l (perfLock); perfE.recording = false; } play(); } else { stop(); push(); } }
void Processor::performLive (perf::Live& v) const
{
    const juce::SpinLock::ScopedLockType l (perfLock); const auto& e = perfE; v.playing = e.playing; v.recording = e.recording; v.strip = stripOn && runningNow.load(); v.slot = e.slotNow; v.ending = e.ending; v.phraseAt = e.phraseAt(); v.have = e.have; v.chord = e.chord; v.stripAt = v.strip ? beatNow.load() : e.recording ? (double) e.recAt : -1;
    const double now = clock.load(); for (int i = 0; i < perf::MaxP; ++i) { const double a = now - hitAt[(size_t) i].load(); v.lit[i] = a < 0 || a > 2 ? 0 : hitV[(size_t) i].load() * (float) std::exp (-a * 5); }
    if (v.strip && e.stripN > 0) { const double b = beatNow.load(); const int k = (int) std::fmod (std::max (0.0, b), (double) ((e.stripN + 3) / 4 * 4)); v.stripAt = k; if (k < e.stripN && e.strip[k].slot >= 0) { v.playing = true; v.slot = e.strip[k].slot; v.chord = e.strip[k].c; v.have = true; v.phraseAt = std::fmod (b, 4.0) * 4; if (v.phraseAt >= e.s.ph[v.slot].n) v.phraseAt = std::fmod (v.phraseAt, (double) e.s.ph[v.slot].n); } }
}
juce::String Processor::performText() const { auto b = std::make_unique<char[]> (200000); const juce::SpinLock::ScopedLockType l (perfLock); perf::save (perfE, b.get(), 200000); return juce::String::fromUTF8 (b.get()); }
void Processor::performLoad (const juce::String& t) { auto e = std::make_unique<perf::Engine>(); if (t.isEmpty() || ! perf::load (*e, t.toRawUTF8())) return; { const juce::SpinLock::ScopedLockType l (perfLock); const auto k = perfE.s.key; const bool mj = perfE.s.major; perfE.s = e->s; perfE.s.key = k; perfE.s.major = mj; std::memcpy (perfE.strip, e->strip, sizeof (e->strip)); perfE.stripN = e->stripN; perfE.slotNow = e->slotNow; } performChanged(); }
// the strip, or the phrase you're on for four bars, written out. A channel for each player
std::shared_ptr<Timeline> Processor::performTimeline() const
{
    auto e = std::make_unique<perf::Engine>(); int N[perf::MaxP][3]; { const juce::SpinLock::ScopedLockType l (perfLock); *e = perfE; std::memcpy (N, perfIns, sizeof (N)); } auto& s = e->s; if (! e->playing) s.dyn = dynNow.load(); int beats = e->stripN; if (beats == 0) { const auto c = e->chord.n > 0 ? e->chord : perf::triad (s, s.key); beats = 16; for (int i = 0; i < beats; ++i) { e->strip[i].c = c; e->strip[i].slot = (signed char) s.slot; e->strip[i].dyn = (unsigned char) (s.dyn * 255); } s.ending = false; } const int len = (beats + 3) / 4 * 4;
    struct Out : perf::Sink { const perf::State* s; const int (*N)[3]; std::vector<std::vector<TEv>> L { (size_t) perf::MaxP }; void note (int p, const char* id, int n, double at, float l, float v) override { const auto& q = s->p[p]; const int k = id == q.brief ? 1 : id == q.odd ? 2 : 0; L[(size_t) p].push_back ({ at, l, p, N[p][k], n, v }); } void cut (int p, double at) override { for (auto& e : L[(size_t) p]) if (e.t + e.d > at) e.d = (float) std::max (0.03, at - e.t); } } o; 
    // the engine writes with its own copy of the players, so ids are matched by what they say
    struct Named : perf::Sink { Out* o; void note (int p, const char* id, int n, double at, float l, float v) override { const auto& q = o->s->p[p]; const char* w = q.id; if (q.odd[0] && perf::same (id, q.odd)) w = q.odd; if (q.brief[0] && perf::same (id, q.brief)) w = q.brief; if (perf::same (id, q.id)) w = q.id; o->note (p, w, n, at, l, v); } void cut (int p, double at) override { o->cut (p, at); } } nm; o.s = &s; o.N = N; nm.o = &o; e->write (e->strip, beats, nm);
    auto t = std::make_shared<Timeline>(); t->len = len; t->loop = true; t->tag = 2; for (int i = 0; i < s.players; ++i) { const auto& p = s.p[i]; PartEv q; q.key = p.role == perf::Bass ? "b" : p.role == perf::Perc ? "p" : "h"; q.nm = juce::String::fromUTF8 (p.name); q.i = i; q.perc = p.role == perf::Perc; q.pan = p.pan; q.g = perf::gainOf (s, i) * 1.15f; std::map<int, double> held; for (auto& x : o.L[(size_t) i]) { if (x.t >= len) continue; q.ev.push_back ({ x.t, x.d, x.p, juce::jlimit (1, 127, juce::roundToInt (x.v * 127)) }); held[x.ins] += x.d; if (q.g > 0) t->ev.push_back (x); } double most = -1; q.ins = N[i][0]; for (auto& x : held) if (x.second > most) { most = x.second; q.ins = x.first; } if (q.g <= 0) q.ev.clear(); t->g.push_back (q.g); t->pan.push_back (q.pan); t->parts.push_back (std::move (q)); }
    std::stable_sort (t->ev.begin(), t->ev.end(), [] (auto& a, auto& b) { return a.t < b.t; }); return t;
}
void Processor::performBlock (juce::MidiBuffer& midi, int N, bool roll, bool wasRoll, double ppq, double bpm)
{
    const juce::SpinLock::ScopedLockType l (perfLock); auto& e = perfE; const double per = bpm / 60 / ens.sr; e.s.dyn = dynNow.load(); for (int i = 0; i < perf::MaxP; ++i) ens.setPart (i, perf::gainOf (e.s, i));
    struct Live : perf::Sink { Processor& p; int at = 0, n = 0; double per = 1, bpm = 120; explicit Live (Processor& q) : p (q) {} void note (int i, const char* id, int note, double beat, float beats, float v) override { const auto& q = p.perfE.s.p[i]; const int ins = p.perfIns[i][id == q.brief ? 1 : id == q.odd ? 2 : 0], w = at + juce::jmax (0, (int) (beat / per)); const double secs = beats * 60 / bpm; p.ens.start (ins, note, secs, v, 1, q.pan, i, true, w, bpm); p.hit (i, v, secs, w); if (p.par ("midi") > 0.5f) p.sendAt (p.out, i, note, v, w, secs, w < n); } void cut (int i, double) override { p.ens.releaseLive (i); } } o (*this); o.n = N; o.per = per; o.bpm = bpm;
    if (roll) { if (! wasRoll || std::abs (ppq - e.pos) > 0.01) { e.clock = true; if (! wasRoll) { e.allOff (o); } e.jump (ppq); } } else if (wasRoll) { e.stop (o); ens.releaseAll (0.2); e.clock = false; }
    if (perfPadAsk == 4) { e.stop (o); ens.releaseAll (0.3); perfPadAsk = 0; } if (perfPadAsk) { if (perfPadAsk != 2) { e.clock = roll; e.play (perfPad, e.pos, o); } if (perfPadAsk >= 2) e.release (e.pos + 0.05, o); perfPadAsk = 0; } if (e.waiting && e.have) { e.waiting = false; e.startRecording (e.pos); }
    int at = 0; auto run = [&] (int to) { if (to <= at) return; o.at = at; const double a = e.pos; e.tick (a, a + (to - at) * per, o); at = to; };
    for (auto it = midi.begin(); it != midi.end();)
    {
        const int pos = juce::jlimit (0, N - 1, (*it).samplePosition); run (pos); o.at = pos; bool on = false, off = false; for (; it != midi.end() && juce::jlimit (0, N - 1, (*it).samplePosition) == pos; ++it) { const auto m = (*it).getMessage(); if (m.isNoteOn()) { if (e.chooses (m.getNoteNumber())) { e.choose (m.getNoteNumber() - perf::KeyLow); perfSlotAsked = e.s.slot; } else { hold (m.getNoteNumber(), true); on = true; } } else if (m.isNoteOff()) { if (! e.chooses (m.getNoteNumber())) { hold (m.getNoteNumber(), false); off = true; } } else if (m.isController() && m.getControllerNumber() == 1) { dynNow = e.s.dyn = (float) m.getControllerValue() / 127.0f; dynFromWheel = true; } else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (int i = 0; i < 128; ++i) hold (i, false); off = true; } }
        perf::Chord c; if (on && perf::chordOf (e.s, held, c)) { e.clock = roll; e.play (c, e.pos, o); } if (off && nHeld == 0) e.release (e.pos, o); if (nHeld == 0) juce::zeromem (peak, sizeof (peak));
    }
    run (N); beat = e.pos;
}

// ---- Classics under your hands ------------------------------------------------------------------------------------------------
void Processor::key (int n, float v) { int a, b, c, d; keyFifo.prepareToWrite (1, a, b, c, d); if (b > 0) { keyIn[(size_t) a] = n | (juce::roundToInt (juce::jlimit (0.0f, 1.0f, v) * 127) << 8); keyFifo.finishedWrite (1); } }
void Processor::answer (int i) { if (answers.empty()) return; answerAt = ((i % (int) answers.size()) + (int) answers.size()) % (int) answers.size(); push(); goAnswer = true; changed.sendChangeMessage(); }
bool Processor::keepPlayed()
{
    const int n = juce::jmin (64, model->mix.bars * 4); int last = -1; for (int i = 0; i < n && last < 0; ++i) last = kp.beats[i].load(); if (last < 0) return false; juce::String s; for (int i = 0; i < n; ++i) { const int b = kp.beats[i].load(); if (b >= 0) last = b; const int d = ((last % 12 - model->key) % 12 + 12) % 12; s << juce::String::charToString ((juce::juce_wchar) (d < 10 ? '0' + d : 'A' + d - 10)) << juce::String::charToString ("MmDd"[last / 12 & 3]); }
    { const juce::ScopedLock ml (modelLock); model->mix.mine = s; model->mix.from = 'k'; } push(); changed.sendChangeMessage(); return true;
}
void Processor::keysTimer()
{
    if (model->view != 1) return; const int a = kp.asked.exchange (0);
    if (a & 1) { const unsigned r = kp.roles.load(); { const juce::ScopedLock ml (modelLock); for (int i = 0; i < 4; ++i) model->mix.s[i].off = ! ((r >> i) & 1); } push(); changed.sendChangeMessage(); }
    if (a & 6) { { const juce::ScopedLock ml (modelLock); model->surpriseMix ({}, a & 4 ? -1 : 0); } push(); changed.sendChangeMessage(); }
    if (kp.ready.load())
    {
        { const juce::SpinLock::ScopedLockType l (kp.recLock); lastPlayed.assign (kp.rec, kp.rec + kp.recN); } kp.ready = false; answers = matcher.find (shared->lib, lastPlayed); answer (0);
    }
}
void Processor::keysBlock (juce::MidiBuffer& midi, int N, bool roll, double ppq, double bpm)
{
    struct Live : KeySink { Processor& p; double bpm = 120; int n = 0; float lift = 1; explicit Live (Processor& q) : p (q) {} void start (const KEv& e, int note, double secs, float v, float g, float pan, int tag, int w) override { p.ens.start (e.ins, note, secs, v, g * lift, pan, e.ch & 63, false, w, bpm, tag); if (e.ch < 60) p.hit (e.ch, v, secs, w); auto& l = p.lits[p.litN.fetch_add (1) & 127]; l.p = note; l.role = e.ch == 62 ? 4 : e.role; l.len = std::min (secs, 4.0); l.at = ((double) p.samples + w) / p.ens.sr; if (p.par ("midi") > 0.5f) p.sendAt (p.out, e.ch == 62 ? 0 : e.ch, note, v, w, std::min (secs, 8.0), w < n); } void cut (int tag, double secs) override { p.ens.releaseTag (tag, secs); } } o (*this);
    o.bpm = bpm; o.n = N; o.lift = 0.35f + 0.93f * dynNow.load(); auto& k = kp; k.rolling = roll; if (k.K->mode == kAnswer) { if (goAnswer.exchange (false)) { k.quiet (o, 0.2); k.pos = 0; k.going = true; k.answering = true; } bpm = k.K->bpm > 0 ? k.K->bpm : bpm; }
    const bool tied = roll && k.K->mode == kFollow; if (tied && ! k.stut) { const double at = ppq * k.speed(); if (std::abs (at - k.pos) > 0.01) { k.quiet (o, 0.12); k.pos = at; } k.going = k.root >= 0 && (k.nHeld > 0 || par ("latch") > 0.5f); } if (tied) k.pos = std::max (0.0, k.pos);
    int at = 0; auto run = [&] (int to) { if (to <= at) return; if (tied && ! k.going) k.pos += (to - at) * bpm / 60 / ens.sr * k.speed(); else k.run (o, to - at, bpm, at); at = to; };
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, N - 1, meta.samplePosition); run (pos); const auto m = meta.getMessage(); if (m.isNoteOn()) k.noteOn (m.getNoteNumber(), m.getFloatVelocity(), o, bpm, pos); else if (m.isNoteOff()) k.noteOff (m.getNoteNumber(), o, par ("latch") > 0.5f); else if (m.isController() && m.getControllerNumber() == 1) { dynNow = (float) m.getControllerValue() / 127.0f; dynFromWheel = true; } else if (m.isAllNotesOff() || m.isAllSoundOff()) for (int i = 0; i < 128; ++i) k.noteOff (i, o, false);
    }
    run (N); k.tick (N); beat = k.pos;
}

void Processor::push()
{
    const juce::ScopedLock ml (modelLock); auto& m = *model; m.setKey ((int) par ("key"), par ("mode") > 0.5f); m.bpm = tempo(); Program n; { const juce::SpinLock::ScopedLockType l (perfLock); perfE.s.key = m.key; perfE.s.major = m.maj; } if (m.view != 3) stripOn = false;
    n.live = std::make_shared<LiveSet>(); n.live->parts = m.parts(); n.live->line = m.line (m.prog); n.live->pads = m.pads(); n.live->col = m.col; n.live->key = m.key; n.live->maj = m.maj; n.live->write = m.write;
    const int pv = previewing.load();
    if (pv >= 0 && pv < (int) m.lib.pass.size()) { const auto& x = m.lib.pass[(size_t) pv]; n.tl = makeTimeline (m.original (x), x.b * x.q, false, 1); n.tl->ownBpm = x.bpm; }
    else if (m.view == 1) { n.tl = makeTimeline (m.mixNotes (m.mix, m.mix.bars), m.mix.bars * 4, true, 2); if (m.keys == kAnswer) n.keys = makeAnswer (m, answers.empty() ? Answer() : answers[(size_t) juce::jlimit (0, (int) answers.size() - 1, answerAt)], m.keyAfter, m.keyStep); else if (m.keys > 0) n.keys = makeKeys (m, m.keys, m.keyStep, m.keyWait); if (n.keys != nullptr) kp.roles = n.keys->on; }
    else if (m.view == 2) n.tl = makePiece (m);
    keySet = n.keys;
    if (m.view == 3 && pv < 0) { n.perform = true; n.live = nullptr; if (stripOn) n.tl = performTimeline(); }
    { const juce::SpinLock::ScopedLockType sl (progLock); std::swap (prog, n); } warm();
}   // what was playing is freed here, on this thread
void Processor::warm()
{
    const double sp = 60 / juce::jmax (30.0, tempo()); if (prog.keys != nullptr) { for (auto& e : prog.keys->ev) for (int d : { 0, -3, 3 }) if (d == 0 || (prog.keys->mode == kFollow && ! e.perc)) sounds().ask (e.ins, (float) (e.p + d), e.d * sp, e.v); if (prog.keys->mode == kAnswer) for (int p = 48; p <= 86; p += 3) for (float v : { 0.5f, 0.8f }) sounds().ask (prog.keys->melIns, (float) p, 2, v); }
    if (prog.tl != nullptr) for (auto& e : prog.tl->ev) { if (e.ch >= 0) sounds().ask (e.ins, (float) e.p, e.d * sp, e.v); }
    else if (prog.live != nullptr) for (auto& p : prog.live->parts) { if (p.off) continue; bool brief = false; for (auto& s : p.pat) for (size_t i = 0; i < s.size(); ++i) brief = brief || (s[i] != '-' && s[i] != '.' && (i + 1 >= s.size() || s[i + 1] != '-')); for (int k = 0; k <= 24; k += 3) for (float v : { 0.5f, 0.75f, 0.95f }) { sounds().ask (p.ins, (float) (p.lo + k), 2, v); if (brief) sounds().ask (p.ins, (float) (p.lo + k), 0.12, v); } }
}
void Processor::touch (const Touch& t) { if (t.kind == 1) sounds().ask (t.ins, (float) t.note, t.secs, t.vel); int a, b, c, d; touchFifo.prepareToWrite (1, a, b, c, d); if (b > 0) { touches[(size_t) a] = t; touchFifo.finishedWrite (1); } }
void Processor::edited() { push(); }
void Processor::play() { previewing = -1; push(); seekTo = 0; cmd = 1; }
void Processor::playFrom (double b) { previewing = -1; push(); seekTo = b; cmd = 1; }
void Processor::stop() { cmd = 2; }
void Processor::playPassage (int i) { if (previewing.load() == i && running()) { stop(); return; } previewing = i; push(); seekTo = 0; cmd = 1; }
void Processor::padChord (const Chord& c) { const juce::SpinLock::ScopedLockType sl (padLock); padWait = c; padNew = true; }

void Processor::prepareToPlay (double rate, int block)
{
    const juce::SpinLock::ScopedLockType sl (progLock); roomNow = (int) par ("room"); ens.prepare (rate, block, roomNow); for (auto& o : offs) o.on = false; for (auto& l : later) l.on = false; lastStep = -1; dynNow = par ("dyn"); volNow = par ("vol"); out.ensureSize (8192); srWas = rate;
    for (int i = 0; i < 64; ++i) ens.setPart (i, 0.0f, true); if (prog.live != nullptr) for (auto& p : prog.live->parts) ens.setPart (p.i, partGain (p, dynNow), true);
}

void Processor::timerCallback()
{
    keysTimer(); if (dirty.exchange (false)) { push(); changed.sendChangeMessage(); }
    if (dynFromWheel.exchange (false)) setParam ("dyn", dynNow.load());
    if (srWas > 0 && roomNow != (int) par ("room")) { const int r = (int) par ("room"); auto ir = ens.makeRoom (r); const juce::SpinLock::ScopedLockType sl (progLock); ens.takeRoom (ir, room (r).send); roomNow = r; }
    if (learnReady.exchange (false))
    {
        Chord c; { const juce::SpinLock::ScopedLockType sl (learnLock); c = learnt; } auto& m = *model;
        if (m.view == 0 && m.write) { { const juce::ScopedLock ml (modelLock); if (m.fresh) { m.prog.clear(); m.fresh = false; } if (m.line (m.prog).size() < 16) { m.prog.push_back (c); m.own = true; } } push(); changed.sendChangeMessage(); if (! running() && ! hostRolling()) { seekTo = 0; cmd = 1; } }
    }
    if (! running() && previewing.load() >= 0 && cmd.load() == 0) { previewing = -1; push(); changed.sendChangeMessage(); }
}

/* ---------- audio thread ---------- */
void Processor::hit (int ch, float v, double secs, int wait) { if (ch < 0 || ch >= 64) return; hitAt[(size_t) ch] = ((double) samples + wait) / ens.sr; hitV[(size_t) ch] = v; hitL[(size_t) ch] = (float) secs; }
void Processor::send (juce::MidiBuffer& mb, int ch, int note, float vel, int at, double secs)
{
    note = juce::jlimit (0, 127, note); const int c = 1 + (ch % 16); for (auto& o : offs) if (o.on && o.ch == c && o.note == note) { mb.addEvent (juce::MidiMessage::noteOff (c, note), at); o.on = false; }
    for (auto& o : offs) if (! o.on) { o = { true, c, note, samples + at + (juce::int64) (secs * ens.sr) }; mb.addEvent (juce::MidiMessage::noteOn (c, note, juce::jlimit (0.01f, 1.0f, vel)), at); return; }
}
void Processor::sendAt (juce::MidiBuffer& mb, int ch, int note, float vel, int at, double secs, bool now) { if (now) { send (mb, ch, note, vel, at, secs); return; } for (auto& l : later) if (! l.on) { l = { true, ch, note, vel, samples + at, secs }; return; } }
void Processor::flushOffs (juce::MidiBuffer& mb, int from, int n, bool all) { for (auto& l : later) if (l.on && (all || l.at < samples + from + n)) { l.on = false; if (! all) send (mb, l.ch, l.note, l.vel, (int) juce::jlimit ((juce::int64) from, (juce::int64) (from + n - 1), l.at - samples), l.secs); }
    for (auto& o : offs) if (o.on && (all || o.at < samples + from + n)) { mb.addEvent (juce::MidiMessage::noteOff (o.ch, o.note), all ? from : (int) juce::jlimit ((juce::int64) from, (juce::int64) (from + n - 1), o.at - samples)); o.on = false; } }
void Processor::hold (int note, bool on) { if (held[note] == on) return; held[note] = on; nHeld += on ? 1 : -1; if (on) peak[note] = true; }

static bool chordOf (const bool* h, const LiveSet& L, Chord& c)
{
    int lo = -1, n = 0; for (int i = 0; i < 128; ++i) if (h[i]) { if (lo < 0) lo = i; ++n; } if (lo < 0) return false;
    bool iv[12] {}; for (int i = lo; i < 128; ++i) if (h[i]) iv[(i - lo) % 12] = true;
    const int d = (((lo % 12) - L.key) % 12 + 12) % 12; const char q = iv[3] && ! iv[4] ? (iv[6] && ! iv[7] ? 'd' : 'm') : 'M'; c.b = 1; c.n = 0; c.d = d; c.q = q;
    if (n > 2) { for (int i = 0; i < 12; ++i) if (iv[i]) c.iv[(size_t) c.n++] = i; return true; }
    for (auto& p : L.pads) if (p.d == d) { c.q = p.q; return true; } return true;
}

void Processor::setChord (const Chord& c, int wait)
{
    const bool diff = ! haveChord || ! chord.same (c) || chord.n != c.n || chord.iv != c.iv; chord.d = c.d; chord.q = c.q; chord.n = c.n; chord.iv = c.iv; haveChord = true;
    if (! internal && ! rolling.load()) { internal = true; beat = 0; lastStep = -1; curSec = (int) par ("sec"); return; }
    if (! diff || prog.live == nullptr) return;
    // a new chord while long notes ring: they move to it straight away
    auto& L = *prog.live; const double at = beat * 4; const int now = (int) std::floor (at + 1e-4); const double bpm = tempo(), dyn = dynNow.load();
    for (auto& p : L.parts)
    {
        const auto& s = p.pat[curSec]; if (s.empty() || p.perc || p.off) continue;
        if (s[0] == '@')   // notes still sounding move to the new chord
        {
            roll::Head H; if (! roll::head (s.c_str(), H)) continue; const double n = H.bars * 16, x = at - std::floor (at / n) * n; const char* c = H.at; roll::Note q; bool cut = false; while (roll::next (c, q)) { double in = x - q.s; if (in < 0) in += n; if (in < 0.01 || q.l < 2.5f || in > q.l - 0.8) continue; if (! cut) { ens.releaseLive (p.i); cut = true; } const double left = (q.l - in) / 4 * 0.98 * 60 / bpm; const float v = (float) q.v / 127.0f * (0.5f + 0.5f * (float) dyn); const int z = rollPitch (p, q, H, chord, L.key, L.maj); ens.start (p.ins, z, left, v, 1, p.pan, p.i, true, wait, bpm); if (par ("midi") > 0.5f && partGain (p, (float) dyn) > 0.02f) send (out, p.i, z, v, wait, left); } continue;
        } const int n = (int) s.size(); int j = now; while (j > now - n && s[(size_t) (((j % n) + n) % n)] == '-') --j;
        Hit h; if (! stepHit (p, curSec, j, chord, L.col, L.key, L.maj, h) || h.len <= 2) continue; const double left = (j + h.len - at) / 4; if (j == now && at - now < 0.01) continue; if (left < 0.2) continue;
        ens.releaseLive (p.i); const float v = h.acc * (0.5f + 0.5f * (float) dyn); for (int k = 0; k < h.n; ++k) { ens.start (p.ins, h.p[k], left * 0.98 * 60 / bpm, v, 1, p.pan, p.i, true, wait, bpm); if (par ("midi") > 0.5f && partGain (p, (float) dyn) > 0.02f) send (out, p.i, h.p[k], v, wait, left * 0.98 * 60 / bpm); } hit (p.i, h.acc, left * 60 / bpm, wait);
    }
}

void Processor::step (LiveSet& L, int k, int wait, double bpm, bool)
{
    if (((k % 16) + 16) % 16 == 0) curSec = (int) par ("sec"); const Chord* c = nullptr;
    if (L.write) { if (! L.line.empty()) { const int b = (int) std::floor (k / 16.0), n = (int) L.line.size(), i = ((b % n) + n) % n; c = &L.line[(size_t) i]; chordNow = i; } } else if (haveChord) { c = &chord; chordNow = -1; } if (c == nullptr) return;
    const float dyn = dynNow.load(); const bool mid = par ("midi") > 0.5f; Hit h;
    for (auto& p : L.parts)
    {
        const float g = partGain (p, dyn); if (g < 0.02f || ! stepHit (p, curSec, k, *c, L.col, L.key, L.maj, h)) continue; if (h.own) { const double sx = 15 / bpm; for (int i = 0; i < h.n; ++i) { const double d1 = h.l[i] * sx * (h.l[i] > 2 ? 0.98 : 0.86); const float v = h.v[i] * (0.5f + 0.5f * dyn); const int w = wait + (int) (h.at[i] * sx * ens.sr); ens.start (p.ins, h.p[i], d1, v, 1, p.pan, p.i, true, w, bpm); if (mid) sendAt (out, p.i, h.p[i], v, w, d1, h.at[i] < 0.001f); } hit (p.i, h.acc, h.len * sx, wait); continue; } const double sp = 60 / bpm, d = (h.rep > 1 ? h.len / 4.0 / h.rep * 0.8 : h.len / 4.0 * (h.len > 2 ? 0.98 : 0.8)) * sp;
        for (int r = 0; r < h.rep; ++r) { const float v = h.acc * (0.5f + 0.5f * dyn) * rollVel (r, h.rep); const int w = wait + (int) (r * h.len / 4.0 / h.rep * sp * ens.sr); for (int i = 0; i < h.n; ++i) { ens.start (p.ins, h.p[i], d, v, 1, p.pan, p.i, true, w, bpm); if (mid) sendAt (out, p.i, h.p[i], v, w, d, r == 0); } } hit (p.i, h.acc, h.len / 4.0 * 60 / bpm, wait);
    }
}

// n samples from sample 'at' of this block
void Processor::seg (LiveSet* L, Timeline* T, juce::MidiBuffer& mb, int at, int n, double& b, double bpm)
{
    const double per = bpm / 60 / ens.sr, e = b + n * per;
    if (T == nullptr)
    {
        if (L != nullptr) { const int k0 = (int) std::ceil (b * 4 - 1e-4); for (int k = k0; k / 4.0 < e - 1e-4 / 4; ++k) if (k != lastStep) { lastStep = k; step (*L, k, at + (int) std::max (0.0, (k / 4.0 - b) / per), bpm, false); } }
    }
    else if (! T->ev.empty() && T->len > 0 && e > 0)
    {
        const bool mid = par ("midi") > 0.5f; double from = std::max (0.0, b), to = e;
        while (from < to)
        {
            const double turn = T->loop ? std::floor (from / T->len + 1e-12) * T->len : 0, end = T->loop ? std::min (to, turn + T->len) : to; const double a = from - turn, z = end - turn;
            for (auto it = std::lower_bound (T->ev.begin(), T->ev.end(), a, [] (const TEv& x, double v) { return x.t < v; }); it != T->ev.end() && it->t < z; ++it)
            {
                const int w = at + (int) juce::jlimit (0.0, (double) n - 1, (it->t + turn - b) / per); const double d = it->d * 60 / bpm; const bool f = it->ch < 0;
                ens.start (it->ins, it->p, d, it->v, f ? 1 : T->g[(size_t) it->ch], f ? 0 : T->pan[(size_t) it->ch], juce::jmax (0, it->ch), false, w, bpm); if (! f) { hit (it->ch, it->v, d, w); if (mid) send (mb, it->ch, it->p, it->v, w, d); }
            }
            if (end <= from) break; from = end;
        }
    }
    b = e;
}

void Processor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int N = audio.getNumSamples(); audio.clear(); if (N == 0 || audio.getNumChannels() < 2) { midi.clear(); return; } out.clear();
    const juce::SpinLock::ScopedLockType sl (progLock); auto* L = prog.live.get(); auto* T = prog.tl.get();
    double hb = 0, ppq = 0; bool hostPlay = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto b = p->getBpm()) hb = *b; if (auto q = p->getPpqPosition()) ppq = *q; hostPlay = p->getIsPlaying() && p->getPpqPosition().hasValue(); }
    hostBpm = hb; const bool own = T != nullptr && T->ownBpm > 0, roll = hostPlay && par ("follow") > 0.5f && ! own; rolling = roll; const double bpm = own ? T->ownBpm : juce::jlimit (20.0, 400.0, tempo());
    for (int i = 0; L != nullptr && i < (int) L->parts.size() && i < 64; ++i) ens.setPart (i, partGain (L->parts[(size_t) i], dynNow.load()));
    auto quiet = [&] { ens.releaseAll(); flushOffs (out, 0, N, true); };
    auto* K = prog.keys.get(); { struct Cut : KeySink { Ensemble& e; explicit Cut (Ensemble& q) : e (q) {} void start (const KEv&, int, double, float, float, float, int, int) override {} void cut (int t, double s) override { e.releaseTag (t, s); } } cut (ens); kp.swapTo (K, ens.sr, cut); if (K == nullptr && (kp.going || kp.nHeld > 0)) { kp.halt (cut); kp.drop (cut); } const int c = cmd.load(); if (c == 1 || c == 2) { kp.halt (cut); kp.drop (cut); kp.m = -1; } }
    switch (cmd.exchange (0)) { case 1: { quiet(); internal = true; const double s = seekTo.exchange (-1); beat = s >= 0 ? s : 0; lastStep = -1; curSec = (int) par ("sec"); if (! haveChord && L != nullptr && ! L->pads.empty()) { chord = L->pads[0]; haveChord = true; chordFromMidi = false; } break; } case 2: quiet(); internal = false; if (chordFromMidi) haveChord = false; break; default: break; }
    if (roll && ! wasRolling) { quiet(); internal = false; beat = ppq; lastStep = -1; curSec = (int) par ("sec"); if (chordFromMidi && nHeld == 0) haveChord = false; }
    if (! roll && wasRolling) { quiet(); internal = false; }
    wasRolling = roll; if (roll && std::abs (ppq - beat) > 0.002) { beat = ppq; lastStep = -1; }
    if (! roll && ! internal) curSec = (int) par ("sec");
    { const juce::SpinLock::ScopedTryLockType pl (padLock); if (pl.isLocked() && padNew) { padNew = false; chordFromMidi = false; if (T == nullptr) setChord (padWait, 0); } }
    if (isNonRealtime() && sounds().pending() > 0) sounds().finish (4000);
    { int a, b, c, d; const int n = touchFifo.getNumReady(); touchFifo.prepareToRead (n, a, b, c, d); for (int i = 0; i < b + d; ++i) { const auto& t = touches[(size_t) (i < b ? a + i : c + i - b)]; if (t.kind == 1) ens.start (t.ins, t.note, t.secs, t.vel, 1.1f, 0, 63, false, 0, bpm, t.tag); else if (t.kind == 2) ens.releaseTag (t.tag, t.secs); else ens.releaseAll (0.15); } touchFifo.finishedRead (b + d); }
    if (K != nullptr)
    {
        { int a, b, c, d; const int n = keyFifo.getNumReady(); keyFifo.prepareToRead (n, a, b, c, d); for (int i = 0; i < b + d; ++i) { const int q = keyIn[(size_t) (i < b ? a + i : c + i - b)]; midi.addEvent ((q >> 8) > 0 ? juce::MidiMessage::noteOn (1, q & 255, (juce::uint8) (q >> 8)) : juce::MidiMessage::noteOff (1, q & 255), 0); } keyFifo.finishedRead (b + d); }
        bool on = false; for (const auto meta : midi) on = on || (meta.numBytes > 2 && (meta.data[0] & 0xf0) == 0x90 && meta.data[2] > 0);
        if (on && internal) { if (kp.K->mode == kFollow) kp.pos = beat; quiet(); internal = false; }   // your hands take over from Play
        if (! internal && (! roll || K->wait || K->mode != kFollow || on || kp.root >= 0))
        {
            keysBlock (midi, N, roll, ppq, bpm); flushOffs (out, 0, N, false); ens.process (audio.getWritePointer (0), audio.getWritePointer (1), N); const float v = par ("vol") * 1.25f; audio.applyGainRamp (0, N, volNow, v); volNow = v; midi.clear(); if (! out.isEmpty()) midi.addEvents (out, 0, N, 0); samples += N; clock = (double) samples / ens.sr; beatNow = beat; runningNow = kp.going || roll; return;
        }
    }
    if (prog.perform && T == nullptr)
    {
        performBlock (midi, N, roll, perfRoll, ppq, bpm); perfRoll = roll; flushOffs (out, 0, N, false); ens.process (audio.getWritePointer (0), audio.getWritePointer (1), N); const float v = par ("vol") * 1.25f; audio.applyGainRamp (0, N, volNow, v); volNow = v; midi.clear(); if (! out.isEmpty()) midi.addEvents (out, 0, N, 0); samples += N; clock = (double) samples / ens.sr; beatNow = beat; runningNow = perfE.playing || roll; return;
    }
    int at = 0; const bool live = L != nullptr && T == nullptr;
    auto run = [&] (int to) { const int n = to - at; if (n <= 0) return; if (roll || internal) seg (L, T, out, at, n, beat, bpm); at = to; };
    for (auto it = midi.begin(); it != midi.end();)
    {
        const int pos = juce::jlimit (0, N - 1, (*it).samplePosition); run (pos); bool newOn = false, off = false;
        for (; it != midi.end() && juce::jlimit (0, N - 1, (*it).samplePosition) == pos; ++it)
        {
            const auto m = (*it).getMessage(); if (m.isNoteOn()) { hold (m.getNoteNumber(), true); newOn = true; } else if (m.isNoteOff()) { hold (m.getNoteNumber(), false); off = true; } else if (m.isController() && m.getControllerNumber() == 1) { dynNow = (float) m.getControllerValue() / 127.0f; dynFromWheel = true; }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (int i = 0; i < 128; ++i) hold (i, false); off = true; }
        }
        if (! live) { if (nHeld == 0) juce::zeromem (peak, sizeof (peak)); continue; }
        if (L->write) { if (off && nHeld == 0 && ! roll) { Chord c; if (chordOf (peak, *L, c)) { c.r = {}; const juce::SpinLock::ScopedTryLockType ll (learnLock); if (ll.isLocked()) { learnt = c; learnReady = true; } } } }
        else { Chord c; if (newOn && chordOf (held, *L, c)) { chordFromMidi = true; setChord (c, pos); } if (off && nHeld == 0 && par ("latch") < 0.5f && chordFromMidi) { haveChord = false; ens.releaseAll (0.3); flushOffs (out, pos, N - pos, true); if (internal) internal = false; } }
        if (nHeld == 0) juce::zeromem (peak, sizeof (peak));
    }
    run (N);
    if (internal && T != nullptr && ! T->loop && beat > T->len + (own ? 0.5 : 1)) internal = false;
    flushOffs (out, 0, N, false);
    ens.process (audio.getWritePointer (0), audio.getWritePointer (1), N); const float v = par ("vol") * 1.25f; audio.applyGainRamp (0, N, volNow, v); volNow = v;
    midi.clear(); if (! out.isEmpty()) midi.addEvents (out, 0, N, 0);
    samples += N; clock = (double) samples / ens.sr; beatNow = beat; secNow = curSec; runningNow = internal || roll;
}

/* ---------- saving ---------- */
void Processor::getStateInformation (juce::MemoryBlock& mb)
{
    const juce::ScopedLock ml (modelLock); auto t = params.copyState(); t.setProperty ("perform", performText(), nullptr); t.setProperty ("music", juce::JSON::toString (model->toVar(), true), nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, mb);
}
void Processor::setStateInformation (const void* d, int n)
{
    auto x = getXmlFromBinary (d, n); if (x == nullptr) return; auto t = juce::ValueTree::fromXml (*x); if (! t.hasType ("CrateScore")) return; const juce::String m = t.getProperty ("music").toString(); const juce::String pf = t.getProperty ("perform").toString(); t.removeProperty ("perform", nullptr); t.removeProperty ("music", nullptr); params.replaceState (t);
    { const juce::ScopedLock ml (modelLock); model->key = (int) par ("key"); model->maj = par ("mode") > 0.5f; model->fromVar (juce::JSON::parse (m)); } previewing = -1; dynNow = par ("dyn"); performLoad (pf); loadShared(); push(); changed.sendChangeMessage();
}
// kept mixes and shapes are there in every song; a song also keeps the ones it uses
void Processor::loadShared()
{
    const auto v = juce::JSON::parse (shared->file); if (! v.isObject()) return; const juce::ScopedLock ml (modelLock);
    if (auto* X = v["mixes"].getDynamicObject()) for (auto& m : X->getProperties()) if (! model->mixes.count (m.name.toString())) model->mixes[m.name.toString()] = Mix::from_ (m.value);
    if (auto* Y = v["shapes"].getDynamicObject()) for (auto& m : Y->getProperties()) if (! model->myShapes.count (m.name.toString())) { auto L = Model::secs (m.value); if (! L.empty()) model->myShapes[m.name.toString()] = L; } if (auto* W = v["sounds"].getDynamicObject()) for (auto& m : W->getProperties()) if (! model->mySounds.count (m.name.toString())) model->mySounds[m.name.toString()] = m.value.toString();
}
void Processor::saveShared()
{
    const auto v = model->toVar(); auto* o = new juce::DynamicObject(); juce::var keep (o); o->setProperty ("mixes", v["mixes"]); o->setProperty ("shapes", v["shapes"]); o->setProperty ("sounds", v["sounds"]); shared->file.getParentDirectory().createDirectory(); shared->file.replaceWithText (juce::JSON::toString (keep));
}

/* ---------- files ---------- */
std::shared_ptr<Timeline> Processor::currentTimeline() const
{
    if (model->view == 3) return performTimeline(); const juce::ScopedLock ml (modelLock); auto& m = *model; if (m.view == 1 && m.keys == kAnswer && keySet != nullptr && ! keySet->ev.empty()) { std::vector<PartEv> P (keySet->g.size()); int n[4] = {}; for (size_t i = 0; i < P.size(); ++i) { P[i].i = (int) i; P[i].g = keySet->g[i]; P[i].pan = keySet->pan[i]; } for (auto& e : keySet->ev) { auto& p = P[(size_t) e.ch]; if (p.ev.empty()) { p.ins = e.ins; p.perc = e.perc; p.key = juce::String::charToString (kRoles[e.role]) + juce::String (n[e.role]); p.nm = juce::String (roleName (e.role)) + (n[e.role]++ ? " " + juce::String (n[e.role]) : juce::String()); } p.ev.push_back ({ e.t, e.d, e.p, juce::roundToInt (e.v * 127) }); } P.erase (std::remove_if (P.begin(), P.end(), [] (auto& p) { return p.ev.empty(); }), P.end()); return makeTimeline (std::move (P), std::ceil (keySet->len / 4) * 4, true, 2); } if (m.view == 1) return makeTimeline (m.mixNotes (m.mix, m.mix.bars), m.mix.bars * 4, true, 2); if (m.view == 2) { auto t = makePiece (m); t->loop = false; return t; }
    const int bars = m.loopBars ((int) par ("sec")); const double d = dynNow.load(); return makeTimeline (m.scNotes ((int) par ("sec"), m.prog, bars, d, d, m.col, m.parts()), bars * 4, true, 0);
}
std::shared_ptr<Timeline> Processor::exportTimeline() const { bool whole = false; { const juce::SpinLock::ScopedLockType l (perfLock); whole = model->view == 3 && perfE.s.split; } if (whole) { auto t = performTimeline(); std::vector<PartEv> P; for (auto& p : t->parts) if (! p.ev.empty()) P.push_back (p); return makeTimeline (std::move (P), t->len, true, 2); } std::vector<std::vector<int>> f; return asShown (*currentTimeline(), f); }   // what drags out: one track for each part in the window
juce::File Processor::exportDir() const { auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports/Score"); d.createDirectory(); return d; }
juce::String Processor::fileName() const
{
    auto& m = *model; juce::String n = m.view == 3 ? juce::String (perfE.s.title) + " " + juce::String (perfE.s.ph[perfE.s.slot].name) : m.view == 0 ? m.score + " " + secName ((int) par ("sec")) : m.view == 1 ? m.mixName (m.mix) : m.score + " piece"; if (m.view == 1) { n = plain (n.replace (juce::String::fromUTF8 (" \xc3\x97 "), " and ").replace (" + ", " and ").replace (", ", " ")); juce::StringArray w; w.addTokens (n, " ", ""); for (auto& x : w) if (x != "and") x = x.substring (0, 1).toUpperCase() + x.substring (1); n = w.joinIntoString (" ") + " mix"; } n = n.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -").trim();
    return n + " " + juce::String (juce::roundToInt (tempo())) + " BPM " + juce::String (keyName (m.key)).replaceCharacter ('#', 's') + (m.maj ? " major" : " minor");
}
static bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile(); auto os = f.createOutputStream(); if (os == nullptr) return false; juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> a (w.createWriterFor (os.get(), sr, 2, 24, {}, 0)); if (a == nullptr) return false; os.release(); return a->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
juce::File Processor::audioFile()
{
    auto t = currentTimeline(); if (t->ev.empty()) return {}; const double sr = getSampleRate() > 0 ? getSampleRate() : 44100; const juce::String sig = juce::JSON::toString (model->toVar(), true) + fileName() + juce::String (par ("room")) + juce::String (par ("vol")) + juce::String (dynNow.load()) + juce::String (sr) + juce::String (tempo());
    if (lastBounce.first.existsAsFile() && lastBounce.second == sig) return lastBounce.first; const auto b = bounce (*t, tempo(), sr, (int) par ("room"), -2, par ("vol") * 1.25f); auto f = exportDir().getNonexistentChildFile (fileName(), ".wav", false); if (! writeWav (f, b, sr)) return {}; lastBounce = { f, sig }; return f;
}
juce::StringArray Processor::stemFiles()
{
    auto t = currentTimeline(); juce::StringArray out2; if (t->ev.empty()) return out2; const double sr = getSampleRate() > 0 ? getSampleRate() : 44100, bpm = tempo(); auto dir = exportDir().getNonexistentChildFile (fileName() + " stems", "", false); dir.createDirectory();
    std::vector<std::vector<int>> from; const auto shown = asShown (*t, from); std::vector<std::pair<std::vector<int>, juce::String>> jobs; for (size_t i = 0; i < from.size(); ++i) jobs.push_back ({ from[i], shown->parts[i].nm }); for (auto& e : t->ev) if (e.ch < 0) { jobs.push_back ({ { -1 }, "Transitions" }); break; }
    std::vector<juce::String> made (jobs.size()); std::atomic<int> next { 0 }; const int rm = (int) par ("room"); const float vol = par ("vol") * 1.25f; std::vector<std::thread> pool;
    for (int k = juce::jlimit (1, 8, (int) std::thread::hardware_concurrency()); --k >= 0;) pool.emplace_back ([&] { for (;;) { const int j = next++; if (j >= (int) jobs.size()) return; auto f = dir.getChildFile (juce::String (j + 1).paddedLeft ('0', 2) + " " + juce::File::createLegalFileName (jobs[(size_t) j].second) + ".wav"); juce::AudioBuffer<float> b; for (int c : jobs[(size_t) j].first) { auto x = bounce (*t, bpm, sr, rm, c, vol); if (b.getNumSamples() == 0) b = std::move (x); else for (int q = 0; q < 2; ++q) b.addFrom (q, 0, x, q, 0, juce::jmin (b.getNumSamples(), x.getNumSamples())); } if (writeWav (f, b, sr)) made[(size_t) j] = f.getFullPathName(); } });
    for (auto& p : pool) p.join(); for (auto& m : made) if (m.isNotEmpty()) out2.add (m); return out2;
}
juce::File Processor::midiFile()
{
    auto t = exportTimeline(); if (t->ev.empty()) return {}; juce::MidiFile mf; mf.setTicksPerQuarterNote (960); juce::MidiMessageSequence s0; s0.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / tempo()))); s0.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4)); mf.addTrack (s0); int c = 0;
    for (auto& p : t->parts) { juce::MidiMessageSequence s; s.addEvent (juce::MidiMessage::textMetaEvent (3, p.nm)); const int ch = 1 + c++ % 16; for (auto& e : p.ev) { s.addEvent (juce::MidiMessage::noteOn (ch, juce::jlimit (0, 127, e.p), (juce::uint8) juce::jlimit (1, 127, e.v)), e.t * 960); s.addEvent (juce::MidiMessage::noteOff (ch, juce::jlimit (0, 127, e.p)), (e.t + juce::jmax (0.05, e.d)) * 960 - 1); } s.updateMatchedPairs(); s.addEvent (juce::MidiMessage::endOfTrack(), juce::jmax (t->len * 960, s.getEndTime())); mf.addTrack (s); }
    keepParts (partList (*t));   // so Crate Instrument knows these parts when it meets them
    auto f = exportDir().getNonexistentChildFile (fileName(), ".mid", false); juce::FileOutputStream os (f); if (! os.openedOk()) return {}; mf.writeTo (os); os.flush(); return f;
}
// each part's name, sound and level, and enough of its notes to know it by
PartList Processor::partList (const Timeline& t) const
{
    PartList l; l.name = fileName(); l.beats = t.len; l.room = (int) par ("room"); l.loop = t.loop; l.at = juce::Time::currentTimeMillis(); const double sp = 60 / tempo();
    for (auto& p : t.parts) { PartInfo q; q.nm = p.nm; q.id = sounds().patch (p.ins).id; q.g = p.g; q.pan = p.pan; std::vector<double> d; for (auto& e : p.ev) { d.push_back (e.d * sp); q.n.push_back ({ e.t, e.p }); } std::sort (q.n.begin(), q.n.end()); if (! d.empty()) { std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end()); q.len = d[d.size() / 2]; if (q.len < 0.26) { int brief = 0; for (double x : d) brief += x < 0.26; if (brief < (int) d.size() * 9 / 10) q.len = 0.26; } } l.parts.push_back (std::move (q)); }
    PartInfo f; f.nm = "Transitions"; f.id = "fx"; f.g = 1; for (auto& e : t.ev) if (e.ch < 0) f.n.push_back ({ e.t, fxNote (e.ins, juce::roundToInt (e.d / 4)) }); if (! f.n.empty()) l.parts.push_back (std::move (f)); return l;
}
bool Processor::hasInstrument()
{
   #if JUCE_MAC
    for (auto root : { juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library"), juce::File ("/Library") }) for (auto* n : { "Audio/Plug-Ins/VST3/Crate Instrument.vst3", "Audio/Plug-Ins/Components/Crate Instrument.component" }) if (root.getChildFile (n).exists()) return true; return false;
   #else
    return true;
   #endif
}
// a Live Set with every part on its own track. It asks for the instrument in the format this plug-in itself was loaded as, since that one is switched on in Live
juce::File Processor::liveFile()
{
    auto t = exportTimeline(); if (t->ev.empty()) return {}; const auto L = partList (*t); std::vector<std::vector<LiveSet12::Note>> N;
    for (auto& p : t->parts) { std::vector<LiveSet12::Note> n; for (auto& e : p.ev) n.push_back ({ e.t, e.d, e.p, e.v }); N.push_back (std::move (n)); } if (L.parts.size() > N.size()) { std::vector<LiveSet12::Note> n; for (auto& e : t->ev) if (e.ch < 0) n.push_back ({ e.t, (double) e.d, fxNote (e.ins, juce::roundToInt (e.d / 4)), 127 }); N.push_back (std::move (n)); }
    keepParts (L); const LiveSet12 S; auto f = exportDir().getNonexistentChildFile (fileName(), ".als", false); return LiveSet12::write (f, S.make (L, N, tempo(), wrapperType == wrapperType_AudioUnit)) ? f : juce::File();
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace cs

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new cs::Processor(); }
