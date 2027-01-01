#include "Plugin.h"
#include "Window.h"

namespace ckey
{
Processor::Processor() : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread ("Crate Key") { finder.prepare (44100); startThread (juce::Thread::Priority::low); startTimer (200); }
Processor::~Processor() { stopTimer(); alive->store (false); stopThread (4000); pool.removeAllJobs (true, 10000); }
juce::File& Processor::folder() { static juce::File f = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Music/Crate/.bridge"); return f; }
void Processor::prepareToPlay (double r, int) { const juce::ScopedLock l (finding); if (r != sr) finder.prepare (r); sr = r; }
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), C = b.getNumChannels(); if (n == 0 || C == 0) return;
    if (! hold && ! busy.load()) { finder.push (b.getReadPointer (0), b.getReadPointer (std::min (1, C - 1)), n); for (const auto q : midi) { const auto m = q.getMessage(); if (m.isNoteOn()) finder.note (m.getNoteNumber(), m.getFloatVelocity(), true); else if (m.isNoteOff()) finder.note (m.getNoteNumber(), 0, false); else if (m.isAllNotesOff() || m.isAllSoundOff()) for (int i = 0; i < 128; ++i) finder.note (i, 0, false); } } midi.clear();
    // the key's own chord, so you can check it by ear
    if (chord.exchange (false)) { const int k = chordKey.load(), r = 48 + k % 12; const int N[4] = { r - 12, r, r + (k >= 12 ? 3 : 4), r + 7 }; for (int i = 0; i < 4; ++i) { hz[i] = 440 * std::exp2 ((float) (N[i] - 69) / 12); ph[i] = 0; } env = 1; }
    if (env > 1e-4f) { const float d = (float) std::exp (-1 / (0.55 * sr)); for (int i = 0; i < n; ++i) { float v = 0; for (int k = 0; k < 4; ++k) { ph[k] += hz[k] / sr; if (ph[k] >= 1) ph[k] -= 1; const float x = (float) ph[k] * juce::MathConstants<float>::twoPi; v += std::sin (x) + 0.3f * env * std::sin (2 * x) + 0.12f * env * std::sin (3 * x); } env *= d; for (int c = 0; c < C; ++c) b.addSample (c, i, v * env * 0.07f); } }
}
void Processor::run() { while (! threadShouldExit()) { wait (60); if (busy.load()) continue; Result r; { const juce::ScopedLock l (finding); if (! finder.work()) continue; r = finder.result(); } const juce::ScopedLock l (lock); shown = r; } }
// the key only changes when the new one has been ahead for a while, so it doesn't flicker
void Processor::settle()
{
    const auto r = result(); if (! r.any) { if (haveHeard) { haveHeard = false; agree = 0; } return; } const auto k = r.best[0].key; if (k == next) ++agree; else { next = k; agree = 1; } const int need = ! haveHeard ? 3 : 12; if (! haveHeard ? agree >= need && r.sure > 0.15f : agree >= need && ! (k == heard) && r.best[0].fit > r.best[1].fit + 0.02f) { heard = k; haveHeard = true; }
}
void Processor::timerCallback() { const auto was = key(); const bool had = known(); settle(); if (! (key() == was) || had != known()) tell (true); else if (++tick % 10 == 0) tell (false); if (follow && tick % 2 == 0) readCrate(); chordKey = key().root + (key().minor ? 12 : 0); changed.sendChangeMessage(); }
void Processor::setKey (Key k) { mine = k; yours = true; touched = juce::Time::currentTimeMillis(); chordKey = k.root + (k.minor ? 12 : 0); tell (true); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); changed.sendChangeMessage(); }
void Processor::backToListening() { yours = false; tell (true); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); changed.sendChangeMessage(); }
void Processor::listenAgain() { yours = false; haveHeard = false; agree = 0; fileName = {}; finder.forget(); { const juce::ScopedLock l (lock); shown = {}; } changed.sendChangeMessage(); }
void Processor::hearFile (const juce::File& f)
{
    busy = true; fileName = "Listening to " + f.getFileName() + "..."; changed.sendChangeMessage();
    pool.addJob ([this, live = alive, f] { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); auto q = std::make_unique<Finder>(); q->memory = 0; Result res; if (r != nullptr && r->lengthInSamples > 100) { juce::AudioBuffer<float> b (2, (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 600))); r->read (&b, 0, b.getNumSamples(), 0, true, true); q->hear (b, r->sampleRate); res = q->result(); }
        juce::MessageManager::callAsync ([this, live, f, res] { if (! live->load()) return; busy = false; if (! res.any) { fileName = "Couldn't hear a key in " + f.getFileName(); changed.sendChangeMessage(); return; } yours = false; fileName = f.getFileName(); { const juce::ScopedLock l (lock); shown = res; } hold = true; heard = next = res.best[0].key; haveHeard = true; agree = 20; tell (true); changed.sendChangeMessage(); }); });
}

