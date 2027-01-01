#include "Processor.h"
#include "Editor.h"
using namespace juce;

AudioProcessor::BusesProperties CrateBassProcessor::buses() {
    return BusesProperties().withInput("Input", AudioChannelSet::stereo(), true).withOutput("Output", AudioChannelSet::stereo(), true);
}
CrateBassProcessor::CrateBassProcessor() : AudioProcessor(buses()), engine(std::make_unique<rp::Engine>()) {
    auto addF = [this](const String& id, const String& name, float def, int fmt) {
        auto attr = AudioParameterFloatAttributes();
        if (fmt >= 0) attr = attr.withStringFromValueFunction([fmt](float v, int) { char t[32]; rp::formatParam(fmt, v, t, 32); return String(t); });
        else attr = attr.withStringFromValueFunction([](float v, int) { return String(roundToInt(v * 100)) + "%"; });
        auto* p = new AudioParameterFloat(ParameterID{ id, 1 }, name, NormalisableRange<float>(0, 1), def, attr); addParameter(p); return p; };
    auto addB = [this](const String& id, const String& name, bool def) { auto* p = new AudioParameterBool(ParameterID{ id, 1 }, name, def); addParameter(p); return p; };
    for (int i = 0; i < rp::NMACRO; i++) macro[i] = addF("m" + String(i + 1), "Macro " + String(i + 1), 0, -1);
    for (int i = 0; i < rp::NPARAM; i++) param[i] = addF("p" + String(i), String(rp::moduleName(jmin(rp::modOf(i), (int) rp::NMOD))) + " " + rp::pinfo(i).name, rp::pinfo(i).def, i);
    for (int i = 0; i < rp::NMOD; i++) on[i] = addB("on" + String(i), String(rp::moduleName(i)) + " on", false);
    monitor = addB("monitor", "Hear print only", false); sync = addB("sync", "Lock loop to host", false);
    for (int i = 0; i < cor::NP; i++) { auto attr = AudioParameterFloatAttributes().withStringFromValueFunction([this, i](float v, int) { char t[40]; if (i >= cor::A0 && i < cor::MV && xyParam[cor::FX0 + (i - cor::A0) % 4]) { cor::Patch q; q.init(); const int c = (i - cor::A0) % 4; q.v[cor::FX0 + c] = xyParam[cor::FX0 + c]->getValue(); cor::format(i, v, t, 40, &q); } else cor::format(i, v, t, 40); return String(t); }); char k[12], nm[40]; { rp::Txt a(k, 12), b(nm, 40); cor::code(i, a); cor::nameOf(i, b); } auto* q = new AudioParameterFloat(ParameterID{ "xy_" + String(k), 1 }, "XY " + String(nm), NormalisableRange<float>(0, 1), cor::defOf(i), attr); addParameter(q); xyParam[i] = q; }
    xyOn = addB("xy_on", "XY on", false); xyPost = addB("xy_post", "XY after the effects", true); xyLive.init(); { int n; auto* q = cor::presets(n); cor::Patch s; cor::parse(q[0].text, s); String(q[0].name).copyToUTF8(s.name, 28); xySet(s, true); }
    formats.registerBasicFormats(); patch.init(); loadPreset(0, false); startTimerHz(60);
}
CrateBassProcessor::~CrateBassProcessor() { stopTimer(); pool.removeAllJobs(true, 20000); }
bool CrateBassProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    auto in = l.getMainInputChannelSet(); return in == AudioChannelSet::stereo() || in == AudioChannelSet::mono();
}
void CrateBassProcessor::prepareToPlay(double s, int) { sr = s; engine = std::make_unique<rp::Engine>(); engine->prepare((float) s); if (conv) { conv->clear(); conv->have = -1; conv->next = -1; engine->rack.conv = conv.get(); } xy = std::make_unique<cor::Engine>(); xy->prepare((float) s); capture = 0; capBuf.setSize(2, (int) (maxSeconds * s)); wasPreview = wasSynced = false; }

