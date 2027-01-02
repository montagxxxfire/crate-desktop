// Crate Score - the recordings and the presets: what each instrument is made of, read from the same list as Crate
#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <map>
#include <set>
#include <vector>
#include <cmath>
#include <memory>
#include <thread>
#include <array>

namespace cs
{
enum Par { pBr, pBo, pAt, pRl, pVb, pEn, pTr, pVr, pDr, pSp, pCh, pO1, pO2, pO3, pO4, pWv, pUn, pCt, pRs, pEv, pDe, pSu, pDc, pSb, pNz, pGl, pH1, pH2, pH3, pH4, pH5, pH6, pH7, pH8, kPar };
struct ParInfo { juce::String id, name; float lo = 0, hi = 1, def = 0; };
struct Preset { juce::String name, hint; std::map<int, float> v; int a = 0; bool old = false; };
struct Art { juce::String name, set, shortSet; };
struct InsDef { juce::String id, name, ui; bool ring = false; float vol = 0.1f; std::vector<Art> arts; std::vector<int> knobs; std::map<int, float> d; std::vector<Preset> presets; };

// one bent wave, kept at several brightnesses so high notes stay clean
struct Wave
{
    static constexpr int N = 2048; std::vector<std::vector<float>> t; std::vector<int> h;
    void make (const std::vector<float>& amp)
    {
        double e = 0; for (float a : amp) e += a * a; const double r = 0.6 / std::sqrt (e / 2 + 1e-9);
        for (int top : { 48, 34, 24, 17, 12, 8, 6, 4, 3, 2, 1 }) { std::vector<float> w ((size_t) N + 1, 0.0f); for (int k = 0; k < juce::jmin (top, (int) amp.size()); ++k) if (std::abs (amp[(size_t) k]) > 1e-6f) for (int i = 0; i <= N; ++i) w[(size_t) i] += (float) (amp[(size_t) k] * r * std::sin (juce::MathConstants<double>::twoPi * (k + 1) * i / N)); t.push_back (std::move (w)); h.push_back (top); }
    }
    const float* pick (double f, double sr) const { for (size_t i = 0; i < h.size(); ++i) if (f * h[i] < sr * 0.45) return t[i].data(); return t.back().data(); }
};
struct Patch { int base = 0, a = 0; bool old = false; float v[kPar] {}; juce::String id, name; std::map<int, float> ed; bool edA = false, edOld = false; Wave wave; std::vector<float> harm; };

struct Zone { float p = 60, n = 60, rms = 0.1f; int lo = 0, hi = 127, layer = 0, rr = 0, off = 0, bytes = 0; double ls = 0, le = 0; std::atomic<const std::vector<juce::int16>*> data { nullptr }; std::atomic<bool> wanted { false }; int frames = 0; };
struct Set { juce::String name; juce::MemoryBlock pack; size_t base = 0; std::vector<std::unique_ptr<Zone>> z; bool ok = false; };

class Sounds : private juce::Thread
{
public:
    static Sounds*& here() { static Sounds* s = nullptr; return s; }
    Sounds() : juce::Thread ("Crate Score sounds")
    {
        here() = this;
        const juce::var j = juce::JSON::parse (juce::String::fromUTF8 (BinaryData::instruments_json, BinaryData::instruments_jsonSize)); static const char* ids[] = { "br", "bo", "at", "rl", "vb", "en", "tr", "vr", "dr", "sp", "ch", "o1", "o2", "o3", "o4", "wv", "un", "ct", "rs", "ev", "de", "su", "dc", "sb", "nz", "gl", "h1", "h2", "h3", "h4", "h5", "h6", "h7", "h8" };
        for (int i = 0; i < kPar; ++i) { const auto& p = j["params"][ids[i]]; pars[i] = { ids[i], p[0].toString(), p[1], p[2], p[3] }; }
        auto read = [this] (const juce::var& o, std::map<int, float>& m, int* a, bool* old) { if (auto* d = o.getDynamicObject()) for (auto& x : d->getProperties()) { const juce::String k = x.name.toString(); if (k == "a") { if (a) *a = x.value; } else if (k == "old") { if (old) *old = (int) x.value != 0; } else { const int i = par (k); if (i >= 0) m[i] = x.value; } } };
        for (auto& x : *j["ins"].getArray())
        {
            InsDef d; d.id = x["id"].toString(); d.name = x["n"].toString(); d.ui = x["ui"].toString(); d.ring = x["ring"]; d.vol = x["vol"]; if (auto* A = x["a"].getArray()) for (auto& a : *A) d.arts.push_back ({ a[0].toString(), a[1].toString(), a.size() > 2 ? a[2].toString() : juce::String() }); for (auto& k : *x["k"].getArray()) d.knobs.push_back (par (k.toString())); read (x["d"], d.d, nullptr, nullptr);
            for (auto& p : *x["p"].getArray()) { Preset q; q.name = p["n"].toString(); q.hint = p["h"].toString(); read (p["v"], q.v, &q.a, &q.old); d.presets.push_back (q); } Preset o; o.name = "Original synth"; o.hint = "The sound Crate used before"; o.old = true; d.presets.push_back (o); defs.push_back (std::move (d));
        }
        static const char* order[] = { "piano", "ep", "pluck", "saw", "pad", "bell", "bass", "sub", "808", "str", "strs", "pizz", "brass", "horn", "choir", "flute", "harp", "timp", "taiko", "cym", "oboe", "clar", "bsn", "organ", "kit" }; std::vector<InsDef> s; for (auto* o : order) for (auto& d : defs) if (d.id == o) s.push_back (d); defs = s;
        for (auto& p : slot) p = nullptr; for (int i = 0; i < (int) defs.size(); ++i) first.push_back (parse (defs[(size_t) i].id, i)); startThread (juce::Thread::Priority::normal);
    }
    ~Sounds() override { stopThread (4000); for (auto& s : sets) for (auto& z : s.second->z) delete z->data.load(); for (auto& p : slot) delete p.load(); for (auto* p : first) delete p; here() = nullptr; }
    ParInfo pars[kPar]; std::vector<InsDef> defs; int par (const juce::String& k) const { for (int i = 0; i < kPar; ++i) if (pars[i].id == k) return i; return -1; }