// ---- with Crate -------------------------------------------------------------------------------------------------------------
// Crate reads live.json about twice a second. If Crate Key is on several tracks, the one you touched last, or the surest, does the talking
void Processor::tell (bool now)
{
    if (! share || ! known()) return; const auto f = folder().getChildFile ("live.json"); const auto t = juce::Time::currentTimeMillis(); if (t - touched > 15000) { const auto v = juce::JSON::parse (f.loadFileAsString()); otherOpen = v["id"].toString().isNotEmpty() && v["id"].toString() != id && t - (juce::int64) v["t"] < 6000; if (otherOpen && ((bool) v["set"] ? ! yours : ! yours && (double) v["sure"] >= result().sure)) return; } else otherOpen = false;
    const auto k = key(); const auto s = nameOf (k) + (k.minor ? "m" : ""); if (! now && s == toldAs && t - told < 1900) return; toldAs = s; told = t; juce::Array<juce::var> iv; const auto sc = scaleOf ({ 0, k.minor }); for (int i = 0; i < 12; ++i) if (sc[(size_t) i]) iv.add (i); auto* o = new juce::DynamicObject(); const juce::var keep (o); o->setProperty ("t", t); o->setProperty ("root", k.root); o->setProperty ("key", kNames[k.root]); o->setProperty ("minor", k.minor ? 1 : 0); o->setProperty ("scale", k.minor ? "Minor" : "Major"); o->setProperty ("intervals", iv); o->setProperty ("from", "Crate Key"); o->setProperty ("id", id); o->setProperty ("sure", yours ? 1.0 : (double) result().sure); o->setProperty ("set", yours);
    folder().createDirectory(); f.replaceWithText (juce::JSON::toString (keep, true));
}
void Processor::readCrate()
{
    const auto f = folder().getChildFile ("crate-key.json"); if (! f.existsAsFile()) return; const auto v = juce::JSON::parse (f.loadFileAsString()); if (! v.isObject()) return; const auto s = (juce::int64) v["seq"]; if (lastSeq < 0) { lastSeq = s; return; } if (s == lastSeq) return; lastSeq = s; crateAt = s; const int r = v["root"]; if (r >= 0 && r < 12) { const Key k { r, (int) v["minor"] != 0 }; if (! (k == key()) || ! known()) setKey (k); }
}
void Processor::getStateInformation (juce::MemoryBlock& m) { juce::XmlElement x ("CrateKey"); x.setAttribute ("root", key().root); x.setAttribute ("minor", key().minor); x.setAttribute ("known", known()); x.setAttribute ("yours", yours); x.setAttribute ("share", share); x.setAttribute ("follow", follow); x.setAttribute ("hold", hold); x.setAttribute ("memory", memory); copyXmlToBinary (x, m); }
void Processor::setStateInformation (const void* d, int n) { auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("CrateKey")) return; const Key k { juce::jlimit (0, 11, x->getIntAttribute ("root")), x->getBoolAttribute ("minor", true) }; yours = x->getBoolAttribute ("yours"); if (yours) mine = k; else { heard = next = k; haveHeard = false; } share = x->getBoolAttribute ("share", true); follow = x->getBoolAttribute ("follow", true); hold = x->getBoolAttribute ("hold"); setMemory ((float) x->getDoubleAttribute ("memory", 45)); changed.sendChangeMessage(); }
juce::AudioProcessorEditor* Processor::createEditor() { return new Window (*this); }
} // namespace ckey
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ckey::Processor(); }
