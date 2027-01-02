// Crate Score - Classics under your hands. Three ways for the music to answer the keyboard: it follows the chords you hold, it moves on each
// time you press a key, or it listens to a phrase and answers with the passage that is most like it.
#pragma once
#include "Engine.h"

namespace cs
{
enum { kOff, kFollow, kConduct, kAnswer };
struct KEv { double t = 0; float d = 0; int ch = 0, ins = 0, p = 60, role = 0; float v = 0.8f; int root = 0; char q = 'M'; bool strong = false, perc = false; };
// the music, ready for the keys. Made on the message thread and handed over whole
struct KeySet
{
    static int next() { static std::atomic<int> n { 0 }; return ++n; } int id = next(); int mode = kOff, step = 0; bool wait = true, loop = true; double len = 0, bpm = 0; std::vector<KEv> ev; std::vector<double> at; std::vector<float> g, pan; juce::uint32 sc = 0; int key = 0; bool maj = false; int melIns = 0; unsigned on = 15;
};
inline juce::uint32 scaleOf (int key, bool maj) { juce::uint32 sc = 0; if (maj) { for (int q : { 0, 2, 4, 5, 7, 9, 11 }) sc |= 1u << ((q + key) % 12); } else for (int q : { 0, 2, 3, 5, 7, 8, 10, 11 }) sc |= 1u << ((q + key) % 12); return sc; }
// where a written note goes over the chord you hold: the bass takes its root, strong notes the nearest note of the chord, passing notes the nearest that fits
inline int keyFollow (const KEv& e, int root, juce::uint32 mask, juce::uint32 sc)
{
    if (e.perc || root < 0) return e.p; if (e.ins == Timp) return Model::nearest (e.p, (1u << root) | (1u << ((root + 7) % 12)));
    if (e.role == 2 && ((e.p % 12) + 12) % 12 == e.root) return Model::nearest (e.p, 1u << root); return Model::nearest (e.p, e.strong || e.role == 1 || e.role == 2 ? mask : sc | mask);
}
inline std::shared_ptr<KeySet> makeKeys (const Model& m, int mode, int step, bool wait)
{
    auto k = std::make_shared<KeySet>(); k->mode = mode; k->step = step; k->wait = wait; k->key = m.key; k->maj = m.maj; k->sc = scaleOf (m.key, m.maj); k->len = m.mix.bars * 4; const auto H = m.harmony (m.mix); int c = 0; k->on = 0; k->melIns = Piano; bool mel = false;
    for (int r = 0; r < 4; ++r)
    {
        if (! m.mix.s[r].off) k->on |= 1u << r; for (auto& p : m.slotNotes (m.mix, r, m.mix.bars, H))
        {
            if (r == 0 && ! mel) { mel = true; k->melIns = p.ins; } k->g.push_back (p.g); k->pan.push_back (p.pan);
            for (auto& e : p.ev) { const auto& h = H.at (e.t); k->ev.push_back ({ e.t, (float) e.d, c, p.ins, e.p, r, (float) e.v / 127.0f, h.root, h.q, std::abs (e.t - jround (e.t)) < 0.02 || e.d >= 0.5, p.perc }); } if (++c >= 60) break;
        }
    }
    std::stable_sort (k->ev.begin(), k->ev.end(), [] (auto& a, auto& b) { return a.t < b.t; });
    // where each press lands: every note of the tune, every beat, or every bar
    if (step > 0) for (double t = 0; t < k->len - 0.01; t += step == 1 ? 1 : 4) k->at.push_back (t);
    else { const unsigned who = (k->on & 1) && mel ? 1u : k->on ? k->on : 15u; for (auto& e : k->ev) if (((who >> e.role) & 1) && (k->at.empty() || e.t > k->at.back() + 0.05)) k->at.push_back (e.t); if (! k->at.empty() && k->at[0] > 0.01) k->at[0] = 0; }
    if (k->at.empty()) k->at.push_back (0); return k;
}

/* ---- which passage sounds most like what you played ---- */
struct Played { int note = 60; double on = 0, off = 0; float vel = 0.8f; };
struct Answer { int pass = -1, shift = 0; double from = 0, next = 0, bpm = 100; float like = 0; };
class Matcher
{
public:
    struct Tune { std::vector<float> t; std::vector<int> p; };
    std::vector<Tune> tunes;
    void read (const Library& lib)
    {
        if (! tunes.empty()) return; tunes.resize (lib.pass.size());
        for (size_t i = 0; i < lib.pass.size(); ++i) for (auto& z : lib.pass[i].tr) if (z.role == 'm') { auto L = Model::raw (z.s); auto& o = tunes[i]; for (auto& e : L) { if (! o.t.empty() && e.t - o.t.back() < 0.04) { o.p.back() = std::max (o.p.back(), e.p); continue; } o.t.push_back ((float) e.t); o.p.push_back (e.p); } break; }
    }
    // the top note of each chord you played, at most the last sixteen
    static std::vector<Played> line (std::vector<Played> N) { std::stable_sort (N.begin(), N.end(), [] (auto& a, auto& b) { return a.on < b.on; }); std::vector<Played> o; for (auto& n : N) { if (! o.empty() && n.on - o.back().on < 0.045) { if (n.note > o.back().note) { const double t = o.back().on; o.back() = n; o.back().on = t; } continue; } o.push_back (n); } if (o.size() > 16) o.erase (o.begin(), o.end() - 16); return o; }
    std::vector<Answer> find (const Library& lib, const std::vector<Played>& all, int want = 6)
    {
        read (lib); const auto N = line (all); const int n = (int) N.size(); std::vector<Answer> best; if (n < 3) return best; const double span = std::max (0.05, N.back().on - N[0].on);
        for (size_t i = 0; i < tunes.size(); ++i)
        {
            const auto& T = tunes[i]; Answer top; double low = 1e9; for (int a = 0; a + n <= (int) T.p.size(); ++a)
            {
                const double sp = T.t[(size_t) (a + n - 1)] - T.t[(size_t) a]; if (sp <= 0) continue; const double k = span / sp; if (k < 0.12 || k > 3) continue; double e = 0;
                for (int j = 1; j < n && e < low; ++j) { const int du = N[(size_t) j].note - N[(size_t) (j - 1)].note, dt = T.p[(size_t) (a + j)] - T.p[(size_t) (a + j - 1)]; e += std::min (7, std::abs (du - dt)) * 0.14; if ((du > 0) != (dt > 0) || (du < 0) != (dt < 0)) e += 0.35; const double ru = N[(size_t) j].on - N[(size_t) (j - 1)].on, rt = (T.t[(size_t) (a + j)] - T.t[(size_t) (a + j - 1)]) * k; e += std::min (1.0, std::abs (std::log2 (std::max (0.02, ru) / std::max (0.02, rt)))) * 0.55; }
                e += a == 0 ? 0 : 0.12; if (e >= low) continue; low = e; top.pass = (int) i; top.from = T.t[(size_t) a]; top.next = a + n < (int) T.t.size() ? T.t[(size_t) (a + n)] : -1; double s = 0; for (int j = 0; j < n; ++j) s += N[(size_t) j].note - T.p[(size_t) (a + j)]; top.shift = (int) jround (s / n); double b = 60 / k; while (b > 190) b /= 2; while (b < 46) b *= 2; top.bpm = b;
            }
            if (top.pass < 0) continue; top.like = (float) std::exp (-low / (n - 1) * 1.1); const auto stem = [&] (int i) { const auto& q = lib.pass[(size_t) i]; return q.c + q.t.upToFirstOccurrenceOf (", bar", false, false).upToFirstOccurrenceOf (" (", false, false); }; bool twice = false; for (size_t z = 0; z < best.size(); ++z) if (stem (best[z].pass) == stem (top.pass)) { if (best[z].like >= top.like) twice = true; else best.erase (best.begin() + (int) z); break; } if (twice) continue; auto it = std::upper_bound (best.begin(), best.end(), top, [] (auto& a, auto& b) { return a.like > b.like; }); best.insert (it, top); if ((int) best.size() > want) best.pop_back();
        }
        return best;
    }
};
// the answer: the passage in the key and at the speed you played, from where it matched or from what comes after
inline std::shared_ptr<KeySet> makeAnswer (const Model& m, const Answer& a, bool after, int step)
{
    auto k = makeKeys (m, kAnswer, step, true); k->ev.clear(); k->g.clear(); k->pan.clear(); k->loop = false; k->bpm = a.bpm; k->on = 15; if (a.pass < 0) return k; const auto& x = m.lib.pass[(size_t) a.pass]; const double all = x.b * x.q; double t0 = after && a.next >= 0 ? a.next : a.from; if (after && all - t0 < x.q) t0 = 0; const double len = std::min (all - t0, x.q * 8);
    int low = ((a.shift % 12) + 12) % 12; if (low > 6) low -= 12; int c = 0; for (auto& p : m.original (x)) { const int r = juce::jmax (0, juce::String (kRoles).indexOf (x.tr[(size_t) c].role == 'm' ? "m" : x.tr[(size_t) c].role == 'b' ? "b" : x.tr[(size_t) c].role == 'p' ? "p" : "h")); k->g.push_back (p.g); k->pan.push_back (p.pan); for (auto& e : p.ev) if (e.t >= t0 - 0.01 && e.t < t0 + len - 0.01) { int n = p.perc ? e.p : e.p + (r == 0 ? a.shift : low); while (n > 103) n -= 12; while (n < 24) n += 12; k->ev.push_back ({ std::max (0.0, e.t - t0), (float) std::min (e.d, t0 + len - e.t), c, p.ins, n, r, (float) e.v / 127.0f, 0, 'M', false, p.perc }); } ++c; }
    std::stable_sort (k->ev.begin(), k->ev.end(), [] (auto& q, auto& z) { return q.t < z.t; }); k->len = len; return k;
}

/* ---- plays it. Runs on the audio thread ---- */
struct KeySink { virtual ~KeySink() = default; virtual void start (const KEv&, int pitch, double secs, float vel, float gain, float pan, int tag, int wait) = 0; virtual void cut (int tag, double secs) = 0; };
enum { cMelody, cTop, cHarmony, cNew, cBass, cPulse, cSurprise, cStutter, c8, cHalf, c10, cDouble };   // the lowest octave, C to B
struct KeyPlay
{
    static constexpr int kLow = 24, kFirst = 36;
    std::atomic<double> posNow { 0 }, limitNow { 1e9 }, bpmNow { 0 }; std::atomic<bool> goingNow { false }, answering { false }, listening { false }, ready { false }, stutNow { false }; std::atomic<unsigned> roles { 15 }; std::atomic<int> rootNow { -1 }, asked { 0 }, rateNow { 0 }; std::atomic<juce::uint32> maskNow { 0 }; std::atomic<int> beats[64]; std::atomic<juce::uint32> touchedAt { 0 };   // beats: the chord you held on each beat, root + 12 * kind, or -1
    juce::SpinLock recLock; Played rec[64]; int recN = 0; double recNow = 0;
    KeyPlay() { for (auto& b : beats) b = -1; }

