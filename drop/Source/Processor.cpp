#include "Processor.h"
#include "Editor.h"
#include "DrumRack.h"

namespace drp
{
static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; static const char* n[kLevels] = { "Call level", "Response level", "Second call level", "Second response level", "Drums level", "Volume" }; static const char* id[kLevels] = { "lA", "lB", "lC", "lD", "lK", "vol" };
    for (int i = 0; i < kLevels; ++i) l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id[i], 1 }, n[i], juce::NormalisableRange<float> (0, 1.5f), 1.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.001f ? String ("Off") : String (juce::Decibels::gainToDecibels (v), 1) + " dB"; }))); l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "follow", 1 }, "Play with the DAW", true)); return l;
}
juce::AudioProcessor::BusesProperties Processor::buses() { auto b = juce::AudioProcessor::BusesProperties().withOutput ("Mix", juce::AudioChannelSet::stereo(), true); for (auto* n : { "Call", "Response", "Second call", "Second response", "Drums" }) b = b.withOutput (n, juce::AudioChannelSet::stereo(), false); return b; }

Processor::Processor() : juce::AudioProcessor (buses()), params (*this, nullptr, "CrateDrop", layout())
{
    addDefaultFormatsToManager (formats); static const char* id[kLevels] = { "lA", "lB", "lC", "lD", "lK", "vol" }; for (int i = 0; i < kLevels; ++i) lev[i] = params.getRawParameterValue (id[i]); follow = params.getRawParameterValue ("follow"); for (auto& p : players) p = nullptr; for (auto& m : meters) m = 0;
    d.key = 5; fresh ("neuro"); past.clear(); startTimerHz (20);
}
Processor::~Processor() { stopTimer(); alive->store (false); windows.clear(); pool.removeAllJobs (true, 20000); for (auto& p : players) p = nullptr; prog = nullptr; kitNowA = nullptr; }
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return true; }

void Processor::retire (std::shared_ptr<const void> p) { if (p != nullptr) old.push_back ({ std::move (p), blocks.load(), juce::Time::getMillisecondCounter() }); }
void Processor::timerCallback() { const auto b = blocks.load(), ms = juce::Time::getMillisecondCounter(); old.erase (std::remove_if (old.begin(), old.end(), [&] (const Old& o) { return b - o.at >= 3 || ms - o.ms > 3000; }), old.end()); for (int v = 0; v < 4; ++v) if (playerKept[v] != nullptr && d.v[v].src.kind == kHigh) static_cast<HighPlayer*> (playerKept[v].get())->tick(); listen(); take(); }

// ---- the mix -----------------------------------------------------------------------------------------------------------
String Processor::loudKey (int v) const
{
    String k; if (v == 4) { k << "drums" << d.rows().joinIntoString ("") << d.kitId() << (int) d.ds; for (int i = 0; i < 8; ++i) k << d.hit[i] << "," << String (d.rowLevel[i], 2); for (auto& f : d.kfx) k << f.first << String (f.second, 2); k << (kit != nullptr ? kit->hit[1] != nullptr ? kit->hit[1]->name : String ("-") : String ("none")); return k; }
    const auto& s = d.v[v].src; k << s.kind << "|" << s.name << "|" << s.ident << "|" << s.mine.hashCode64() << "|" << s.sound << "|" << d.base (v) << "|" << (int) s.hold << String (s.tune, 1) << String (s.fade, 3) << String (s.start, 2) << s.rootNote; for (float m : s.macro) k << "," << String (m, 2); for (auto& f : d.v[v].fx) k << f.first << String (f.second, 2); return k;
}
// plays one voice by itself through its own effects, on notes of a few lengths, and says how loud it was
Loud Processor::measure (const Drop& d, int v, std::shared_ptr<Player> p, std::shared_ptr<const Kit> k, double bpm)
{
    constexpr double R = 44100; constexpr int B = 512; Program g; g.beats = 8; g.phrase = 4; g.mix = true; for (auto& x : g.level) x = 1; if (v == 4) { auto q = d; q.len = 4; q.drums = true; const auto r = programOf (q); g.lane[4] = r->lane[4]; for (auto& x : g.lane[4].au) x.clear(); g.lane[4].wins.clear(); for (int i = 0; i < 8; ++i) g.row[i] = r->row[i]; if (k == nullptr) return {}; }
    else { const int b = juce::jlimit (0, 127, d.base (v)); auto& L = g.lane[v]; const bool wide = d.v[v].src.kind == kHigh; if (wide) L.ev = { { 0, 3.9, b, 110 }, { 4, 3.9, b + 3, 110 } }; else L.ev = { { 0, 0.5, b, 112 }, { 0.75, 0.25, b, 104 }, { 1.25, 0.75, b + 3, 112 }, { 2, 1.5, b, 112 }, { 4, 0.5, b, 112 }, { 4.5, 0.25, b + 7, 104 }, { 5, 0.5, b, 104 }, { 6, 1.5, b - 2, 112 } }; for (auto& f : d.v[v].fx) for (int c = 0; c < 7; ++c) if (f.first == kColours[c].id) L.col[c] = f.second; if (p == nullptr) return {}; p->prepare (R, B); }
    auto r = std::make_unique<Rack>(); r->prepare (R, B); r->ducks = false; Player* pl[4] = {}; if (v < 4) { pl[v] = p.get(); r->maxLatency = std::min (8000, p->latency()); } Probe ear; ear.prepare (R); r->probe[v] = &ear; double at = 0; const int n = (int) (8 * 60 / bpm * R); for (int i = 0; i < n && at >= 0; i += B) at = r->block (g, pl, k.get(), B, at, 0, 8, true, bpm, nullptr, 0, 1 << v); return { Probe::mean (ear.e, false), Probe::mean (ear.e, true) };
}
void Processor::fillTrims (Program& p)
{
    for (int v = 0; v < 5; ++v) { Loud q { -15.5, -18 }; auto f = known.find (loudKey (v)); if (f != known.end()) q = last[v] = f->second, hasLast[v] = true; else if (hasLast[v] && (v == 4 || d.v[v].src.kind != kHost)) q = last[v]; p.trim[v] = v == 4 ? drumTrim (q, d.drumPush) : trimFor (q, d.sub, d.v[v].src.kind == kHigh); }
}
void Processor::listen()
{
    for (int v = 0; v < 5; ++v)
    {
        const auto k = loudKey (v); const bool same = k == wasKey[v]; wasKey[v] = k; if (! same || known.count (k)) continue;
        // another plug-in can only be heard while it plays
        if (v < 4 && d.v[v].src.kind == kHost) { if (earsReady.load() >> v & 1) { known[k] = { Probe::mean (ears[v].e, false), Probe::mean (ears[v].e, true) }; earsReady &= ~(1 << v); push(); } continue; }
        if (asked.count (k) || (v == 4 && kit == nullptr)) continue; auto p = v < 4 ? playerFor (v, true) : std::shared_ptr<Player>(); if (v < 4 && p == nullptr) continue; asked.insert (k);
        pool.addJob ([this, live = alive, v, k, p, d = d, kit = kit, bpm = bpmNow.load()] { const auto q = measure (d, v, p, kit, bpm); juce::MessageManager::callAsync ([this, live, k, q] { if (! live->load()) return; if (known.size() > 4000) known.clear(); known[k] = q; asked.erase (k); push(); }); });
    }
}
// before anything is written to a file, every sound has been heard
void Processor::hearNow() { bool any = false; for (int v = 0; v < 5; ++v) { const auto k = loudKey (v); if (known.count (k) || (v < 4 && d.v[v].src.kind == kHost) || (v == 4 && kit == nullptr)) continue; auto p = v < 4 ? playerFor (v, true) : std::shared_ptr<Player>(); if (v < 4 && p == nullptr) continue; known[k] = measure (d, v, p, kit, bpmNow.load()); any = true; } if (any) push(); }

