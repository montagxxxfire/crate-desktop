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
    virtual void changed() = 0; virtual void play (int part) = 0; virtual void stop() = 0;          // part: 0 all of it, 1 the lift, 2 the impact
    virtual void dragOut (int part) = 0;                     // the mouse is moving with one of the handles held
    virtual void keep (int part) = 0;                        // one of the handles was clicked
    virtual void pickSample (int layer) = 0; virtual const char* sampleName (int layer) = 0;
    virtual int mine() = 0; virtual const char* mineName (int i) = 0; virtual void loadMine (int i) = 0; virtual void forgetMine (int i) = 0; virtual bool fav (int) { return false; } virtual void setFav (int, bool) {} virtual void save() = 0; virtual unsigned random() = 0; virtual bool live() { return true; }
    // the sounds Crate knows about, to build your own from
    virtual int bank() { return 0; } virtual const char* bankName (int) { return ""; } virtual int bankGroup (int) { return 0; } virtual int bankGroups() { return 0; } virtual const char* bankGroupName (int) { return ""; } virtual const char* bankAbout (int) { return ""; } virtual void bankHear (int) {} virtual void bankUse (int /*layer*/, int) {} virtual const char* bankEmpty() { return "Open the Crate app once and your sounds show up here."; } virtual const char* fileLabel() { return "A file"; }
    virtual const char* dragHint() = 0;
};
constexpr Col Ink = 0xf3f1ffff, Muted = 0x9a96b8ff, Panel = 0x1b1a2cff, Panel2 = 0x28263eff, Line = 0x39365200 | 0xff, Dark = 0x0c0b16ff, Hot = 0xff6a5cff, Ice = 0x6fe3ffff; static const Col kLay[Layers] = { 0x6fb7ffff, 0xa98bffff, 0xff7fc4ff, 0xffb36bff, 0xff5f56ff, 0xffd166ff, 0xff8a3dff };
static const char* const kKey[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; static const int kBeats[] = { 1, 2, 4, 8, 12, 16, 24, 32, 48, 64 };

// ---- your Crate sounds: what you've got down the left, every sound in columns, and what to do with it on the right. Laid out like the preset menu
struct BankView
{
    static constexpr int Most = 12000; bool searching = false; int group = -1, typedN = 0, n = 0, pick = -1, overAt = -1, seen = -1; char typed[32] = {}; float scroll = 0, full = 0; int idx[Most], counts[33] = {}; bool stale = true; struct Z { int k, id; float x, y, w, h; }; Z z[420]; int nz = 0; static constexpr float X = 16, Y = 58, W = 1128, H = 618, Lw = 184, Rw = 232, Top = 54; enum { Search = 1, Group, Item, Use, Lift, Land, Close };
    template <class U> void open (U& u) { searching = false; typedN = 0; typed[0] = 0; scroll = 0; pick = -1; stale = true; if (group >= u.h.bankGroups()) group = -1; }
    static char low (char c) { return c >= 'A' && c <= 'Z' ? (char) (c + 32) : c; } bool has (const char* t) const { for (; t && *t; ++t) { int k = 0; while (typed[k] && low (t[k]) == low (typed[k])) ++k; if (! typed[k]) return true; } return false; }
    template <class U> void sift (U& u) { stale = false; n = 0; seen = u.h.bank(); for (auto& c : counts) c = 0; for (int i = 0; i < seen && i < Most; ++i) { const int g = clampi (u.h.bankGroup (i), 0, 31); ++counts[g]; if (typedN ? has (u.h.bankName (i)) || has (u.h.bankAbout (i)) : group < 0 || group == g) idx[n++] = i; } if (scroll < 0) scroll = 0; }
    template <class U> void key (int c, U& u) { if (c == 6) { searching = true; return; } if (c == 1 || c == 2) { int at = -1; for (int i = 0; i < n; ++i) if (idx[i] == pick) at = i; if (n) { at = clampi (at + (c == 1 ? -1 : 1), 0, n - 1); pick = idx[at]; u.h.bankHear (pick); const float row = 38.0f * (float) (at / 3); if (row < scroll) scroll = row; if (row > scroll + H - Top - 50) scroll = row - (H - Top - 50); } return; } if (c == 27) { if (searching || typedN) { searching = false; typedN = 0; typed[0] = 0; stale = true; } else u.bankOpen = false; return; } if (! searching) return; if (c == 13) { searching = false; return; } if (c == 8) { if (typedN > 0) typed[--typedN] = 0; } else if (c >= 32 && c < 127 && typedN < 30) { typed[typedN++] = (char) c; typed[typedN] = 0; } scroll = 0; stale = true; }
    const Z* find (float x, float y) const { for (int i = nz; --i >= 0;) if (x >= z[i].x && x < z[i].x + z[i].w && y >= z[i].y && y < z[i].y + z[i].h) return &z[i]; return nullptr; }
    template <class U> void down (float x, float y, int clicks, U& u) { const Z* q = find (x, y); if (q && q->k == Item && clicks > 1) { u.bankTake (u.sel, q->id); } }
    template <class U> void click (float x, float y, U& u)
    {
        const Z* q = find (x, y); if (! q) { searching = false; return; } const int id = q->id; switch (q->k) { case Search: searching = true; break; case Group: group = id; typedN = 0; typed[0] = 0; searching = false; scroll = 0; stale = true; break; case Item: searching = false; pick = id; u.h.bankHear (id); break; case Use: if (pick >= 0) { u.bankTake (u.sel, pick); u.bankOpen = false; } break; case Close: u.bankOpen = false; break;
            case Lift: case Land: if (pick >= 0) { u.mark(); const int l = u.addLayer (q->k == Lift); if (l >= 0) { u.bankTake (l, pick); u.bankOpen = false; } } break; default: break; }
    }
    template <class U> void draw (Canvas& g, U& u)
    {
        if (stale || seen != u.h.bank()) sift (u); nz = 0; const float mx = u.mouseX(), my = u.mouseY(); const auto zone = [&] (int k, int id, float a, float b, float w, float h) { if (nz < 420) z[nz++] = { k, id, a, b, w, h }; return mx >= a && mx < a + w && my >= b && my < b + h; }; g.rect (X, Y, W, H, 12, 0x17162aff); g.rect (X, Y, W, Top, 12, 0x211f38ff); g.rect (X, Y + Top - 14, W, 14, 0, 0x211f38ff); const Col c = kLay[u.sel];
        { const float a = X + 10, b = Y + 10, w = 260; const bool o = zone (Search, 0, a, b, w, 34); g.rect (a, b, w, 34, 6, 0x17162aff); if (searching || o) g.frame (a, b, w, 34, 6, searching ? 2.0f : 1.0f, searching ? Hot : Line); char t[40]; int k = 0; for (; typed[k]; ++k) t[k] = typed[k]; if (searching && ((int) (u.t * 2) & 1)) t[k++] = '|'; t[k] = 0; g.text (typedN || searching ? t : "Search your Crate sounds", a + 12, b + 17, w - 20, -1, 14, 0, typedN || searching ? Ink : Muted); }
        g.text ("Click to hear one. Double-click to use it", X + 288, Y + 27, 400, -1, 13, 0, Muted); { const bool o = zone (Close, 0, X + W - 86, Y + 11, 76, 32); g.rect (X + W - 86, Y + 11, 76, 32, 8, o ? 0x4a466cff : Panel2); g.text ("Done", X + W - 86, Y + 27, 76, 0, 13, 1, Ink); }
        const int G = u.h.bankGroups(); int at = -1; for (int i = -1; i < G; ++i) { if (i >= 0 && ! counts[i]) continue; const float b = Y + Top + 8 + 34 * (float) ++at; if (b > Y + H - 34) break; const bool on = group == i && ! typedN, o = zone (Group, i, X + 8, b, Lw - 16, 32); if (on || o) g.rect (X + 8, b, Lw - 16, 32, 5, on ? Ink : Panel2); char t[12]; int m = i < 0 ? seen : counts[i]; menu::Menu<U>::num (t, m); g.text (i < 0 ? "All" : u.h.bankGroupName (i), X + 18, b + 16, Lw - 60, -1, 14, on, on ? Dark : Ink); g.text (t, X + 18, b + 16, Lw - 36, 1, 12, 0, on ? Dark : Muted); }
        g.rect (X + Lw, Y + Top, 1, H - Top, 0, Line); g.rect (X + W - Rw, Y + Top, 1, H - Top, 0, Line); const float lx = X + Lw + 8, lw = W - Lw - Rw - 16, cw = lw / 3, ly = Y + Top + 4, lh = H - Top - 8; full = 38.0f * (float) ((n + 2) / 3) + 8; if (scroll > full - lh) scroll = full - lh; if (scroll < 0) scroll = 0; g.clip (X + Lw + 1, ly, W - Lw - Rw - 2, lh); int now = -1;
        for (int k = (int) (scroll / 38) * 3; k < n; ++k) { const int i = idx[k]; const float a = lx + cw * (float) (k % 3), b = ly + 38.0f * (float) (k / 3) - scroll; if (b > ly + lh) break; const float vy = b < ly ? ly : b, vh = (b + 38 > ly + lh ? ly + lh : b + 38) - vy; const bool on = pick == i, o = zone (Item, i, a, vy, cw - 4, vh); if (o) now = i; if (on || o) g.rect (a, b, cw - 4, 36, 5, on ? c : Panel2); g.text (u.h.bankName (i), a + 10, b + 12, cw - 20, -1, 13, on, on ? Dark : Ink); g.text (u.h.bankAbout (i), a + 10, b + 26, cw - 20, -1, 10.5f, 0, on ? Dark : Muted); }
        if (n == 0) { if (seen == 0) menu::Menu<U>::wrap (g, u.h.bankEmpty(), lx + 6, ly + 24, lw - 20, 14, Muted, 4); else g.text ("Nothing matches.", lx + 6, ly + 24, lw, -1, 14, 0, Muted); } g.unclip(); if (full > lh) { const float bh = maxf (24, lh * lh / full), by = ly + (lh - bh) * scroll / (full - lh); g.rect (X + W - Rw - 7, by, 4, bh, 2, Line); }
        const int d = pick >= 0 ? pick : now; const float rx = X + W - Rw + 16, rw = Rw - 32; float b = Y + Top + 24; if (d >= 0) { b = menu::Menu<U>::wrap (g, u.h.bankName (d), rx, b, rw, 17, Ink, 3) + 4; g.text (u.h.bankAbout (d), rx, b, rw, -1, 12.5f, 0, Muted); b += 34; } else { menu::Menu<U>::wrap (g, "These are the sounds in your Crate library. Any of them can be stretched into a lift or dropped in as an impact.", rx, b, rw, 13.5f, Muted, 8); return; }
        if (pick < 0) return; const auto key_ = [&] (int k, const char* t, bool live, Col fill) { const bool o = zone (live ? k : 0, 0, rx, b, rw, 36) && live; g.rect (rx, b, rw, 36, 9, fill ? (o ? mixc (fill, 0xffffffff, 0.2f) : fill) : o ? 0x4a466cff : Panel2); g.text (t, rx, b + 18, rw, 0, 13, 1, fill ? Dark : withA (Ink, live ? 255 : 80)); b += 42; }; g.text ("Put it in", rx, b, rw, -1, 12, 1, Muted); b += 14; if (u.s.l[u.sel].on) { char t[40]; int k = 0; for (const char* q = u.lift (u.sel) ? "This lift" : "This impact"; *q; ++q) t[k++] = *q; t[k] = 0; key_ (Use, t, true, c); } key_ (Lift, "A new lift", u.freeLayer (true) >= 0, 0); key_ (Land, "A new impact", u.freeLayer (false) >= 0, 0);
    }
};

class Ui
{
public:
    static constexpr float W = 1160, H = 744; Host& h; State s; Info info; int sel = 0, lane = 0; bool bankOpen = false; float at = -1; int current = 0, mineAt = -1; bool playing = false, busy = false, tiles = true; float bpm = 120, t = 0, level = 0; char title[48] = {};
    explicit Ui (Host& x) : h (x) { use (0); } bool hit (float x, float y) const { return (bankOpen && y > 54 && y < 684) || find (x, y) >= 0; } bool soft (float, float) const { return false; } bool wantsKeys() const { return sheet ? list_.searching : bankOpen && bk.searching; } bool sheet = false; menu::Menu<Ui> list_ { *this }; BankView bk; float mouseX() const { return mx; } float mouseY() const { return my; }
    void use (int i) { const State was = s; s = preset (i).s; if (kept) { s.root = was.root; s.major = was.major; keepKeys (was, s); } kept = true; firstLayer(); current = clampi (i, 0, NumPresets - 1); mineAt = -1; name (preset (current).name); }
    static void keepKeys (const State& a, State& b) { b.shift = 0; if (a.follow) { b.follow = true; b.gate = a.gate; b.plays = a.plays; } } void firstLayer() { if (sel >= 0 && s.l[sel].on) return; sel = 0; for (int i = 0; i < Layers; ++i) if (s.l[i].on) { sel = i; break; } }
    void name (const char* n) { int i = 0; for (; n[i] && i < 47; ++i) title[i] = n[i]; for (; i < 48; ++i) title[i] = 0; }
    void hover (float x, float y) { mx = x; my = y; } // 6 is Command+F, 1 and 2 are up and down, 27 closes; the rest is typing, once the search box has been clicked
    void key (int k)
    {
        if (bankOpen) { bk.key (k, *this); return; }
        if (k == 6) { if (! sheet) { sheet = true; list_.open(); list_.group = -1; } list_.key (6); } else if (k == 1 || k == 2) step (k == 1 ? -1 : 1); else if (k == 27 && ! list_.searching) sheet = false; else if (sheet) list_.key (k);
    }
    void wheel (float, float, float d) { if (bankOpen) bk.scroll -= d * 40; else if (sheet) list_.wheel (d * 40); }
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
    void mark() { if (undoN == 16) { for (int i = 1; i < 16; ++i) past[i - 1] = past[i]; --undoN; } past[undoN++] = s; } void undo() { if (undoN) { s = past[--undoN]; firstLayer(); h.changed(); } }
    void hearLayer (int i) { h.play (i < Rises ? 1 : 2); } bool lift (int i) const { return i < Rises; } bool ownAt (int i) const { return lift (i) ? s.l[i].type == OwnRise : s.l[i].type == OwnHit; }
    // turns on the next layer that isn't in use
    int freeLayer (bool up_) const { for (int i = up_ ? 0 : Rises; i < (up_ ? Rises : Layers); ++i) if (! s.l[i].on) return i; return -1; }
    int addLayer (bool up_) { const int i = freeLayer (up_); if (i < 0) return -1; auto& q = s.l[i]; const int n = up_ ? (int) OwnRise : (int) OwnHit; int t = q.type; for (int z = 0; z < n; ++z) { bool used = t >= n; for (int k = up_ ? 0 : Rises; k < (up_ ? Rises : Layers); ++k) if (k != i && s.l[k].on && s.l[k].type == t) used = true; if (! used) break; t = (t + 1) % n; } q = Layer(); q.type = t; q.on = true; q.level = 0.6f; if (up_ && s.mode == HitOnly) s.mode = RiseHit; if (! up_ && (s.mode == RiseOnly || s.mode == Whoosh)) s.mode = RiseHit; if (! up_ && s.mode == Fall) s.mode = HitFall; sel = i; lane = lane == 1 && ! up_ ? 0 : lane; return i; }
    void openBank (int layer) { sel = layer; sheet = false; bankOpen = true; bk.open (*this); }
    void bankTake (int layer, int i) { mark(); auto& q = s.l[layer]; q.on = true; q.mute = false; q.type = lift (layer) ? (int) OwnRise : (int) OwnHit; sel = layer; h.bankUse (layer, i); }
    // ---- the curve you draw: where it runs on the picture
    struct Span { float a = 0, b = 1, top = 0, base = 1; }; Span span (int i) const
    {
        const float gx = 36, gw = W - 72, pk = info.n > 0 ? (float) info.peak / (float) info.n : 0; Span z; z.top = PicY + 62; z.base = PicY + PicH - 34; if (! lift (i)) { z.a = gx + gw * pk; z.b = gx + gw; return z; }
        const float st = clampf (s.l[i].start, 0, 0.9f); if (s.mode == Fall || s.mode == HitFall) { const float rs = (float) s.beats * 60 / bpm, k = rs / (rs + minf (s.tail, 1.5f)); z.a = gx + gw * k * (1 - st); z.b = gx; } else { z.a = gx + gw * pk * st; z.b = gx + gw * pk; } return z;
    }
    bool canDraw (int i) const { return i >= 0 && s.l[i].on && (lift (i) ? hasRise (s.mode) : hasHit (s.mode)) && ! (lane == 1 && ! lift (i)); }
    void startCurve (int i, int ln) { auto& q = s.l[i]; if ((q.drawn >> ln) & 1) return; for (int k = 0; k < Pts; ++k) q.c[ln][k] = curveOf (q, lift (i), ln, (float) k / (Pts - 1), s.m[0]); q.drawn |= 1 << ln; }
    void drawAt (float x0, float y0, float x1, float y1)
    {
        const auto z = span (sel); auto& q = s.l[sel]; if (absf (z.b - z.a) < 4) return; startCurve (sel, lane); const auto U = [&] (float x) { return (x - z.a) / (z.b - z.a) * (Pts - 1); }; float u0 = U (x0), u1 = U (x1); if (u0 > u1) { float t_ = u0; u0 = u1; u1 = t_; t_ = y0; y0 = y1; y1 = t_; }
        for (int k = 0; k < Pts; ++k) { const float u = (float) k; if (u < u0 - 0.5f || u > u1 + 0.5f) continue; const float y = u1 - u0 > 0.01f ? mix (y0, y1, clampf ((u - u0) / (u1 - u0), 0, 1)) : y1; q.c[lane][k] = clampf ((z.base - y) / (z.base - z.top), 0, 1); }
    }
    void shape (int k) { auto& q = s.l[sel]; if (k == 6) { q.drawn &= ~(1 << lane); return; } for (int i = 0; i < Pts; ++i) q.c[lane][i] = shapeAt (k, (float) i / (Pts - 1)); q.drawn |= 1 << lane; }
    float hill (int k, int i) const { const float a = info.shape[k][i], sm = (a * 2 + info.shape[k][i ? i - 1 : 0] + info.shape[k][i < Cols - 1 ? i + 1 : i]) / 4; return powf_ (1 - expf_ (-sm * 2.4f), 0.72f) * (PicH - 96) * (k < Rises ? 1 : 0.92f); }

    void down (float x, float y, int mods, int clicks)
    {
        mx = x; my = y; px = x; py = y; moved = false; act = {}; if (bankOpen && y > 54) { bk.down (x, y, clicks, *this); act.k = ZNone; return; } const int i = find (x, y); if (i < 0) { sheet = false; return; } if (sheet && zones[i].k == ZNone) { act = zones[i]; return; } act = zones[i]; const int a = act.a, b = act.b; (void) mods; if (act.k != ZNone) bankOpen = false;
        switch (act.k)
        {
            case ZSheet: sheet = ! sheet; if (sheet) list_.open(); act = {}; break; case ZStep: step (a); break;
            case ZDice: mark(); dice(); h.changed(); h.play (0); break; case ZSeed: mark(); s.seed = h.random() | 1; h.changed(); h.play (0); break; case ZSave: h.save(); break; case ZUndo: undo(); break;
            case ZMode: mark(); s.mode = a; h.changed(); h.play (0); break; case ZRoot: mark(); acc = (float) s.root; if (b) { s.root = clampi (s.root + b, 33, 56); h.changed(); } break; case ZScale: mark(); s.major = ! s.major; h.changed(); break;
            case ZPic: if (canDraw (sel)) mark(); break; case ZPeak: mark(); acc = (float) s.beats; break; case ZTail: mark(); acc = s.tail; break; case ZGap: mark(); acc = s.gap; if (clicks > 1) { s.gap = 0; h.changed(); act = {}; } break; case ZBeats: mark(); stepBeats (a); h.changed(); break;
            case ZMacro: mark(); acc = s.m[a]; if (clicks > 1) { s.m[a] = a == 4 || a == 5 ? 0 : 0.5f; h.changed(); act = {}; } break;
            case ZType: mark(); { auto& l = s.l[a]; l.type = b; l.on = true; l.mute = false; const bool own = ownAt (a); h.changed(); if (own && ! h.sampleName (a)[0]) openBank (a); else hearLayer (a); } break;
            case ZPick: sel = a; if (! lift (a) && lane == 1) lane = 0; if (clicks > 1) hearLayer (a); break; case ZLevel: mark(); sel = a; s.l[a].level = clampf ((x - act.x) / act.w, 0, 1); h.changed(); break; case ZAdd: mark(); if (addLayer (a == 0) >= 0) { h.changed(); hearLayer (sel); } break; case ZDel: mark(); s.l[a].on = false; if (solo == a) solo = -1; firstLayer(); h.changed(); break; case ZMute: mark(); s.l[a].mute = ! s.l[a].mute; h.changed(); break;
            case ZLane: lane = a; break; case ZShape: mark(); shape (a); h.changed(); hearLayer (sel); break; case ZBank: openBank (a); break; case ZKeys: mark(); s.l[a].keys = ! s.l[a].keys; h.changed(); break;
            case ZFollow: mark(); if (a == 0) s.follow = ! s.follow; else if (a == 1) s.gate = ! s.gate; else s.plays = b; s.shift = 0; h.changed(); break;
            case ZKnob: mark(); acc = *knob (a, b); if (clicks > 1) { *knob (a, b) = b == 0 ? 0.7f : b == 3 || b == 5 ? 0 : 0.5f; h.changed(); act = {}; } break; case ZOct: mark(); s.l[a].oct = clampi (s.l[a].oct + b, -2, 2); h.changed(); hearLayer (a); break; case ZSolo: solo = solo == a ? -1 : a; h.changed(); break; case ZSample: h.pickSample (a); break;
            case ZPlay: if (playing) h.stop(); else h.play (0); break; default: break;
        }
    }
    void move (float x, float y, int mods)
    {
        if (bankOpen && act.k == ZNone) { if (absf (y - py) > 4) moved = true; if (moved) bk.scroll -= y - my; mx = x; my = y; return; } if (sheet && act.k == ZNone) { if (absf (y - py) > 4) moved = true; if (moved) { list_.scroll -= y - my; } mx = x; my = y; return; } const float ox = mx, oy = my; mx = x; my = y; if (! act.k) return; if (absf (x - px) + absf (y - py) > 4) moved = true; if (! moved) return; const float fine = mods & 1 ? 0.25f : 1, d = (py - y + (x - px) * 0.5f) / 170 * fine; const int a = act.a;
        switch (act.k)
        {
            case ZPic: if (canDraw (sel)) { drawAt (ox, oy, x, y); h.changed(); } break; case ZLevel: s.l[a].level = clampf ((x - act.x) / act.w, 0, 1); h.changed(); break;
            case ZDrag: { const int p = act.a; act = {}; h.dragOut (p); break; } case ZMacro: s.m[a] = clampf (acc + d, 0, 1); h.changed(); break; case ZKnob: { float v = clampf (acc + d * (act.b == 5 ? 2 : 1), act.b == 5 ? -1 : 0, act.b == 3 ? 0.9f : 1); if (act.b == 5 && absf (v) < 0.06f) v = 0; *knob (a, act.b) = v; h.changed(); break; } case ZRoot: if (! act.b) { s.root = clampi ((int) (acc + (py - y) / 12), 33, 56); h.changed(); } break;
            case ZPeak: { const float b = acc * powf_ (2, (x - px) / 130); int best = 0; for (int i = 0; i < 10; ++i) if (absf ((float) kBeats[i] - b) < absf ((float) kBeats[best] - b)) best = i; if (kBeats[best] != s.beats) { s.beats = kBeats[best]; h.changed(); } break; } case ZTail: s.tail = clampf (acc * powf_ (2, (x - px) / 120), 0.3f, 12); h.changed(); break; case ZGap: { float g = clampf (acc + (px - x) / 60, 0, 4); g = (float) (int) (g * 4 + 0.5f) / 4; if (g > (float) s.beats * 0.5f) g = (float) s.beats * 0.5f; if (g != s.gap) { s.gap = g; h.changed(); } break; } default: break;
        }
    }
    void up (float x, float y)
    {
        if (bankOpen && act.k == ZNone) { if (! moved) bk.click (x, y, *this); act = {}; return; } if (sheet && act.k == ZNone) { if (! moved) list_.click (x, y); act = {}; return; }
        if (act.k == ZPic && ! moved) { if (canDraw (sel)) --undoN; const float gx = 36, gw = W - 72, base = PicY + PicH - 34; const int q = clampi ((int) ((x - gx) / gw * Cols), 0, Cols - 1); int best = -1; float near = 1e9f; for (int k = 0; k < Layers; ++k) if (s.l[k].on && ! s.l[k].mute) { const float top = base - hill (k, q); if (base - top < 3) continue; const float d = y >= top ? y - top : (top - y) * 2; if (d < near) { near = d; best = k; } } if (best >= 0) { sel = best; if (! lift (sel) && lane == 1) lane = 0; } }
        else if (act.k == ZPic) hearLayer (sel); else if (act.k == ZDrag && ! moved) h.keep (act.a); else if (moved && (act.k == ZPeak || act.k == ZTail || act.k == ZGap)) h.play (0); act = {};
    }
    int solo = -1; static constexpr float PicY = 60, PicH = 306;
    void draw (Canvas& g, float dt)
    {
        t += dt; zn = 0; g.rect (0, 0, W, H, 0, 0x12111fff); char b[48];
        // ---- top
        btn (g, "<", 16, 14, 32, 34, ZStep, -1); btn (g, ">", 52, 14, 32, 34, ZStep, 1); { const bool o = over (90, 14, 300, 34); g.rect (90, 14, 300, 34, 10, o ? Panel2 : Panel); add (ZSheet, 0, 0, 90, 14, 300, 34); g.text (title, 106, 31, 250, -1, 17, 1, Ink); g.text ("v", 366, 30, 16, 0, 11, 1, Muted); } btn (g, "Surprise me", 396, 14, 100, 34, ZDice, 0, false, Hot); btn (g, "Save", 500, 14, 54, 34, ZSave, 0); btn (g, "Undo", 558, 14, 54, 34, undoN ? ZUndo : ZNone, 0);
        float x = 644; static const float MW[NumModes] = { 112, 48, 66, 48, 112, 72 }; for (int i = 0; i < NumModes; ++i) { btn (g, kMode[i], x, 14, MW[i], 34, ZMode, i, s.mode == i); x += MW[i] + 4; }
        if (bankOpen) { zoneBlock = true; bk.draw (g, *this); foot (g); zoneBlock = false; return; }
        firstLayer(); picture (g); layers (g, 16, 378, 300, 298); sound (g, 328, 378, 484, 298); whole (g, 824, 378, 320, 298); foot (g); (void) b;
        tip = nullptr; if (sheet) list (g);
    }
    // ---- bottom
    void foot (Canvas& g)
    {
        g.rect (0, 684, W, 60, 0, Dark); { const bool o = over (16, 694, 112, 40); g.rect (16, 694, 112, 40, 12, playing ? Panel2 : mixc (Hot, 0xffffffff, o ? 0.15f : 0)); g.text (playing ? "Stop" : "Play", 16, 714, 112, 0, 15, 1, playing ? Ink : Dark); add (ZPlay, 0, 0, 16, 694, 112, 40); } btn (g, "Another take", 136, 694, 110, 40, ZSeed, 0); g.text (tip ? tip : s.follow ? "Play the keyboard: the whole sound moves to the note" : h.dragHint(), 262, 714, 380, -1, 12, 0, tip ? Ink : Muted);
        static const char* const D[3] = { "Drag it all", "Drag the lift", "Drag the impact" }; static const float DW[3] = { 150, 140, 156 }; float x = W - 16; if (tiles) for (int i : A3<const int> { 2, 1, 0 }) { if ((i == 1 && ! (hasRise (s.mode) && hasHit (s.mode))) || (i == 2 && ! (hasRise (s.mode) && hasHit (s.mode)))) continue; x -= DW[i]; const bool o = over (x, 694, DW[i], 40); g.rect (x, 694, DW[i], 40, 12, i == 0 ? (o ? 0x8fd0ffff : 0x6fb7ffff) : o ? 0x4a466cff : Panel2); for (int q = 0; q < 6; ++q) g.dot (x + 14 + (float) (q % 2) * 5, 707 + (float) (q / 2) * 6, 1.5f, i == 0 ? Dark : Muted); g.text (D[i], x + 22, 714, DW[i] - 26, 0, 13, 1, i == 0 ? Dark : Ink); add (ZDrag, i, 0, x, 694, DW[i], 40); x -= 8; }
    }
private:
    template <class T> using A3 = T[]; enum Z { ZNone = 1, ZSheet, ZStep, ZPreset, ZDice, ZSeed, ZSave, ZUndo, ZMode, ZRoot, ZScale, ZPic, ZPeak, ZTail, ZGap, ZBeats, ZMacro, ZType, ZOn, ZKnob, ZOct, ZSolo, ZSample, ZPlay, ZDrag, ZPick, ZLevel, ZAdd, ZDel, ZMute, ZLane, ZShape, ZBank, ZKeys, ZFollow }; bool zoneBlock = false;
    struct Zone { int k = 0, a = 0, b = 0; float x = 0, y = 0, w = 0, h = 0; } zones[300], act; int zn = 0; float mx = -1, my = -1, px = 0, py = 0, acc = 0; bool moved = false, kept = false; const char* tip = nullptr; State past[16]; int undoN = 0;
    void add (int k, int a, int b, float x, float y, float w, float hh) { if (zn < 300) zones[zn++] = { k, a, b, x, y, w, hh }; } int find (float x, float y) const { for (int i = zn - 1; i >= 0; --i) { const auto& z = zones[i]; if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) return i; } return -1; } bool over (float x, float y, float w, float hh) const { return mx >= x && my >= y && mx < x + w && my < y + hh && ! (sheet && my > 54 && my < 684); }
    static float sn (float a) { float p = a / kTau - 0.25f; while (p < 0) p += 1; while (p >= 1) p -= 1; return sine (p); } static float cs (float a) { float p = a / kTau; while (p < 0) p += 1; while (p >= 1) p -= 1; return sine (p); }
    static void num (char* b, int n) { int i = 0; if (n < 0) { b[i++] = '-'; n = -n; } char q[8]; int k = 0; do { q[k++] = (char) ('0' + n % 10); n /= 10; } while (n); while (k) b[i++] = q[--k]; b[i] = 0; } static void cat (char* b, const char* a) { int i = 0; while (b[i]) ++i; while (*a && i < 46) b[i++] = *a++; b[i] = 0; } static void tenth (char* b, float v) { num (b, (int) v); cat (b, "."); char q[4]; num (q, (int) (v * 10) % 10); cat (b, q); }
    void stepBeats (int d) { int k = 0; for (int i = 0; i < 10; ++i) if (kBeats[i] <= s.beats) k = i; s.beats = kBeats[clampi (k + d, 0, 9)]; }
    float* knob (int l, int k) { auto& q = s.l[l]; float* f[6] = { &q.level, &q.a, &q.b, &q.start, &q.curve, &q.pan }; return f[k]; }
    void btn (Canvas& g, const char* n, float x, float y, float w, float hh, int k, int a, bool on = false, Col c = 0) { const bool live = k != ZNone, o = live && over (x, y, w, hh); g.rect (x, y, w, hh, 9, on ? Ink : o ? 0x3a3758ff : Panel); g.text (n, x, y + hh / 2, w, 0, 12, on || c, on ? Dark : c ? c : live ? Ink : withA (Ink, 80)); add (k, a, 0, x, y, w, hh); }
    // a new one, from parts that go together
    void dice()
    {
        Rng r; r.s = h.random() | 1; const auto pickR = [&] { return (int) (r.bits() % OwnRise); }; const auto pickH = [&] { return (int) (r.bits() % OwnHit); }; const State was = s; s = State(); s.root = was.root; s.major = was.major; keepKeys (was, s); s.mode = was.mode; s.beats = was.beats; s.seed = r.bits() | 1; const int nr = 2 + (int) (r.bits() % 2), nh = 2 + (int) (r.bits() % 2); int used = 0; for (int i = 0; i < Rises; ++i) { auto& q = s.l[i]; do q.type = pickR(); while (used >> q.type & 1); used |= 1 << q.type; q.on = i < nr; q.level = i == 0 ? 0.8f : 0.35f + 0.35f * r.f(); q.a = 0.25f + 0.6f * r.f(); q.b = 0.15f + 0.6f * r.f(); q.start = i && r.f() < 0.5f ? 0.5f * r.f() : 0; q.curve = 0.3f + 0.4f * r.f(); q.pan = i ? 0.5f * r.n() : 0; } used = 0;
        static const int weight[4] = { Boom, Slam, SubDrop, Thunder }; for (int i = 0; i < Hits; ++i) { auto& q = s.l[Rises + i]; if (i == 0) q.type = weight[r.bits() % 4]; else do q.type = pickH(); while (used >> q.type & 1); used |= 1 << q.type; q.on = i < nh; q.level = i == 0 ? 0.9f : 0.4f + 0.3f * r.f(); q.a = 0.3f + 0.6f * r.f(); q.b = 0.2f + 0.6f * r.f(); } s.m[0] = 0.3f + 0.6f * r.f(); s.m[1] = 0.6f * r.f(); s.m[2] = 0.3f + 0.5f * r.f(); s.m[3] = 0.4f + 0.4f * r.f(); s.m[4] = r.f() < 0.3f ? 0.4f + 0.5f * r.f() : 0; s.m[5] = r.f() < 0.35f ? 0.7f * r.f() : 0; s.m[6] = 0.2f + 0.6f * r.f(); s.m[7] = 0.4f + 0.5f * r.f(); s.tail = 1.5f + 4 * r.f(); s.gap = r.f() < 0.35f ? 0.25f * (float) (1 + r.bits() % 4) : 0; static const char* const A[12] = { "Loose", "Burning", "Hollow", "Electric", "Silent", "Crooked", "Golden", "Broken", "Heavy", "Distant", "Nervous", "Velvet" }; static const char* const B[12] = { "Ladder", "Engine", "Horizon", "Alarm", "Kite", "Elevator", "Comet", "Siren", "Balloon", "Staircase", "Rocket", "Weather" }; char n[48]; n[0] = 0; cat (n, A[r.bits() % 12]); cat (n, " "); cat (n, B[r.bits() % 12]); name (n); mineAt = -2; sel = hasRise (s.mode) ? 0 : Rises;
        for (int i = 0; i < nr; ++i) if (r.f() < 0.35f) { const int k = 1 + (int) (r.bits() % 4), ln = (int) (r.bits() % 3); auto& q = s.l[i]; for (int z = 0; z < Pts; ++z) q.c[ln][z] = ln == 2 ? mix (0.35f, 1, shapeAt (k, (float) z / (Pts - 1))) : shapeAt (k, (float) z / (Pts - 1)); q.drawn |= 1 << ln; }
    }
    // ---- the picture: every layer is a hill, as high as it's loud and as pale as it's bright, all climbing to one point
    void picture (Canvas& g)
    {
        const float X = 16, Y = PicY, w = W - 32, hh = PicH, base = Y + hh - 34; g.rect (X, Y, w, hh, 16, 0x0d0c19ff); g.clip (X, Y, w, hh); const float total = info.n > 0 ? (float) info.n : 1, pk = (float) info.peak / total; { const float v[8] = { X, Y, X + w, Y, X + w, Y + hh, X, Y + hh }; g.poly (v, 4, true, 0, 0x1a1440ff, 0x0b0a16ff, X + w * pk, Y, X, Y + hh); }
        const float gx = X + 20, gw = w - 40; const float rs = (float) s.beats * 60 / bpm, secs = info.n > 0 && rs > 0 ? rs / (float) (info.peak > 0 ? info.peak : 1) * total : 1; (void) secs; const bool up_ = s.mode == RiseHit || s.mode == RiseOnly || s.mode == Whoosh;
        // the glow where it lands
        if (hasHit (s.mode)) for (int q = 7; q > 0; --q) g.dot (gx + gw * pk, base - 60, (float) q * 26 * (0.6f + s.m[7]), withA (Hot, 7)); if (up_) { const int n = s.beats; const float bw = gw * pk / (float) n; for (int i = 0; i <= n; ++i) { if (bw < 7 && i % 4) continue; g.rect (gx + bw * (float) i, base, 1, i % 4 ? 5 : 11, 0, i % 4 ? 0x4a466cff : Muted); } }
        float v[(Cols + 2) * 2]; for (int k = 0; k < Layers; ++k)
        {
            if (! s.l[k].on || s.l[k].mute || (solo >= 0 && solo != k)) continue; const bool o = hot == k || sel == k; float top = 0, bright = 0, mass = 0; for (int i = 0; i < Cols; ++i) { const float a = info.shape[k][i], e = hill (k, i); v[2 * i] = gx + gw * ((float) i + 0.5f) / Cols; v[2 * i + 1] = base - e; top = maxf (top, e); bright += info.tone[k][i] * a; mass += a; } v[2 * Cols] = gx + gw; v[2 * Cols + 1] = base; v[2 * Cols + 2] = gx; v[2 * Cols + 3] = base; if (top < 1) continue; const Col c = mixc (kLay[k], 0xffffffff, mass > 0 ? bright / mass * 0.25f : 0); g.poly (v, Cols + 2, true, 0, withA (c, o ? 190 : 120), withA (c, 14), 0, base - top, 0, base); int a = 0, z = Cols; while (a < Cols && v[2 * a + 1] > base - 1.5f) ++a; while (z > a && v[2 * z - 1] > base - 1.5f) --z; if (z - a > 2) g.poly (v + 2 * a, z - a, false, o ? 3 : 1.8f, c, c, 0, 0, 1, 0);
        } hot = -1;
        g.rect (gx, base, gw, 1, 0, 0x5a5680ff); char b[48]; add (ZPic, 0, 0, X, Y, w, hh);
        if (up_) { const float hx = gx + gw * pk; if (s.gap > 0) { const float q = gw * pk * s.gap / (float) s.beats; g.rect (hx - q, Y + 30, q, base - Y - 30, 0, 0x0d0c19b0); if (q > 50) g.text ("silence", hx - q - 30, Y + 54, q + 60, 0, 10.5f, 0, Muted); } const bool o = over (hx - 13, Y + 36, 26, 26) || act.k == ZPeak; g.rect (hx - 0.8f, Y + 48, 1.6f, base - Y - 48, 0, o ? Ink : withA (Ink, 130)); g.dot (hx, Y + 48, o ? 8.0f : 6.0f, Ink); add (ZPeak, 0, 0, hx - 13, Y + 36, 26, 26); const float gq = gw * pk * s.gap / (float) s.beats; if (s.mode != Whoosh) { const bool og = over (hx - gq - 24, base - 40, 15, 40); g.rect (hx - gq - 19, base - 32, 4, 26, 2, og || act.k == ZGap ? Ink : withA (Ink, 90)); add (ZGap, 0, 0, hx - gq - 26, base - 42, 17, 42); if (og) tip = "Drag left for a moment of silence before the impact"; } if (o) tip = "Drag to change how long the lift is"; }
        // the curve of the layer you're on, ready to draw over
        if (canDraw (sel)) { const auto z = span (sel); const auto& q = s.l[sel]; float c[2 * 65]; for (int k = 0; k < 65; ++k) { const float u = (float) k / 64; c[2 * k] = mix (z.a, z.b, u); c[2 * k + 1] = mix (z.base, z.top, curveOf (q, lift (sel), lane, u, s.m[0])); } const bool dr = (q.drawn >> lane) & 1; g.poly (c, 65, false, 6, 0x0d0c1990, 0x0d0c1990, 0, 0, 1, 0); g.poly (c, 65, false, dr || act.k == ZPic ? 2.6f : 1.6f, withA (Ink, dr ? 255 : 150), withA (Ink, dr ? 255 : 150), 0, 0, 1, 0); if (dr) for (int k = 0; k < Pts; ++k) g.dot (mix (z.a, z.b, (float) k / (Pts - 1)), mix (z.base, z.top, q.c[lane][k]), 3, kLay[sel]); if (over (X, Y + 36, w, base - Y - 36) && ! tip) tip = lane == 0 ? "Drag across the picture to draw how loud this layer is" : lane == 1 ? "Drag across the picture to draw how high it climbs" : "Drag across the picture to draw how open it sounds"; }
        lanes (g, X + 12, Y + 9);
        // how long, in words
        { const float y = Y + hh - 15; num (b, s.beats % 4 ? s.beats : s.beats / 4); cat (b, s.beats % 4 ? (s.beats == 1 ? " beat" : " beats") : s.beats == 4 ? " bar" : " bars"); if (s.mode != HitOnly) { btn (g, "-", gx, y - 11, 24, 22, ZBeats, -1); g.text (b, gx + 24, y, 76, 0, 12.5f, 1, Ink); btn (g, "+", gx + 100, y - 11, 24, 22, ZBeats, 1); } tenth (b, s.tail); cat (b, " s tail"); const float tx = gx + gw - 96; if (s.mode != Fall && s.mode != Whoosh) { const bool o = over (tx, y - 11, 96, 22) || act.k == ZTail; g.rect (tx, y - 11, 96, 22, 9, o ? 0x3a3758ff : Panel); g.text (b, tx, y, 96, 0, 12, 1, Ink); add (ZTail, 0, 0, tx, y - 11, 96, 22); if (o) tip = "Drag sideways for how long it rings"; } num (b, (int) (bpm + 0.5f)); cat (b, " BPM"); g.text (b, gx + 136, y, 80, -1, 11.5f, 0, Muted); if (busy) g.text ("working it out", gx + 210, y, 120, -1, 11.5f, 0, Muted); }
        if (at >= 0 && at <= 1) { const float x = gx + gw * at; for (int q = 0; q < 5; ++q) g.rect (x - (float) q * 7, Y, 7, base - Y, 0, withA (Ink, 20 - q * 4)); g.rect (x, Y, 1.8f, base - Y, 0, Ink); } g.unclip(); g.frame (X + 0.5f, Y + 0.5f, w - 1, hh - 1, 16, 1, 0x2c2946ff);
    }
    // ---- what you're drawing, and some shapes to start from
    void lanes (Canvas& g, float x, float y)
    {
        const auto& q = s.l[sel]; const Kind& k = (lift (sel) ? kRise : kHit)[q.type]; const float w0 = 10 + 7.2f * (float) len (k.name) + 20; g.rect (x, y, w0, 26, 8, withA (kLay[sel], 50)); g.dot (x + 12, y + 13, 4, kLay[sel]); g.text (k.name, x + 22, y + 13, w0 - 24, -1, 12.5f, 1, Ink); x += w0 + 8; static const char* const N[3] = { "Loudness", "Pitch", "Tone" }; static const float NW[3] = { 76, 50, 48 };
        for (int i = 0; i < 3; ++i) { if (i == 1 && ! lift (sel)) continue; const bool on = lane == i, o = over (x, y, NW[i], 26); g.rect (x, y, NW[i], 26, 8, on ? Ink : o ? 0x3a3758ff : Panel); g.text (N[i], x, y + 13, NW[i], 0, 12, on, on ? Dark : Ink); if ((q.drawn >> i) & 1) g.dot (x + NW[i] - 7, y + 7, 2.5f, kLay[sel]); add (ZLane, i, 0, x, y, NW[i], 26); x += NW[i] + 4; }
        x += 10; for (int i = 0; i < 7; ++i) { const int id = i == 6 ? 7 : i; const bool o = over (x, y, 34, 26); g.rect (x, y, 34, 26, 8, o ? 0x3a3758ff : Panel); float v[2 * 25]; for (int z = 0; z < 25; ++z) { v[2 * z] = x + 7 + 20 * (float) z / 24; v[2 * z + 1] = y + 20 - 14 * shapeAt (id, (float) z / 24); } g.poly (v, 25, false, 1.6f, o ? Ink : Muted, o ? Ink : Muted, 0, 0, 1, 0); add (ZShape, id, 0, x, y, 34, 26); if (o) tip = "Start from this shape, then drag across it to make it yours"; x += 37; }
        if ((q.drawn >> lane) & 1) { const bool o = over (x + 4, y, 52, 26); g.rect (x + 4, y, 52, 26, 8, o ? 0x3a3758ff : Panel); g.text ("Clear", x + 4, y + 13, 52, 0, 12, 0, Ink); add (ZShape, 6, 0, x + 4, y, 52, 26); }
    }
    static int len (const char* a) { int n = 0; while (a[n]) ++n; return n; }
    const char* layerName (int i) { if (ownAt (i)) { const char* n = h.sampleName (i); if (n[0]) return n; } return (lift (i) ? kRise : kHit)[s.l[i].type].name; }
    void head (Canvas& g, const char* n, float x, float y) { g.text (n, x + 14, y + 19, 200, -1, 13, 1, Ink); }
    // ---- the layers: one row each
    void layers (Canvas& g, float x, float y, float w, float hh)
    {
        g.rect (x, y, w, hh, 14, Panel); head (g, "Layers", x, y); const bool fl = freeLayer (true) >= 0, fi = freeLayer (false) >= 0; { const bool o = fl && over (x + w - 156, y + 6, 62, 26), p = fi && over (x + w - 90, y + 6, 80, 26); g.rect (x + w - 156, y + 6, 62, 26, 8, o ? 0x4a466cff : Panel2); g.text ("+ Lift", x + w - 156, y + 19, 62, 0, 12, 1, withA (kLay[0], fl ? 255 : 80)); g.rect (x + w - 90, y + 6, 80, 26, 8, p ? 0x4a466cff : Panel2); g.text ("+ Impact", x + w - 90, y + 19, 80, 0, 12, 1, withA (kLay[4], fi ? 255 : 80)); if (fl) add (ZAdd, 0, 0, x + w - 156, y + 6, 62, 26); if (fi) add (ZAdd, 1, 0, x + w - 90, y + 6, 80, 26); if (o) tip = "Add something that goes up"; if (p) tip = "Add something that lands"; }
        float ry = y + 40; int n = 0; for (int i = 0; i < Layers; ++i)
        {
            auto& q = s.l[i]; if (! q.on) continue; ++n; const bool used = (lift (i) ? hasRise (s.mode) : hasHit (s.mode)) && ! q.mute, on = sel == i, o = over (x + 6, ry, w - 12, 34); const int al = used ? 255 : 105; if (o) hot = i; g.rect (x + 6, ry, w - 12, 34, 9, on ? 0x36335aff : o ? 0x28263eff : 0x211f36ff); g.rect (x + 6, ry + 6, 3, 22, 1.5f, withA (kLay[i], al)); add (ZPick, i, 0, x + 6, ry, w - 12, 34);
            g.text (layerName (i), x + 18, ry + 11, 150, -1, 13, on, withA (Ink, al)); g.text (lift (i) ? "Lift" : "Impact", x + w - 116, ry + 11, 40, 1, 10, 0, withA (Muted, al)); { const float lx = x + 18, lw = w - 112; g.rect (lx, ry + 24, lw, 4, 2, Line); g.rect (lx, ry + 24, lw * q.level, 4, 2, withA (kLay[i], al)); g.dot (lx + lw * q.level, ry + 26, over (lx, ry + 19, lw, 15) ? 5.0f : 3.5f, withA (Ink, al)); add (ZLevel, i, 0, lx, ry + 19, lw, 15); if (over (lx, ry + 19, lw, 15)) tip = "How loud this layer is"; }
            const float bx = x + w - 72; const bool so = solo == i; small (g, "S", bx, ry + 8, so, 0xffd166ff, ZSolo, i, "Hear this layer by itself"); small (g, "M", bx + 21, ry + 8, q.mute, 0xff8f6bff, ZMute, i, "Silence this layer"); small (g, "x", bx + 42, ry + 8, false, 0, ZDel, i, "Take this layer out"); ry += 36.5f;
        }
        if (n == 0) g.text ("Press + Lift or + Impact to start one", x, y + 120, w, 0, 13, 0, Muted);
    }
    void small (Canvas& g, const char* n, float x, float y, bool on, Col c, int k, int a, const char* what) { const bool o = over (x, y, 19, 18); g.rect (x, y, 19, 18, 5, on ? c : o ? 0x4a466cff : Panel2); g.text (n, x, y + 9, 19, 0, 10, 1, on ? Dark : o ? Ink : Muted); add (k, a, 0, x, y, 19, 18); if (o) tip = what; }
    // ---- the layer you're on: what it's made of
    void sound (Canvas& g, float x, float y, float w, float hh)
    {
        g.rect (x, y, w, hh, 14, Panel); const int i = sel; auto& q = s.l[i]; if (! q.on) return; const bool up_ = lift (i); const Kind* K = up_ ? kRise : kHit; const int n = up_ ? (int) NumRise : (int) NumHit, own = n - 1; const Col c = kLay[i]; head (g, up_ ? "What goes up" : "What lands", x, y); g.text (K[q.type].about, x + 130, y + 19, w - 144, 1, 12, 0, Muted);
        const int cols = 5; const float cw = (w - 20) / cols; for (int k = 0; k < own; ++k) { const float a = x + 10 + cw * (float) (k % cols), b = y + 36 + 30 * (float) (k / cols); const bool on = q.type == k, o = over (a, b, cw - 4, 27); g.rect (a, b, cw - 4, 27, 8, on ? c : o ? 0x4a466cff : Panel2); g.text (K[k].name, a, b + 13.5f, cw - 4, 0, 12, on, on ? Dark : Ink); add (ZType, i, k, a, b, cw - 4, 27); if (o) tip = K[k].about; }
        // your own sounds
        const float oy = y + (up_ ? 132 : 102); { const bool on = q.type == own, o = over (x + 10, oy, w - 20, 40); g.rect (x + 10, oy, w - 20, 40, 10, on ? withA (c, 55) : 0x211f36ff); g.frame (x + 10.5f, oy + 0.5f, w - 21, 39, 10, on ? 1.6f : 1, on ? c : Line); const char* nm = h.sampleName (i); g.text (nm[0] ? nm : "Your own sound", x + 24, oy + 20, 190, -1, 13, 1, on ? Ink : Muted); if (nm[0] && ! on) add (ZType, i, own, x + 10, oy, w - 20, 40); if (o && nm[0] && ! on) tip = "Go back to your own sound"; const float fw = 20 + 6.6f * (float) len (h.fileLabel()); const bool oc = over (x + w - 30 - fw - 130, oy + 6, 126, 28), of = over (x + w - 20 - fw, oy + 6, fw, 28); g.rect (x + w - 30 - fw - 130, oy + 6, 126, 28, 8, oc ? mixc (c, 0xffffffff, 0.2f) : c); g.text ("Pick from Crate", x + w - 30 - fw - 130, oy + 20, 126, 0, 12.5f, 1, Dark); add (ZBank, i, 0, x + w - 30 - fw - 130, oy + 6, 126, 28); g.rect (x + w - 20 - fw, oy + 6, fw, 28, 8, of ? 0x4a466cff : Panel2); g.text (h.fileLabel(), x + w - 20 - fw, oy + 20, fw, 0, 12, 0, Ink); add (ZSample, i, 0, x + w - 20 - fw, oy + 6, fw, 28); }
        // its dials
        const float dy = oy + 40 + (y + hh - oy - 40) / 2 - 6; const char* const N[6] = { "Level", K[q.type].a, K[q.type].b, "Comes in", "", "Pan" }; const int show[4] = { 1, 2, 3, 5 }; float cx = x + 52; for (int j : show) { if (j == 3 && ! up_) continue; dial (g, cx, dy, 24, *knob (i, j), j == 5, j == 3 ? 0.9f : 1, N[j], c, i, j); cx += 82; }
        { const float ox = x + w - 148; char b[8]; num (b, q.oct); const bool a = over (ox, dy - 22, 26, 26), z = over (ox + 64, dy - 22, 26, 26); g.rect (ox, dy - 22, 90, 26, 8, Panel2); if (a) g.rect (ox, dy - 22, 26, 26, 8, 0x4a466cff); if (z) g.rect (ox + 64, dy - 22, 26, 26, 8, 0x4a466cff); g.text ("-", ox, dy - 9, 26, 0, 14, 1, Ink); g.text ("+", ox + 64, dy - 9, 26, 0, 14, 1, Ink); g.text (b, ox + 26, dy - 9, 38, 0, 13, 1, Ink); g.text ("Octave", ox, dy + 13, 90, 0, 11, 0, Muted); add (ZOct, i, -1, ox, dy - 22, 26, 26); add (ZOct, i, 1, ox + 64, dy - 22, 26, 26); }
        if (s.follow) { const float ox = x + w - 48; toggle (g, ox, dy - 18, q.keys, c, ZKeys, i, 0); g.text ("Keys", ox - 8, dy + 13, 52, 0, 11, 0, Muted); if (over (ox - 6, dy - 24, 50, 44)) tip = "Whether this layer moves with the note you play"; }
    }
    void toggle (Canvas& g, float x, float y, bool on, Col c, int k, int a, int b) { g.rect (x, y, 34, 19, 9.5f, on ? c : Line); g.dot (x + (on ? 24.5f : 9.5f), y + 9.5f, 7, on ? Dark : Muted); add (k, a, b, x - 4, y - 4, 42, 27); }
    void dial (Canvas& g, float cx, float cy, float r, float v, bool both, float most, const char* name_, Col c, int i, int id)
    {
        const float n = both ? (v + 1) / 2 : v / most, a = -2.35f + 4.7f * n; const bool o = over (cx - 40, cy - r - 6, 80, r * 2 + 28) || (act.k == ZKnob && act.a == i && act.b == id); add (ZKnob, i, id, cx - 40, cy - r - 6, 80, r * 2 + 28); g.arc (cx, cy, r, -2.35f, 2.35f, 5, Line); if (both) { if (absf (v) > 0.01f) g.arc (cx, cy, r, minf (0, a), maxf (0, a), 5, c); } else if (n > 0.005f) g.arc (cx, cy, r, -2.35f, a, 5, c); g.dot (cx, cy, r - 8, o ? 0x343152ff : Panel2); g.line (cx + sn (a) * (r - 15), cy - cs (a) * (r - 15), cx + sn (a) * (r - 9), cy - cs (a) * (r - 9), 2.6f, Ink);
        char b[8]; num (b, both ? (int) (v * 100) : (int) (n * 100 + 0.5f)); g.text (o ? b : name_, cx - 40, cy + r + 11, 80, 0, 12, o, o ? Ink : Muted); if (o && id == 3) tip = "How late this layer comes in";
    }
    // ---- the whole sound: eight dials, then how the keyboard plays it
    void whole (Canvas& g, float X, float y, float w, float hh)
    {
        g.rect (X, y, w, hh, 14, Panel); head (g, "The whole sound", X, y); for (int i = 0; i < Macros; ++i) { const float cx = X + 43 + (float) (i % 4) * 78, cy = y + 64 + (float) (i / 4) * 78, r = 23, n = s.m[i]; const bool o = over (cx - 38, cy - 30, 76, 72) || (act.k == ZMacro && act.a == i); const Col c = mixc (0x6fb7ffff, 0xff5f56ff, (float) i / 7); add (ZMacro, i, 0, cx - 38, cy - 30, 76, 72); if (n > 0.02f) for (int q = 2; q > 0; --q) g.arc (cx, cy, r + 1, -2.35f, -2.35f + 4.7f * n, 4 + (float) q * 4, withA (c, (int) (18 * n + (o ? 10 : 0)))); g.arc (cx, cy, r, -2.35f, 2.35f, 5, Line); if (n > 0.004f) g.arc (cx, cy, r, -2.35f, -2.35f + 4.7f * n, 5, c); g.dot (cx, cy, r - 7, o ? 0x343152ff : Panel2); const float a = -2.35f + 4.7f * n; g.line (cx + sn (a) * (r - 14), cy - cs (a) * (r - 14), cx + sn (a) * (r - 8), cy - cs (a) * (r - 8), 2.6f, Ink); char b[8]; num (b, (int) (n * 100 + 0.5f)); g.text (o ? b : kMacro[i], cx - 38, cy + 35, 76, 0, 12, 1, Ink); if (o) tip = kMacroTip[i]; }
        // the keyboard
        const float ky = y + 196; g.rect (X + 12, ky, w - 24, 1, 0, Line); g.text ("Follow the keys", X + 14, ky + 20, 130, -1, 13, 1, Ink); toggle (g, X + 124, ky + 11, s.follow, Ice, ZFollow, 0, 0); if (over (X + 10, ky + 6, 160, 30)) tip = "Every note plays it in that key, and stays in time"; g.text ("Key", X + w - 138, ky + 20, 50, 1, 11, 0, Muted);
        { char b[8], k[8]; num (b, s.root / 12 - 2); int n = 0; for (const char* q = kKey[s.root % 12]; *q; ++q) k[n++] = *q; for (const char* q = b; *q; ++q) k[n++] = *q; k[n] = 0; const bool o = over (X + w - 84, ky + 7, 34, 26); g.rect (X + w - 84, ky + 7, 34, 26, 8, o ? 0x4a466cff : Panel2); g.text (k, X + w - 84, ky + 20, 34, 0, 12, 1, Ink); add (ZRoot, 0, 0, X + w - 84, ky + 7, 34, 26); if (o) tip = "Drag up and down for the key"; const bool p = over (X + w - 47, ky + 7, 37, 26); g.rect (X + w - 47, ky + 7, 37, 26, 8, p ? 0x4a466cff : Panel2); g.text (s.major ? "maj" : "min", X + w - 47, ky + 20, 37, 0, 12, 0, Ink); add (ZScale, 0, 0, X + w - 47, ky + 7, 37, 26); }
        const float by = ky + 42; if (s.follow) { static const char* const P[3] = { "All of it", "Lift", "Impact" }; static const float PW[3] = { 60, 38, 54 }; g.text ("Keys play", X + 14, by + 14, 60, -1, 11.5f, 0, Muted); float x = X + 74; for (int i = 0; i < 3; ++i) { const bool on = s.plays == i, o = over (x, by, PW[i], 27); g.rect (x, by, PW[i], 27, 8, on ? Ice : o ? 0x4a466cff : Panel2); g.text (P[i], x, by + 13.5f, PW[i], 0, 11.5f, on, on ? Dark : Ink); add (ZFollow, 2, i, x, by, PW[i], 27); x += PW[i] + 3; } } else g.text ("C plays it all, D the lift, E the impact", X + 14, by + 14, w - 28, -1, 12, 0, Muted);
        g.text ("Stop when I let go", X + 14, by + 42, 140, -1, 12, 0, Ink); toggle (g, X + 124, by + 32, s.gate, Ice, ZFollow, 1, 0); if (over (X + 10, by + 30, 160, 26)) tip = "Off: it plays to the end. On: it stops with your finger";
    }
    void list (Canvas& g)
    {
        gg = &g; static const menu::Look lk { 0x17162aff, 0x211f38ff, 0x39365200 | 0xff, Ink, Muted, Hot, Dark, Panel2 }; g.rect (0, 54, W, 630, 0, 0x12111fff); add (ZNone, 0, 0, 0, 56, W, 628); list_.draw (g, lk, 16, 58, W - 32, 618, mx, my, t);
    }
    int hot = -1;
};
} // namespace up