    bool held[128] = {}; int nHeld = 0; double pos = 0, limit = 0, spb = 0.5, clock = 0, lastTap = -9, lastOff = -9, idle = -9, stutAt = 0; int m = -1, rate = 0, turn = 0; bool going = false, stut = false; float vel = 0.8f; int root = -1; juce::uint32 mask = 0;
    struct Ring { bool on = false; KEv e; int tag = 0, p = 0; double end = 0; }; Ring ring[96]; double sr = 44100; const KeySet* K = nullptr;

    double speed() const { return rate < 0 ? 0.5 : rate > 0 ? 2 : 1; }
    void quiet (KeySink& s, double secs) { for (auto& r : ring) if (r.on) { s.cut (r.tag, secs); r.on = false; } }
    void drop (KeySink& s) { for (int i = 0; i < 128; ++i) if (held[i]) { held[i] = false; s.cut (200000 + i, 0.25); } nHeld = 0; listening = false; stut = false; stutNow = false; }   // forgets what's held, when the keys change their job
    void halt (KeySink& s, double secs = 0.35) { quiet (s, secs); going = false; idle = clock; answering = false; }
    void fire (const KEv& e, double bpm, KeySink& s, int wait)
    {
        if (! ((roles.load() >> e.role) & 1) && K->mode != kAnswer) return; const int p = K->mode == kFollow ? keyFollow (e, root, mask, K->sc) : e.p; const float v = K->mode == kAnswer ? e.v : juce::jlimit (0.05f, 1.0f, e.v * (0.42f + 0.72f * vel)); const double secs = std::max (0.06, e.d * 60 / bpm * (K->mode == kConduct ? 1.2 : 1));
        for (auto& r : ring) if (r.on && r.end <= pos - 0.01) r.on = false; Ring* q = nullptr; for (auto& r : ring) if (! r.on) { q = &r; break; } if (q == nullptr) return; turn = (turn + 1) & 0xffff; *q = { true, e, 100000 + turn, p, pos + e.d }; s.start (e, p, secs, v, K->g[(size_t) e.ch], K->pan[(size_t) e.ch], q->tag, wait);
    }
    // the chord in your hands
    void chord (KeySink& s, double bpm, int wait)
    {
        int lo = -1, n = 0; bool pc[12] = {}; for (int i = kFirst; i < 128; ++i) if (held[i]) { if (lo < 0) lo = i; if (! pc[i % 12]) { pc[i % 12] = true; ++n; } } if (lo < 0) return; int r = lo % 12; char q = 'M'; juce::uint32 k = 0;
        if (n < 3) { const int d = ((r - K->key) % 12 + 12) % 12; for (auto& c : K->maj ? pads (true) : pads (false)) if (c.d == d) { q = c.q; break; } if (n == 2) { for (int i = 0; i < 12; ++i) if (pc[i] && i != r) { const int iv = (i - r + 12) % 12; if (iv == 3) q = 'm'; else if (iv == 4) q = 'M'; else if (iv == 8 || iv == 9) { r = i; q = iv == 9 ? 'm' : 'M'; } } } k = Model::maskOf (r, q); }
        else { int best = -1; for (int a = 0; a < 12; ++a) if (pc[a]) { const bool m3 = pc[(a + 3) % 12], M3 = pc[(a + 4) % 12], f = pc[(a + 7) % 12], d5 = pc[(a + 6) % 12]; const int sc = (m3 || M3 ? 3 : 0) + (f ? 3 : d5 && m3 ? 1 : 0) + (a == lo % 12 ? 2 : 0); if (sc > best) { best = sc; r = a; q = M3 ? (pc[(a + 10) % 12] ? 'D' : 'M') : m3 ? (f || ! d5 ? 'm' : 'd') : 'M'; } } for (int i = 0; i < 12; ++i) if (pc[i]) k |= 1u << i; }
        if (r == root && k == mask) return; root = r; mask = k; rootNow = r + 12 * (q == 'm' ? 1 : q == 'D' ? 2 : q == 'd' ? 3 : 0); maskNow = k;
        // notes that are still sounding move to it straight away
        if (going) for (auto& x : ring) if (x.on && ! x.e.perc) { const double left = x.end - pos; if (left < 0.2) continue; const int p = keyFollow (x.e, root, mask, K->sc); if (p == x.p) continue; s.cut (x.tag, 0.09); turn = (turn + 1) & 0xffff; x.tag = 100000 + turn; x.p = p; s.start (x.e, p, left * 60 / bpm / speed(), juce::jlimit (0.05f, 1.0f, x.e.v * (0.4f + 0.6f * vel)), K->g[(size_t) x.e.ch], K->pan[(size_t) x.e.ch], x.tag, wait); }
    }
    static const std::vector<Chord>& pads (bool maj) { static const std::vector<Chord> a = Model::padsFor (true), b = Model::padsFor (false); return maj ? a : b; }
    void tap (KeySink& s, int wait)
    {
        const int n = (int) K->at.size(); if (n == 0) return; if (m >= n) m = -1; const double was = m >= 0 ? K->at[(size_t) m] : 0; const bool first = m < 0; m = (m + 1) % n; const double dt = clock - lastTap, db = K->at[(size_t) m] - was;
        if (! first && dt < 3.5) { const double b = m == 0 ? K->len - was : db; if (b > 0.02) { const double q = juce::jlimit (0.16, 2.6, dt / b); spb += (q - spb) * (std::abs (q / spb - 1) > 0.5 ? 0.75 : 0.5); } }
        lastTap = clock; pos = K->at[(size_t) m]; limit = m + 1 < n ? K->at[(size_t) (m + 1)] : K->len; for (auto& r : ring) if (r.on && (r.end <= pos + 0.06 || m == 0)) { s.cut (r.tag, 0.12); r.on = false; } going = true; run (s, 1, 60 / spb, wait, true);
    }
    void noteOn (int n, float v, KeySink& s, double bpm, int wait)
    {
        touchedAt = juce::Time::getMillisecondCounter(); if (K->mode != kAnswer && n >= kLow && n < kFirst) { cue (n - kLow, true, s); return; } if (held[n]) return; held[n] = true; ++nHeld; vel = v;
        if (K->mode == kFollow) { if (! going && ! rolling && clock - idle > 2) { pos = 0; } chord (s, bpm, wait); going = true; }
        else if (K->mode == kConduct) { if (clock - lastTap > 0.03) tap (s, wait); }
        else { if (going) halt (s, 0.25); answering = false; ready = false; KEv e; e.ins = K->melIns; e.p = n; e.ch = 62; s.start (e, n, 10, v, 0.95f, 0, 200000 + n, wait); const juce::SpinLock::ScopedTryLockType l (recLock); if (l.isLocked()) { if (! listening.load()) recN = 0; listening = true; if (recN == 64) { for (int i = 1; i < 64; ++i) rec[i - 1] = rec[i]; --recN; } rec[recN++] = { n, clock, -1, v }; } }
    }
    void noteOff (int n, KeySink& s, bool latch)
    {
        if (K->mode != kAnswer && n >= kLow && n < kFirst) { cue (n - kLow, false, s); return; } if (! held[n]) return; held[n] = false; --nHeld;
        if (K->mode == kAnswer) { s.cut (200000 + n, 0.25); lastOff = clock; const juce::SpinLock::ScopedTryLockType l (recLock); if (l.isLocked()) for (int i = recN; --i >= 0;) if (rec[i].note == n && rec[i].off < 0) { rec[i].off = clock; break; } return; }
        if (nHeld > 0) return; if (K->mode == kFollow && ! latch) halt (s); else if (K->mode == kConduct && K->step == 0) for (auto& r : ring) if (r.on && r.e.role == 0) { s.cut (r.tag, 0.3); r.on = false; }   // in Conduct a note of the tune lasts as long as your finger
    }
    void cue (int c, bool on, KeySink& s)
    {
        static const int role[12] = { 0, -1, 1, -1, 2, 3, -1, -1, -1, -1, -1, -1 }; if (c == cStutter) { stut = on; stutNow = on; if (on) stutAt = std::floor (pos * 2 + 1e-6) / 2; return; } if (! on) return;
        if (role[c] >= 0) { const unsigned r = roles.load() ^ (1u << role[c]); roles = r; if (! ((r >> role[c]) & 1)) for (auto& x : ring) if (x.on && x.e.role == role[c]) { s.cut (x.tag, 0.15); x.on = false; } asked = asked.load() | 1; }
        else if (c == cTop) { quiet (s, 0.15); pos = 0; m = -1; limit = 0; } else if (c == cNew) asked = asked.load() | 2; else if (c == cSurprise) asked = asked.load() | 4; else if (c == cHalf) { rate = rate < 0 ? 0 : -1; rateNow = rate; } else if (c == cDouble) { rate = rate > 0 ? 0 : 1; rateNow = rate; }
    }
    bool rolling = false;
    // n samples on from sample 'at'
    void run (KeySink& s, int n, double bpm, int at, bool now = false)
    {
        const bool con = K->mode == kConduct; if (! going || K->ev.empty() || K->len <= 0) return; if (con) bpm = 60 / spb; const double per = bpm / 60 / sr * (con ? 1 : speed()); const double from = pos; double b = pos, e = now ? pos + 0.02 : pos + n * per; if (con) e = std::min (e, limit); const bool st = stut && ! con && K->mode == kFollow;
        if (st && e >= stutAt + 0.5) { e = stutAt + 0.5; }
        while (b < e)
        {
            const double turnAt = K->loop ? std::floor (b / K->len + 1e-12) * K->len : 0, end = K->loop && ! con ? std::min (e, turnAt + K->len) : e, a = b - turnAt, z = end - turnAt;
            for (auto it = std::lower_bound (K->ev.begin(), K->ev.end(), a - 1e-9, [] (const KEv& x, double v) { return x.t < v; }); it != K->ev.end() && it->t < z - 1e-9; ++it) { pos = it->t + turnAt; fire (*it, bpm * (con ? 1 : speed()), s, at + (now ? 0 : (int) juce::jlimit (0.0, (double) n - 1, (pos - from) / per))); }
            if (end <= b) break; b = end;
        }
        pos = e; if (st && pos >= stutAt + 0.5 - 1e-9) pos = stutAt; if (! K->loop && pos >= K->len) { going = false; answering = false; idle = clock; }
        if (K->mode == kFollow && root >= 0) { const int i = (int) std::floor (std::fmod (pos + 1e-6, K->len)); if (i >= 0 && i < 64) beats[i] = rootNow.load(); }
    }
    // the end of a block: has the phrase ended?
    void tick (int n) { clock += n / sr; posNow = pos; limitNow = limit; goingNow = going; bpmNow = K->mode == kConduct ? 60 / spb : 0; recNow = clock; if (K->mode == kAnswer && listening.load() && nHeld == 0 && ! ready.load()) { double gap = 0.6; if (recN > 2) gap = juce::jlimit (0.45, 1.1, (rec[recN - 1].on - rec[0].on) / (recN - 1) * 1.7); if (clock - lastOff > gap) { listening = false; if (recN >= 3) ready = true; } } }
    void swapTo (const KeySet* k, double rate_, KeySink& s) { sr = rate_; if (k == nullptr ? K == nullptr : k->id == lastId) { K = k; return; } lastId = k == nullptr ? 0 : k->id; const bool same = K != nullptr && k != nullptr && lastMode == k->mode && k->mode != kAnswer; K = k; if (k == nullptr) return; lastMode = k->mode; if (same) { for (auto& r : ring) if (r.on && r.e.ch >= (int) k->g.size()) { s.cut (r.tag, 0.2); r.on = false; } if (m >= (int) k->at.size()) m = -1; } else { quiet (s, 0.25); drop (s); if (k->mode != kAnswer) { going = false; m = -1; pos = 0; } } }
    int lastMode = 0, lastId = 0;
};
} // namespace cs
