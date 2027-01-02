// Updraft's window. It draws through Canvas and talks through Host, so the plug-in and Crate's own page share all of it.
#pragma once
#include "Presets.h"
#include "PresetMenu.h"
namespace up
{
using Col = unsigned;      // 0xRRGGBBAA
constexpr Col withA (Col c, int a) { return (c & 0xffffff00u) | (Col) a; }
inline Col mixc (Col a, Col b, float t) { Col o = 0; t = clampf (t, 0.0f, 1.0f); for (int s = 0; s < 32; s += 8) { const float x = (float) ((a >> s) & 255), y = (float) ((b >> s) & 255); o |= (Col) (x + (y - x) * t + 0.5f) << s; } return o; }

struct Canvas
{
    virtual void rect (float x, float y, float w, float h, float r, Col c) = 0;
    virtual void frame (float x, float y, float w, float h, float r, float lw, Col c) = 0;
    virtual void poly (const float* xy, int n, bool fill, float lw, Col c0, Col c1, float x0, float y0, float x1, float y1) = 0;   // a gradient from c0 to c1
    virtual void arc (float x, float y, float r, float a0, float a1, float lw, Col c) = 0;     // from the top, clockwise
    virtual void dot (float x, float y, float r, Col c) = 0;
    virtual void text (const char* s, float x, float y, float w, int align, float size, int bold, Col c) = 0;      // y is the middle. align -1, 0, 1
    virtual void clip (float x, float y, float w, float h) = 0;
    virtual void unclip() = 0;
    void line (float x0, float y0, float x1, float y1, float lw, Col c) { const float p[4] = { x0, y0, x1, y1 }; poly (p, 2, false, lw, c, c, 0, 0, 1, 0); }
};
struct Host
{
    virtual void changed() = 0; virtual void play (int part) = 0; virtual void stop() = 0;          // part: 0 all of it, 1 what rises, 2 what lands
    virtual void dragOut (int part) = 0;                     // the mouse is moving with one of the handles held
    virtual void keep (int part) = 0;                        // one of the handles was clicked
    virtual void pickSample (int layer) = 0; virtual const char* sampleName (int layer) = 0;
    virtual int mine() = 0; virtual const char* mineName (int i) = 0; virtual void loadMine (int i) = 0; virtual void forgetMine (int i) = 0; virtual bool fav (int) { return false; } virtual void setFav (int, bool) {} virtual void save() = 0; virtual unsigned random() = 0; virtual const char* dragHint() = 0;
};
constexpr Col Ink = 0xf3f1ffff, Muted = 0x9a96b8ff, Panel = 0x1b1a2cff, Panel2 = 0x28263eff, Line = 0x39365200 | 0xff, Dark = 0x0c0b16ff, Hot = 0xff6a5cff, Ice = 0x6fe3ffff; static const Col kLay[Layers] = { 0x6fb7ffff, 0xa98bffff, 0xff7fc4ff, 0xffb36bff, 0xff5f56ff, 0xffd166ff, 0xff8a3dff };
static const char* const kKey[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; static const int kBeats[] = { 1, 2, 4, 8, 12, 16, 24, 32, 48, 64 };

class Ui
{
public:
    static constexpr float W = 1160, H = 744; Host& h; State s; Info info; float at = -1; int current = 0, mineAt = -1; bool playing = false, busy = false, tiles = true; float bpm = 120, t = 0, level = 0; char title[48] = {};
    explicit Ui (Host& x) : h (x) { use (0); } bool hit (float x, float y) const { return find (x, y) >= 0; } bool soft (float, float) const { return false; } bool wantsKeys() const { return sheet && list_.searching; } bool sheet = false; menu::Menu<Ui> list_ { *this };
    void use (int i) { const int root = s.root; const bool mj = s.major; s = preset (i).s; if (kept) { s.root = root; s.major = mj; } kept = true; current = clampi (i, 0, NumPresets - 1); mineAt = -1; name (preset (current).name); }
    void name (const char* n) { int i = 0; for (; n[i] && i < 47; ++i) title[i] = n[i]; for (; i < 48; ++i) title[i] = 0; }
    void hover (float x, float y) { mx = x; my = y; } // 6 is Command+F, 1 and 2 are up and down, 27 closes; the rest is typing, once the search box has been clicked
    void key (int k) { if (k == 6) { if (! sheet) { sheet = true; list_.open(); list_.group = -1; } list_.key (6); } else if (k == 1 || k == 2) step (k == 1 ? -1 : 1); else if (k == 27 && ! list_.searching) sheet = false; else if (sheet) list_.key (k); } void wheel (float, float, float d) { if (sheet) list_.wheel (d * 40); }
    void step (int d) { const int n = mCount(); mLoad (sheet ? list_.step (d) : (mCurrent() + d + n) % n); }
    // ---- what the sound list asks for
    int mCount() const { return NumPresets + h.mine(); } bool mMine (int i) const { return i >= NumPresets; } const char* mName (int i) const { return mMine (i) ? h.mineName (i - NumPresets) : preset (i).name; } const char* mHint (int i) const { return mMine (i) ? "Saved by you" : preset (i).hint; } int mGroup (int i) const { return mMine (i) ? NumGroups : preset (i).group; } int mGroups() const { return NumGroups; } const char* mGroupName (int g) const { return g < NumGroups ? kGroup[g] : "Mine"; }
    bool mFav (int i) const { return h.fav (i); } void mSetFav (int i, bool o) { h.setFav (i, o); } int mCurrent() const { return mineAt >= 0 ? NumPresets + mineAt : current; } void mForget (int i) { h.forgetMine (i - NumPresets); } void mLoad (int i) { if (mMine (i)) { h.loadMine (i - NumPresets); mineAt = i - NumPresets; name (h.mineName (mineAt)); } else use (i); h.changed(); h.play (0); }
    int mTags() const { return 7; } const char* mTagName (int k) const { static const char* const n[7] = { "Short", "Long", "Tonal", "Noisy", "Drums", "Chopped", "Huge" }; return n[k]; }
    bool mTagged (int i, int k) const
    {
        if (mMine (i)) return false; const State& q = preset (i).s; const auto uses = [&] (unsigned r, unsigned l) { for (int a = 0; a < Layers; ++a) if (q.l[a].on && (((a < Rises ? r : l) >> q.l[a].type) & 1)) return true; return false; };
        switch (k) { case 0: return q.beats <= 8; case 1: return q.beats >= 32 || q.tail >= 5; case 2: return uses (0x1246, 0x60); case 3: return uses (0x401, 0x8); case 4: return uses (0x10, 0); case 5: return q.m[4] > 0.25f; default: return q.m[7] > 0.7f || q.m[6] > 0.65f; }
    }
    void mArt (int i, float x, float y, float w, float hh, Col c, bool big)
    {
        if (mMine (i)) { gg->dot (x + w / 2, y + hh / 2, big ? 12 : 4, c); return; } const State& q = preset (i).s; const int n = big ? 60 : 20; float v[2 * 64]; const float rise = (float) q.beats * 0.5f, land = hasHit (q.mode) ? q.tail : 0, pk = q.mode == RiseOnly ? 1 : q.mode == HitOnly || q.mode == Fall || q.mode == HitFall ? 0.04f : q.mode == Whoosh ? 0.55f : clampf (rise / (rise + land), 0.35f, 0.85f);
        for (int k = 0; k < n; ++k) { const float u = (float) k / (float) (n - 1); const float e = u < pk ? powf_ (u / pk, 1.8f) * (q.mode == RiseHit ? 0.72f : 1) : q.mode == Whoosh ? powf_ (1 - (u - pk) / (1 - pk), 1.5f) : expf_ (-(u - pk) / (1 - pk + 0.001f) * 3.4f); v[2 * k] = x + u * w; v[2 * k + 1] = y + hh - clampf (e, 0, 1) * hh; } v[2 * n] = x + w; v[2 * n + 1] = y + hh; v[2 * n + 2] = x; v[2 * n + 3] = y + hh; gg->poly (v, n + 2, true, 0, withA (c, big ? 130 : 200), withA (c, 30), 0, y, 0, y + hh); gg->poly (v, n, false, big ? 2.2f : 1.5f, c, c, 0, 0, 1, 0);
    }
    bool mFact (int i, int k, const char*& title_, char* o) const
    {
        if (mMine (i)) return false; const State& q = preset (i).s; const auto parts = [&] (int a, int b) { int n = 0; for (; a < b; ++a) if (q.l[a].on) { if (n++) menu::add (", ", o); menu::add ((a < Rises ? kRise : kHit)[q.l[a].type].name, o); } };
        switch (k)
        {
            case 0: title_ = "Shape"; menu::add (kMode[q.mode], o); if (q.mode != HitOnly) { char b[12]; num (b, q.beats % 4 ? q.beats : q.beats / 4); menu::add (", ", o); menu::add (b, o); menu::add (q.beats % 4 ? " beats" : q.beats == 4 ? " bar" : " bars", o); } return true;
            case 1: title_ = "Rising"; if (hasRise (q.mode)) parts (0, Rises); return true; case 2: title_ = "Landing"; if (hasHit (q.mode)) parts (Rises, Layers); return true;
            case 3: { title_ = "Character"; int n = 0; for (int t2 = 0; t2 < mTags(); ++t2) if (mTagged (i, t2)) { if (n++) menu::add (", ", o); menu::add (mTagName (t2), o); } return true; } default: return false;
        }
    }
    Canvas* gg = nullptr;
    void mark() { if (undoN == 16) { for (int i = 1; i < 16; ++i) past[i - 1] = past[i]; --undoN; } past[undoN++] = s; } void undo() { if (undoN) { s = past[--undoN]; h.changed(); } }
    void down (float x, float y, int mods, int clicks)
    {
        mx = x; my = y; px = x; py = y; moved = false; act = {}; const int i = find (x, y); if (i < 0) { sheet = false; return; } if (sheet && zones[i].k == ZNone) { act = zones[i]; return; } act = zones[i]; const int a = act.a, b = act.b; (void) mods;
        switch (act.k)
        {
            case ZSheet: sheet = ! sheet; if (sheet) list_.open(); act = {}; break; case ZStep: step (a); break;
            case ZDice: mark(); dice(); h.changed(); h.play (0); break; case ZSeed: mark(); s.seed = h.random() | 1; h.changed(); h.play (0); break; case ZSave: h.save(); break; case ZUndo: undo(); break;
            case ZMode: mark(); s.mode = a; h.changed(); h.play (0); break; case ZRoot: mark(); acc = (float) s.root; if (b) { s.root = clampi (s.root + b, 33, 56); h.changed(); } break; case ZScale: mark(); s.major = ! s.major; h.changed(); break;
            case ZPic: break; case ZPeak: mark(); acc = (float) s.beats; break; case ZTail: mark(); acc = s.tail; break; case ZGap: mark(); acc = s.gap; if (clicks > 1) { s.gap = 0; h.changed(); act = {}; } break; case ZBeats: mark(); stepBeats (a); h.changed(); break;
            case ZMacro: mark(); acc = s.m[a]; if (clicks > 1) { s.m[a] = a == 4 || a == 5 ? 0 : 0.5f; h.changed(); act = {}; } break; case ZType: mark(); { auto& l = s.l[a]; const int n = a < Rises ? NumRise : NumHit; l.type = (l.type + b + n) % n; l.on = true; if ((a < Rises && l.type == OwnRise) || (a >= Rises && l.type == OwnHit)) if (! h.sampleName (a)[0]) h.pickSample (a); } h.changed(); h.play (a < Rises ? 1 : 2); break;
            case ZOn: mark(); s.l[a].on = ! s.l[a].on; h.changed(); break; case ZKnob: mark(); acc = *knob (a, b); if (clicks > 1) { *knob (a, b) = b == 0 ? 0.7f : b == 3 || b == 5 ? 0 : 0.5f; h.changed(); act = {}; } break; case ZOct: mark(); s.l[a].oct = s.l[a].oct >= 2 ? -2 : s.l[a].oct + 1; h.changed(); h.play (a < Rises ? 1 : 2); break; case ZSolo: solo = solo == a ? -1 : a; h.changed(); break; case ZSample: h.pickSample (a); break;
            case ZPlay: if (playing) h.stop(); else h.play (0); break; default: break;
        }
    }
    void move (float x, float y, int mods)
    {
        if (sheet && act.k == ZNone) { if (absf (y - py) > 4) moved = true; if (moved) { list_.scroll -= y - my; } mx = x; my = y; return; } mx = x; my = y; if (! act.k) return; if (absf (x - px) + absf (y - py) > 4) moved = true; if (! moved) return; const float fine = mods & 1 ? 0.25f : 1, d = (py - y + (x - px) * 0.5f) / 170 * fine; const int a = act.a;
        switch (act.k)
        {
            case ZDrag: { const int p = act.a; act = {}; h.dragOut (p); break; } case ZMacro: s.m[a] = clampf (acc + d, 0, 1); h.changed(); break; case ZKnob: { float v = clampf (acc + d * (act.b == 5 ? 2 : 1), act.b == 5 ? -1 : 0, act.b == 3 ? 0.9f : 1); if (act.b == 5 && absf (v) < 0.06f) v = 0; *knob (a, act.b) = v; h.changed(); break; } case ZRoot: if (! act.b) { s.root = clampi ((int) (acc + (py - y) / 12), 33, 56); h.changed(); } break;
            case ZPeak: { const float b = acc * powf_ (2, (x - px) / 130); int best = 0; for (int i = 0; i < 10; ++i) if (absf ((float) kBeats[i] - b) < absf ((float) kBeats[best] - b)) best = i; if (kBeats[best] != s.beats) { s.beats = kBeats[best]; h.changed(); } break; } case ZTail: s.tail = clampf (acc * powf_ (2, (x - px) / 120), 0.3f, 12); h.changed(); break; case ZGap: { float g = clampf (acc + (px - x) / 60, 0, 4); g = (float) (int) (g * 4 + 0.5f) / 4; if (g > (float) s.beats * 0.5f) g = (float) s.beats * 0.5f; if (g != s.gap) { s.gap = g; h.changed(); } break; } default: break;
        }
    }
    void up (float x, float y) { if (sheet && act.k == ZNone) { if (! moved) list_.click (x, y); act = {}; return; } if (act.k == ZPic && ! moved) h.play (0); else if (act.k == ZDrag && ! moved) h.keep (act.a); else if (moved && (act.k == ZPeak || act.k == ZTail || act.k == ZGap)) h.play (0); (void) x; act = {}; }
    int solo = -1;
    void draw (Canvas& g, float dt)
    {
        t += dt; zn = 0; g.rect (0, 0, W, H, 0, 0x12111fff); char b[48];
        // ---- top
        btn (g, "<", 16, 14, 32, 34, ZStep, -1); btn (g, ">", 52, 14, 32, 34, ZStep, 1); { const bool o = over (90, 14, 300, 34); g.rect (90, 14, 300, 34, 10, o ? Panel2 : Panel); add (ZSheet, 0, 0, 90, 14, 300, 34); g.text (title, 106, 31, 250, -1, 17, 1, Ink); g.text ("v", 366, 30, 16, 0, 11, 1, Muted); } btn (g, "Surprise me", 396, 14, 100, 34, ZDice, 0, false, Hot); btn (g, "Save", 500, 14, 54, 34, ZSave, 0); btn (g, "Undo", 558, 14, 54, 34, undoN ? ZUndo : ZNone, 0);
        float x = 628; static const float MW[NumModes] = { 92, 50, 40, 44, 92, 68 }; for (int i = 0; i < NumModes; ++i) { btn (g, kMode[i], x, 14, MW[i], 34, ZMode, i, s.mode == i); x += MW[i] + 4; } { num (b, s.root / 12 - 2); char k[8]; int n = 0; for (const char* q = kKey[s.root % 12]; *q; ++q) k[n++] = *q; for (const char* q = b; *q; ++q) k[n++] = *q; k[n] = 0; const bool o = over (1042, 14, 44, 34); g.rect (1042, 14, 44, 34, 9, o ? Panel2 : Panel); g.text (k, 1042, 31, 44, 0, 13, 1, Ink); add (ZRoot, 0, 0, 1042, 14, 44, 34); btn (g, s.major ? "major" : "minor", 1090, 14, 54, 34, ZScale, 0); }
        picture (g);
        // ---- eight big dials
        for (int i = 0; i < Macros; ++i) { const float cx = 84 + (float) i * 141.7f, cy = 394, r = 34, n = s.m[i]; const bool o = over (cx - 62, cy - 44, 124, 108) || (act.k == ZMacro && act.a == i); const Col c = mixc (0x6fb7ffff, 0xff5f56ff, (float) i / 7); add (ZMacro, i, 0, cx - 62, cy - 44, 124, 108); if (n > 0.02f) for (int q = 3; q > 0; --q) g.arc (cx, cy, r + 1, -2.35f, -2.35f + 4.7f * n, 5 + (float) q * 5, withA (c, (int) (18 * n + (o ? 10 : 0)))); g.arc (cx, cy, r, -2.35f, 2.35f, 6, Line); if (n > 0.004f) g.arc (cx, cy, r, -2.35f, -2.35f + 4.7f * n, 6, c); g.dot (cx, cy, r - 9, o ? 0x343152ff : Panel2); const float a = -2.35f + 4.7f * n; g.line (cx + sn (a) * (r - 20), cy - cs (a) * (r - 20), cx + sn (a) * (r - 11), cy - cs (a) * (r - 11), 3, Ink); num (b, (int) (n * 100 + 0.5f)); if (o) g.text (b, cx - 30, cy + 2, 60, 0, 13, 1, Ink); g.text (kMacro[i], cx - 60, cy + 47, 120, 0, 13.5f, 1, Ink); if (o) tip = kMacroTip[i]; }
        // ---- what it's made of
        for (int i = 0; i < Layers; ++i) card (g, i, 16 + (float) i * 162 + (i >= Rises ? 0.0f : 0), 474);
        // ---- bottom
        g.rect (0, 684, W, 60, 0, Dark); { const bool o = over (16, 694, 112, 40); g.rect (16, 694, 112, 40, 12, playing ? Panel2 : mixc (Hot, 0xffffffff, o ? 0.15f : 0)); g.text (playing ? "Stop" : "Play", 16, 714, 112, 0, 15, 1, playing ? Ink : Dark); add (ZPlay, 0, 0, 16, 694, 112, 40); } btn (g, "Another take", 136, 694, 110, 40, ZSeed, 0); g.text (tip ? tip : h.dragHint(), 262, 714, 360, -1, 12, 0, tip ? Ink : Muted);
        static const char* const D[3] = { "Drag the whole thing", "Drag the rise", "Drag the hit" }; static const float DW[3] = { 196, 140, 132 }; x = W - 16; if (tiles) for (int i : A3<const int> { 2, 1, 0 }) { if ((i == 1 && ! (hasRise (s.mode) && hasHit (s.mode))) || (i == 2 && ! (hasRise (s.mode) && hasHit (s.mode)))) continue; x -= DW[i]; const bool o = over (x, 694, DW[i], 40); g.rect (x, 694, DW[i], 40, 12, i == 0 ? (o ? 0x8fd0ffff : 0x6fb7ffff) : o ? 0x4a466cff : Panel2); for (int q = 0; q < 6; ++q) g.dot (x + 14 + (float) (q % 2) * 5, 707 + (float) (q / 2) * 6, 1.5f, i == 0 ? Dark : Muted); g.text (D[i], x + 22, 714, DW[i] - 26, 0, 13, 1, i == 0 ? Dark : Ink); add (ZDrag, i, 0, x, 694, DW[i], 40); x -= 8; }
        tip = nullptr; if (sheet) list (g);
    }
private:
    template <class T> using A3 = T[]; enum Z { ZNone = 1, ZSheet, ZStep, ZPreset, ZDice, ZSeed, ZSave, ZUndo, ZMode, ZRoot, ZScale, ZPic, ZPeak, ZTail, ZGap, ZBeats, ZMacro, ZType, ZOn, ZKnob, ZOct, ZSolo, ZSample, ZPlay, ZDrag };
    struct Zone { int k = 0, a = 0, b = 0; float x = 0, y = 0, w = 0, h = 0; } zones[300], act; int zn = 0; float mx = -1, my = -1, px = 0, py = 0, acc = 0; bool moved = false, kept = false; const char* tip = nullptr; State past[16]; int undoN = 0;
    void add (int k, int a, int b, float x, float y, float w, float hh) { if (zn < 300) zones[zn++] = { k, a, b, x, y, w, hh }; } int find (float x, float y) const { for (int i = zn - 1; i >= 0; --i) { const auto& z = zones[i]; if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) return i; } return -1; } bool over (float x, float y, float w, float hh) const { return mx >= x && my >= y && mx < x + w && my < y + hh && ! (sheet && my > 54); }
    static float sn (float a) { float p = a / kTau - 0.25f; while (p < 0) p += 1; while (p >= 1) p -= 1; return sine (p); } static float cs (float a) { float p = a / kTau; while (p < 0) p += 1; while (p >= 1) p -= 1; return sine (p); }
    static void num (char* b, int n) { int i = 0; if (n < 0) { b[i++] = '-'; n = -n; } char q[8]; int k = 0; do { q[k++] = (char) ('0' + n % 10); n /= 10; } while (n); while (k) b[i++] = q[--k]; b[i] = 0; } static void cat (char* b, const char* a) { int i = 0; while (b[i]) ++i; while (*a && i < 46) b[i++] = *a++; b[i] = 0; } static void tenth (char* b, float v) { num (b, (int) v); cat (b, "."); char q[4]; num (q, (int) (v * 10) % 10); cat (b, q); }
    void stepBeats (int d) { int k = 0; for (int i = 0; i < 10; ++i) if (kBeats[i] <= s.beats) k = i; s.beats = kBeats[clampi (k + d, 0, 9)]; }
    float* knob (int l, int k) { auto& q = s.l[l]; float* f[6] = { &q.level, &q.a, &q.b, &q.start, &q.curve, &q.pan }; return f[k]; }
    void btn (Canvas& g, const char* n, float x, float y, float w, float hh, int k, int a, bool on = false, Col c = 0) { const bool live = k != ZNone, o = live && over (x, y, w, hh); g.rect (x, y, w, hh, 9, on ? Ink : o ? 0x3a3758ff : Panel); g.text (n, x, y + hh / 2, w, 0, 12, on || c, on ? Dark : c ? c : live ? Ink : withA (Ink, 80)); add (k, a, 0, x, y, w, hh); }
    // a new one, from parts that go together
    void dice()
    {
        Rng r; r.s = h.random() | 1; const auto pickR = [&] { return (int) (r.bits() % OwnRise); }; const auto pickH = [&] { return (int) (r.bits() % OwnHit); }; const State was = s; s = State(); s.root = was.root; s.major = was.major; s.mode = was.mode; s.beats = was.beats; s.seed = r.bits() | 1; const int nr = 2 + (int) (r.bits() % 2), nh = 2 + (int) (r.bits() % 2); int used = 0; for (int i = 0; i < Rises; ++i) { auto& q = s.l[i]; do q.type = pickR(); while (used >> q.type & 1); used |= 1 << q.type; q.on = i < nr; q.level = i == 0 ? 0.8f : 0.35f + 0.35f * r.f(); q.a = 0.25f + 0.6f * r.f(); q.b = 0.15f + 0.6f * r.f(); q.start = i && r.f() < 0.5f ? 0.5f * r.f() : 0; q.curve = 0.3f + 0.4f * r.f(); q.pan = i ? 0.5f * r.n() : 0; } used = 0;
        static const int weight[4] = { Boom, Slam, SubDrop, Thunder }; for (int i = 0; i < Hits; ++i) { auto& q = s.l[Rises + i]; if (i == 0) q.type = weight[r.bits() % 4]; else do q.type = pickH(); while (used >> q.type & 1); used |= 1 << q.type; q.on = i < nh; q.level = i == 0 ? 0.9f : 0.4f + 0.3f * r.f(); q.a = 0.3f + 0.6f * r.f(); q.b = 0.2f + 0.6f * r.f(); } s.m[0] = 0.3f + 0.6f * r.f(); s.m[1] = 0.6f * r.f(); s.m[2] = 0.3f + 0.5f * r.f(); s.m[3] = 0.4f + 0.4f * r.f(); s.m[4] = r.f() < 0.3f ? 0.4f + 0.5f * r.f() : 0; s.m[5] = r.f() < 0.35f ? 0.7f * r.f() : 0; s.m[6] = 0.2f + 0.6f * r.f(); s.m[7] = 0.4f + 0.5f * r.f(); s.tail = 1.5f + 4 * r.f(); s.gap = r.f() < 0.35f ? 0.25f * (float) (1 + r.bits() % 4) : 0; static const char* const A[12] = { "Loose", "Burning", "Hollow", "Electric", "Silent", "Crooked", "Golden", "Broken", "Heavy", "Distant", "Nervous", "Velvet" }; static const char* const B[12] = { "Ladder", "Engine", "Horizon", "Alarm", "Kite", "Elevator", "Comet", "Siren", "Balloon", "Staircase", "Rocket", "Weather" }; char n[48]; n[0] = 0; cat (n, A[r.bits() % 12]); cat (n, " "); cat (n, B[r.bits() % 12]); name (n); mineAt = -2;
    }
    // ---- the picture: every layer is a hill, as high as it's loud and as pale as it's bright, all climbing to one point
    void picture (Canvas& g)
    {
        const float X = 16, Y = 60, w = W - 32, hh = 264, base = Y + hh - 34; g.rect (X, Y, w, hh, 16, 0x0d0c19ff); g.clip (X, Y, w, hh); const float total = info.n > 0 ? (float) info.n : 1, pk = (float) info.peak / total; { const float v[8] = { X, Y, X + w, Y, X + w, Y + hh, X, Y + hh }; g.poly (v, 4, true, 0, 0x1a1440ff, 0x0b0a16ff, X + w * pk, Y, X, Y + hh); }
        const float gx = X + 20, gw = w - 40; const float rs = (float) s.beats * 60 / bpm, secs = info.n > 0 && rs > 0 ? rs / (float) (info.peak > 0 ? info.peak : 1) * total : 1; (void) secs; const bool up_ = s.mode == RiseHit || s.mode == RiseOnly || s.mode == Whoosh;
        // the glow where it lands
        if (hasHit (s.mode)) for (int q = 7; q > 0; --q) g.dot (gx + gw * pk, base - 60, (float) q * 26 * (0.6f + s.m[7]), withA (Hot, 7)); if (up_) { const int n = s.beats; const float bw = gw * pk / (float) n; for (int i = 0; i <= n; ++i) { if (bw < 7 && i % 4) continue; g.rect (gx + bw * (float) i, base, 1, i % 4 ? 5 : 11, 0, i % 4 ? 0x4a466cff : Muted); } }
        float v[(Cols + 2) * 2]; for (int k = 0; k < Layers; ++k)
        {
            if (! s.l[k].on || (solo >= 0 && solo != k)) continue; const bool o = hot == k; float top = 0, bright = 0, mass = 0; for (int i = 0; i < Cols; ++i) { const float a = info.shape[k][i], sm = (a * 2 + info.shape[k][i ? i - 1 : 0] + info.shape[k][i < Cols - 1 ? i + 1 : i]) / 4, e = powf_ (1 - expf_ (-sm * 2.4f), 0.72f) * (base - Y - 26) * (k < Rises ? 1 : 0.92f); v[2 * i] = gx + gw * ((float) i + 0.5f) / Cols; v[2 * i + 1] = base - e; top = maxf (top, e); bright += info.tone[k][i] * a; mass += a; } v[2 * Cols] = gx + gw; v[2 * Cols + 1] = base; v[2 * Cols + 2] = gx; v[2 * Cols + 3] = base; if (top < 1) continue; const Col c = mixc (kLay[k], 0xffffffff, mass > 0 ? bright / mass * 0.25f : 0); g.poly (v, Cols + 2, true, 0, withA (c, o ? 190 : 120), withA (c, 14), 0, base - top, 0, base); int a = 0, z = Cols; while (a < Cols && v[2 * a + 1] > base - 1.5f) ++a; while (z > a && v[2 * z - 1] > base - 1.5f) --z; if (z - a > 2) g.poly (v + 2 * a, z - a, false, o ? 3 : 1.8f, c, c, 0, 0, 1, 0);
        } hot = -1;
        g.rect (gx, base, gw, 1, 0, 0x5a5680ff); char b[48]; add (ZPic, 0, 0, X, Y, w, hh);
        if (up_) { const float hx = gx + gw * pk; if (s.gap > 0) { const float q = gw * pk * s.gap / (float) s.beats; g.rect (hx - q, Y + 30, q, base - Y - 30, 0, 0x0d0c19b0); if (q > 50) g.text ("silence", hx - q - 30, Y + 44, q + 60, 0, 10.5f, 0, Muted); } const bool o = over (hx - 9, Y, 18, hh - 30) || act.k == ZPeak; g.rect (hx - 0.8f, Y + 24, 1.6f, base - Y - 24, 0, o ? Ink : withA (Ink, 130)); g.dot (hx, Y + 24, o ? 7.0f : 5.0f, Ink); add (ZPeak, 0, 0, hx - 9, Y, 18, hh - 30); const float gq = gw * pk * s.gap / (float) s.beats; if (s.mode != Whoosh) { const bool og = over (hx - gq - 24, base - 40, 15, 40); g.rect (hx - gq - 19, base - 32, 4, 26, 2, og || act.k == ZGap ? Ink : withA (Ink, 90)); add (ZGap, 0, 0, hx - gq - 26, base - 42, 17, 42); if (og) tip = "Drag left for a moment of silence before the hit"; } if (o) tip = "Drag to change how long it rises"; }
        // how long, in words
        { const float y = Y + hh - 15; num (b, s.beats % 4 ? s.beats : s.beats / 4); cat (b, s.beats % 4 ? (s.beats == 1 ? " beat" : " beats") : s.beats == 4 ? " bar" : " bars"); if (s.mode != HitOnly) { btn (g, "-", gx, y - 11, 24, 22, ZBeats, -1); g.text (b, gx + 24, y, 76, 0, 12.5f, 1, Ink); btn (g, "+", gx + 100, y - 11, 24, 22, ZBeats, 1); } tenth (b, s.tail); cat (b, " s tail"); const float tx = gx + gw - 96; if (s.mode != Fall && s.mode != Whoosh) { const bool o = over (tx, y - 11, 96, 22) || act.k == ZTail; g.rect (tx, y - 11, 96, 22, 9, o ? 0x3a3758ff : Panel); g.text (b, tx, y, 96, 0, 12, 1, Ink); add (ZTail, 0, 0, tx, y - 11, 96, 22); if (o) tip = "Drag sideways for how long it rings"; } num (b, (int) (bpm + 0.5f)); cat (b, " BPM"); g.text (b, gx + 136, y, 80, -1, 11.5f, 0, Muted); if (busy) g.text ("working it out", gx + 210, y, 120, -1, 11.5f, 0, Muted); }
        if (at >= 0 && at <= 1) { const float x = gx + gw * at; for (int q = 0; q < 5; ++q) g.rect (x - (float) q * 7, Y, 7, base - Y, 0, withA (Ink, 20 - q * 4)); g.rect (x, Y, 1.8f, base - Y, 0, Ink); } g.unclip(); g.frame (X + 0.5f, Y + 0.5f, w - 1, hh - 1, 16, 1, 0x2c2946ff);
    }
    void card (Canvas& g, int i, float x, float y)
    {
        const auto& q = s.l[i]; const bool r = i < Rises, used = r ? hasRise (s.mode) : hasHit (s.mode), on = q.on && used; const float w = 156, hh = 200; const Col c = kLay[i]; const Kind& k = (r ? kRise : kHit)[q.type]; const bool o = over (x, y, w, hh); if (o && q.on) hot = i; g.rect (x, y, w, hh, 13, o ? 0x211f36ff : Panel); g.rect (x + 12, y + 2, w - 24, 2.5f, 1, on ? c : withA (c, 60)); const int al = on ? 255 : 110;
        g.text (r ? "RISE" : "HIT", x + 12, y + 17, 50, -1, 9, 1, withA (c, al)); { const float bx = x + w - 34; g.rect (bx, y + 10, 24, 14, 7, q.on ? c : Line); g.dot (bx + (q.on ? 17.0f : 7.0f), y + 17, 5, q.on ? Dark : Muted); add (ZOn, i, 0, bx - 4, y + 5, 32, 24); const bool so = solo == i; g.rect (bx - 22, y + 9, 16, 16, 5, so ? 0xffd166ff : Panel2); g.text ("S", bx - 22, y + 17, 16, 0, 9, 1, so ? Dark : Muted); add (ZSolo, i, 0, bx - 24, y + 7, 20, 20); }
        mini (g, "<", x + 8, y + 32, ZType, i, -1); mini (g, ">", x + w - 28, y + 32, ZType, i, 1); g.text (k.name, x + 30, y + 43, w - 60, 0, 13, 1, withA (Ink, al)); const bool own = (r && q.type == OwnRise) || (! r && q.type == OwnHit); if (own) { const char* n = h.sampleName (i); const bool os = over (x + 10, y + 56, w - 20, 20); g.rect (x + 10, y + 56, w - 20, 20, 6, os ? 0x4a466cff : Panel2); g.text (n[0] ? n : "Choose or drop a file", x + 14, y + 66, w - 28, 0, 10, 0, n[0] ? Ink : c); add (ZSample, i, 0, x + 10, y + 56, w - 20, 20); } else g.text (k.about, x + 8, y + 65, w - 16, 0, 10, 0, withA (Muted, al));
        const char* const N[6] = { "Level", k.a, k.b, "Starts", "Curve", "Pan" }; const int show[6] = { 0, 1, 2, r ? 3 : 5, 4, 5 }; const int count = r ? 6 : 4; for (int j = 0; j < count; ++j) { const int z = show[j]; const float cx = x + (r ? 28 + (float) (j % 3) * 50 : 45 + (float) (j % 2) * 66), cy = y + 98 + (float) (r ? j / 3 : j / 2) * 52; const float v = *knob (i, z), n = z == 5 ? (v + 1) / 2 : z == 3 ? v / 0.9f : v, rr = 13; const bool ok = over (cx - 24, cy - 17, 48, 46) || (act.k == ZKnob && act.a == i && act.b == z); add (ZKnob, i, z, cx - 24, cy - 17, 48, 46); g.arc (cx, cy, rr, -2.35f, 2.35f, 3, Line); const float a = -2.35f + 4.7f * n; if (z == 5) { if (absf (v) > 0.01f) g.arc (cx, cy, rr, minf (0, a), maxf (0, a), 3, withA (c, al)); } else if (n > 0.01f) g.arc (cx, cy, rr, -2.35f, a, 3, withA (c, al)); g.line (cx + sn (a) * 4, cy - cs (a) * 4, cx + sn (a) * 9, cy - cs (a) * 9, 2, withA (Ink, al)); char b[8]; num (b, z == 5 ? (int) (v * 100) : (int) (n * 100 + 0.5f)); g.text (ok ? b : N[z == 5 ? 5 : z == 4 ? 4 : z], cx - 26, cy + 23, 52, 0, 10, ok, ok ? Ink : withA (Muted, al)); if (ok && z == 3) tip = "How late this one comes in"; else if (ok && z == 4) tip = "Left: fills in early. Right: holds back, then rushes"; }
        if (! r) { char b[20]; b[0] = 0; cat (b, "Octave "); char n[6]; num (n, q.oct); cat (b, n); const bool oo = over (x + 40, y + 178, w - 80, 17); g.text (b, x + 30, y + 186, w - 60, 0, 10.5f, 0, oo ? Ink : Muted); add (ZOct, i, 0, x + 40, y + 177, w - 80, 19); } else { char b[20]; b[0] = 0; cat (b, "Octave "); char n[6]; num (n, q.oct); cat (b, n); const bool oo = over (x + 40, y + 182, w - 80, 15); g.text (b, x + 30, y + 189, w - 60, 0, 10, 0, oo ? Ink : Muted); add (ZOct, i, 0, x + 40, y + 182, w - 80, 16); }
    }
    void mini (Canvas& g, const char* n, float x, float y, int k, int a, int b) { const bool o = over (x, y, 20, 22); g.rect (x, y, 20, 22, 6, o ? 0x4a466cff : Panel2); g.text (n, x, y + 11, 20, 0, 11, 1, Ink); add (k, a, b, x, y, 20, 22); }
    void list (Canvas& g)
    {
        gg = &g; static const menu::Look lk { 0x17162aff, 0x211f38ff, 0x39365200 | 0xff, Ink, Muted, Hot, Dark, Panel2 }; g.rect (0, 54, W, H - 54, 0, 0x12111fff); add (ZNone, 0, 0, 0, 56, W, H - 56); list_.draw (g, lk, 16, 58, W - 32, H - 72, mx, my, t);
    }
    int hot = -1;
};
} // namespace up