// ---- playing it in ------------------------------------------------------------------------------------------------------
void Processor::record (bool b) { if (b == recording.load()) return; held.clear(); fifo.reset(); if (b) { mark(); recorded = 0; } recording = b; changed.sendChangeMessage(); }
void Processor::take()
{
    if (! recording.load() && fifo.getNumReady() == 0) return; int a, n, b, m; fifo.prepareToRead (fifo.getNumReady(), a, n, b, m); std::vector<Played> got; for (int i = 0; i < n; ++i) got.push_back (played[a + i]); for (int i = 0; i < m; ++i) got.push_back (played[b + i]); fifo.finishedRead (n + m); bool any = false; const double U = d.u * 4, N = d.u * 16;
    for (auto& e : got)
    {
        if (e.on) { held[e.note] = e; continue; } auto h = held.find (e.note); if (h == held.end()) continue; const auto q = h->second; held.erase (h); const int i = juce::jlimit (0, d.cells() - 1, (int) (q.beat / U)), v = d.voiceOf (d.at (i)); if (v < 0) continue;
        const double raw = (q.beat - i * U) * 4; double s = std::round (raw / recordGrid) * recordGrid; if (s >= N) s = 0; double l = (e.beat - q.beat) * 4; if (l <= 0) l += N; Note x; x.s = s; x.l = juce::jlimit (recordGrid, N - s, std::max (recordGrid, std::round (l / recordGrid) * recordGrid)); x.p = juce::jlimit (-36, 36, q.note - d.base (v)); x.v = juce::jlimit (1, 127, juce::roundToInt (q.vel * 127));
        auto L = d.line (i); L.erase (std::remove_if (L.begin(), L.end(), [&] (auto& z) { return z.s >= x.s - 0.01 && z.s < x.s + x.l - 0.01; }), L.end()); L.push_back (x); d.keep (i, L, recordOne); ++recorded; any = true;
    } if (any) push();
}