// ---------------- audio thread ----------------
void CrateBassProcessor::processBlock(AudioBuffer<float>& b, MidiBuffer&) {
    ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0) return;
    if (getMainBusNumInputChannels() == 1 && b.getNumChannels() > 1) b.copyFrom(1, 0, b, 0, 0, n);
    for (int c = getMainBusNumInputChannels() == 1 ? 2 : getTotalNumInputChannels(); c < b.getNumChannels(); c++) b.clear(c, 0, n);
    { SpinLock::ScopedTryLockType l(lock); if (l.isLocked()) { live = patch; playing = current; } }
    for (int i = 0; i < cor::NP; i++) xyLive.v[i] = xyParam[i]->getValue(); xyLive.on = xyOn->getValue() > .5f;
    for (int i = 0; i < rp::NMACRO; i++) live.macro[i] = macro[i]->getValue();
    for (int i = 0; i < rp::NPARAM; i++) live.base[i] = param[i]->getValue();
    for (int i = 0; i < rp::NMOD; i++) live.on[i] = on[i]->getValue() > .5f;
    double bpm = 120, ppq = 0; bool rolling = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { bpm = pos->getBpm().orFallback(120); if (bpm < 10) bpm = 120; rolling = pos->getIsPlaying(); ppq = pos->getPpqPosition().orFallback(0); }
    float *L = b.getWritePointer(0), *R = b.getWritePointer(1);

    if (int cs = capture.load()) { // grab the dry input
        double bps = bpm / 60 / sr; int from = 0, to = n;
        auto bar = [&] { double nx = std::ceil(ppq / 4 - 1e-9) * 4; int k = (int) std::ceil((nx - ppq) / bps); return k < n ? jmax(0, k) : -1; };
        if (cs == 1) { from = rolling ? bar() : 0; if (from >= 0) { capLen = 0; capBpm = rolling ? bpm : 0; cs = 2; capture = 2; } }
        else if (cs == 3 && rolling) { int k = bar(); if (k >= 0) to = k; else cs = 2; }
        else if (cs == 3) to = 0;
        if (cs >= 2) { int at = capLen, m = jmin(to - from, capBuf.getNumSamples() - at); if (m > 0) { capBuf.copyFrom(0, at, L + from, m); capBuf.copyFrom(1, at, R + from, m); capLen = at + m; } if (cs == 3 || at + jmax(0, m) >= capBuf.getNumSamples()) { capture = 0; capReady = true; } }
    }
    const bool sy = sync->getValue() > .5f && rolling, pv = preview; auto& e = *engine; e.monitorPrint = monitor->getValue() > .5f && playing != nullptr;
    if (sy != wasSynced || pv != wasPreview) { if (sy || pv) e.playLoop(); else if (e.mode == rp::LOOPING) e.stop(); wasSynced = sy; wasPreview = pv; }
    rp::Sample s; if (playing) s = playing->view();
    float inPk = b.getMagnitude(0, n); int at = 0; auto run = [&](int to) { if (to > at) { e.process(live, s, L + at, R + at, to - at, bpm, rolling && !(pv && !sy) ? ppq + at * bpm / 60 / sr : -1); at = to; } };
    const double xb = rolling ? ppq : xyFree; if (!rolling) xyFree += n * bpm / 60 / sr; const bool post = xyPost->getValue() > .5f; if (!post) xy->process(xyLive, L, R, n, xb, bpm);
    run(n); if (post) xy->process(xyLive, L, R, n, xb, bpm); { const SpinLock::ScopedTryLockType l(xySeeLock); if (l.isLocked()) { xySee.px = xy->px; xySee.py = xy->py; for (int i = 0; i < 4; i++) xySee.am[i] = xy->am[i]; } } { const auto& rk = e.rack; const float* v = live.nMods ? rk.mt : e.eff; for (int i = 0; i < rp::NPARAM; i++) shown[i].store(v[i], std::memory_order_relaxed); for (int i = 0; i < live.nMods; i++) modAt[i].store(rk.mv[i], std::memory_order_relaxed); for (int i = 0; i < rp::NMACRO; i++) macAt[i].store(live.nMods ? rk.mac[i] : live.macro[i], std::memory_order_relaxed); modFrom = rk.mFrom; level = inPk > level ? inPk : level * .9f; bpmNow = (float) bpm; beatNow = rk.cBeat; } { int w = scopeAt; for (int i = 0; i < n; i++) scope[(w + i) & (scopeN - 1)] = (L[i] + R[i]) * .5f; scopeAt = (w + n) & (scopeN - 1); }
    playhead = e.mode == rp::STOPPED ? -1.f : e.mode == rp::SLICE ? (e.slice + (float) (e.spos / jmax(1, s.len) * 16)) / 16 : (float) (e.ph - std::floor(e.ph)); peak = e.peak;
}