    /* sounds by name: "str~Silk|br=.4". A sound's number holds its instrument in the low byte, so it can be passed around like one */
    int number (const juce::String& id, int none = -1)
    {
        const juce::String b = id.upToFirstOccurrenceOf ("~", false, false); int base = -1; for (int i = 0; i < (int) defs.size(); ++i) if (defs[(size_t) i].id == b) base = i; if (base < 0) return none; std::unique_ptr<Patch> p (parse (id, base)); if (p->id == defs[(size_t) base].id) return base;
        const juce::ScopedLock l (lock); auto it = known.find (p->id); if (it != known.end()) return it->second; if (used >= kSlots) return base; const int k = used++, n = base | ((k + 1) << 8); known[p->id] = n; slot[(size_t) k] = p.release(); return n;
    }
    const Patch& patch (int n) const { const int k = (n >> 8) - 1, b = juce::jlimit (0, (int) first.size() - 1, n & 255); if (k >= 0 && k < kSlots) if (auto* p = slot[(size_t) k].load()) return *p; return *first[(size_t) b]; }
    juce::String write (const Patch& p) const { const auto& d = defs[(size_t) p.base]; juce::String s = d.id; const bool plain = p.ed.empty() && ! p.edA && ! p.edOld; if (p.name != d.presets[0].name || ! plain) s << "~" << p.name; if (p.edA) s << "|a=" << p.a; if (p.edOld) s << "|old=" << (p.old ? 1 : 0); for (auto& e : p.ed) s << "|" << pars[e.first].id << "=" << juce::String (e.second, 3); return s; }
    // the same sound with one thing changed
    int with (int n, int par2, float v) { Patch p = copy (patch (n)); const auto& d = defs[(size_t) p.base]; v = juce::jlimit (pars[par2].lo, pars[par2].hi, v); float u = base (d, preset (d, p.name), par2); if (std::abs (v - u) < 0.004f) p.ed.erase (par2); else p.ed[par2] = v; return number (write (p)); }
    int withArt (int n, int a) { Patch p = copy (patch (n)); const auto& d = defs[(size_t) p.base]; p.a = a; p.old = false; p.edA = a != preset (d, p.name).a; p.edOld = false; if (preset (d, p.name).old) { p.name = d.presets[0].name; p.edA = a != 0; } return number (write (p)); }
    int plain (int n) { const auto& p = patch (n); const auto& d = defs[(size_t) p.base]; return number (d.id + "~" + p.name); }
    juce::String label (int n) const { const auto& p = patch (n); return defs[(size_t) p.base].name + (p.id.containsChar ('~') ? juce::String::fromUTF8 (" \xc2\xb7 ") + p.name + (p.ed.empty() && ! p.edA ? "" : " *") : juce::String()); }