// ---- writing a drop ---------------------------------------------------------------------------------------------------
Source Processor::rollSource (int v) const
{
    auto& r = juce::Random::getSystemRandom(); const auto& q = style (d.g); const bool airy = q.id == "liquid" || q.id == "house" || q.id == "ukg" || q.id == "jungle" || q.id == "dance"; const int kind = soundsFrom == lowOnly ? kLow : soundsFrom == solOnly ? kSol : soundsFrom == hilOnly || (soundsFrom == both && v > 0 && v < 3 && r.nextFloat() < 0.3f) ? kHil : soundsFrom == highOnly || (airy && v == 2 && r.nextFloat() < 0.4f) ? kHigh : r.nextFloat() < 0.6f ? kLow : kSol; if (kind == kHil) { const auto& H = presetsOf (kHil); const auto& p = H[(size_t) r.nextInt ((int) H.size())]; Source s; s.kind = kHil; s.name = p.name; s.shift = p.shift; return s; } if (kind == kHigh) { const auto& H = presetsOf (kHigh); int at = r.nextInt ((int) H.size()); for (int t = 0; t < 200 && ! quick (at); ++t) at = r.nextInt ((int) H.size()); const auto& p = H[(size_t) at]; Source s; s.kind = kHigh; s.name = p.name; s.shift = p.shift; return s; } const auto& want = (kind == kSol ? q.sol : q.gun)[v & 1]; std::vector<const Synth*> L; for (auto& p : presetsOf (kind)) if (want.contains (p.group)) L.push_back (&p);
    Source s; s.kind = kind; if (L.empty()) { s.kind = kLow; s.name = presetsOf (kLow).front().name; return s; } auto* p = L[(size_t) r.nextInt ((int) L.size())]; s.name = p->name; s.shift = p->shift; return s;
}
void Processor::fresh (const String& g)
{
    if (version > 0) mark(); Drop n; n.g = style (g).id; n.key = d.key; n.major = d.major; if (version > 0) { n.len = d.len; n.u = d.u; n.form = d.form; n.en = d.en; n.sp = d.sp; n.mx = d.mx; n.drums = d.drums; n.sub = d.sub; n.duck = d.duck; n.drumPush = d.drumPush; n.mix = d.mix; } n.clearSnare = style (g).snare; n.ds = dice(); n.ms = dice(); d.g = n.g; Source keep[4]; bool kept[4];
    for (int i = 0; i < 4; ++i) { kept[i] = d.v[i].lock; if (kept[i]) n.v[i] = d.v[i]; else { n.v[i].src = rollSource (i); n.v[i].seed = dice(); n.colour (i); } keep[i] = n.v[i].src; } n.seq = n.shape(); n.plan(); d = n; for (int i = 0; i < 4; ++i) if (! kept[i]) rebuild (i);
    if (! hosted.load()) { ownBpm = style (g).bpm; bpmNow = ownBpm; } loadKit(); push();
}
// the same style and sounds to choose from, with every phrase waiting for you to write it
void Processor::blank() { fresh (d.g); d.blank(); push(); }
void Processor::vary()
{
    mark(); auto& r = juce::Random::getSystemRandom(); const float x = r.nextFloat(); for (int i = 1; i < 4; ++i) if (! d.v[i].lock) { if (x < 0.7f) { d.v[i].seed = dice(); const String L = String::charToString ((juce::juce_wchar) ('A' + i)); d.own.erase (L); d.own.erase (L.toLowerCase()); } if (x > 0.35f) { d.v[i].src = rollSource (i); rebuild (i); } }
    String s; for (int i = 0; i < d.seq.length(); ++i) { auto c = d.seq[i]; if (c != '.' && c != 'F' && i > 1 && r.nextFloat() < 0.35f) c = juce::CharacterFunctions::isUpperCase (c) ? juce::CharacterFunctions::toLowerCase (c) : juce::CharacterFunctions::toUpperCase (c); s << String::charToString (c); } d.seq = s; if (d.mx > 0) { d.ms = dice(); d.plan (true); } push();
}
// the same call, with new answers in another shape
void Processor::second()
{
    mark(); auto& r = juce::Random::getSystemRandom(); for (int i = 0; i < 4; ++i) if (! d.v[i].lock) { if (i == 0) { if (r.nextBool()) d.v[0].seed = dice(); continue; } d.v[i].src = rollSource (i); d.v[i].seed = dice(); d.colour (i); rebuild (i); } StringArray f; for (auto& x : forms()) if (x.id != d.form && x.id != "solo") f.add (x.id); d.form = f[r.nextInt (f.size())]; d.seq = d.shape(); d.own.clear(); d.cell.clear(); for (auto& m : d.mv) for (auto& x : m.second) x.me = false; d.ms = dice(); d.plan(); push();
}
void Processor::push()
{
    while (d.seq.length() < d.cells()) d.seq << "."; auto p = std::make_shared<Program> (*programOf (d)); fillTrims (*p); retire (progKept); progKept = p; prog.store (p.get()); if (looping >= d.cells()) looping = -1; if (looping < 0) { loA = 0; hiA = p->beats; } else { loA = looping * d.u * 4; hiA = (looping + 1) * d.u * 4; } bounced.clear(); ++version; changed.sendChangeMessage();
}
void Processor::remember() { for (int i = 0; i < 4; ++i) if (playerKept[i] != nullptr && playerKept[i]->plugin() != nullptr) { juce::MemoryBlock m; playerKept[i]->plugin()->getStateInformation (m); d.v[i].src.state = m; } }
String Processor::snapshot() { auto v = d.toVar(); v.getDynamicObject()->setProperty ("bpm", ownBpm); return juce::JSON::toString (v, true); }
void Processor::mark() { past.push_back (snapshot()); if (past.size() > 60) past.erase (past.begin()); future.clear(); }
void Processor::undo() { if (past.empty()) return; future.push_back (snapshot()); const auto s = past.back(); past.pop_back(); restore (s); }
void Processor::redo() { if (future.empty()) return; past.push_back (snapshot()); const auto s = future.back(); future.pop_back(); restore (s); }
static bool same (const Source& a, const Source& b) { return a.kind == b.kind && a.name == b.name && a.ident == b.ident && a.mine == b.mine && a.sound == b.sound; }
void Processor::restore (const String& s)
{
    const auto v = juce::JSON::parse (s); if (! v.isObject()) return; auto was = d; d = Drop::fromVar (v); if (v.hasProperty ("bpm")) { ownBpm = juce::jlimit (40.0, 300.0, (double) v["bpm"]); if (! hosted.load()) bpmNow = ownBpm; }
    for (int i = 0; i < 4; ++i) { if (playerKept[i] != nullptr && same (was.v[i].src, d.v[i].src)) { if (d.v[i].src.kind != kHost) { for (int m = 0; m < 8; ++m) was.v[i].src.macro[m] = d.v[i].src.macro[m]; setMacro (i, 0, d.v[i].src.macro[0]); } } else rebuild (i); } loadKit(); push();
}
void Processor::getStateInformation (juce::MemoryBlock& m)
{
    remember(); auto* o = new juce::DynamicObject(); const var k (o); o->setProperty ("drop", juce::JSON::parse (snapshot())); o->setProperty ("from", soundsFrom); o->setProperty ("keys", keysTo.load()); auto* S = new juce::DynamicObject();
    // a one-shot of yours is kept inside the project too, so it still plays if the file moves
    for (int i = 0; i < 4; ++i) if (d.v[i].src.kind == kSample && samples[i] != nullptr && samples[i]->audio.getNumSamples() < samples[i]->rate * 20) { juce::MemoryOutputStream os; { juce::FlacAudioFormat f; juce::MemoryBlock b; if (auto* w = f.createWriterFor (new juce::MemoryOutputStream (b, false), samples[i]->rate, (unsigned) samples[i]->audio.getNumChannels(), 24, {}, 5)) { Buffer c (samples[i]->audio); const float mx = c.getMagnitude (0, c.getNumSamples()); if (mx > 1) c.applyGain (1 / mx); w->writeFromAudioSampleBuffer (c, 0, c.getNumSamples()); delete w; S->setProperty ("s" + String (i), juce::Base64::toBase64 (b.getData(), b.getSize())); } } }
    o->setProperty ("samples", var (S)); auto t = params.copyState(); t.setProperty ("drop", juce::JSON::toString (k, true), nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, m);
}
static SamplePtr readSample (std::unique_ptr<juce::AudioFormatReader> r, const String& name, const juce::File& f) { if (r == nullptr || r->lengthInSamples < 2 || r->sampleRate < 1000) return {}; auto s = std::make_shared<Sample>(); const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 120)); s->audio.setSize (std::min (2, (int) r->numChannels), n); r->read (&s->audio, 0, n, 0, true, r->numChannels > 1); s->rate = r->sampleRate; s->name = name; s->file = f; return s; }
static SamplePtr readFile (const juce::File& f) { juce::AudioFormatManager m; m.registerBasicFormats(); return readSample (std::unique_ptr<juce::AudioFormatReader> (m.createReaderFor (f)), f.getFileNameWithoutExtension(), f); }
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (x == nullptr || ! x->hasTagName ("CrateDrop")) return; auto t = juce::ValueTree::fromXml (*x); const auto v = juce::JSON::parse (t.getProperty ("drop").toString()); t.removeProperty ("drop", nullptr); params.replaceState (t); if (! v.isObject()) return; soundsFrom = juce::jlimit (0, 4, (int) v["from"]); keysTo = juce::jlimit (0, 4, (int) v["keys"]);
    for (int i = 0; i < 4; ++i) { samples[i].reset(); const auto b = v["samples"][juce::Identifier ("s" + String (i))].toString(); if (b.isEmpty()) continue; juce::MemoryOutputStream os; juce::Base64::convertFromBase64 (os, b); juce::FlacAudioFormat f; const auto src = v["drop"]["v"][(int) i]; samples[i] = readSample (std::unique_ptr<juce::AudioFormatReader> (f.createReaderFor (new juce::MemoryInputStream (os.getData(), os.getDataSize(), true), true)), src["name"].toString(), juce::File::isAbsolutePath (src["ident"].toString()) ? juce::File (src["ident"].toString()) : juce::File()); }
    for (auto& p : playerKept) if (p != nullptr) { const int i = (int) (&p - playerKept); closeWindow (i); players[i] = nullptr; retire (p); p.reset(); } past.clear(); future.clear(); restore (juce::JSON::toString (v["drop"], true)); past.clear();
}