// ---------------- message thread ----------------
void CrateBassProcessor::timerCallback() {
    if (capReady.exchange(false)) finishCapture(); convTick();
    keep.erase(std::remove_if(keep.begin(), keep.end(), [](auto& c) { return c->getReferenceCount() == 1; }), keep.end());
}
rp::State CrateBassProcessor::snapshot() const {
    rp::State s = patch; for (int i = 0; i < rp::NMACRO; i++) s.macro[i] = macro[i]->getValue();
    for (int i = 0; i < rp::NPARAM; i++) s.base[i] = param[i]->getValue();
    for (int i = 0; i < rp::NMOD; i++) s.on[i] = on[i]->getValue() > .5f; return s;
}
void CrateBassProcessor::edit(std::function<void(rp::State&)> f) { auto s = patch; f(s); { const SpinLock::ScopedLockType l(lock); patch = s; } revision++; updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void CrateBassProcessor::loadPatch(const String& text) {
    rp::State s; if (!rp::parsePatch(text.toRawUTF8(), s)) { status = "That text is not a Crate FX patch"; revision++; return; }
    status = {}; applyState(s);
}
void CrateBassProcessor::applyState(const rp::State& s) {
    for (int i = 0; i < rp::NMACRO; i++) set(macro[i], s.macro[i]); for (int i = 0; i < rp::NPARAM; i++) set(param[i], s.base[i]); for (int i = 0; i < rp::NMOD; i++) set(on[i], s.on[i] ? 1.f : 0.f);
    edit([&](rp::State& p) { p = s; });
}
String CrateBassProcessor::patchText() const { std::vector<char> b(20000); auto* t = b.data(); auto s = snapshot(); rp::writePatch(s, t, 20000); return t; }
void CrateBassProcessor::loadPreset(int i, bool src) { auto& p = rp::preset(i); rp::State s; rp::loadPresetState(i, s); applyState(s); if (src) loadSource(p.source); set(monitor, 0); }
void CrateBassProcessor::loadSource(int k) {
    Clip::Ptr c = new Clip; c->sr = 48000; c->buf.setSize(2, 48000 * 8); float beats = 8; int n = rp::makeSource(k, c->buf.getWritePointer(0), c->buf.getWritePointer(1), 48000 * 8, 48000, &beats);
    c->buf.setSize(2, n, true); c->beats = beats; c->label = rp::sourceName(k); addClip(c, true);
}
bool CrateBassProcessor::loadFile(const File& f) {
    std::unique_ptr<AudioFormatReader> r(formats.createReaderFor(f)); if (!r || r->lengthInSamples < 256) { status = "Could not read " + f.getFileName(); revision++; return false; }
    int n = (int) jmin(r->lengthInSamples, (int64) (maxSeconds * r->sampleRate)); Clip::Ptr c = new Clip; c->sr = r->sampleRate; c->buf.setSize(2, n); r->read(&c->buf, 0, n, 0, true, true);
    if (r->numChannels == 1) c->buf.copyFrom(1, 0, c->buf, 0, 0, n); rp::sealEdges(c->buf.getWritePointer(0), c->buf.getWritePointer(1), n, (float) c->sr);
    c->beats = rp::guessBeats(n, (float) c->sr); c->label = f.getFileNameWithoutExtension(); status = r->lengthInSamples > n ? "Kept the first 24 seconds" : String(); addClip(c, true); return true;
}
void CrateBassProcessor::addClip(Clip::Ptr c, bool clear) { if (clear) { gens.clear(); gen = -1; } gens.resize((size_t) (gen + 1)); if (gens.size() >= 16) gens.erase(gens.begin() + 1); gens.push_back(c); gen = (int) gens.size() - 1; publish(); }
void CrateBassProcessor::publish() { Clip::Ptr c = gen >= 0 ? gens[(size_t) gen] : nullptr; if (c) keep.push_back(c); { const SpinLock::ScopedLockType l(lock); current = c; } revision++; }
void CrateBassProcessor::selectGeneration(int i) { if (i >= 0 && i < (int) gens.size()) { gen = i; publish(); } }
void CrateBassProcessor::setBeats(float b) { if (gen < 0) return; Clip::Ptr c = new Clip; auto& o = *gens[(size_t) gen]; c->buf = o.buf; c->sr = o.sr; c->label = o.label; c->beats = b; gens[(size_t) gen] = c; publish(); }
void CrateBassProcessor::toggleCapture() { int c = capture; if (c == 0) capture = 1; else if (c == 1) capture = 0; else capture = 3; revision++; }
void CrateBassProcessor::finishCapture() {
    int n = capLen; if (n < 256) return; Clip::Ptr c = new Clip; c->sr = sr; c->buf.setSize(2, n); for (int k = 0; k < 2; k++) c->buf.copyFrom(k, 0, capBuf, k, 0, n);
    c->beats = capBpm > 0 ? jmax(1.f, (float) roundToInt(n / sr * capBpm / 60)) : rp::guessBeats(n, (float) sr); c->label = "Captured"; rp::sealEdges(c->buf.getWritePointer(0), c->buf.getWritePointer(1), n, (float) sr); addClip(c, true);
}
void CrateBassProcessor::print(int passes, float drift, float repitch) {
    if (busy || gen < 0) return; busy = true; done = 0; revision++; auto st = snapshot(); Clip::Ptr src = gens[(size_t) gen]; int g = gen; auto seed = (uint32) Random::getSystemRandom().nextInt(); WeakReference<CrateBassProcessor> weak(this);
    auto irb = irBuf; const double irs = irSr; pool.addJob([=, this] {
        auto rack = std::make_unique<rp::Rack>(); std::unique_ptr<rir::Conv> cv; if (st.on[rp::CONV]) { cv = std::make_unique<rir::Conv>(); cv->now = true; if (irb.getNumSamples()) { cv->own[0] = irb.getReadPointer(0); cv->own[1] = irb.getReadPointer(1); cv->ownN = irb.getNumSamples(); cv->ownSr = irs; } rack->conv = cv.get(); } std::vector<Clip::Ptr> out; Clip::Ptr from = src; int cap = (int) (maxSeconds * 2 * src->sr);
        for (int p = 0; p < passes; p++) {
            if (auto* job = ThreadPoolJob::getCurrentThreadPoolJob()) if (job->shouldExit()) return;
            Clip::Ptr c = new Clip; c->sr = src->sr; c->buf.setSize(2, cap); int n = rp::printPass(*rack, st, from->view(), c->buf.getWritePointer(0), c->buf.getWritePointer(1), cap, p, drift, repitch, seed); if (n < 256) break;
            c->buf.setSize(2, n, true); float e[rp::NPARAM]; st.effective(e); c->beats = p ? from->beats : jmax(.25f, from->beats * e[rp::G_LEN] * (1 - e[rp::G_START])); c->label = src->label; out.push_back(c); from = c; done = p + 1;
        }
        MessageManager::callAsync([weak, out, g] { if (auto* t = weak.get()) { t->busy = false; t->gen = jmin(g, (int) t->gens.size() - 1); for (auto& c : out) t->addClip(c, false);
            if (!out.empty()) { set(t->param[rp::G_PITCH], .5f); set(t->param[rp::G_START], 0); set(t->param[rp::G_LEN], 1); set(t->monitor, 1); t->edit([](rp::State& s) { s.resetSteps(); }); } t->revision++; } });
    });
}
bool CrateBassProcessor::writeWav(const File& f) const {
    if (gen < 0) return false; auto c = gens[(size_t) gen]; f.deleteFile(); auto os = f.createOutputStream(); if (!os) return false; WavAudioFormat w;
    std::unique_ptr<AudioFormatWriter> wr(w.createWriterFor(os.get(), c->sr, 2, 24, {}, 0)); if (!wr) return false; os.release(); return wr->writeFromAudioSampleBuffer(c->buf, 0, c->buf.getNumSamples());
}
File CrateBassProcessor::writeTempWav() const { auto f = File::getSpecialLocation(File::tempDirectory).getChildFile("Crate FX").getNonexistentChildFile(File::createLegalFileName(gen < 0 ? "Crate FX" : gens[(size_t) gen]->label + " gen " + String(gen)), ".wav"); f.getParentDirectory().createDirectory(); return writeWav(f) ? f : File(); }

void CrateBassProcessor::getStateInformation(MemoryBlock& mb) {
    ValueTree t("Crate Bass"); // the plug-in's first name; kept so older projects load
    t.setProperty("patch", patchText(), nullptr); t.setProperty("monitor", monitor->getValue(), nullptr); t.setProperty("sync", sync->getValue(), nullptr); t.setProperty("bypassed", bypassed, nullptr); t.setProperty("folded", folded, nullptr);
    { char b[500]; cor::write(xyPatch(), b, 500); t.setProperty("xy", String(b), nullptr); t.setProperty("irFile", irFile, nullptr); t.setProperty("xyPost", xyPost->getValue(), nullptr); t.setProperty("xyHold", xyHold, nullptr); t.setProperty("xyOpen", xyOpen, nullptr); }
    if (gen >= 0) { auto c = gens[(size_t) gen]; MemoryBlock a; FlacAudioFormat f; { std::unique_ptr<AudioFormatWriter> w(f.createWriterFor(new MemoryOutputStream(a, false), c->sr, 2, 24, {}, 5)); if (w) w->writeFromAudioSampleBuffer(c->buf, 0, c->buf.getNumSamples()); }
        t.setProperty("audio", a, nullptr); t.setProperty("beats", c->beats, nullptr); t.setProperty("label", c->label, nullptr); }
    MemoryOutputStream os(mb, false); t.writeToStream(os);
}
void CrateBassProcessor::setStateInformation(const void* d, int n) {
    auto t = ValueTree::readFromData(d, (size_t) n); if (!t.hasType("Crate Bass")) return; loadPatch(t["patch"].toString()); bypassed = (int64) t["bypassed"]; folded = (int64) t["folded"]; revision++; set(monitor, t["monitor"]); set(sync, t["sync"]);
    irFile = t["irFile"].toString(); irBuf.setSize(0, 0); if (irFile.isNotEmpty()) loadIr(library("Convolution sounds").getChildFile(irFile), false);
    if (t.hasProperty("xy")) { cor::Patch q; cor::parse(t["xy"].toString().toRawUTF8(), q); xySet(q, true); set(xyOn, q.on ? 1.f : 0.f); set(xyPost, t["xyPost"]); xyHold = t.getProperty("xyHold", true); xyOpen = t["xyOpen"]; } else set(xyOn, 0);
    if (auto* a = t["audio"].getBinaryData()) { FlacAudioFormat f; std::unique_ptr<AudioFormatReader> r(f.createReaderFor(new MemoryInputStream(*a, false), true)); if (r && r->lengthInSamples > 64) { Clip::Ptr c = new Clip; c->sr = r->sampleRate; c->buf.setSize(2, (int) r->lengthInSamples); r->read(&c->buf, 0, (int) r->lengthInSamples, 0, true, true); c->beats = t["beats"]; c->label = t["label"].toString(); addClip(c, true); } }
    else { gens.clear(); gen = -1; publish(); }
}
cor::Patch CrateBassProcessor::xyPatch() const { cor::Patch q; q.init(); xyName.copyToUTF8(q.name, 28); for (int i = 0; i < cor::NP; i++) q.v[i] = xyParam[i]->getValue(); q.on = xyOn->getValue() > .5f; return q; }
void CrateBassProcessor::xySet(const cor::Patch& q, bool values) { xyName = q.name; if (values) for (int i = 0; i < cor::NP; i++) if (xyParam[i]->getValue() != q.v[i]) set(xyParam[i], q.v[i]); revision++; updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
AudioProcessorEditor* CrateBassProcessor::createEditor() { return new CrateBassEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrateBassProcessor(); }
// The convolution needs a lot of memory, so it is only made once it's switched on, and its sounds are worked out away from the audio
void CrateBassProcessor::convTick() {
    if (on[rp::CONV]->getValue() < .5f) return; if (!conv) { conv = std::make_unique<rir::Conv>(); if (irBuf.getNumSamples()) { conv->own[0] = irBuf.getReadPointer(0); conv->own[1] = irBuf.getReadPointer(1); conv->ownN = irBuf.getNumSamples(); conv->ownSr = irSr; } engine->rack.conv = conv.get(); conv->want = rir::Conv::key(rp::irIndex(param[rp::modBase(rp::CONV)]->getValue()), param[rp::modBase(rp::CONV) + 1]->getValue(), param[rp::modBase(rp::CONV) + 5]->getValue() > .5f); }
    if (conv->want != conv->have && conv->next < 0 && !convBusy.exchange(true)) pool.addJob([this] { conv->build((float) sr); tail = jmax(2.f, conv->len[1 - conv->cur] / (float) sr); convBusy = false; });
}
bool CrateBassProcessor::loadIr(const File& f, bool keepCopy) {
    std::unique_ptr<AudioFormatReader> r(formats.createReaderFor(f)); if (!r || r->lengthInSamples < 32) { if (keepCopy) { status = "That file couldn't be opened"; revision++; } return false; }
    for (int i = 0; i < 400 && convBusy; i++) Thread::sleep(5); const int n = (int) std::min((double) r->lengthInSamples, r->sampleRate * 12); irBuf.setSize(2, n); r->read(&irBuf, 0, n, 0, true, true); if (r->numChannels == 1) irBuf.copyFrom(1, 0, irBuf, 0, 0, n); irSr = r->sampleRate;
    if (keepCopy) { auto to = library("Convolution sounds").getChildFile(f.getFileName()); if (to != f) f.copyFileTo(to); irFile = to.getFileName(); set(param[rp::modBase(rp::CONV)], 1); set(on[rp::CONV], 1); status = "The convolution uses " + f.getFileNameWithoutExtension(); revision++; } else irFile = f.getFileName();
    if (conv) { conv->own[0] = irBuf.getReadPointer(0); conv->own[1] = irBuf.getReadPointer(1); conv->ownN = n; conv->ownSr = irSr; conv->have = -1; } return true;
}
