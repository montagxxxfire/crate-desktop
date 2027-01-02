// Longlight's window. It draws through Canvas and talks through Host, so the plug-in and the browser share every pixel of it.
// The sky at the top is the sound: its shape is the spectrum you're hearing. Drag across to morph, up to open the filter.
#pragma once
#include "Spectrum.h"
#include "Presets.h"

#include "PresetMenu.h"

namespace high
{
using Col = unsigned;      // 0xRRGGBBAA
constexpr Col withA (Col c, int a) { return (c & 0xffffff00u) | (Col) a; }
inline Col mixc (Col a, Col b, float t) { Col o = 0; t = clampv (t, 0.0f, 1.0f); for (int s = 0; s < 32; s += 8) { const float x = (float) ((a >> s) & 255), y = (float) ((b >> s) & 255); o |= (Col) (x + (y - x) * t + 0.5f) << s; } return o; }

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
    virtual bool sees (float, float, float, float) { return true; }      // false where nothing drawn would show
    void line (float x0, float y0, float x1, float y1, float lw, Col c) { const float p[4] = { x0, y0, x1, y1 }; poly (p, 2, false, lw, c, c, 0, 0, 1, 0); }
};
struct Host
{
    virtual float get (int p) = 0;                    // where a control is set, 0..1
    virtual void set (int p, float n) = 0;
    virtual void grab (int p, bool down) = 0;
    virtual float live (int p) = 0;                   // where it is right now, movement included, 0..1
    virtual float macro (int m) = 0;
    virtual void setMacro (int m, float v) = 0;
    virtual void grabMacro (int m, bool down) = 0;
    virtual const char* macroName (int m) = 0;
    virtual float src (int s) = 0;
    virtual float journeyAt() = 0;
    virtual float lfoPos (int l) = 0;
    virtual float level() = 0;
    virtual int sounds() = 0;                         // the built-in ones, then yours
    virtual const char* soundName (int i) = 0;
    virtual const char* soundHint (int i) = 0;
    virtual int soundGroup (int i) = 0;               // NumGroups for yours
    virtual int current() = 0;
    virtual void load (int i) = 0;
    virtual bool fav (int) { return false; } virtual void setFav (int, bool) {}
    virtual void save() = 0;
    virtual void forget (int i) = 0;
    virtual bool riff() = 0;
    virtual void setRiff (bool on) = 0;
    virtual unsigned random() = 0;
};