// ---- sounds -----------------------------------------------------------------------------------------------------------
std::shared_ptr<Player> Processor::playerFor (int v, bool forFile)
{
    const auto& s = d.v[v].src; std::shared_ptr<Player> p; if (s.kind == kLow) p = std::make_shared<LowPlayer> (settingsOf<LowNS> (s)); else if (s.kind == kSol) p = std::make_shared<SolPlayer> (settingsOf<SolNS> (s)); else if (s.kind == kHigh) p = std::make_shared<HighPlayer> (settingsOf<HighNS> (s), forFile); else if (s.kind == kHil) p = std::make_shared<HilPlayer> (settingsOf<HilNS> (s)); else if (s.kind == kSample) { if (samples[v] == nullptr || (s.ident.isNotEmpty() && samples[v]->file.getFullPathName() != s.ident && juce::File (s.ident).existsAsFile())) if (auto q = s.ident.contains ("/") && ! juce::File::isAbsolutePath (s.ident) ? studioHit (s.ident) : juce::File::isAbsolutePath (s.ident) ? readFile (juce::File (s.ident)) : SamplePtr()) samples[v] = q; p = std::make_shared<SamplePlayer> (samples[v], s); } return p;
}
void Processor::rebuild (int v)
{
    closeWindow (v); ++tickets[v]; loading[v] = {}; if (d.v[v].src.kind == kHost) { players[v] = nullptr; retire (playerKept[v]); playerKept[v].reset(); const auto s = d.v[v].src; Found f { s.name, {}, s.ident.startsWith ("AudioUnit:") ? "AudioUnit" : "VST3", s.ident }; hostPlugin (v, f, s.sound); return; }
    auto p = playerFor (v); if (ready && p != nullptr) p->prepare (sr, blockSize); players[v] = p.get(); retire (playerKept[v]); playerKept[v] = p; setLatencies();
}
void Processor::setSource (int v, const Source& s) { mark(); remember(); auto q = s; if (q.kind == kSample) { q.rootNote = d.root() + q.shift + d.v[v].oct * 12; } d.v[v].src = q; if (q.kind != kHost) rebuild (v); push(); }
void Processor::setMacro (int v, int m, float x)
{
    auto& s = d.v[v].src; s.macro[m] = x; auto* p = playerKept[v].get(); if (p == nullptr) return; if (s.kind == kLow) static_cast<LowPlayer*> (p)->set (settingsOf<LowNS> (s)); else if (s.kind == kSol) static_cast<SolPlayer*> (p)->set (settingsOf<SolNS> (s)); else if (s.kind == kHigh) static_cast<HighPlayer*> (p)->set (settingsOf<HighNS> (s)); else if (s.kind == kHil) static_cast<HilPlayer*> (p)->set (settingsOf<HilNS> (s)); else if (s.kind == kSample) static_cast<SamplePlayer*> (p)->set (s); bounced.clear();
}
void Processor::stepSound (int v, int by)
{
    auto s = d.v[v].src; if (isSynth (s.kind)) { const auto& P = presetsOf (s.kind); int i = presetIndex (s.kind, s.name); const int n = (int) P.size(); i = i < 0 ? 0 : (i + by + n) % n; if (s.kind == kSol && P[(size_t) i].group == "Your Voice") i = by > 0 ? (presetIndex (kSol, s.name) + 11) % n : juce::jmax (0, i - 10); Source q; q.kind = s.kind; q.name = P[(size_t) i].name; q.shift = P[(size_t) i].shift; setSource (v, q); }
    else if (s.kind == kSample && juce::File::isAbsolutePath (s.ident)) { const juce::File f (s.ident); auto L = f.getParentDirectory().findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg"); L.sort(); const int i = L.indexOf (f); if (L.size() > 1) loadSample (v, L[(juce::jmax (0, i) + by + L.size()) % L.size()]); }
    else if (s.kind == kHost && s.sound.isNotEmpty()) { const auto& C = crateSounds(); int i = 0; for (size_t k = 0; k < C.size(); ++k) if (C[k].id == s.sound) i = (int) k; if (! C.empty()) { i = (i + by + (int) C.size()) % (int) C.size(); if (auto* f = crateInstrument()) { mark(); hostPlugin (v, *f, C[(size_t) i].id); } } }
    else if (s.kind == kHost && playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr) { auto* p = playerKept[v]->plugin(); const int n = p->getNumPrograms(); if (n > 1) { p->setCurrentProgram ((p->getCurrentProgram() + by + n) % n); ++version; changed.sendChangeMessage(); } else if (say) say ("Change its sound in its own window"); }
}
bool Processor::loadSample (int v, const juce::File& f)
{
    auto s = readFile (f); if (s == nullptr) { if (say) say ("Couldn't read " + f.getFileName()); return false; } mark(); samples[v] = s; Source q; q.kind = kSample; q.name = s->name; q.ident = f.getFullPathName(); q.hold = s->audio.getNumSamples() < s->rate * 1.5; q.rootNote = d.root() + d.v[v].oct * 12; d.v[v].src = q; rebuild (v); push(); return true;
}
const std::vector<Found>& Processor::instruments() { if (! looked) { found = findInstruments (formats); looked = true; } return found; }
const Found* Processor::crateInstrument() { const Found* r = nullptr; const bool au = wrapperType == wrapperType_AudioUnit; for (auto& f : instruments()) if (f.name == "Crate Instrument" && (r == nullptr || (f.format == "AudioUnit") == au)) r = &f; return r; }
const std::vector<Processor::CrateSound>& Processor::crateSounds()
{
    if (! lookedCrate) { lookedCrate = true; const auto v = juce::JSON::parse (String::fromUTF8 (BinaryData::instruments_json, BinaryData::instruments_jsonSize)); if (auto* A = v["ins"].getArray()) for (auto& x : *A) { const String id = x["id"], n = x["n"]; if (auto* P = x["p"].getArray()) for (auto& p : *P) crate.push_back ({ p["n"].toString(), id + "~" + p["n"].toString(), n }); }
        // sounds you saved in Crate Instrument or Crate Score
        const auto m = juce::JSON::parse (juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate/Crate Score/saved.json")); if (auto* W = m["sounds"].getDynamicObject()) for (auto& p : W->getProperties()) crate.push_back ({ p.name.toString(), p.value.toString(), "Yours" }); } return crate;
}
static juce::MemoryBlock crateState (const String& id) { juce::XmlElement x ("CrateInstrument"); x.setAttribute ("sound", id); x.setAttribute ("auto", 0); x.setAttribute ("part", ""); juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (x, m); return m; }
void Processor::hostPlugin (int v, const Found& f, const String& sound)
{
    Source s; s.kind = kHost; s.name = f.name; s.ident = f.ident; s.sound = sound; if (sound.isNotEmpty()) s.shift = sound.startsWith ("808") || sound.startsWith ("bass") || sound.startsWith ("sub") ? 0 : 24; if (d.v[v].src.kind == kHost && d.v[v].src.ident == f.ident && d.v[v].src.sound == sound) s = d.v[v].src; else if (sound.isEmpty()) s.shift = 12;
    // already running: only its sound changes
    if (sound.isNotEmpty() && playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr && d.v[v].src.ident == f.ident) { const auto m = crateState (sound); playerKept[v]->plugin()->setStateInformation (m.getData(), (int) m.getSize()); d.v[v].src = s; push(); return; }
    d.v[v].src = s; closeWindow (v); players[v] = nullptr; retire (playerKept[v]); playerKept[v].reset(); loading[v] = "Opening " + f.name + "..."; const int ticket = ++tickets[v]; push(); juce::AudioPluginFormat* fmt = nullptr; for (auto* x : formats.getFormats()) if (x->getName() == (f.format == "AudioUnit" ? "AudioUnit" : "VST3")) fmt = x; juce::OwnedArray<juce::PluginDescription> types; if (fmt != nullptr) fmt->findAllTypesForFile (types, f.ident);
    const juce::PluginDescription* pick = nullptr; for (auto* t : types) if (pick == nullptr || (t->isInstrument && ! pick->isInstrument) || (t->isInstrument && t->name == f.name)) pick = t; if (pick == nullptr || ! pick->isInstrument) { loading[v] = pick == nullptr ? "Couldn't open " + f.name : f.name + " is an effect, not an instrument"; if (say) say (loading[v]); ++version; changed.sendChangeMessage(); return; }
    formats.createPluginInstanceAsync (*pick, sr, blockSize, [this, live = alive, v, ticket, s] (std::unique_ptr<juce::AudioPluginInstance> p, const String& err) { if (live->load()) finishHost (v, ticket, std::move (p), err, s); });
}
void Processor::finishHost (int v, int ticket, std::unique_ptr<juce::AudioPluginInstance> p, const String& err, Source s)
{
    if (ticket != tickets[v]) return; if (p == nullptr) { loading[v] = "Couldn't open " + s.name + (err.isNotEmpty() ? ": " + err : String()); if (say) say (loading[v]); ++version; changed.sendChangeMessage(); return; } const auto st = s.state.getSize() > 0 ? s.state : s.sound.isNotEmpty() ? crateState (s.sound) : juce::MemoryBlock(); auto h = std::make_shared<HostPlayer> (std::move (p)); if (ready) h->prepare (sr, blockSize); if (st.getSize() > 0) h->p->setStateInformation (st.getData(), (int) st.getSize()); loading[v] = {}; players[v] = h.get(); playerKept[v] = h; setLatencies(); push();
}
void Processor::setLatencies() { int m = 0; for (auto& p : playerKept) if (p != nullptr) m = std::max (m, p->latency()); m = std::min (m, 8000); rack.maxLatency = m; if (getLatencySamples() != m) setLatencySamples (m); }
String Processor::sourceName (int v) const { const auto& s = d.v[v].src; if (s.sound.isNotEmpty()) return s.sound.fromFirstOccurrenceOf ("~", false, false).isNotEmpty() ? s.sound.fromFirstOccurrenceOf ("~", false, false) : s.name; if (s.kind == kHost && playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr) { auto* p = playerKept[v]->plugin(); if (p->getNumPrograms() > 1) { const auto n = p->getProgramName (p->getCurrentProgram()); if (n.isNotEmpty()) return s.name + ": " + n; } } return s.name; }
String Processor::sourceHint (int v) const { const auto& s = d.v[v].src; if (loading[v].isNotEmpty()) return loading[v]; if (isSynth (s.kind)) { const String w = synthName (s.kind); if (s.mine.isNotEmpty()) return w + ", saved by you"; const int i = presetIndex (s.kind, s.name); return i < 0 ? w : w + ". " + presetsOf (s.kind)[(size_t) i].hint; } if (s.kind == kSample) return samples[v] == nullptr ? "The file is missing" : "One-shot in the sampler"; return s.sound.isNotEmpty() ? "Crate Instrument" : "Plug-in"; }

void Processor::loadKit()
{
    StringArray ids; for (int i = 0; i < 8; ++i) ids.add (d.hitId (i)); const int ticket = ++kitTicket; pool.addJob ([this, live = alive, ids, ticket] { auto k = std::make_shared<Kit>(); for (int i = 0; i < 8; ++i) { if (kitTicket.load() != ticket || ! live->load()) return; k->hit[i] = juce::File::isAbsolutePath (ids[i]) ? readFile (juce::File (ids[i])) : studioHit (ids[i]); } juce::MessageManager::callAsync ([this, live, k, ticket] { if (! live->load() || kitTicket.load() != ticket) return; kitNowA = k.get(); retire (kit); kit = k; bounced.clear(); ++version; changed.sendChangeMessage(); }); });
}
void Processor::stepHit (int row, int by)
{
    const auto id = d.hitId (row); if (juce::File::isAbsolutePath (id)) { const juce::File f (id); auto L = f.getParentDirectory().findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg"); L.sort(); if (L.size() > 1) d.hit[row] = L[(juce::jmax (0, L.indexOf (f)) + by + L.size()) % L.size()].getFullPathName(); } else { const auto t = StringArray::fromTokens (id, "/", ""); d.hit[row] = t[0] + "/" + t[1] + "/" + String ((t[2].getIntValue() - 1 + by + kTakes) % kTakes + 1); } loadKit(); push();
}

// ---- a hosted plug-in's own window ---------------------------------------------------------------------------------------
struct PluginWindow : juce::DocumentWindow
{
    int voice; std::function<void (int)> shut; PluginWindow (const String& n, int v, juce::AudioProcessorEditor* e, std::function<void (int)> f) : juce::DocumentWindow (n, look::panel, juce::DocumentWindow::closeButton, true), voice (v), shut (std::move (f)) { setUsingNativeTitleBar (true); setContentOwned (e, true); setResizable (e->isResizable(), false); setAlwaysOnTop (true); centreWithSize (getWidth(), getHeight()); setVisible (true); }
    void closeButtonPressed() override { auto f = shut; const int v = voice; juce::MessageManager::callAsync ([f, v] { f (v); }); }
};
bool Processor::hasWindow (int v) const { return playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr; }
void Processor::openWindow (int v) { if (! hasWindow (v)) return; for (auto& w : windows) if (static_cast<PluginWindow*> (w.get())->voice == v) { w->toFront (true); return; } auto* p = playerKept[v]->plugin(); auto* e = p->createEditorIfNeeded(); if (e == nullptr) { if (say) say (p->getName() + " has no window of its own"); return; } mark(); windows.push_back (std::make_unique<PluginWindow> (String (kWho[v]) + ": " + p->getName(), v, e, [this, live = alive] (int k) { if (live->load()) { closeWindow (k); remember(); push(); } })); }
void Processor::closeWindow (int v) { windows.erase (std::remove_if (windows.begin(), windows.end(), [v] (auto& w) { return static_cast<PluginWindow*> (w.get())->voice == v; }), windows.end()); }

// ---- playing ------------------------------------------------------------------------------------------------------------
void Processor::prepareToPlay (double r, int block)
{
    sr = r; blockSize = std::max (32, block); rack.prepare (r, blockSize); limiter.prepare (r); typed.reset(); for (auto& e : ears) e.prepare (r); earsReady = 0; for (auto& p : playerKept) if (p != nullptr) p->prepare (r, blockSize); ready = true; setLatencies();
}
void Processor::play (bool b) { once = false; only = 31; if (b) { seek = loA.load(); running = true; } else { running = false; } }
void Processor::hear (int lane, int phrase) { if (phrase < 0) for (int i = 0; i < d.cells() && phrase < 0; ++i) if (d.voiceOf (d.at (i)) == lane) phrase = i; if (phrase < 0) phrase = 0; only = 1 << lane; once = true; seek = phrase * d.u * 4.0; running = true; }
void Processor::hearHit (int row) { tap = row; }
void Processor::loopPhrase (int i) { looping = i; push(); if (i >= 0 && ! running.load() && ! hosted.load()) play (true); }
void Processor::processBlock (Buffer& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); ++blocks; const auto* P = prog.load(); if (P == nullptr || n == 0) { midi.clear(); return; } typed.processNextMidiBuffer (midi, 0, n, true); double bpm = ownBpm; bool go = running.load(), host = false; double at = pos;
    if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto t = q->getBpm()) if (*t > 20 && *t < 400) { bpm = *t; } if (follow->load() > 0.5f && q->getIsPlaying()) if (auto p = q->getPpqPosition()) { host = true; const double lo = loA.load(), L = std::max (1.0, hiA.load() - lo); at = lo + std::fmod (std::fmod (*p, L) + L, L); } }
    if (wrapperType == wrapperType_Standalone) { bpm = ownBpm; host = false; } hosted = host; bpmNow = bpm; const double s = seek.exchange (-1); if (s >= 0) { pos = s; rack.stopNotes (0); } const bool solo = once.load() && ! host; if (! host) at = pos; if (host) go = true;
    Player* pl[4]; for (int i = 0; i < 4; ++i) pl[i] = players[i].load(); const double lo = solo ? 0 : loA.load(), hi = solo ? std::min (P->beats, (std::floor (at / P->phrase + 1e-9) + 1) * P->phrase) : hiA.load();
    rack.ducks = ! solo; { const int r = earsReady.load(); for (int i = 0; i < 4; ++i) { const bool other = pl[i] != nullptr && pl[i]->plugin() != nullptr && ! (r >> i & 1); rack.probe[i] = other ? &ears[i] : nullptr; if (pl[i] != heardAs[i]) { heardAs[i] = pl[i]; if (! (r >> i & 1)) ears[i].prepare (sr); } if (other && ears[i].e.size() > 60) { double mx = 0; for (auto& e : ears[i].e) mx = std::max (mx, e.first + e.second); int loud = 0; for (auto& e : ears[i].e) loud += e.first + e.second > mx * 0.003 && mx > 1e-6; if (loud > 20) { rack.probe[i] = nullptr; earsReady |= 1 << i; } else if (ears[i].e.size() > 1100) ears[i].prepare (sr); } } }
    if (recording.load() && go && keysTo.load() < 4) for (const auto q : midi) { const auto m = q.getMessage(); if (! m.isNoteOnOrOff()) continue; double b = at + q.samplePosition * bpm / 60 / sr; if (b >= hi) b -= hi - lo; int s1, n1, s2, n2; fifo.prepareToWrite (1, s1, n1, s2, n2); if (n1 > 0) { played[s1] = { b, m.getNoteNumber(), m.getFloatVelocity(), m.isNoteOn() }; fifo.finishedWrite (1); } }
    for (int from = 0; from < n;)
    {
        const int m = std::min (blockSize, n - from); juce::MidiBuffer part; part.addEvents (midi, from, m, -from); const int t = tap.exchange (-1); if (t >= 0) part.clear();
        juce::MidiBuffer hit; if (t >= 0) hit.addEvent (juce::MidiMessage::noteOn (1, kDrumNote[t & 7], (juce::uint8) 120), 0); const double e = rack.block (*P, pl, kitNowA.load(), m, go ? at : -1, lo, hi, solo, bpm, t >= 0 ? &hit : &part, t >= 0 ? 4 : keysTo.load(), solo ? only.load() : P->heard); if (go) { at = e; if (e < 0) { go = false; running = false; once = false; } }
        for (int v = 0; v < 5; ++v) { const float g = lev[v]->load() * lev[lMaster]->load(); auto* bus = getBus (false, v + 1); const bool own = bus != nullptr && bus->isEnabled(); auto o = getBusBuffer (b, false, own ? v + 1 : 0); for (int c = 0; c < 2 && c < o.getNumChannels(); ++c) o.addFrom (c, from, rack.out[v], c, 0, m, g); meters[v] = rack.peak[v] * g; } from += m;
    }
    auto mix = getBusBuffer (b, false, 0); if (mix.getNumChannels() > 1) limiter.process (mix.getWritePointer (0), mix.getWritePointer (1), n); if (go && ! host) pos = at; beatNow = go ? at : -1; midi.clear();
}

// ---- getting it out ------------------------------------------------------------------------------------------------------
juce::File& Processor::exportRoot() { static juce::File f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports/Drop"); return f; }
juce::File Processor::exportDir() const { auto f = exportRoot(); f.createDirectory(); return f; }
String Processor::fileName (int lanes) const { const String who = lanes == 31 || lanes == used() ? "drop" : lanes == 16 ? "drums" : lanes == 1 ? "call" : lanes == 2 ? "response" : lanes == 4 ? "second call" : lanes == 8 ? "second response" : "drop"; return juce::File::createLegalFileName (style (d.g).name + " " + who + " " + String (juce::roundToInt (bpmNow.load())) + " " + String (kKeys[d.key]).replace ("#", "sharp") + (d.major ? " major" : " minor")); }
int Processor::used() const { int m = 0; if (progKept != nullptr) for (int i = 0; i < 5; ++i) if (progKept->lane[i].used) m |= 1 << i; return m; }
juce::File Processor::keepWav (const Sample& s, const juce::File& dir, const String& name)
{
    // a file of yours stays where it is; anything worked out here is written beside the set
    if (s.file.existsAsFile()) return s.file; dir.createDirectory(); auto f = dir.getChildFile (juce::File::createLegalFileName (name.replace ("&", "and")) + ".wav"); if (f.existsAsFile()) return f; f.deleteFile(); juce::WavAudioFormat w; if (auto* x = w.createWriterFor (new juce::FileOutputStream (f), s.rate, (unsigned) s.audio.getNumChannels(), 24, {}, 0)) { x->writeFromAudioSampleBuffer (s.audio, 0, s.audio.getNumSamples()); delete x; } return f;
}
static juce::MemoryBlock stateOf (const Source& s) { return s.kind == kSol ? synthState<SolNS> (s) : s.kind == kHigh ? synthState<HighNS> (s) : s.kind == kHil ? synthState<HilNS> (s) : synthState<LowNS> (s); }
std::vector<LiveTrack> Processor::tracks (int lanes, const juce::File& dir)
{
    std::vector<LiveTrack> o; static const int COL[5] = { 14, 20, 1, 24, 17 }; problem = {}; hearNow(); if (progKept == nullptr) return o; const auto& P = *progKept; const bool au = wrapperType == wrapperType_AudioUnit;
    for (int v = 0; v < 4; ++v)
    {
        if (! (lanes >> v & 1) || ! P.lane[v].used) continue; LiveTrack t; const auto& s = d.v[v].src; t.name = String (kWho[v]) + " - " + sourceName (v); t.colour = COL[v]; t.gain = (d.mix ? juce::jlimit (0.1f, 1.9f, 0.7f * progKept->trim[v].hi) : 0.7f) * d.v[v].level / 0.8f * lev[v]->load(); t.pan = d.v[v].pan; for (auto& e : P.lane[v].ev) t.notes.push_back ({ e.at, e.len, e.note, e.vel });
        if (isSynth (s.kind)) { const String code = synthCode (s.kind); t.plugin = synthName (s.kind); t.maker = "Crate"; t.state = stateOf (s); t.what = au ? LiveTrack::au : LiveTrack::vst3; if (au) t.state = auState (t.state, code, "Untitled"); t.type = four ("aumu"); t.sub = four (code); t.manu = four ("Crte"); t.uid[0] = (juce::int32) 0xABCDEF01; t.uid[1] = (juce::int32) 0x9182FAEB; t.uid[2] = (juce::int32) four ("Crte"); t.uid[3] = (juce::int32) four (code); }
        else if (s.kind == kSample && samples[v] != nullptr) { t.what = LiveTrack::simpler; t.sample = keepWav (*samples[v], dir.getChildFile ("Samples"), samples[v]->name); t.frames = samples[v]->audio.getNumSamples(); t.rate = (int) samples[v]->rate; t.root = s.rootNote; t.oneShot = s.hold; t.start = s.start; t.fade = s.fade; t.tune = s.tune; }
        else if (s.kind == kHost && playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr) { if (! describe (*playerKept[v]->plugin(), t)) problem = s.name + " couldn't be put on its track. Add it there yourself"; }
        o.push_back (std::move (t));
    }
    if (lanes & 16 && P.lane[4].used) for (int r = 0; r < 8; ++r)
    {
        LiveTrack t; for (auto& e : P.lane[4].ev) if (e.note == kDrumNote[r]) t.notes.push_back ({ e.at, e.len, 60, e.vel }); if (t.notes.empty()) continue; t.name = kDrum[r]; t.colour = COL[4]; t.gain = 0.9f * P.row[r] * P.level[4] * lev[4]->load(); t.what = LiveTrack::simpler; const auto h = kit != nullptr ? kit->hit[r] : SamplePtr(); if (h == nullptr) { t.what = LiveTrack::nothing; } else { t.sample = keepWav (*h, dir.getChildFile ("Samples"), h->name); t.frames = h->audio.getNumSamples(); t.rate = (int) h->rate; } o.push_back (std::move (t));
    }
    return o;
}
juce::File Processor::liveFile (int lanes)
{
    const auto dir = exportDir(); auto L = tracks (lanes, dir); if (L.empty()) return {}; static LiveSet::Simpler S; static bool tried = false; if (! tried || ! S.ok()) { S = LiveSet::findSimpler(); tried = true; } bool need = false; for (auto& t : L) need = need || t.what == LiveTrack::simpler; if (need && ! S.ok()) problem = "Couldn't find Live's Simpler on this computer, so the one-shot tracks have notes but no sound. Drag each sound from the Samples folder onto its track"; static const LiveSet W; auto f = dir.getNonexistentChildFile (fileName (lanes), ".als", false); return LiveSet::write (f, W.make (L, bpmNow.load(), progKept->beats, dir, S)) ? f : juce::File();
}
juce::File Processor::midiFile (int lanes)
{
    if (progKept == nullptr) return {}; juce::MidiFile mf; mf.setTicksPerQuarterNote (960); juce::MidiMessageSequence s0; s0.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpmNow.load()))); s0.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4)); mf.addTrack (s0); int c = 0;
    for (int v = 0; v < 5; ++v) { const auto& E = progKept->lane[v].ev; if (! (lanes >> v & 1) || E.empty()) continue; juce::MidiMessageSequence s; s.addEvent (juce::MidiMessage::textMetaEvent (3, v < 4 ? String (kWho[v]) + " - " + sourceName (v) : String ("Drums"))); const int ch = v == 4 ? 10 : 1 + c++; for (auto& e : E) { s.addEvent (juce::MidiMessage::noteOn (ch, e.note, (juce::uint8) e.vel), e.at * 960); s.addEvent (juce::MidiMessage::noteOff (ch, e.note), (e.at + std::max (0.05, e.len)) * 960 - 1); } s.updateMatchedPairs(); s.addEvent (juce::MidiMessage::endOfTrack(), progKept->beats * 960); mf.addTrack (s); }
    auto f = exportDir().getNonexistentChildFile (fileName (lanes), ".mid", false); juce::FileOutputStream os (f); if (! os.openedOk()) return {}; mf.writeTo (os); os.flush(); return f;
}
// plays it into memory. Built-in sounds get fresh voices of their own, so what you are hearing isn't disturbed; a hosted plug-in is borrowed while it happens
Buffer Processor::bounce (int lanes, double rate, double tail)
{
    hearNow(); if (progKept == nullptr) return {}; constexpr int B = 512; auto keep = std::make_unique<Rack>(); auto& r = *keep; r.prepare (rate, B); const bool several = (lanes & (lanes - 1)) != 0; if (several) lanes &= progKept->heard | (lanes & ~used()); std::shared_ptr<Player> own[4]; Player* pl[4] = {}; bool lent[4] = {}; int lat = 0; for (int v = 0; v < 4; ++v) { if (! (lanes >> v & 1) || ! progKept->lane[v].used || playerKept[v] == nullptr) continue; if (playerKept[v]->plugin() != nullptr) { players[v] = nullptr; lent[v] = true; const auto was = blocks.load(); for (int k = 0; k < 30 && ready && blocks.load() - was < 2; ++k) juce::Thread::sleep (2); own[v] = playerKept[v]; playerKept[v]->plugin()->setNonRealtime (true); own[v]->prepare (rate, B); } else { own[v] = playerFor (v, true); own[v]->prepare (rate, B); } pl[v] = own[v].get(); lat = std::max (lat, pl[v]->latency()); }
    r.maxLatency = std::min (lat, 8000); const double bpm = bpmNow.load(), beats = progKept->beats; const int total = (int) std::ceil (beats * 60 / bpm * rate), all = total + (int) (tail * rate), skip = r.maxLatency; Buffer o (2, all); o.clear(); double at = 0; for (int i = 0; i < all + skip; i += B) { at = r.block (*progKept, pl, lanes >> 4 & 1 ? kit.get() : nullptr, B, at, 0, beats, true, bpm, nullptr, 0, lanes); for (int v = 0; v < 5; ++v) if (lanes >> v & 1) for (int c = 0; c < 2; ++c) { const int to = i - skip, a = std::max (0, -to), m = std::min (B, all - to) - a; if (m > 0) o.addFrom (c, to + a, r.out[v], c, a, m, lev[v]->load()); } }
    for (int v = 0; v < 4; ++v) if (lent[v]) { playerKept[v]->plugin()->setNonRealtime (false); playerKept[v]->quiet(); if (ready) playerKept[v]->prepare (sr, blockSize); players[v] = playerKept[v].get(); } if (several) { Limiter q; q.prepare (rate); q.process (o.getWritePointer (0), o.getWritePointer (1), all); } return o;
}
static bool writeWav (const juce::File& f, const Buffer& b, double rate, double beats, double bpm) { return adg::writeWav (f, b, rate, beats, bpm); }
// exactly the drop's length, with what rings past the end folded back to the start, so it loops
static Buffer folded (Buffer b, int n) { Buffer o (2, n); for (int c = 0; c < 2; ++c) { o.copyFrom (c, 0, b, c, 0, n); const int m = std::min (n, b.getNumSamples() - n); if (m > 0) o.addFrom (c, 0, b, c, n, m); } const float p = o.getMagnitude (0, n); if (p > 0.98f) o.applyGain (0.98f / p); return o; }
juce::File Processor::audioFile (int lanes)
{
    const String key = "a" + String (lanes); auto k = bounced.find (key); if (k != bounced.end() && k->second.existsAsFile()) return k->second; const double rate = sr > 0 ? sr : 44100; auto b = bounce (lanes, rate, 2.5); if (b.getNumSamples() == 0) return {}; const int n = juce::roundToInt (progKept->beats * 60 / bpmNow.load() * rate); auto f = exportDir().getNonexistentChildFile (fileName (lanes), ".wav", false); if (! writeWav (f, folded (std::move (b), n), rate, progKept->beats, bpmNow.load())) return {}; return bounced[key] = f;
}
StringArray Processor::stemFiles()
{
    StringArray o; const double rate = sr > 0 ? sr : 44100; auto dir = exportDir().getNonexistentChildFile (fileName (31) + " stems", "", false); dir.createDirectory(); const int n = juce::roundToInt (progKept->beats * 60 / bpmNow.load() * rate); for (int v = 0; v < 5; ++v) if (progKept->lane[v].used) { auto f = dir.getChildFile (juce::File::createLegalFileName (v < 4 ? String (kWho[v]) + " " + sourceName (v) : String ("Drums")) + ".wav"); if (writeWav (f, folded (bounce (1 << v, rate, 2.5), n), rate, progKept->beats, bpmNow.load())) o.add (f.getFullPathName()); } return o;
}
juce::File Processor::rackFile()
{
    if (kit == nullptr) return {}; const auto dir = exportDir().getNonexistentChildFile (fileName (16) + " kit", "", false); dir.createDirectory(); std::vector<adg::Pad> P; for (int i = 0; i < 8; ++i) if (auto h = kit->hit[i]) { adg::Pad p; p.name = kDrum[i]; p.file = keepWav (*h, dir, h->name); p.note = kDrumNote[i]; p.frames = h->audio.getNumSamples(); p.rate = h->rate; p.choke = i == 3 || i == 4 ? 1 : 0; P.push_back (p); } auto f = dir.getChildFile (fileName (16) + ".adg"); if (! adg::write (f, P, style (d.g).name + " kit")) { problem = "Couldn't find a Drum Rack in Live to copy. The eight sounds are in " + dir.getFullPathName(); return {}; } return f;
}
// Logic can't be handed an instrument by dragging, but it lists these under the plug-in's own presets
int Processor::logicSounds()
{
    int n = 0; const auto root = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets"); for (int v = 0; v < 4; ++v) { if (progKept == nullptr || ! progKept->lane[v].used) continue; const auto& s = d.v[v].src; juce::MemoryBlock m; String maker = "Crate", plug; const String nm = juce::File::createLegalFileName (style (d.g).name + " " + String (kWho[v]).toLowerCase() + " - " + sourceName (v).fromLastOccurrenceOf (": ", false, false));
        if (isSynth (s.kind)) { plug = synthName (s.kind); m = auState (stateOf (s), synthCode (s.kind), nm); } else if (s.kind == kHost && playerKept[v] != nullptr && playerKept[v]->plugin() != nullptr && s.ident.startsWith ("AudioUnit:")) { LiveTrack t; if (! describe (*playerKept[v]->plugin(), t)) continue; plug = t.plugin; maker = t.maker; m = t.state; } else continue;
        auto f = root.getChildFile (juce::File::createLegalFileName (maker)).getChildFile (juce::File::createLegalFileName (plug)).getChildFile ("Crate Drop"); f.createDirectory(); if (f.getChildFile (nm + ".aupreset").replaceWithData (m.getData(), m.getSize())) ++n; } return n;
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace drp
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new drp::Processor(); }