    /* recordings */
    struct Use { const Set* s = nullptr; float note = 60, g = 1, dbl = -1, secs = 0; };
    int uses (const Patch& p, float n, double d, Use* o) const
    {
        const auto& I = defs[(size_t) p.base]; const auto& V = p.v; if (I.arts.empty() || p.old) return 0; const double hp = juce::MathConstants<double>::halfPi;
        if (I.id == "choir") { static const char* nm[] = { "choirm", "choiru", "choiro", "choira" }; const float q = juce::jmin (2.999f, V[pCh] * 3); const int i = (int) q; const float f = q - (float) i; o[0] = { find (nm[i]), n, (float) std::cos (f * hp) }; if (f <= 0.04f) return 1; o[1] = { find (nm[i + 1]), n, (float) std::sin (f * hp) }; return 2; }
        const auto& a = I.arts[(size_t) juce::jlimit (0, (int) I.arts.size() - 1, p.a)]; if (I.id == "organ") { static const float k[] = { -12, 0, 12, 19 }; int c = 0; for (int i = 0; i < 4; ++i) if (V[pO1 + i] > 0.02f) o[c++] = { find (a.set), n + k[i], V[pO1 + i] * (i == 3 ? 0.6f : 0.85f) }; return c; }
        if (I.id == "cym" && p.a == 0 && d > 1) { o[0] = { find ("swell"), d < 1.8 ? 1.0f : d < 3 ? 2.0f : d < 5.8 ? 4.0f : 7.0f, 1.1f, -1, (float) d }; return 1; } const Set* s = find (a.shortSet.isNotEmpty() && d < 0.26 ? a.shortSet : a.set); o[0] = { s, n, 1 }; if (V[pEn] <= 0.02f) return 1; o[1] = { s, n + (n > 40 ? 1.9f : -1.9f), 0.75f * juce::jmin (1.0f, V[pEn] * 1.6f), n }; return 2;
    }
    // the nearest recording, at the layer for how hard it is, taking turns
    static Zone* pick (const Set& s, float n, float v, int turn, bool have) { const int r = (int) std::lround (n); float best = 1e9f; for (auto& z : s.z) if (r >= z->lo && r <= z->hi && (! have || z->data.load() != nullptr)) best = juce::jmin (best, std::abs (z->n - n)); if (best > 1e8f) return nullptr; int m = 0; auto in = [&] (const Zone& z) { return r >= z.lo && r <= z.hi && (! have || z.data.load() != nullptr) && std::abs (z.n - n) < best + 0.01f; }; for (auto& z : s.z) if (in (*z)) m = juce::jmax (m, z->layer); const int l = juce::jmin (m, (int) (juce::jlimit (0.0f, 0.999f, (v - 0.12f) / 0.8f) * (float) (m + 1))); int c = 0; for (auto& z : s.z) if (in (*z) && z->layer == l) ++c; const bool any = c == 0; if (any) for (auto& z : s.z) c += in (*z); if (c == 0) return nullptr; int k = turn % c; for (auto& z : s.z) if (in (*z) && (any || z->layer == l) && k-- == 0) return z.get(); return nullptr; }
    void ask (int number_, float note, double d, float v) { if (! ready.load()) { const juce::ScopedLock l (askLock); if (! ready.load() && early.size() < 20000) early.push_back ({ number_, note, d, v }); return; } Use u[4]; const int c = uses (patch (number_), note, d, u); for (int i = 0; i < c; ++i) if (u[i].s != nullptr) for (int t = 0; t < 2; ++t) if (auto* z = pick (*u[i].s, u[i].note, v, t, false)) if (z->data.load() == nullptr) { z->wanted = true; } wake.signal(); }
    // waits until everything asked for is ready: before a file is written, or while a DAW renders
    void finish (int ms = 20000) { const auto t = juce::Time::getMillisecondCounter(); while (pending() > 0 && juce::Time::getMillisecondCounter() - t < (juce::uint32) ms) { if (! loadOne()) juce::Thread::sleep (2); } }
    int pending() const { if (! ready.load()) return 1; int n = busy.load(); for (auto& s : sets) for (auto& z : s.second->z) n += z->wanted.load() && z->data.load() == nullptr; return n; }
    bool present() const { return folder().isDirectory(); }
    const Set* find (const juce::String& n) const { if (! ready.load()) return nullptr; auto it = sets.find (n); return it == sets.end() || ! it->second->ok ? nullptr : it->second.get(); }
    static juce::File folder()
    {
        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
       #if JUCE_MAC
        const auto one = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Application Support/Crate/Sounds");
       #else
        const auto one = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Crate/Sounds");
       #endif
        for (auto f : { one, exe.getParentDirectory().getSiblingFile ("Resources").getChildFile ("Sounds"), exe.getSiblingFile ("Sounds"), juce::File (juce::SystemStats::getEnvironmentVariable ("CRATE_SOUNDS", "/nowhere")), juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate/.engine/crate-score/Sounds") }) if (f.getChildFile ("str.pack").existsAsFile()) return f; return {};
    }
    void open() { const juce::ScopedLock l (lock); if (opened) return; opened = true; std::set<juce::String> N { "choirm", "choiru", "choiro", "choira", "swell" }; for (auto& d : defs) for (auto& a : d.arts) { N.insert (a.set); if (a.shortSet.isNotEmpty()) N.insert (a.shortSet); } const auto dir = folder(); for (auto& n : N) { auto s = std::make_unique<Set>(); s->name = n; const auto f = dir.getChildFile (n + ".pack"); if (dir != juce::File() && f.existsAsFile()) index (*s, f); sets[n] = std::move (s); } ready = true; std::vector<Ask> e; { const juce::ScopedLock k (askLock); e.swap (early); } for (auto& a : e) ask (a.n, a.note, a.d, a.v); }
private:
    static constexpr int kSlots = 60000; struct Ask { int n; float note; double d; float v; }; std::vector<Ask> early; juce::CriticalSection askLock;
    static Patch copy (const Patch& p) { Patch q; q.base = p.base; q.a = p.a; q.old = p.old; std::copy (p.v, p.v + kPar, q.v); q.id = p.id; q.name = p.name; q.ed = p.ed; q.edA = p.edA; q.edOld = p.edOld; return q; }
    static const Preset& preset (const InsDef& d, const juce::String& n) { for (auto& p : d.presets) if (p.name == n) return p; return d.presets[0]; }
    float base (const InsDef& d, const Preset& q, int i) const { auto a = q.v.find (i); if (a != q.v.end()) return a->second; auto b = d.d.find (i); return b != d.d.end() ? b->second : pars[i].def; }
    Patch* parse (const juce::String& id, int b) const
    {
        auto p = std::make_unique<Patch>(); const auto& d = defs[(size_t) b]; p->base = b; juce::StringArray t; t.addTokens (id.fromFirstOccurrenceOf ("~", false, false), "|", ""); const auto& q = preset (d, t[0]); p->name = q.name; p->a = q.a; p->old = q.old; for (int i = 0; i < kPar; ++i) p->v[i] = base (d, q, i);
        for (int i = 1; i < t.size(); ++i) { const juce::String k = t[i].upToFirstOccurrenceOf ("=", false, false), x = t[i].fromFirstOccurrenceOf ("=", false, false); if (k == "a") { p->a = x.getIntValue(); p->edA = p->a != q.a; } else if (k == "old") { p->old = x.getIntValue() != 0; p->edOld = p->old != q.old; } else { const int j = par (k); if (j >= 0) { p->v[j] = juce::jlimit (pars[j].lo, pars[j].hi, x.getFloatValue()); p->ed[j] = p->v[j]; } } }
        p->id = write (*p); if (d.arts.empty()) { p->harm = harmonics (p->v); p->wave.make (p->harm); } return p.release();
    }
public:
    static std::vector<float> harmonics (const float* v) { bool own = false; for (int i = 0; i < 8; ++i) own = own || v[pH1 + i] > 0.01f; std::vector<float> o; if (own) { for (int i = 0; i < 8; ++i) o.push_back (i ? v[pH1 + i] : juce::jmax (v[pH1], 0.0001f)); return o; } const float p = juce::jmin (2.999f, v[pWv] * 3), f = p - std::floor (p); const int i = (int) p; auto w = [] (int s, int k) { return s == 0 ? (k == 1 ? 1.0f : 0.0f) : s == 1 ? (k % 2 ? (k % 4 == 1 ? 1.0f : -1.0f) * 0.81f / (float) (k * k) : 0.0f) : s == 2 ? (k % 2 ? 0.637f : -0.637f) / (float) k : (k % 2 ? 1.02f / (float) k : 0.0f); }; for (int k = 1; k <= 48; ++k) o.push_back (w (i, k) * (1 - f) + w (i + 1, k) * f); return o; }
private:
    static void index (Set& s, const juce::File& f)
    {
        if (! f.loadFileAsData (s.pack) || s.pack.getSize() < 16 || std::memcmp (s.pack.getData(), "CRS1", 4) != 0) return; const auto* b = static_cast<const char*> (s.pack.getData()); const int n = (int) juce::ByteOrder::littleEndianInt (b + 4); if (n <= 0 || (size_t) n + 8 > s.pack.getSize()) return; s.base = (size_t) n + 8; const auto j = juce::JSON::parse (juce::String::fromUTF8 (b + 8, n)); auto* Z = j["z"].getArray(); if (Z == nullptr) return;
        for (auto& x : *Z) { auto z = std::make_unique<Zone>(); z->p = x[0]; z->lo = x[1]; z->hi = x[2]; z->layer = x[3]; z->rr = x[4]; z->ls = x[5]; z->le = x[6]; z->rms = x[7]; z->off = x[8]; z->bytes = x[9]; z->n = x[11]; if (s.base + (size_t) z->off + (size_t) z->bytes > s.pack.getSize()) return; s.z.push_back (std::move (z)); } s.ok = ! s.z.empty();
    }
    bool loadOne()
    {
        if (! ready.load()) return false; const Set* S = nullptr; Zone* Z = nullptr; { const juce::ScopedLock l (loadLock); for (auto& s : sets) { for (auto& z : s.second->z) if (z->wanted.load() && z->data.load() == nullptr) { S = s.second.get(); Z = z.get(); break; } if (Z != nullptr) break; } if (Z == nullptr) return false; Z->wanted = false; ++busy; }
        std::unique_ptr<std::vector<juce::int16>> v; juce::OggVorbisAudioFormat F; std::unique_ptr<juce::AudioFormatReader> r (F.createReaderFor (new juce::MemoryInputStream (static_cast<const char*> (S->pack.getData()) + S->base + Z->off, (size_t) Z->bytes, false), true));
        if (r != nullptr) { const int n = (int) r->lengthInSamples; juce::AudioBuffer<float> b (2, n + 4); b.clear(); r->read (&b, 0, n, 0, true, true); v = std::make_unique<std::vector<juce::int16>> ((size_t) (n + 4) * 2); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) (*v)[(size_t) (i * 2 + c)] = (juce::int16) juce::jlimit (-32767, 32767, juce::roundToInt (b.getSample (c, i) * 32767.0f)); Z->frames = n; } else { v = std::make_unique<std::vector<juce::int16>> (8, (juce::int16) 0); Z->frames = 0; }
        Z->data.store (v.release()); --busy; return true;
    }
    void run() override { open(); std::vector<std::thread> T; const int k = juce::jlimit (1, 4, (int) std::thread::hardware_concurrency() - 1); for (int i = 1; i < k; ++i) T.emplace_back ([this] { while (! threadShouldExit()) if (! loadOne()) juce::Thread::sleep (15); }); while (! threadShouldExit()) if (! loadOne()) wake.wait (15); for (auto& t : T) t.join(); }
    std::map<juce::String, std::unique_ptr<Set>> sets; bool opened = false; std::atomic<bool> ready { false }; std::atomic<int> busy { 0 }; juce::CriticalSection lock, loadLock; juce::WaitableEvent wake; std::vector<Patch*> first; std::array<std::atomic<Patch*>, kSlots> slot; int used = 0; std::map<juce::String, int> known;
};
inline Sounds& sounds() { jassert (Sounds::here() != nullptr); return *Sounds::here(); }   // every Crate Score holds a share of it
} // namespace cs