class Ui
{
public:
    float W = 1180, H = 760;
    explicit Ui (Host& host) : h (host) { Rng r; r.s = 77; for (auto& s : star) { s[0] = 0.5f + 0.5f * r.next(); s[1] = 0.5f + 0.5f * r.next(); s[2] = 0.4f + 0.3f * r.next(); } for (auto& l : sky) for (auto& x : l) x = 0; }
    struct Box { float x, y, w, h; }; Box moving[64]; int nMoving = 0;      // what is moving by itself, so the plug-in can redraw only that
    void layout (bool) {}
    enum { Shift = 1, Alt = 2 };
    bool hit (float x, float y) const { return find (x, y) >= 0; }
    bool soft (float x, float y) const { const int i = find (x, y); if (i < 0) return true; const int k = zones[i].kind; return k != K_Knob && k != K_Sky && k != K_Node && k != K_Macro && k != K_List && k != K_Sound && k != K_Env && k != K_Pad; }
    // ---- what the sound list asks for
    int mCount() const { return h.sounds(); } const char* mName (int i) const { return h.soundName (i); } const char* mHint (int i) const { return h.soundHint (i); } int mGroup (int i) const { return h.soundGroup (i); } int mGroups() const { return NumGroups; } const char* mGroupName (int g) const { return g < NumGroups ? kGroups[g].name : "Mine"; } bool mMine (int i) const { return i >= NumPresets; } bool mFav (int i) const { return h.fav (i); } void mSetFav (int i, bool o) { h.setFav (i, o); } int mCurrent() const { return h.current(); } void mLoad (int i) { h.load (i); } void mForget (int i) { h.forget (i); }
    int mTags() const { return 9; } const char* mTagName (int k) const { static const char* const n[9] = { "Bright", "Dark", "Short", "Slow", "Long", "Wide", "Moving", "Airy", "Mono" }; return n[k]; }
    const float* peek (int i) const { if (peekI != i) { peekI = i; loadPreset (i, peekV); } return peekV; }
    bool mTagged (int i, int k) const
    {
        if (mMine (i)) return false; const float* q = peek (i); switch (k) { case 0: return q[P_Cut] >= 6500; case 1: return q[P_Cut] <= 1700; case 2: return q[P_Sus] < 0.05f && q[P_Dec] < 1400; case 3: return q[P_Atk] >= 800; case 4: return q[P_Rel] >= 3500; case 5: return q[P_Width] > 0.6f && q[P_Layers] > 1.5f && q[P_Spread] >= 10; case 7: return q[P_AirL] > 0.1f; case 8: return q[P_Mode] < 1.5f; default: break; }
        if (q[P_JAmt] > 0.1f && q[P_MatA] != q[P_MatB]) return true; for (int m = 0; m < NumMods; ++m) { const int s_ = (int) q[P_Mod1 + m * 3]; if ((s_ == S_L1 || s_ == S_L2 || s_ == S_Wander || s_ == S_Journey) && fabs_ (q[P_Mod1 + m * 3 + 2]) > 0.02f) return true; } return false;
    }
    void mArt (int i, float x, float y, float w, float hh, Col k, bool big)
    {
        if (mMine (i)) { c->dot (x + w / 2, y + hh / 2, big ? 12 : 4, k); return; } const float* q = peek (i); const int N = big ? 40 : 14, a = (int) q[P_MatA], b = (int) q[P_MatB]; float v[2 * 44]; const float mx2 = q[P_JAmt] > 0.1f ? 0.5f : q[P_Morph], f0 = big ? 110.0f : 220.0f; float pk = 0.02f, e[44];
        for (int n = 0; n < N; ++n) { const float f = f0 * (float) (n + 1), cut_ = 1 / (1 + fpow (f / maxf (q[P_Cut], 300.0f), 3)); e[n] = fpow (((1 - mx2) * matAmp (a, n + 1, f) + mx2 * matAmp (b, n + 1, f)) * cut_, 0.5f); pk = maxf (pk, e[n]); } for (int n = 0; n < N; ++n) { v[2 * n] = x + w * (float) n / (float) (N - 1); v[2 * n + 1] = y + hh - e[n] / pk * hh; } v[2 * N] = x + w; v[2 * N + 1] = y + hh; v[2 * N + 2] = x; v[2 * N + 3] = y + hh; c->poly (v, N + 2, true, 0, withA (k, big ? 130 : 200), withA (k, 30), 0, y, 0, y + hh); c->poly (v, N, false, big ? 2 : 1.4f, k, k, 0, 0, 1, 0);
    }
    bool mFact (int i, int k, const char*& title, char* o) const
    {
        if (mMine (i)) return false; const float* q = peek (i);
        switch (k)
        {
            case 0: title = "Built from"; menu::pickFrom (kParams[P_MatA].choices, (int) q[P_MatA], o); if (q[P_MatA] != q[P_MatB] && (q[P_JAmt] > 0.05f || q[P_Morph] > 0.05f)) { menu::add (q[P_JAmt] > 0.05f ? " into " : " and ", o); menu::pickFrom (kParams[P_MatB].choices, (int) q[P_MatB], o); } if (q[P_AirL] > 0.03f) { menu::add (", with air", o); } return true;
            case 1: title = "Macros"; for (int m = 0; m < NumMacros; ++m) { if (m) menu::add (", ", o); menu::add (kPresets[i].macro[m].name, o); } return true;
            case 2: { title = "Character"; int n = 0; for (int t = 0; t < mTags(); ++t) if (mTagged (i, t)) { if (n++) menu::add (", ", o); menu::add (mTagName (t), o); } return true; }
            case 3: title = "Plays"; menu::add (q[P_Mode] > 1.5f ? "Chords" : "One note at a time", o); return true;
            default: return false;
        }
    }
    void key (int k)        // 6 is Command+F, 1 and 2 are up and down, 27 closes; the rest is typing, once the search box has been clicked
    {
        if (k == 6) { if (! browsing) { browsing = true; list_.open(); list_.group = -1; } list_.key (6); return; }
        if (k == 1 || k == 2) { stepSound (k == 1 ? -1 : 1); return; } if (k == 27 && ! list_.searching) { if (menu >= 0) menu = -1; else browsing = false; return; } if (browsing) list_.key (k);
    }
    bool wantsKeys() const { return browsing && list_.searching; } bool listOpen() const { return browsing; }
    void hover (float x, float y) { mx = x; my = y; const int i = find (x, y); hot = i < 0 ? Zone {} : zones[i]; }
    void down (float x, float y, int mods, int clicks)
    {
        (void) mods; hover (x, y); px = x; py = y; moved = false; dragging = true; act = hot; const int p = act.id; if (act.kind != K_None && act.kind != K_Undo && act.kind != K_Redo && act.kind != K_Tab && act.kind != K_Menu && act.kind != K_Name && act.kind != K_Save && act.kind != K_Riff && act.kind != K_Lock) remember();
        if (menu >= 0) { if (act.kind == K_Item) pick (menu, p); menu = -1; act = {}; return; }
        switch (act.kind)
        {
            case K_Knob: if (clicks >= 2) { pickN (p, toNorm (p, kParams[p].def)); act = {}; break; } acc = h.get (p); h.grab (p, true); break;
            case K_Macro: if (clicks >= 2) { h.grabMacro (p, true); h.setMacro (p, 0); h.grabMacro (p, false); act = {}; break; } acc = h.macro (p); h.grabMacro (p, true); break;
            case K_Sky: acc = h.get (P_Morph); acc2 = h.get (P_Cut); h.grab (P_Morph, true); h.grab (P_Cut, true); break;
            case K_Pad: { const int a = padX (p), b = padY (p); if (clicks >= 2) { pickN (a, toNorm (a, kParams[a].def)); pickN (b, toNorm (b, kParams[b].def)); act = {}; break; } acc = h.get (a); acc2 = h.get (b); h.grab (a, true); h.grab (b, true); break; }
            case K_Node: acc = h.get (P_J1 + p); h.grab (P_J1 + p, true); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; acc = h.get (q[p]); acc2 = h.get (P_Sus); h.grab (q[p], true); if (p == 1) h.grab (P_Sus, true); break; }
            case K_Toggle: pickN (p, h.get (p) > 0.5f ? 0.0f : 1.0f); break;
            case K_Choice: pick (p >> 8, p & 255); break;
            case K_Step: { const int q = p >> 1, d = p & 1 ? 1 : -1, n = (int) (kParams[q].max - kParams[q].min); int v = (int) (h.get (q) * (float) n + 0.5f) + d; const bool round = kParams[q].choices != nullptr; if (v < 0) v = round ? n : 0; if (v > n) v = round ? 0 : n; pick (q, v); break; }
            case K_Menu: menu = p; menuX = act.x; menuY = act.y + act.h + 4; break;
            case K_Tab: tab = p; break;
            case K_Prev: stepSound (-1); break; case K_Next: stepSound (1); break;
            case K_Name: browsing = ! browsing; if (browsing) list_.open(); break;
            case K_Save: h.save(); break; case K_Riff: h.setRiff (! h.riff()); break; case K_Forget: break;
            case K_Dice: dice(); break; case K_Undo: undo(); break; case K_Redo: redo(); break; case K_Vary: vary(); break; case K_Lock: lock ^= 1u << p; break;
            case K_Clear: pickN (P_Mod1 + p * 3, 0); pickN (P_Mod1 + p * 3 + 1, 0); pickN (P_Mod1 + p * 3 + 2, 0.5f); break;
            case K_Swap: { const float a = h.get (P_MatA), b = h.get (P_MatB); pickN (P_MatA, b); pickN (P_MatB, a); break; }
            default: break;
        }
    }
    void move (float x, float y, int mods)
    {
        if (! dragging) { hover (x, y); return; } const float dx = x - px, dy = y - py; mx = x; my = y; moved = moved || fabs_ (dx) + fabs_ (dy) > 2; const float f = mods & Shift ? 0.15f : 1.0f; const int p = act.id;
        switch (act.kind)
        {
            case K_Knob: acc = c01 (acc + (dx - dy) / 190 * f); h.set (p, acc); break;
            case K_Macro: acc = c01 (acc + (dx - dy) / 170 * f); h.setMacro (p, acc); break;
            case K_Sky: acc = c01 (acc + dx / act.w * f); acc2 = c01 (acc2 - dy / act.h * 0.9f * f); h.set (P_Morph, acc); h.set (P_Cut, acc2); break;
            case K_Pad: acc = c01 (acc + dx / act.w * f); acc2 = c01 (acc2 - dy / act.h * f); h.set (padX (p), acc); h.set (padY (p), acc2); break;
            case K_Node: acc = c01 (acc - dy / (jBox[3] - 20) * f); h.set (P_J1 + p, acc); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; if (p == 2) { acc2 = c01 (acc2 - dy / 90 * f); h.set (P_Sus, acc2); } else { acc = c01 (acc + dx / 90 * f); h.set (q[p], acc); if (p == 1) { acc2 = c01 (acc2 - dy / 90 * f); h.set (P_Sus, acc2); } } break; }
            case K_List: list_.scroll -= dy; break;
            default: break;
        }
        px = x; py = y;
    }
    void up (float x, float y)
    {
        if (! dragging) return; dragging = false; const Zone a = act; act = {}; const int p = a.id;
        switch (a.kind)
        {
            case K_Knob: h.grab (p, false); break; case K_Macro: h.grabMacro (p, false); break; case K_Sky: h.grab (P_Morph, false); h.grab (P_Cut, false); break; case K_Node: h.grab (P_J1 + p, false); break; case K_Pad: h.grab (padX (p), false); h.grab (padY (p), false); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; h.grab (q[p], false); if (p == 1) h.grab (P_Sus, false); break; }
            case K_List: if (! moved) list_.click (x, y); break; default: break;
        }
        hover (x, y);
    }
    void wheel (float x, float y, float d) { if (browsing) { list_.wheel (d * 34); return; } const int i = find (x, y); if (i >= 0 && zones[i].kind == K_Knob) { const int p = zones[i].id; pickN (p, c01 (h.get (p) + d * (isStepped (p) ? 1 / (kParams[p].max - kParams[p].min) : 0.02f))); } }

    void draw (Canvas& cv, float dt)
    {
        c = &cv; nz = 0; nMoving = 0; time += dt; cv.rect (0, 0, W, H, 0, 0x0b0e17ff); header(); if (browsing) { static const menu::Look lk { 0x131826ff, 0x181e2fff, 0x2a3350ff, Ink, Dim, Gold, 0x0b0e17ff, 0x1f2740ff }; zone (K_List, 0, 16, 62, W - 32, H - 76); list_.draw (cv, lk, 16, 62, W - 32, H - 76, mx, my, time); if (list_.searching) moves (16, 62, W - 32, 60); } else { skyView (dt); journeyView(); macros(); panel(); } tip(); if (menu >= 0) popup();
        if (! dragging && mx >= 0) { const int i = find (mx, my); hot = i < 0 ? Zone {} : zones[i]; }
    }

private:
    void moves (float x, float y, float w, float hh) { if (nMoving < 64) moving[nMoving++] = { x, y, w, hh }; }
    enum Kind { K_None, K_Search, K_Pad, K_Knob, K_Macro, K_Sky, K_Node, K_Env, K_Toggle, K_Choice, K_Step, K_Menu, K_Item, K_Tab, K_Prev, K_Next, K_Name, K_Group, K_Sound, K_List, K_Forget, K_Save, K_Riff, K_Dice, K_Clear, K_Swap, K_Undo, K_Redo, K_Vary, K_Lock };
    struct Zone { int kind = K_None, id = 0; float x = 0, y = 0, w = 0, h = 0; };
    static constexpr Col Ink = 0xeef1f8ff, Dim = 0x8b93abff, Faint = 0x565e78ff, Panel = 0x131826ff, Line = 0x242b3fff, Ice = 0x9fd6ffff, Rose = 0xffa9c6ff, Gold = 0xffd9a1ff, Mint = 0x9ff0cfff;
    static float c01 (float x) { return clampv (x, 0.0f, 1.0f); }
    void zone (int k, int id, float x, float y, float w, float hh) { if (nz < 420) zones[nz++] = { k, id, x, y, w, hh }; }
    int find (float x, float y) const { for (int i = nz; --i >= 0;) { const auto& z = zones[i]; if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) return i; } return -1; }
    bool over (int k, int id) const { return (dragging ? act.kind == k && act.id == id : hot.kind == k && hot.id == id); }
    void pickN (int p, float n) { h.grab (p, true); h.set (p, n); h.grab (p, false); }
    void pick (int p, int v) { pickN (p, kParams[p].max > kParams[p].min ? (float) v / (kParams[p].max - kParams[p].min) : 0); }
    int stepOf (int p) const { return (int) (h.get (p) * (kParams[p].max - kParams[p].min) + 0.5f); }
    void stepSound (int d) { if (browsing) { h.load (list_.step (d)); return; } const int n = h.sounds(); int i = h.current(); i = i < 0 ? 0 : (i + d + n) % n; h.load (i); }
    static int lockOf (int p) { if (p >= P_MatA && p <= P_Sub) return p == P_Morph ? 4 : 0; if (p >= P_AirT && p <= P_AirD) return 1; if (p >= P_FType && p <= P_FEnv) return 2; if (p >= P_Atk && p <= P_Rel) return 3; if (p >= P_J1 && p <= P_JSmo) return 4; if (p >= P_Tape && p <= P_LoCut) return 5; return -1; }
    bool kept (int p) const { const int l = lockOf (p); return l >= 0 && (lock >> l & 1); }
    void may (int p, float n) { if (! kept (p)) pickN (p, n); }
    void mayPick (int p, int v) { if (! kept (p)) pick (p, v); }
    float rnd() { return (float) (h.random() % 1000) / 1000; }
    void dice()
    {
        auto r = [this] { return rnd(); }; mayPick (P_MatA, (int) (r() * 37.99f)); mayPick (P_MatB, (int) (r() * 37.99f)); may (P_Blur, 0.1f + 0.55f * r()); may (P_Strch, r() < 0.75f ? 0.5f : 0.35f + 0.3f * r()); for (int k = 0; k < 8; ++k) may (P_J1 + k, r()); mayPick (P_JMode, (int) (r() * 2.99f)); mayPick (P_JLen, 1 + (int) (r() * 4.99f));
        may (P_Cut, 0.45f + 0.45f * r()); may (P_JAmt, 0.5f + 0.5f * r()); mayPick (P_AirT, (int) (r() * 7.99f)); may (P_AirL, r() < 0.5f ? 0.0f : 0.5f * r()); may (P_Str, r() < 0.7f ? 0.0f : 0.6f * r()); may (P_Shim, r() < 0.5f ? 0.0f : 0.7f * r());
        // now and then something that speaks at once instead of swelling
        const bool quick = r() < 0.4f; may (P_Atk, quick ? 0.02f + 0.1f * r() : 0.3f + 0.4f * r()); may (P_Dec, 0.3f + 0.5f * r()); may (P_Sus, quick && r() < 0.6f ? 0.1f + 0.4f * r() : 0.7f + 0.3f * r()); may (P_Rel, 0.3f + 0.45f * r()); may (P_Echo, r() < 0.6f ? 0.0f : 0.5f * r()); may (P_Hall, 0.25f + 0.5f * r());
    }
    // the same sound, a little different: every shape and amount moves a bit, and nothing that changes what it is
    void vary() { for (int p = P_Blur; p <= P_LoCut; ++p) { if (isStepped (p) || p == P_JAmt || (p >= P_L1Shape && p <= P_WRate)) continue; const float n = h.get (p); if (n < 0.004f && (p < P_J1 || p > P_J8)) continue; may (p, c01 (n + (rnd() - 0.5f) * (p >= P_J1 && p <= P_J8 ? 0.34f : 0.18f))); } }
    // ---- undo: every control and macro as it was before each thing you did
    static constexpr int NumPast = 48, NumKept = NumParams + NumMacros; float past[NumPast][NumKept], ahead[NumPast][NumKept]; int nUndo = 0, nRedo = 0; unsigned lock = 0;
    void picture (float* o) { for (int p = 0; p < NumParams; ++p) o[p] = h.get (p); for (int m = 0; m < NumMacros; ++m) o[NumParams + m] = h.macro (m); }
    static bool same (const float* a, const float* b) { for (int i = 0; i < NumKept; ++i) if (fabs_ (a[i] - b[i]) > 1.0e-5f) return false; return true; }
    static void push (float (*st)[NumKept], int& n, const float* v) { if (n == NumPast) { for (int k = 1; k < NumPast; ++k) for (int i = 0; i < NumKept; ++i) st[k - 1][i] = st[k][i]; --n; } for (int i = 0; i < NumKept; ++i) st[n][i] = v[i]; ++n; }
    void remember() { float v[NumKept]; picture (v); if (nUndo > 0 && same (past[nUndo - 1], v)) return; push (past, nUndo, v); nRedo = 0; }
    void back (float (*from)[NumKept], int& nf, float (*to)[NumKept], int& nt) { float now[NumKept]; picture (now); while (nf > 0 && same (from[nf - 1], now)) --nf; if (nf == 0) return; push (to, nt, now); --nf; const float* v = from[nf]; for (int p = 0; p < NumParams; ++p) if (fabs_ (now[p] - v[p]) > 1.0e-5f) pickN (p, v[p]); for (int m = 0; m < NumMacros; ++m) if (fabs_ (now[NumParams + m] - v[NumParams + m]) > 1.0e-5f) { h.grabMacro (m, true); h.setMacro (m, v[NumParams + m]); h.grabMacro (m, false); } }
public:
    void undo() { back (past, nUndo, ahead, nRedo); } void redo() { back (ahead, nRedo, past, nUndo); }
private:

    // ---- small parts
    static void num (char* o, float v, int dec) { int n = 0; if (v < 0) { o[n++] = '-'; v = -v; } int k = 1; for (int i = 0; i < dec; ++i) k *= 10; const int t = (int) (v * (float) k + 0.5f); char b[16]; int m = 0, a = t / k; do { b[m++] = (char) ('0' + a % 10); a /= 10; } while (a && m < 12); while (m) o[n++] = b[--m]; if (dec) { o[n++] = '.'; for (int i = dec, q = k / 10; i > 0; --i, q = q > 1 ? q / 10 : 1) o[n++] = (char) ('0' + (t / q) % 10); } o[n] = 0; }
    static void cat (char* o, const char* s) { while (*o) ++o; while (*s) *o++ = *s++; *o = 0; }
    static void choice (int p, int v, char* o) { const char* s = kParams[p].choices; while (v > 0 && *s) if (*s++ == '|') --v; int n = 0; while (*s && *s != '|' && n < 30) o[n++] = *s++; o[n] = 0; }
    void value (int p, char* o) const
    {
        const float v = fromNorm (p, h.get (p)); const char* u = kParams[p].unit; if (kParams[p].choices) { choice (p, (int) v, o); return; }
        switch (u[0]) { case '%': num (o, v * 100, 0); cat (o, "%"); break; case 'H': if (u[2] == '2') { num (o, v, 2); cat (o, " Hz"); } else if (v < 1000) { num (o, v, 0); cat (o, " Hz"); } else { num (o, v / 1000, 1); cat (o, " kHz"); } break; case 'm': if (v < 1000) { num (o, v, 0); cat (o, " ms"); } else { num (o, v / 1000, 1); cat (o, " s"); } break; case 'c': num (o, v, 1); cat (o, " ct"); break; case 'd': num (o, v, 1); cat (o, " dB"); break; case 'n': num (o, v, 0); break; case 'o': if (v > 0) { o[0] = '+'; num (o + 1, v, 0); } else num (o, v, 0); break; default: num (o, v, isStepped (p) ? 0 : 1); cat (o, " st"); }
    }
    void knob (int p, float x, float y, float r, Col col, const char* name = nullptr)
    {
        const float a0 = -2.35f, a1 = 2.35f, n = h.get (p), lv = c01 (h.live (p)); const bool on = over (K_Knob, p), two = kParams[p].min < 0 && ! isStepped (p); const float z = two ? 0 : a0;
        c->arc (x, y, r, a0, a1, 2.2f, Line); const float a = a0 + (a1 - a0) * n; if (fabs_ (a - z) > 0.02f) c->arc (x, y, r, a < z ? a : z, a < z ? z : a, 2.6f, on ? Ink : col);
        const float la = a0 + (a1 - a0) * lv; if (fabs_ (lv - n) > 0.004f) c->dot (x + fsin (la) * (r + 5), y - fcos (la) * (r + 5), 2.0f, col); c->dot (x, y, r - 7, on ? 0x222a40ff : 0x1a2032ff); c->line (x + fsin (a) * (r - 15), y - fcos (a) * (r - 15), x + fsin (a) * (r - 8), y - fcos (a) * (r - 8), 2, Ink);
        char t[40]; t[0] = 0; if (on) value (p, t); c->text (on ? t : name ? name : kParams[p].name, x - 44, y + r + 11, 88, 0, 11.5f, 0, on ? Ink : Dim); zone (K_Knob, p, x - r - 8, y - r - 5, 2 * r + 16, 2 * r + 24);
    }
    void field (int p, float x, float y, float w, Col col, bool arrows = true, int al = 0)      // a menu with its choice in plain sight
    {
        const bool on = hot.kind == K_Menu && hot.id == p; c->rect (x, y, w, 26, 7, on ? 0x222a40ff : 0x1a2032ff); char t[40]; value (p, t); c->text (t, x + (arrows ? 20 : 9), y + 13, w - (arrows ? 40 : 18), al, 12.5f, 1, col); zone (K_Menu, p, x, y, w, 26); if (! arrows) return;
        for (int d = 0; d < 2; ++d) { const float ax = d ? x + w - 11 : x + 11, k = d ? 1.0f : -1.0f; const bool o = hot.kind == K_Step && hot.id == (p * 2 + d); const float q[6] = { ax - 2.5f * k, y + 8.5f, ax + 2.5f * k, y + 13, ax - 2.5f * k, y + 17.5f }; c->poly (q, 3, false, 1.7f, o ? Ink : Faint, o ? Ink : Faint, 0, 0, 1, 0); zone (K_Step, p * 2 + d, d ? x + w - 21 : x, y, 21, 26); }
    }
    void seg (int p, float x, float y, float w, Col col) { int n = (int) (kParams[p].max - kParams[p].min) + 1; const float q = w / (float) n; c->rect (x, y, w, 24, 7, 0x1a2032ff); for (int i = 0; i < n; ++i) { const bool on = stepOf (p) == i; char t[32]; if (kParams[p].choices) choice (p, i, t); else num (t, kParams[p].min + (float) i, 0); if (on) c->rect (x + q * (float) i + 2, y + 2, q - 4, 20, 5, withA (col, 0x38)); c->text (t, x + q * (float) i, y + 12, q, 0, 11.5f, on, on ? Ink : Dim); zone (K_Choice, p * 256 + i, x + q * (float) i, y, q, 24); } }
    void padlock (int i, float x, float y) { const bool on = lock >> i & 1, o = hot.kind == K_Lock && hot.id == i; const Col k = on ? Gold : o ? Ink : Faint; c->arc (x, y - 2, 3.2f, on ? -1.6f : -2.2f, on ? 1.6f : 1.0f, 1.6f, k); c->rect (x - 5, y - 1.5f, 10, 7.5f, 2, k); zone (K_Lock, i, x - 12, y - 12, 24, 24); if (o) { tipAt = { x, y, 0, 0 }; tipS = on ? "Kept by Vary and Surprise me" : "Keep this when you Vary or Surprise"; } }
    Box tipAt { 0, 0, 0, 0 }; const char* tipS = nullptr;
    void tip() { if (tipS == nullptr) return; const float w = 224, xx = clampv (tipAt.x - 20, 8.0f, W - w - 8); c->rect (xx, tipAt.y - 38, w, 23, 6, 0x2a3350ff); c->text (tipS, xx, tipAt.y - 26.5f, w, 0, 11.5f, 0, Ink); tipS = nullptr; }
    void head (const char* t, float x, float y, float w, float hh, Col col) { c->rect (x, y, w, hh, 10, Panel); c->text (t, x + 14, y + 17, w - 20, -1, 12.5f, 1, col); }
    void button (int k, const char* t, float x, float y, float w, bool on, Col col, bool off = false) { const bool o = hot.kind == k && ! off; c->rect (x, y, w, 30, 8, on ? withA (col, 0x40) : o ? 0x222a40ff : 0x171c2bff); c->text (t, x, y + 15, w, 0, 12.5f, 1, off ? Faint : on || o ? Ink : 0xc3c9daff); zone (k, 0, x, y, w, 30); }

    void header()
    {
        c->text ("Longlight", 20, 30, 120, -1, 21, 1, Ink); const int i = h.current(); const float x = 132, w = 396; c->rect (x, 12, w, 36, 10, hot.kind == K_Name ? 0x1f263aff : 0x171c2bff); c->text (i >= 0 ? h.soundName (i) : "Your own", x + 40, 23, w - 80, 0, 14.5f, 1, Ink); c->text (i >= 0 ? h.soundHint (i) : "Changed from where it started", x + 40, 39, w - 80, 0, 11, 0, Dim); zone (K_Name, 0, x + 36, 12, w - 72, 36);
        for (int d = 0; d < 2; ++d) { const float ax = d ? x + w - 18 : x + 18, k = d ? 1.0f : -1.0f; const float q[6] = { ax - 3 * k, 24, ax + 3 * k, 30, ax - 3 * k, 36 }; const bool o = hot.kind == (d ? K_Next : K_Prev); c->poly (q, 3, false, 2, o ? Ink : Ice, o ? Ink : Ice, 0, 0, 1, 0); zone (d ? K_Next : K_Prev, 0, d ? x + w - 36 : x, 12, 36, 36); }
        button (K_Undo, "Undo", 538, 15, 50, false, Ice, nUndo == 0); button (K_Redo, "Redo", 592, 15, 50, false, Ice, nRedo == 0); button (K_Vary, "Vary", 646, 15, 52, false, Gold); button (K_Dice, "Surprise me", 702, 15, 100, false, Gold);
        button (K_Riff, h.riff() ? "Stop" : "Play a chord", 806, 15, 104, h.riff(), Mint); button (K_Save, "Save", 914, 15, 54, false, Ice); const float v = h.get (P_Vol); c->text ("Volume", 1000, 30, 52, 1, 11.5f, 0, Dim); c->arc (1080, 31, 13, -2.35f, 2.35f, 2.2f, Line); c->arc (1080, 31, 13, -2.35f, -2.35f + 4.7f * v, 2.6f, over (K_Knob, P_Vol) ? Ink : Ice); char t[24]; value (P_Vol, t); c->text (t, 1100, 31, 66, -1, 11.5f, 0, Dim); zone (K_Knob, P_Vol, 1060, 12, 104, 38);
    }

    // ---- pictures you drag both ways
    enum { Cloud, Stereo, AirPad, FilterPad, EnsPad, StrPad, EchoPad, HallPad };
    static int padX (int i) { static const int q[8] = { P_Strch, P_Width, P_AirC, P_Cut, P_EnsR, P_StrD, P_EchoF, P_HallS }; return q[i]; }
    static int padY (int i) { static const int q[8] = { P_Blur, P_Spread, P_AirD, P_Res, P_Ens, P_Str, P_Echo, P_Hall }; return q[i]; }
    // the dot, its ghost when something moves it, and what it says. Call after drawing the picture, inside its clip
    void pad (int i, float x, float y, float w, float hh, Col k, const char* nx, const char* ny)
    {
        const bool o = over (K_Pad, i); const float m = 10, px2 = x + m + h.get (padX (i)) * (w - 2 * m), py2 = y + hh - m - h.get (padY (i)) * (hh - 2 * m), lx = x + m + c01 (h.live (padX (i))) * (w - 2 * m), ly = y + hh - m - c01 (h.live (padY (i))) * (hh - 2 * m);
        if (fabs_ (lx - px2) + fabs_ (ly - py2) > 1.5f) { c->line (px2, py2, lx, ly, 1.5f, withA (Ink, 110)); c->dot (lx, ly, 3, Ink); moves (x, y, w, hh); } c->dot (px2, py2, o ? 7.5f : 6, 0x131826ff); c->frame (px2 - 5, py2 - 5, 10, 10, 5, 2, o ? Ink : k); zone (K_Pad, i, x, y, w, hh);
        if (o) { char a[24], b[24], t[80]; value (padX (i), a); value (padY (i), b); t[0] = 0; cat (t, nx); cat (t, " "); cat (t, a); cat (t, "   "); cat (t, ny); cat (t, " "); cat (t, b); const bool low = py2 < y + 24; c->rect (x, low ? y + hh - 20 : y, w, 20, 0, 0x0e1220e0); c->text (t, x + 4, low ? y + hh - 10 : y + 10, w - 8, 0, 11, 1, Ink); }
        else { char t[40]; t[0] = 0; cat (t, "Up: "); cat (t, ny); c->text (t, x + 8, y + 10, w - 16, -1, 10.5f, 0, Dim); t[0] = 0; cat (t, "Across: "); cat (t, nx); c->text (t, x + 8, y + 10, w - 16, 1, 10.5f, 0, Dim); }
    }
    void slab (float x, float y, float w, float hh) { c->rect (x, y, w, hh, 8, 0x0e1220ff); c->clip (x, y, w, hh); }
    void slide (int p, float x, float y, float w, Col k, const char* n = nullptr)
    {
        const float v = h.get (p), l = c01 (h.live (p)); const bool o = over (K_Knob, p), bi = kParams[p].min < 0; c->rect (x, y, w, 22, 7, 0x0e1220ff); c->clip (x, y, w, 22); const float z = bi ? 0.5f : 0.0f, a = minf (z, v), b = maxf (z, v); if (b - a > 0.003f) c->rect (x + w * a, y, maxf (2.0f, w * (b - a)), 22, 3, withA (k, o ? 0x80 : 0x58)); c->unclip();
        if (fabs_ (l - v) > 0.004f) { c->rect (x + w * l - 1, y + 3, 2, 16, 1, Ink); moves (x, y, w, 22); } c->text (n ? n : kParams[p].name, x + 9, y + 11, w - 16, -1, 11.5f, 1, 0xc3c9daff); char t[24]; value (p, t); if (o || w > 120) c->text (t, x + 8, y + 11, w - 16, 1, 11, 0, o ? Ink : Dim); zone (K_Knob, p, x, y, w, 22);
    }

    // ---- the sky
    static constexpr int Cols = 88;
    void profile (int m, float* o, bool other) const
    {
        const float blur = h.get (P_Blur), wide = 1.5f + 5.5f * blur * (0.5f + 0.5f * minf (3.0f, matBlur (m))); (void) other; for (int k = 0; k < Cols; ++k) o[k] = 0; const float str = 1 + 0.16f * (h.get (P_Strch) * 2 - 1);
        for (int q = 1; q <= 60; ++q) { const float f = 110 * fpow (matRatio (m, q), str), a = matAmp (m, q, f), x = (flog2 (f / 48)) / 8.2f * Cols; if (a < 0.003f || x < 0 || x > Cols + 4) continue; const int c0 = clampv ((int) (x - 3 * wide), 0, Cols - 1), c1 = clampv ((int) (x + 3 * wide), 0, Cols - 1); const float g = fsqrt (a); for (int k = c0; k <= c1; ++k) { const float d = ((float) k - x) / wide; o[k] += g * fexp (-d * d) * 0.55f; } }
        float pk = 0.05f; for (int k = 0; k < Cols; ++k) pk = maxf (pk, o[k]); for (int k = 0; k < Cols; ++k) o[k] /= pk;
    }
    void skyView (float dt)
    {
        if (h.level() > 0.0005f || glowL > 0.01f) moves (16, 62, W - 32, 236);
        const float x = 16, y = 62, w = W - 32, hh = 236, base = y + hh - 38; c->rect (x, y, w, hh, 12, 0x0e1220ff); c->clip (x, y, w, hh);
        const int a = stepOf (P_MatA), b = stepOf (P_MatB); const float key = (float) (a * 40 + b) + h.get (P_Blur) * 7 + h.get (P_Strch) * 3; if (key != profKey) { profKey = key; profile (a, pa, false); profile (b, pb, true); }
        const float m = c01 (h.live (P_Morph)), cut = fromNorm (P_Cut, c01 (h.live (P_Cut))), lev = clampv (h.level() * 1.8f, 0.0f, 1.0f); glowL += (lev - glowL) * minf (1.0f, dt * 8); const Col tint = mixc (Ice, Rose, m); const int ft = stepOf (P_FType);
        for (const auto& s : star) { const float tw = 0.5f + 0.5f * fsin (time * (0.4f + s[2]) + s[0] * 40); c->dot (x + s[0] * w, y + s[1] * hh * 0.7f, s[2], withA (Ink, (int) (30 + 60 * tw))); }
        hist += dt; if (hist > 0.3f) { hist = 0; for (int l = 3; l > 0; --l) for (int k = 0; k < Cols; ++k) sky[l][k] = sky[l - 1][k]; }
        for (int k = 0; k < Cols; ++k)
        {
            const float f = 48 * exp2_ (8.2f * (float) k / Cols), lo = 1 / fsqrt (1 + fpow (f / cut, ft == 1 ? 3.0f : 5.0f)), up = 1 / fsqrt (1 + fpow (cut / f, 4)); const float flt = ft == 3 ? up : ft == 2 ? 2 * lo * up : lo; const float u = (0.03f + pa[k]), v = (0.03f + pb[k]); const float q = fpow (u, 1 - m) * fpow (v, m) - 0.03f; const float t = maxf (0.0f, q) * (0.1f + 0.9f * flt) * (0.42f + 0.58f * glowL) * (1 + 0.10f * fsin (time * 0.9f + (float) k * 0.35f) + 0.06f * fsin (time * 1.7f - (float) k * 0.21f)); sky[0][k] += (t - sky[0][k]) * minf (1.0f, dt * 7 + (dt == 0 ? 1.0f : 0.0f));
        }
        // curtains of light: the oldest at the back, higher and fainter
        for (int l = 3; l >= 0; --l)
        {
            float q[(Cols + 2) * 2]; const float by = base - (float) l * 13, top = y + 10; float hi = by; for (int k = 0; k < Cols; ++k) { const float px2 = x - 6 + (w + 12) * (float) k / (Cols - 1), s = sway (k, l); const float yy = by - sky[l][k] * (196 - 20 * (float) l) + s; q[k * 2] = px2; q[k * 2 + 1] = yy < top ? top : yy; hi = minf (hi, q[k * 2 + 1]); } q[Cols * 2] = x + w + 6; q[Cols * 2 + 1] = by + 14; q[Cols * 2 + 2] = x - 6; q[Cols * 2 + 3] = by + 14;
            const Col cc = mixc (tint, 0x6a5cffff, 0.22f * (float) l); const int al = l == 0 ? 0x8c : 0x4a - l * 0x0c; c->poly (q, Cols + 2, true, 0, withA (cc, al), withA (cc, 4), 0, hi, 0, by + 14); if (l == 0) { c->poly (q, Cols, false, 1.6f, withA (Ink, 200), withA (tint, 200), x, 0, x + w, 0); for (int k = 2; k < Cols; k += 3) { const float vy = q[k * 2 + 1]; if (by - vy > 6) { const float ln[4] = { q[k * 2], vy, q[k * 2], by + 6 }; c->poly (ln, 2, false, 1, withA (Ink, 70), withA (tint, 0), 0, vy, 0, by + 6); } } }
        }
        c->rect (x, y + hh - 38, w, 38, 0, 0x0e1220ee); c->unclip(); zone (K_Sky, 0, x, y, w, hh - 38); if (over (K_Sky, 0)) { char t[40], u[40]; value (P_Morph, t); value (P_Cut, u); char o[96]; o[0] = 0; cat (o, "Morph "); cat (o, t); cat (o, "    Cutoff "); cat (o, u); c->text (o, x + 14, y + 18, 300, -1, 12, 1, Ink); } else c->text ("Drag across to morph, up to open the filter", x + 14, y + 18, 400, -1, 11.5f, 0, Faint);
        // from, to, and where you are between them
        const float ry = y + hh - 19, rx0 = x + 190, rx1 = x + w - 190; field (P_MatA, x + 10, ry - 13, 166, Ice); field (P_MatB, x + w - 176, ry - 13, 166, Rose); const float rl[4] = { rx0, ry, rx1, ry }; c->poly (rl, 2, false, 2, withA (Ice, 150), withA (Rose, 150), rx0, 0, rx1, 0);
        const float sx = rx0 + (rx1 - rx0) * h.get (P_Morph), lx = rx0 + (rx1 - rx0) * m; c->frame (sx - 5, ry - 5, 10, 10, 5, 1.5f, Dim); c->dot (lx, ry, 9, withA (tint, 60)); c->dot (lx, ry, 5, Ink);
    }
    float sway (int k, int l) const { return 5 * fsin (time * 0.35f + (float) k * 0.09f + (float) l * 1.3f) + 3 * fsin (time * 0.21f - (float) k * 0.05f); }

    // ---- the journey
    void journeyView()
    {
        const float x = 16, y = 306, w = W - 32, hh = 104; c->rect (x, y, w, hh, 10, Panel); c->text ("Journey", x + 14, y + 20, 100, -1, 13.5f, 1, Gold); padlock (4, x + 140, y + 20); c->text ("where the morph goes", x + 14, y + 37, 150, -1, 11, 0, Faint); field (P_JLen, x + 12, y + 46, 140, Ink); field (P_JMode, x + 12, y + 74, 140, Ink);
        const float gx = x + 174, gw = w - 174 - 92, gy = y + 10, gh = hh - 20; jBox[0] = gx; jBox[1] = gy; jBox[2] = gw; jBox[3] = gh; for (int i = 0; i < 8; ++i) { const float q = gx + 8 + (gw - 16) * (float) i / 7; c->line (q, gy, q, gy + gh, 1, 0x1d2436ff); }
        float v[8]; for (int i = 0; i < 8; ++i) v[i] = h.get (P_J1 + i); const float cv = h.get (P_JSmo); float q[100 * 2 + 4]; for (int i = 0; i < 100; ++i) { const float t = (float) i / 99; float s = t * 7; const int k = clampv ((int) s, 0, 6); s -= (float) k; const float sm = s * s * (3 - 2 * s); s += (sm - s) * cv; q[i * 2] = gx + 8 + (gw - 16) * t; q[i * 2 + 1] = gy + gh - 10 - (v[k] + (v[k + 1] - v[k]) * s) * (gh - 20); }
        q[200] = gx + gw - 8; q[201] = gy + gh; q[202] = gx + 8; q[203] = gy + gh; c->poly (q, 102, true, 0, withA (Gold, 40), withA (Gold, 2), 0, gy, 0, gy + gh); c->poly (q, 100, false, 2, Gold, Gold, 0, 0, 1, 0);
        if (h.level() > 0.0005f) moves (gx, gy, gw, gh); const float at = c01 (h.journeyAt()), px2 = gx + 8 + (gw - 16) * at; c->line (px2, gy, px2, gy + gh, 1, withA (Ink, 90)); c->dot (px2, gy + gh - 10 - c01 (h.src (S_Journey)) * (gh - 20), 4, Ink);
        for (int i = 0; i < 8; ++i) { const float nx = gx + 8 + (gw - 16) * (float) i / 7, ny = gy + gh - 10 - v[i] * (gh - 20); const bool o = over (K_Node, i); c->dot (nx, ny, o ? 7.0f : 5.5f, 0x131826ff); c->frame (nx - (o ? 6 : 4.5f), ny - (o ? 6 : 4.5f), o ? 12.0f : 9.0f, o ? 12.0f : 9.0f, 6, 2, o ? Ink : Gold); zone (K_Node, i, nx - 24, gy, 48, gh); }
        knob (P_JAmt, x + w - 44, y + 42, 23, Gold, "Moves morph");
    }

    void macros()
    {
        const float x = 16, y = 418, w = W - 32, q = w / 8; c->rect (x, y, w, 84, 10, Panel);
        for (int m = 0; m < 8; ++m) { const float cx = x + q * ((float) m + 0.5f), cy = y + 34, v = h.macro (m), a = -2.35f + 4.7f * v; const bool on = over (K_Macro, m); const Col col = mixc (Ice, Rose, (float) m / 7); c->arc (cx, cy, 25, -2.35f, 2.35f, 3, Line); if (v > 0.003f) c->arc (cx, cy, 25, -2.35f, a, 3.4f, on ? Ink : col); c->dot (cx, cy, 18, on ? 0x222a40ff : 0x1a2032ff); char t[16]; num (t, v * 100, 0); if (v > 0.003f || on) c->text (t, cx - 20, cy, 40, 0, 12, 1, on ? Ink : 0xc3c9daff); else c->line (cx + fsin (a) * 9, cy - fcos (a) * 9, cx + fsin (a) * 15, cy - fcos (a) * 15, 2, Faint); c->text (h.macroName (m), cx - 60, y + 71, 120, 0, 12.5f, 1, on ? Ink : 0xc3c9daff); zone (K_Macro, m, cx - q / 2, y, q, 84); }
    }

    // ---- everything else
    void panel()
    {
        static const char* const tn[3] = { "Sound", "Movement", "Space" }; const float y = 512; for (int i = 0; i < 3; ++i) { const float x = 16 + 104 * (float) i; const bool on = tab == i; c->rect (x, y, 98, 26, 8, on ? 0x2a3350ff : 0x131826ff); c->text (tn[i], x, y + 13, 98, 0, 12.5f, 1, on ? Ink : Dim); zone (K_Tab, i, x, y, 98, 26); }
        // one key plays a chord, and the whole sound can breathe with the beat
        { const bool on = stepOf (P_Chord) > 0; c->text ("One key plays", 340, y + 13, 92, -1, 12, 1, on ? Gold : Dim); field (P_Chord, 434, y, 118, on ? Gold : Dim); c->text ("in", 554, y + 13, 20, 0, 12, 0, Dim); field (P_KeyR, 576, y, 76, on ? Ink : Dim); field (P_Scale, 658, y, 92, on ? Ink : Dim); slide (P_Strum, 756, y + 2, 126, on ? Gold : Faint); slide (P_Pump, 906, y + 2, 140, Mint); field (P_PumpR, 1052, y, 112, h.get (P_Pump) > 0.003f ? Mint : Dim); }
        if (tab == 0) soundTab (y + 34); else if (tab == 1) moveTab (y + 34); else spaceTab (y + 34);
    }
    void soundTab (float y)
    {
        const float hh = H - y - 14, ph = 96, py2 = y + 32;
        // Body: how thick each partial is, and where the layers sit
        head ("Body", 16, y, 342, hh, Ice); padlock (0, 342, y + 16);
        { const float x = 26, w = 158; slab (x, py2, w, ph); const float blur = h.live (P_Blur), str = 1 + 0.16f * (h.live (P_Strch) * 2 - 1); for (int n = 1; n < 12; ++n) { const float at = x + 12 + 13.0f * (fpow ((float) n, str) - 0.3f), a = 1 / (1 + 0.28f * (float) (n - 1)), wd = 1.2f + blur * blur * 26, hi = (ph - 30) * a * (1 - 0.45f * blur); const float q[6] = { at - wd, py2 + ph - 8, at, py2 + ph - 8 - hi, at + wd, py2 + ph - 8 }; c->poly (q, 3, true, 0, withA (Ice, 150), withA (Ice, 20), 0, py2 + ph - 8 - hi, 0, py2 + ph); } pad (Cloud, x, py2, w, ph, Ice, "Stretch", "Blur"); c->unclip(); }
        { const float x = 192, w = 156; slab (x, py2, w, ph); const int n = stepOf (P_Layers) + 1; const float wd = h.live (P_Width), sp = h.live (P_Spread); for (int k = 0; k < n; ++k) { const float pos = n == 1 ? 0 : 2 * (float) k / (float) (n - 1) - 1, cx = x + w / 2 + pos * wd * (w / 2 - 24), cy = py2 + ph / 2 + (k & 1 ? 1.0f : -1.0f) * sp * 26 + 2 * fsin (time * (1 + (float) k * 0.3f) + (float) k); c->dot (cx, cy, 15, withA (mixc (Ice, Rose, (float) k / 3), 40)); c->dot (cx, cy, 7, withA (mixc (Ice, Rose, (float) k / 3), 190)); } pad (Stereo, x, py2, w, ph, Ice, "Width", "Spread"); c->unclip(); }
        const float r1 = py2 + ph + 8, r2 = r1 + 28; slide (P_Sub, 26, r1, 158, Ice); c->text ("Layers", 194, r1 + 11, 40, -1, 11, 0, Dim); seg (P_Layers, 236, r1, 112, Ice); seg (P_Mode, 26, r2, 158, Ice); c->text ("Octave", 194, r2 + 11, 40, -1, 11, 0, Dim); seg (P_Oct, 236, r2, 112, Ice);
        // Air: bright to the right, busy at the top
        head ("Air", 366, y, 200, hh, Mint); padlock (1, 550, y + 16); field (P_AirT, 376, y + 32, 180, Mint);
        { const float x = 376, w = 180, ay = y + 64, ah = ph - 12; slab (x, ay, w, ah); const float d = h.live (P_AirD), t = h.live (P_AirC), lv = h.live (P_AirL); const int n = 10 + (int) (d * 60); Rng r; r.s = 991; for (int i = 0; i < n; ++i) { const float a = 0.5f + 0.5f * r.next(), b = 0.5f + 0.5f * r.next(), e = wrap01 (a + time * (0.02f + 0.05f * b)); c->dot (x + e * w, ay + ah * (1 - t * 0.7f) * (0.2f + 0.8f * b) + 6, 0.8f + 1.6f * b * (1 - 0.5f * t), withA (Mint, (int) ((40 + 170 * lv) * (0.4f + 0.6f * b)))); } pad (AirPad, x, ay, w, ah, Mint, "Tone", "Density"); c->unclip(); if (lv > 0.01f && h.level() > 0.0005f) moves (x, ay, w, ah); }
        slide (P_AirL, 376, r2, 180, Mint, "Level"); 
        // Filter
        head ("Filter", 574, y, 260, hh, Rose); padlock (2, 672, y + 17); field (P_FType, 690, y + 5, 134, Rose);
        { const float x = 584, w = 240; slab (x, py2, w, ph); const int ft = stepOf (P_FType); float q[2 * 82]; for (int i = 0; i < 80; ++i) { const float n = c01 (((float) i / 79 * w - 10) / (w - 20)), hz = fromNorm (P_Cut, n); q[i * 2] = x + w * (float) i / 79; q[i * 2 + 1] = maxf (py2 + 3, py2 + ph - 5 - clampv (fpow (resp (ft, hz), 0.6f), 0.0f, 2.0f) * ph * 0.46f); } q[160] = x + w; q[161] = py2 + ph; q[162] = x; q[163] = py2 + ph; c->poly (q, 82, true, 0, withA (Rose, 70), withA (Rose, 6), 0, py2, 0, py2 + ph); c->poly (q, 80, false, 2.2f, Rose, Rose, 0, 0, 1, 0); pad (FilterPad, x, py2, w, ph, Rose, ft == 4 ? "Vowel" : "Cutoff", "Peak"); c->unclip(); }
        slide (P_FEnv, 584, r1, 240, Rose, "Opens with the note"); slide (P_Track, 584, r2, 240, Rose, "Follows the keys");
        // Shape
        head ("Shape", 842, y, 322, hh, Gold); padlock (3, 1148, y + 16); const float ex = 862, ew = 282, ey = y + 42, eh = ph - 20; c->rect (852, py2, 302, ph, 8, 0x0e1220ff); const float A = 8 + 78 * h.get (P_Atk), D = 12 + 66 * h.get (P_Dec), S = h.get (P_Sus), R = 12 + 86 * h.get (P_Rel); float q[2 * 30]; int n = 0; const auto pt = [&] (float a, float b) { q[n * 2] = ex + a; q[n * 2 + 1] = ey + eh * (1 - b); ++n; };
        pt (0, 0); pt (A, 1); for (int i = 1; i <= 10; ++i) pt (A + D * (float) i / 10, S + (1 - S) * fexp (-4 * (float) i / 10)); pt (ew - R, S); for (int i = 1; i <= 10; ++i) pt (ew - R + R * (float) i / 10, S * fexp (-4 * (float) i / 10)); const int m = n; pt (ew, 0); pt (0, 0); c->poly (q, n, true, 0, withA (Gold, 60), withA (Gold, 4), 0, ey, 0, ey + eh); c->poly (q, m, false, 2.2f, Gold, Gold, 0, 0, 1, 0);
        { const float l = h.src (S_Env); if (l > 0.002f || envWas > 0.002f) { if (l > envWas + 1.0e-4f && l > S + 0.01f) envGo = 1; else if (l < envWas - 1.0e-5f) envGo = S > 0.002f && l < S - 0.004f ? 3 : 2; const float f = (l - S) / maxf (1 - S, 0.01f), at = envGo == 1 ? A * l : envGo == 3 ? ew - R + R * c01 (-flog2 (maxf (l / maxf (S, 0.01f), 0.001f)) * 0.1733f) : f < 0.02f ? (A + D + ew - R) / 2 : A + D * c01 (-flog2 (maxf (f, 0.001f)) * 0.1733f); c->line (ex + at, ey + eh, ex + at, ey + eh * (1 - l), 1.5f, withA (Ink, 80)); c->dot (ex + at, ey + eh * (1 - l), 4, Ink); envWas = l; moves (852, py2, 302, ph); } }
        const float nx[4] = { ex + A, ex + A + D, (ex + A + D + ex + ew - R) / 2, ex + ew - R }, ny[4] = { ey, ey + eh * (1 - S), ey + eh * (1 - S), ey + eh * (1 - S) }; for (int i = 0; i < 4; ++i) { const bool o = over (K_Env, i); if (i != 2) { c->dot (nx[i], ny[i], o ? 7 : 5.5f, Panel); c->frame (nx[i] - 4.5f, ny[i] - 4.5f, 9, 9, 5, 2, o ? Ink : Gold); } zone (K_Env, i, nx[i] - 14, ey - 8, 28, eh + 16); }
        static const int ep[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; for (int i = 0; i < 4; ++i) { const float cx = 852 + 37.5f + 75.5f * (float) i; char t[24]; value (ep[i], t); const bool o = over (K_Knob, ep[i]) || over (K_Env, i); c->text (t, cx - 36, r1 + 5, 72, 0, 12.5f, 1, o ? Ink : 0xc3c9daff); c->text (kParams[ep[i]].name, cx - 36, r1 + 20, 72, 0, 10.5f, 0, Dim); zone (K_Knob, ep[i], cx - 36, r1 - 4, 72, 32); }
        slide (P_VelAmt, 852, r2 + 4, 96, Gold); slide (P_Glide, 955, r2 + 4, 96, Gold); slide (P_Pitch, 1058, r2 + 4, 96, Gold);
    }
    float resp (int t, float hz) const
    {
        const float fc = fromNorm (P_Cut, c01 (h.live (P_Cut))), rs = h.live (P_Res), r = hz / fc, q = 0.6f + 9 * rs * rs * rs + 1.5f * rs, d = fsqrt ((1 - r * r) * (1 - r * r) + r * r / (q * q));
        if (t == 0) return 1 / (d * fsqrt ((1 - r * r) * (1 - r * r) + r * r / 0.42f)); if (t == 1) return 1 / d; if (t == 2) return r / (q * d) * 1.3f; if (t == 3) return r * r / d;
        static const float F[5][3] = { { 320, 800, 2300 }, { 450, 880, 2500 }, { 760, 1250, 2600 }, { 560, 1850, 2550 }, { 310, 2250, 3000 } }; const float vp = clampv (flog2 (fc / 200) * 0.75f, 0.0f, 4.0f); const int a = clampv ((int) vp, 0, 3); const float f = vp - (float) a; float y = 0.08f; for (int k = 0; k < 3; ++k) { const float z = flog2 (hz / (F[a][k] + (F[a + 1][k] - F[a][k]) * f)) * 3.4f; y += fexp (-z * z) * (k ? 0.75f : 1.1f); } return y;
    }
    float envWas = 0; int envGo = 2;
    static float lfoAt (int s, float p) { switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: { static const float r[8] = { 0.3f, -0.7f, 0.8f, -0.2f, 0.5f, -0.9f, 0.1f, 0.6f }; return r[(int) (p * 7.99f)]; } default: return 0.6f * fsin (p * kTau) + 0.4f * fsin (p * kTau * 3 + 1); } }
    void moveTab (float y)
    {
        const float hh = H - y - 14; moves (16, y, 510, 100); for (int l = 0; l < 2; ++l)
        {
            const float x = 16 + 190 * (float) l; const int o = l ? P_L2Shape - P_L1Shape : 0; head (l ? "LFO 2" : "LFO 1", x, y, 182, hh, l ? Rose : Ice); float q[120]; for (int i = 0; i < 60; ++i) { q[i * 2] = x + 14 + 154 * (float) i / 59; q[i * 2 + 1] = y + 62 - 22 * lfoAt (stepOf (P_L1Shape + o), (float) i / 60); } c->poly (q, 60, false, 2, l ? Rose : Ice, l ? Rose : Ice, 0, 0, 1, 0); c->dot (x + 14 + 154 * c01 (h.lfoPos (l)), y + 62 - 22 * clampv (h.src (S_L1 + l), -1.0f, 1.0f), 4, Ink);
            field (P_L1Shape + o, x + 12, y + 96, 158, Ink); field (P_L1Sync + o, x + 12, y + 126, 158, Ink); if (stepOf (P_L1Sync + o) == 0) { const float v = h.get (P_L1Hz + o); c->rect (x + 14, y + 172, 92, 4, 2, Line); c->rect (x + 14, y + 172, 92 * v, 4, 2, l ? Rose : Ice); c->dot (x + 14 + 92 * v, y + 174, 5, Ink); char t[24]; value (P_L1Hz + o, t); c->text (t, x + 112, y + 174, 60, -1, 11.5f, 0, Dim); zone (K_Knob, P_L1Hz + o, x + 8, y + 160, 166, 26); }
        }
        head ("Wander", 396, y, 130, hh, Mint); for (int i = 47; i > 0; --i) trail[i] = trail[i - 1]; trail[0] = h.src (S_Wander); float q[96]; for (int i = 0; i < 48; ++i) { q[i * 2] = 512 - 102 * (float) i / 47; q[i * 2 + 1] = y + 62 - 22 * clampv (trail[i], -1.0f, 1.0f); } c->poly (q, 48, false, 1.8f, Mint, withA (Mint, 20), 512, 0, 410, 0); c->dot (512, q[1], 3.5f, Ink); knob (P_WRate, 461, y + 130, 22, Mint, "Speed");
        head ("What moves what", 534, y, 630, hh, Ink); for (int m = 0; m < 8; ++m)
        {
            const float x = 546 + 308 * (float) (m / 4), yy = y + 34 + 38 * (float) (m % 4); const int p = P_Mod1 + m * 3; const bool on = stepOf (p) > 0 && stepOf (p + 1) > 0; field (p, x, yy, 92, on ? Gold : Faint, false); c->text (">", x + 92, yy + 13, 14, 0, 12, 1, Faint); field (p + 1, x + 106, yy, 92, on ? Ink : Faint, false);
            const float v = h.get (p + 2), bx = x + 208, bw = 54; c->rect (bx, yy + 11, bw, 4, 2, Line); const float mid = bx + bw / 2, vx = bx + bw * v; c->rect (vx < mid ? vx : mid, yy + 11, fabs_ (vx - mid), 4, 2, on ? Gold : Faint); c->dot (vx, yy + 13, 5, on ? Ink : Dim); if (over (K_Knob, p + 2)) { char t[24]; value (p + 2, t); c->text (t, bx - 6, yy + 27, bw + 12, 0, 10.5f, 0, Ink); } zone (K_Knob, p + 2, bx - 5, yy, bw + 10, 26); if (on) { const bool o = hot.kind == K_Clear && hot.id == m; c->line (x + 276, yy + 9, x + 284, yy + 17, 1.6f, o ? Ink : Faint); c->line (x + 284, yy + 9, x + 276, yy + 17, 1.6f, o ? Ink : Faint); zone (K_Clear, m, x + 268, yy, 26, 26); }
        }
    }
    void spaceTab (float y)
    {
        const float hh = H - y - 14; head ("Tape", 16, y, 96, hh, Gold); knob (P_Tape, 64, y + 78, 27, Gold, "Wear"); c->text ("drift and", 16, y + 140, 96, 0, 11, 0, Faint); c->text ("soft edges", 16, y + 155, 96, 0, 11, 0, Faint);
        const float py2 = y + 32, ph = 100, r1 = py2 + ph + 8; const bool going = h.level() > 0.0003f; const auto wob = [&] (float x, float w, int n, float amp_, float rate, Col k) { for (int v = 0; v < n; ++v) { float q[2 * 40]; for (int i = 0; i < 40; ++i) { const float u = (float) i / 39; q[2 * i] = x + u * w; q[2 * i + 1] = py2 + ph / 2 + ((float) v - 0.5f * (float) (n - 1)) * 15 + amp_ * 13 * fsin (u * 7 + (float) v * 2.1f + time * rate); } c->poly (q, 40, false, 2, withA (k, 210 - 50 * v), withA (k, 210 - 50 * v), 0, 0, 1, 0); } };
        head ("Ensemble", 120, y, 170, hh, Ice); { const float x = 130, w = 150; slab (x, py2, w, ph); wob (x, w, 3, h.live (P_Ens), 0.6f + 3 * h.live (P_EnsR), Ice); pad (EnsPad, x, py2, w, ph, Ice, "Rate", "Amount"); c->unclip(); if (going && h.get (P_Ens) > 0.01f) moves (x, py2, w, ph); } c->text ("Three slow copies", 120, r1 + 12, 170, 0, 11, 0, Faint);
        head ("Resonance", 298, y, 196, hh, Mint); { const float x = 308, w = 176; slab (x, py2, w, ph); const float a = h.live (P_Str), rg = h.live (P_StrD); for (int v = 0; v < 4; ++v) { float q[2 * 40]; const float yy = py2 + 20 + 20 * (float) v; for (int i = 0; i < 40; ++i) { const float u = (float) i / 39; q[2 * i] = x + 6 + u * (w - 12); q[2 * i + 1] = yy + a * 7 * fsin (u * kPi) * fsin (time * (9 + 4 * (float) v)) * (going ? 0.4f + 0.6f * rg : 0.15f); } c->poly (q, 40, false, 1.6f, withA (Mint, 90 + (int) (130 * a)), withA (Mint, 60 + (int) (130 * rg)), x, 0, x + w, 0); } pad (StrPad, x, py2, w, ph, Mint, "Ring", "Amount"); c->unclip(); if (going && a > 0.01f) moves (x, py2, w, ph); } c->text ("Tuned to", 308, r1 + 12, 60, -1, 11, 0, Dim); field (P_StrC, 364, r1, 120, Mint);
        head ("Echo", 502, y, 196, hh, Rose); { const float x = 512, w = 176; slab (x, py2, w, ph); const float a = h.live (P_Echo), fb = fromNorm (P_EchoF, c01 (h.live (P_EchoF))), st = 12 + 5.5f * (float) stepOf (P_EchoT); float g2 = 0.15f + 0.85f * a; for (int v = 0; v < 24; ++v) { const float ex = x + 14 + st * (float) v; if (ex > x + w - 6 || g2 < 0.02f) break; c->rect (ex - 2, py2 + ph - 6 - g2 * (ph - 26), 4, g2 * (ph - 26), 2, withA (Rose, v ? 190 : 255)); g2 *= fb; } pad (EchoPad, x, py2, w, ph, Rose, "Repeats", "Amount"); c->unclip(); } c->text ("Time", 512, r1 + 12, 60, -1, 11, 0, Dim); field (P_EchoT, 560, r1, 128, Rose);
        head ("Hall", 706, y, 358, hh, Ice); { const float x = 716, w = 338; slab (x, py2, w, ph); const float a = h.live (P_Hall), sz = h.live (P_HallS), dk = h.live (P_HallD), sh = h.live (P_Shim); Rng r; r.s = 4411; for (int v = 0; v < 110; ++v) { const float u = (float) v / 109, e = fexp (-u * (7 - 6 * sz)), q = 0.55f + 0.45f * r.next(), hi = (ph - 24) * e * (0.12f + 0.88f * a) * (0.35f + 0.65f * q); c->rect (x + 4 + u * (w - 8), py2 + ph - 5 - hi, 2, hi, 1, withA (mixc (mixc (Ice, 0x4a5f9aff, dk * 0.8f), Rose, sh * u), 170)); } pad (HallPad, x, py2, w, ph, Ice, "Size", "Amount"); c->unclip(); } slide (P_Shim, 716, r1, 165, Rose); slide (P_HallD, 889, r1, 165, Ice);
        { const bool on = h.get (P_Freeze) > 0.5f, o = hot.kind == K_Toggle; c->rect (716, r1 + 28, 338, 24, 8, on ? withA (Ice, 0x50) : o ? 0x222a40ff : 0x1a2032ff); c->text (on ? "Frozen. Whatever was in the hall stays there" : "Freeze the hall", 716, r1 + 40, 338, 0, 12.5f, 1, on ? Ink : 0xc3c9daff); zone (K_Toggle, P_Freeze, 716, r1 + 28, 338, 24); }
        head ("Low cut", 1072, y, 92, hh, Ink); padlock (5, 1150, y + 16); knob (P_LoCut, 1118, y + 78, 24, 0xc3c9daff, "Below");
    }

    // ---- lists
    void popup()
    {
        const int n = (int) (kParams[menu].max - kParams[menu].min) + 1, cols = n > 24 ? 3 : n > 12 ? 2 : 1, rows = (n + cols - 1) / cols; const float cw = 136, w = cw * (float) cols + 12, hh = 25 * (float) rows + 12; float x = minf (menuX, W - w - 10), y = menuY; if (y + hh > H - 8) y = maxf (8.0f, menuY - hh - 34);
        zone (K_None, 0, 0, 0, W, H); c->rect (x - 1, y - 1, w + 2, hh + 2, 11, 0x3a4464ff); c->rect (x, y, w, hh, 10, 0x171c2bff); for (int i = 0; i < n; ++i) { const float xx = x + 6 + cw * (float) (i / rows), yy = y + 6 + 25 * (float) (i % rows); const bool on = stepOf (menu) == i, o = hot.kind == K_Item && hot.id == i; if (on || o) c->rect (xx, yy, cw, 25, 6, o ? 0x2a3350ff : 0x1f263aff); char t[40]; if (kParams[menu].choices) choice (menu, i, t); else num (t, kParams[menu].min + (float) i, 0); c->text (t, xx + 10, yy + 12.5f, cw - 14, -1, 12.5f, on, on ? Gold : Ink); zone (K_Item, i, xx, yy, cw, 25); }
    }

    Host& h; Canvas* c = nullptr; Zone zones[420]; int nz = 0; Zone hot, act; bool dragging = false, moved = false, browsing = false; menu::Menu<Ui> list_ { *this }; mutable int peekI = -1; mutable float peekV[NumParams]; float mx = -1, my = -1, px = 0, py = 0, acc = 0, acc2 = 0, scroll = 0, time = 0, hist = 0, glowL = 0, menuX = 0, menuY = 0, jBox[4] = { 0, 0, 1, 100 }, profKey = -1;
    int menu = -1, tab = 0, unused_ = 0; float pa[Cols] = {}, pb[Cols] = {}, sky[4][Cols], star[46][3], trail[48] = {};
};
} // namespace high
