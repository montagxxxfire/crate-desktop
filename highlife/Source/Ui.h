// Highlife's window. It draws through Canvas and talks through Host, so the plug-in and the browser share every pixel of it.
// The ridge at the top is the sound: every line is a moment of it. Under it, what makes the sound, what it does to your notes, and the phrase.
#pragma once
#include "Engine.h"
#include "Presets.h"

#include "PresetMenu.h"

namespace hil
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
    float W = 1280, H = 880;
    explicit Ui (Host& host) : h (host) { for (auto& l : ridge) for (auto& x : l) x = 0; }
    struct Box { float x, y, w, h; }; Box moving[64]; int nMoving = 0;      // what is moving by itself, so the plug-in can redraw only that
    void layout (bool) {}
    enum { Shift = 1, Alt = 2 };
    bool hit (float x, float y) const { return find (x, y) >= 0; }
    bool soft (float x, float y) const { const int i = find (x, y); if (i < 0) return true; const int k = zones[i].kind; return k != K_Knob && k != K_Macro && k != K_List && k != K_Sound && k != K_Env && k != K_Pad && k != K_Cell && k != K_Force; }
    // ---- what the sound list asks for
    int mCount() const { return h.sounds(); } const char* mName (int i) const { return h.soundName (i); } const char* mHint (int i) const { return h.soundHint (i); } int mGroup (int i) const { return h.soundGroup (i); } int mGroups() const { return NumGroups; } const char* mGroupName (int g) const { return g < NumGroups ? kGroups[g].name : "Mine"; } bool mMine (int i) const { return i >= NumPresets; } bool mFav (int i) const { return h.fav (i); } void mSetFav (int i, bool o) { h.setFav (i, o); } int mCurrent() const { return h.current(); } void mLoad (int i) { h.load (i); } void mForget (int i) { h.forget (i); }
    int mTags() const { return 9; } const char* mTagName (int k) const { static const char* const n[9] = { "Bright", "Dark", "Short", "Long", "Wide", "Struck", "Phrase", "Echoes", "Mono" }; return n[k]; }
    const float* peek (int i) const { if (peekI != i) { peekI = i; loadPreset (i, peekV); } return peekV; }
    bool mTagged (int i, int k) const
    {
        if (mMine (i)) return false; const float* q = peek (i); switch (k) { case 0: return q[P_Cut] >= 5500 || q[P_AirA] > 0.25f; case 1: return q[P_Cut] <= 1300; case 2: return q[P_Sus] < 0.06f && q[P_Dec] < 700; case 3: return q[P_Rel] >= 900; case 4: return q[P_AWid] > 0.6f && q[P_AUni] > 3.5f; case 5: return q[P_KLev] > 0.25f; case 6: return q[P_Phr] > 0.5f; case 7: return q[P_Echo] > 0.2f; default: return q[P_Mode] < 1.5f; }
    }
    void mArt (int i, float x, float y, float w, float hh, Col k, bool big)
    {
        if (mMine (i)) { c->dot (x + w / 2, y + hh / 2, big ? 12 : 4, k); return; } const float* q = peek (i);
        if (q[P_Phr] > 0.5f) { const int n = (int) q[P_PLen]; for (int s = 0; s < n; ++s) { const int r = (int) q[P_S1 + s * 3]; if (r < 1) continue; const float ww = w / 16; c->rect (x + ww * (float) s, y + hh - hh * (float) minf (8, (float) r) / 8.5f, maxf (1.5f, ww - 1), big ? 5.0f : 2.2f, 1, k); } return; }
        // a few cycles of it, fading the way it does
        const int N = big ? 120 : 44; float v[2 * 120]; const int a = (int) q[P_AWave], b = (int) q[P_BWave]; const float fall = q[P_Sus] < 0.5f ? 4.5f * (1 - q[P_Sus]) * minf (1.0f, 700 / (q[P_Dec] + 100)) + 0.6f : 0.0f;
        for (int n = 0; n < N; ++n) { const float u = (float) n / (float) (N - 1), p = u * (big ? 6 : 3); v[2 * n] = x + w * u; v[2 * n + 1] = y + hh / 2 - hh * 0.46f * fexp (-fall * u) * (q[P_ALev] * shape (a, p) + 0.6f * q[P_BLev] * shape (b, p * 1.003f + 0.2f)); } c->poly (v, N, false, big ? 2 : 1.3f, k, k, 0, 0, 1, 0);
    }
    bool mFact (int i, int k, const char*& title, char* o) const
    {
        if (mMine (i)) return false; const float* q = peek (i);
        switch (k)
        {
            case 0: title = "Built from"; menu::pickFrom (kParams[P_AWave].choices, (int) q[P_AWave], o); if (q[P_BLev] > 0.1f) { menu::add (" and ", o); menu::pickFrom (kParams[P_BWave].choices, (int) q[P_BWave], o); } if (q[P_KLev] > 0.15f) { menu::add (", struck: ", o); menu::pickFrom (kParams[P_KType].choices, (int) q[P_KType], o); } return true;
            case 1: title = "Macros"; for (int m = 0; m < NumMacros; ++m) { if (m) menu::add (", ", o); menu::add (kPresets[i].macro[m].name, o); } return true;
            case 2: { title = "Character"; int n = 0; for (int t = 0; t < mTags(); ++t) if (mTagged (i, t)) { if (n++) menu::add (", ", o); menu::add (mTagName (t), o); } return true; }
            case 3: title = "Plays"; menu::add (q[P_Phr] > 0.5f ? "A phrase from the chord you hold" : q[P_Mode] > 1.5f ? "Chords" : "One note at a time", o); return true;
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
        hover (x, y); px = x; py = y; moved = false; dragging = true; act = hot; const int p = act.id; if (act.kind != K_None && act.kind != K_Undo && act.kind != K_Redo && act.kind != K_Tab && act.kind != K_Menu && act.kind != K_Name && act.kind != K_Save && act.kind != K_Riff && act.kind != K_Lock) remember();
        if (menu >= 0) { if (act.kind == K_Item) pick (menu, p); menu = -1; act = {}; return; }
        switch (act.kind)
        {
            case K_Knob: if (clicks >= 2) { pickN (p, toNorm (p, kParams[p].def)); act = {}; break; } acc = h.get (p); h.grab (p, true); break;
            case K_Macro: if (clicks >= 2) { h.grabMacro (p, true); h.setMacro (p, 0); h.grabMacro (p, false); act = {}; break; } acc = h.macro (p); h.grabMacro (p, true); break;
            case K_Pad: { const int a = padX (p), b = padY (p); if (clicks >= 2) { pickN (a, toNorm (a, kParams[a].def)); pickN (b, toNorm (b, kParams[b].def)); act = {}; break; } acc = h.get (a); acc2 = h.get (b); h.grab (a, true); h.grab (b, true); break; }
            case K_Env: { const int* q = envP (p / 4); acc = h.get (q[p % 4]); acc2 = h.get (q[2]); h.grab (q[p % 4], true); if (p % 4 == 1) h.grab (q[2], true); break; }
            case K_Cell: cellDown (x, y, mods); break;
            case K_Force: forceAt (x, y); break;
            case K_Toggle: pickN (p, h.get (p) > 0.5f ? 0.0f : 1.0f); break;
            case K_Choice: pick (p >> 8, p & 255); break;
            case K_Step: { const int q = p >> 1, d = p & 1 ? 1 : -1, n = (int) (kParams[q].max - kParams[q].min); int v = (int) (h.get (q) * (float) n + 0.5f) + d; const bool round = kParams[q].choices != nullptr; if (v < 0) v = round ? n : 0; if (v > n) v = round ? 0 : n; pick (q, v); break; }
            case K_Menu: menu = p; menuX = act.x; menuY = act.y + act.h + 4; break;
            case K_Tab: tab = p; break;
            case K_Prev: stepSound (-1); break; case K_Next: stepSound (1); break;
            case K_Name: browsing = ! browsing; if (browsing) list_.open(); break;
            case K_Save: h.save(); break; case K_Riff: h.setRiff (! h.riff()); break;
            case K_Dice: dice(); break; case K_Vary: vary(); break; case K_Undo: undo(); break; case K_Redo: redo(); break; case K_Lock: lock ^= 1u << p; break;
            case K_Pattern: pattern (p); break;
            case K_Clear: pickN (P_Mod1 + p * 3, 0); pickN (P_Mod1 + p * 3 + 1, 0); pickN (P_Mod1 + p * 3 + 2, 0.5f); break;
            case K_Swap: for (int q = 0; q < OscStride; ++q) { const float a = h.get (P_AWave + q), b = h.get (P_BWave + q); pickN (P_AWave + q, b); pickN (P_BWave + q, a); } break;
            default: break;
        }
    }
    void move (float x, float y, int mods)
    {
        if (! dragging) { hover (x, y); return; } const float dx = x - px, dy = y - py; mx = x; my = y; moved = moved || fabs_ (dx) + fabs_ (dy) > 2; const float f = mods & Shift ? 0.15f : 1.0f; const int p = act.id;
        switch (act.kind)
        {
            case K_Knob: acc = c01 (acc + (dx - dy) / 190 * f); h.set (p, acc); break;
            case K_Macro: acc = c01 (acc + (dx - dy) / 150 * f); h.setMacro (p, acc); break;
            case K_Pad: acc = c01 (acc + dx / (act.w - 20) * f); acc2 = c01 (acc2 - dy / (act.h - 20) * f); h.set (padX (p), acc); h.set (padY (p), acc2); break;
            case K_Env: { const int* q = envP (p / 4); if (p % 4 == 2) { acc2 = c01 (acc2 - dy / 120 * f); h.set (q[2], acc2); } else { acc = c01 (acc + dx / 150 * f); h.set (q[p % 4], acc); if (p % 4 == 1) { acc2 = c01 (acc2 - dy / 120 * f); h.set (q[2], acc2); } } break; }
            case K_Cell: cellMove (x, y); break;
            case K_Force: forceAt (x, y); break;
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
            case K_Knob: h.grab (p, false); break; case K_Macro: h.grabMacro (p, false); break; case K_Pad: h.grab (padX (p), false); h.grab (padY (p), false); break;
            case K_Env: { const int* q = envP (p / 4); h.grab (q[p % 4], false); if (p % 4 == 1) h.grab (q[2], false); break; }
            case K_Cell: if (! moved && cellWas) pick (P_S1 + cellS * 3, 0); break;
            case K_List: if (! moved) list_.click (x, y); break; default: break;
        }
        hover (x, y);
    }
    void wheel (float x, float y, float d) { if (browsing) { list_.wheel (d * 34); return; } const int i = find (x, y); if (i >= 0 && zones[i].kind == K_Knob) { const int p = zones[i].id; pickN (p, c01 (h.get (p) + d * (isStepped (p) ? 1 / (kParams[p].max - kParams[p].min) : 0.02f))); } }

    void draw (Canvas& cv, float dt)
    {
        c = &cv; nz = 0; nMoving = 0; time += dt; cv.rect (0, 0, W, H, 0, Body); cv.rect (0, 0, W, 264, 0, Ground); header();
        if (browsing) { static const menu::Look lk { 0x262440ff, 0x1d1b35ff, 0x45417aff, Ink, Dim, Gold, 0x221a10ff, 0x34315aff }; zone (K_List, 0, 16, 66, W - 32, H - 80); list_.draw (cv, lk, 16, 66, W - 32, H - 80, mx, my, time); if (list_.searching) moves (16, 66, W - 32, 60); }
        else { ridgeView (dt); waves(); shine(); effects(); macros(); panel(); } tip(); if (menu >= 0) popup();
        if (! dragging && mx >= 0) { const int i = find (mx, my); hot = i < 0 ? Zone {} : zones[i]; }
    }

private:
    void moves (float x, float y, float w, float hh) { if (nMoving < 64) moving[nMoving++] = { x, y, w, hh }; }
    enum Kind { K_None, K_Search, K_Pad, K_Knob, K_Macro, K_Env, K_Toggle, K_Choice, K_Step, K_Menu, K_Item, K_Tab, K_Prev, K_Next, K_Name, K_Group, K_Sound, K_List, K_Forget, K_Save, K_Riff, K_Dice, K_Clear, K_Swap, K_Undo, K_Redo, K_Vary, K_Lock, K_Cell, K_Force, K_Pattern };
    struct Zone { int kind = K_None, id = 0; float x = 0, y = 0, w = 0, h = 0; };
    static constexpr Col Ground = 0x141327ff, Body = 0x262440ff, Card = 0x34315aff, Well = 0x141327ff, Ink = 0xf4f1ffff, Dim = 0xbdb7deff, Faint = 0x8f89b8ff, Line = 0x5a5590ff, Pink = 0xff8fbaff, Gold = 0xffc46bff, Sky = 0x8fe3ffff, Plum = 0xa83f72ff;
    static float c01 (float x) { return clampv (x, 0.0f, 1.0f); }
    void zone (int k, int id, float x, float y, float w, float hh) { if (nz < 420) zones[nz++] = { k, id, x, y, w, hh }; }
    int find (float x, float y) const { for (int i = nz; --i >= 0;) { const auto& z = zones[i]; if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) return i; } return -1; }
    bool over (int k, int id) const { return (dragging ? act.kind == k && act.id == id : hot.kind == k && hot.id == id); }
    void pickN (int p, float n) { h.grab (p, true); h.set (p, n); h.grab (p, false); }
    void pick (int p, int v) { pickN (p, kParams[p].max > kParams[p].min ? (float) v / (kParams[p].max - kParams[p].min) : 0); }
    int stepOf (int p) const { return (int) (h.get (p) * (kParams[p].max - kParams[p].min) + 0.5f); }
    void stepSound (int d) { if (browsing) { h.load (list_.step (d)); return; } const int n = h.sounds(); int i = h.current(); i = i < 0 ? 0 : (i + d + n) % n; h.load (i); }
    // what each padlock looks after: waves, strike, shine, effects, phrase, shape
    static int lockOf (int p) { if (p >= P_AWave && p <= P_Noise) return 0; if (p >= P_KType && p <= P_KLev) return 1; if (p >= P_FType && p <= P_AirA) return 2; if (p >= P_Shim && p <= P_LoCut) return 3; if (p >= P_Phr && p <= P_V16) return 4; if (p >= P_Atk && p <= P_ERel) return 5; return -1; }
    bool kept (int p) const { const int l = lockOf (p); return l >= 0 && (lock >> l & 1); }
    void may (int p, float n) { if (! kept (p)) pickN (p, n); }
    void mayPick (int p, int v) { if (! kept (p)) pick (p, v); }
    void mayReal (int p, float v) { may (p, toNorm (p, v)); }
    float rnd() { return (float) (h.random() % 1000) / 1000; }
    // starts from one of five plans, so what comes out is a pluck, a lead, a stab, a bell or keys, and not a heap of settings
    void dice()
    {
        auto r = [this] { return rnd(); }; const int plan = (int) (r() * 4.999f); static const float A[5] = { 1, 4, 1, 1, 2 }, De[5] = { 380, 900, 300, 2600, 1800 }, S[5] = { 0, 0.85f, 0.1f, 0, 0.2f }, Re[5] = { 260, 180, 140, 1600, 380 }, Cu[5] = { 2400, 4200, 5200, 9000, 3600 }, Fe[5] = { 0.42f, 0.1f, 0.3f, 0.08f, 0.2f }, Ks[5] = { 0.35f, 0, 0.15f, 0.75f, 0.5f };
        mayPick (P_AWave, plan == 3 ? 4 + (int) (r() * 3.99f) : (int) (r() * 15.99f)); mayPick (P_BWave, (int) (r() * 15.99f)); mayReal (P_ALev, 0.8f); mayReal (P_BLev, r() * 0.8f); mayPick (P_AUni, plan == 1 || plan == 2 ? (int) (r() * 6.99f) : (int) (r() * 2.99f)); mayPick (P_BUni, (int) (r() * 4.99f)); mayReal (P_ADet, 4 + 24 * r() * r()); mayReal (P_BDet, 4 + 24 * r() * r()); mayPick (P_BOct, 1 + (int) (r() * 2.99f)); may (P_ABend, r() < 0.6f ? 0.0f : r() * 0.7f); may (P_BBend, r() < 0.6f ? 0.0f : r() * 0.7f); mayReal (P_Noise, 0);
        mayPick (P_KType, (int) (r() * 9.99f)); mayReal (P_KLev, minf (1.0f, Ks[plan] * (0.6f + 0.8f * r()))); may (P_KHard, r()); may (P_KRing, 0.15f + 0.6f * r()); mayReal (P_KPit, r() < 0.6f ? 12.0f : r() < 0.5f ? 0.0f : 24.0f);
        mayReal (P_Cut, Cu[plan] * exp2_ (r() * 1.6f - 0.8f)); may (P_Res, 0.35f * r()); mayReal (P_FEnv, Fe[plan] * (0.6f + 0.8f * r())); may (P_AirA, r() < 0.5f ? 0.0f : 0.5f * r());
        mayReal (P_Atk, A[plan] * (1 + 3 * r())); mayReal (P_Dec, De[plan] * exp2_ (r() * 1.4f - 0.7f)); mayReal (P_Sus, S[plan]); mayReal (P_Rel, Re[plan] * exp2_ (r() * 1.4f - 0.7f)); mayReal (P_EAtk, 1); mayReal (P_EDec, De[plan] * (0.3f + 0.5f * r())); mayReal (P_ESus, plan == 1 ? 0.5f : 0.0f);
        may (P_Echo, r() < 0.4f ? 0.0f : 0.5f * r()); may (P_Chor, 0.5f * r()); may (P_Shim, r() < 0.7f ? 0.0f : 0.5f * r()); may (P_Spac, 0.1f + 0.35f * r()); may (P_Driv, r() < 0.6f ? 0.0f : 0.4f * r()); may (P_Crsh, r() < 0.85f ? 0.0f : 0.4f * r());
        pick (P_Mode, plan == 1 ? 1 : 2); if (plan == 0 && ! (lock >> 4 & 1)) { pick (P_Phr, r() < 0.5f); pattern ((int) (r() * 7.99f)); }
    }
    void vary() { for (int p = P_ADet; p <= P_LoCut; ++p) { if (isStepped (p) || (p >= P_Vib && p <= P_L2Trig)) continue; const float n = h.get (p); if (n < 0.004f) continue; may (p, c01 (n + (rnd() - 0.5f) * 0.2f)); } if (h.get (P_Phr) > 0.5f && ! (lock >> 4 & 1)) for (int s = 0; s < Steps; ++s) { if (rnd() < 0.2f) pick (P_S1 + s * 3, clampv (stepOf (P_S1 + s * 3) + (rnd() < 0.5f ? 1 : -1), 0, 8)); pickN (P_V1 + s * 3, c01 (h.get (P_V1 + s * 3) + 0.3f * (rnd() - 0.5f))); } }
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
    static float shape (int w, float p) { float y = 0; p = wrap01 (p); for (int n = 1; n <= 12; ++n) { const float a = waveAmp (w, n); if (a > 0.01f) y += a * fsin (kTau * ((float) n * p + wavePhase (w, n))); } return clampv (y * 0.62f, -1.1f, 1.1f); }
    // a small dial with its name beside it
    void dial (int p, float x, float y, Col k, const char* n)
    {
        const float a0 = -2.35f, v = h.get (p), l = c01 (h.live (p)); const bool o = over (K_Knob, p), two = kParams[p].min < 0; c->dot (x, y, 11, 0x201e3aff); c->arc (x, y, 9, a0, 2.35f, 3, 0x45417aff); const float z = two ? 0 : a0, a = a0 + 4.7f * v; if (fabs_ (a - z) > 0.03f) c->arc (x, y, 9, a < z ? a : z, a < z ? z : a, 3, o ? Ink : k); if (fabs_ (l - v) > 0.004f) { const float la = a0 + 4.7f * l; c->dot (x + fsin (la) * 13, y - fcos (la) * 13, 1.8f, Ink); moves (x - 15, y - 15, 30, 30); }
        char t[24]; if (o) value (p, t); c->text (o ? t : n, x + 15, y, 52, -1, 11.5f, o, o ? Ink : Dim); zone (K_Knob, p, x - 13, y - 14, 76, 28);
    }
    void field (int p, float x, float y, float w, Col col, bool arrows = true, int al = 0)      // a menu with its choice in plain sight
    {
        const bool on = hot.kind == K_Menu && hot.id == p; c->rect (x, y, w, 26, 7, on ? 0x45417aff : 0x1d1b35ff); char t[40]; value (p, t); c->text (t, x + (arrows ? 20 : 9), y + 13, w - (arrows ? 40 : 18), al, 12.5f, 1, col); zone (K_Menu, p, x, y, w, 26); if (! arrows) return;
        for (int d = 0; d < 2; ++d) { const float ax = d ? x + w - 11 : x + 11, k = d ? 1.0f : -1.0f; const bool o = hot.kind == K_Step && hot.id == (p * 2 + d); const float q[6] = { ax - 2.5f * k, y + 8.5f, ax + 2.5f * k, y + 13, ax - 2.5f * k, y + 17.5f }; c->poly (q, 3, false, 1.7f, o ? Ink : Faint, o ? Ink : Faint, 0, 0, 1, 0); zone (K_Step, p * 2 + d, d ? x + w - 21 : x, y, 21, 26); }
    }
    void seg (int p, float x, float y, float w, Col col) { int n = (int) (kParams[p].max - kParams[p].min) + 1; const float q = w / (float) n; c->rect (x, y, w, 24, 7, 0x1d1b35ff); for (int i = 0; i < n; ++i) { const bool on = stepOf (p) == i; char t[32]; if (kParams[p].choices) choice (p, i, t); else num (t, kParams[p].min + (float) i, 0); if (on) c->rect (x + q * (float) i + 2, y + 2, q - 4, 20, 5, withA (col, 0x38)); c->text (t, x + q * (float) i, y + 12, q, 0, 11.5f, on, on ? Ink : Dim); zone (K_Choice, p * 256 + i, x + q * (float) i, y, q, 24); } }
    void padlock (int i, float x, float y) { const bool on = lock >> i & 1, o = hot.kind == K_Lock && hot.id == i; const Col k = on ? Gold : o ? Ink : Faint; c->arc (x, y - 2, 3.2f, on ? -1.6f : -2.2f, on ? 1.6f : 1.0f, 1.6f, k); c->rect (x - 5, y - 1.5f, 10, 7.5f, 2, k); zone (K_Lock, i, x - 12, y - 12, 24, 24); if (o) { tipAt = { x, y, 0, 0 }; tipS = on ? "Kept by Vary and Surprise me" : "Keep this when you Vary or Surprise"; } }
    Box tipAt { 0, 0, 0, 0 }; const char* tipS = nullptr;
    void tip() { if (tipS == nullptr) return; const float w = 224, xx = clampv (tipAt.x - 20, 8.0f, W - w - 8); c->rect (xx, tipAt.y - 38, w, 23, 6, 0x45417aff); c->text (tipS, xx, tipAt.y - 26.5f, w, 0, 11.5f, 0, Ink); tipS = nullptr; }
    void button (int k, const char* t, float x, float y, float w, bool on, bool gold = false, bool off = false) { const bool o = hot.kind == k && ! off; c->rect (x, y, w, 34, 17, on || gold ? (o ? 0xffd28bff : Gold) : o ? 0x45417aff : Card); c->text (t, x, y + 17, w, 0, 13, 1, off ? Faint : on || gold ? 0x221a10ff : Ink); zone (k, 0, x, y, w, 34); }
    void slide (int p, float x, float y, float w, Col k, const char* n = nullptr, float hh = 24)
    {
        const float v = h.get (p), l = c01 (h.live (p)); const bool o = over (K_Knob, p), bi = kParams[p].min < 0; c->rect (x, y, w, hh, 6, 0x1d1b35ff); c->clip (x, y, w, hh); const float z = bi ? 0.5f : 0.0f, a = minf (z, v), b = maxf (z, v); if (b - a > 0.003f) c->rect (x + w * a, y, maxf (2.0f, w * (b - a)), hh, 3, o ? mixc (k, Ink, 0.15f) : k); c->unclip();
        if (fabs_ (l - v) > 0.004f) { c->rect (x + w * l - 1, y + 3, 2, hh - 6, 1, Ink); moves (x, y, w, hh); } c->text (n ? n : kParams[p].name, x + 10, y + hh / 2, w - 16, -1, 12, 1, Ink); char t[24]; value (p, t); if (o || w > 110) c->text (t, x + 8, y + hh / 2, w - 16, 1, 11.5f, 0, 0xe2ddf7ff); zone (K_Knob, p, x, y, w, hh);
    }
    void flip (int p, const char* on, const char* off, float x, float y, float w) { const bool v = h.get (p) > 0.5f, o = hot.kind == K_Toggle && hot.id == p; c->rect (x, y, w, 28, 7, v ? Gold : o ? 0x45417aff : 0x1d1b35ff); c->text (v ? on : off, x, y + 14, w, 0, 12.5f, 1, v ? 0x221a10ff : Ink); zone (K_Toggle, p, x, y, w, 28); }
    enum { WaveA, WaveB, StrikePad, BrightPad, AirPad, VibPad, ScoopPad };
    static int padX (int i) { static const int q[7] = { P_ADet, P_BDet, P_KHard, P_Cut, P_AirF, P_VibR, P_ScoopT }; return q[i]; }
    static int padY (int i) { static const int q[7] = { P_ABend, P_BBend, P_KRing, P_Res, P_AirA, P_Vib, P_Scoop }; return q[i]; }
    void pad (int i, float x, float y, float w, float hh, Col k, const char* nx, const char* ny, bool whole = true)
    {
        const bool o = over (K_Pad, i); const float m = 10, dx = x + m + h.get (padX (i)) * (w - 2 * m), dy = y + hh - m - h.get (padY (i)) * (hh - 2 * m), lx = x + m + c01 (h.live (padX (i))) * (w - 2 * m), ly = y + hh - m - c01 (h.live (padY (i))) * (hh - 2 * m);
        if (fabs_ (lx - dx) + fabs_ (ly - dy) > 1.5f) { c->line (dx, dy, lx, ly, 1.5f, withA (Ink, 120)); c->dot (lx, ly, 3, Ink); moves (x, y, w, hh); } c->dot (dx, dy, o ? 8 : 6.5f, k); c->dot (dx, dy, 3, Well); if (whole) zone (K_Pad, i, x, y, w, hh); else zones[nz < 420 ? nz++ : 419] = { K_Pad, i, dx - 16, dy - 16, 32, 32 };
        if (o) { char a[24], b[24], t[90]; value (padX (i), a); value (padY (i), b); t[0] = 0; cat (t, nx); cat (t, " "); cat (t, a); cat (t, "   "); cat (t, ny); cat (t, " "); cat (t, b); const float tw = 30 + 6.3f * (float) len (t); const float tx = clampv (dx - tw / 2, x, maxf (x, x + w - tw)), ty = dy < y + 34 ? dy + 12 : dy - 34; c->rect (tx, ty, tw, 21, 6, 0x45417aff); c->text (t, tx, ty + 10.5f, tw, 0, 11.5f, 1, Ink); }
    }
    static int len (const char* s) { int n = 0; while (s[n]) ++n; return n; }

    void header()
    {
        c->text ("highlife", 20, 33, 200, -1, 28, 1, Ink); const int i = h.current(); const float x = 400, w = 400; c->rect (x, 11, w, 44, 22, hot.kind == K_Name ? 0x45417aff : Card); c->text (i >= 0 ? h.soundName (i) : "Your own", x + 44, 25, w - 88, 0, 15.5f, 1, Ink); c->text (i >= 0 ? h.soundHint (i) : "Changed from where it started", x + 44, 43, w - 88, 0, 11.5f, 0, Dim); zone (K_Name, 0, x + 40, 11, w - 80, 44);
        for (int d = 0; d < 2; ++d) { const float ax = d ? x + w - 22 : x + 22, k = d ? 1.0f : -1.0f; const float q[6] = { ax - 3.5f * k, 26, ax + 3.5f * k, 33, ax - 3.5f * k, 40 }; const bool o = hot.kind == (d ? K_Next : K_Prev); c->poly (q, 3, false, 2.2f, o ? Gold : Ink, o ? Gold : Ink, 0, 0, 1, 0); zone (d ? K_Next : K_Prev, 0, d ? x + w - 40 : x, 11, 40, 44); }
        button (K_Undo, "Undo", 816, 16, 58, false, false, nUndo == 0); button (K_Redo, "Redo", 880, 16, 58, false, false, nRedo == 0); button (K_Vary, "Vary", 944, 16, 58, false); button (K_Dice, "Dice", 1008, 16, 58, false); button (K_Save, "Save", 1072, 16, 58, false); button (K_Riff, h.riff() ? "Stop" : h.get (P_Phr) > 0.5f ? "Play phrase" : "Play", 1136, 16, 124, h.riff(), true);
        slide (P_Vol, 240, 21, 140, 0x5a5590ff, "Volume");
    }

    // ---- the ridge. Each line is the sound a moment ago, so a note rolls away from you
    static constexpr int Lines = 24, Cols = 96;
    void ridgeView (float dt)
    {
        const float x = 20, w = W - 40, y0 = 78; const float lev = clampv (h.level() * 1.7f, 0.0f, 1.0f); if (lev > 0.001f || rest > 0.01f) moves (0, 64, W, 200); rest = lev > rest ? lev : rest * (1 - minf (1.0f, dt * 1.2f));
        roll += dt * 14; while (roll >= 1) { roll -= 1; for (int l = Lines - 1; l > 0; --l) for (int k = 0; k < Cols; ++k) ridge[l][k] = ridge[l - 1][k]; }
        const int a = stepOf (P_AWave), b = stepOf (P_BWave); const float cut = fromNorm (P_Cut, c01 (h.live (P_Cut))) * exp2_ (fromNorm (P_FEnv, h.get (P_FEnv)) * 4 * h.src (S_Env)), la = h.live (P_ALev), lb = h.live (P_BLev), air = h.live (P_AirA), oa = exp2_ ((float) stepOf (P_AOct) - 2), ob = exp2_ ((float) stepOf (P_BOct) - 2);
        float t[Cols]; for (auto& v : t) v = 0; for (int q = 0; q < 2; ++q) { const float lv = q ? lb * 0.8f : la; if (lv < 0.02f) continue; for (int n = 1; n <= 26; ++n) { const float am = waveAmp (q ? b : a, n); if (am < 0.02f) continue; const float f = 130 * (float) n * (q ? ob : oa), at = flog2 (f / 90) / 7.3f * Cols; if (at < 0 || at > Cols + 2) continue; const float fl = 1 / fsqrt (1 + fpow (f / maxf (cut, 60.0f), 4)), g = fsqrt (am * lv) * (fl + air * (f > 4000 ? 0.5f : 0.0f)); const int c0 = clampv ((int) at - 5, 0, Cols - 1), c1 = clampv ((int) at + 5, 0, Cols - 1); for (int k = c0; k <= c1; ++k) { const float d = ((float) k - at) / 2.1f; t[k] += g * fexp (-d * d); } } }
        for (int k = 0; k < Cols; ++k) { const float idle = 0.42f + 0.05f * fsin (time * 0.7f + (float) k * 0.21f), v = minf (1.25f, t[k] * 0.8f) * (idle + (1 - idle) * lev); ridge[0][k] += (v - ridge[0][k]) * minf (1.0f, dt * 12 + (dt == 0 ? 1.0f : 0.0f)); } if (dt == 0 || first) { first = false; for (int l = 1; l < Lines; ++l) for (int k = 0; k < Cols; ++k) ridge[l][k] = ridge[0][k] * (1 - 0.02f * (float) l); }
        c->clip (0, 64, W, 200);
        for (int l = Lines - 1; l >= 0; --l)
        {
            const float d = ((float) l + (l ? roll - 1 : 0)) / (float) (Lines - 1), base = y0 + 176 - d * 128, inset = 70 * d, amp = 74 - 26 * d; float q[(Cols + 2) * 2]; for (int k = 0; k < Cols; ++k) { const float u = (float) k / (Cols - 1); q[k * 2] = x + inset + (w - 2 * inset) * u; q[k * 2 + 1] = base - ridge[l][k] * amp - 1.6f * fsin (u * 46 + d * 21 + time * 0.3f); } q[Cols * 2] = x + w - inset; q[Cols * 2 + 1] = base + 12; q[Cols * 2 + 2] = x + inset; q[Cols * 2 + 3] = base + 12;
            c->poly (q, Cols + 2, true, 0, Ground, Ground, 0, 0, 1, 0); const int al = (int) (245 - 190 * d); static const float cutAt = 0.52f; const int half = (int) (Cols * cutAt); c->poly (q, half + 1, false, 1.5f, withA (Pink, al), withA (Gold, al), x, 0, x + w * cutAt, 0); c->poly (q + half * 2, Cols - half, false, 1.5f, withA (Gold, al), withA (Sky, al), x + w * cutAt, 0, x + w, 0);
        }
        c->unclip();
    }

    // ---- what makes the sound
    void waves()
    {
        static const Col k[3] = { Pink, Gold, Sky }; static const char* const nm[3] = { "Wave A", "Wave B", "Strike" };
        for (int i = 0; i < 3; ++i)
        {
            const float x = 16, y = 274 + 84 * (float) i, w = 424; c->rect (x, y, w, 78, 10, Card); const int o = i == 1 ? OscStride : 0; c->rect (x + 8, y + 8, 150, 62, 7, Well); c->clip (x + 8, y + 8, 150, 62); const float lv = i == 2 ? h.live (P_KLev) : h.live (P_ALev + o);
            for (int l = 7; l >= 0; --l)
            {
                float q[2 * 44]; const float oy = y + 44 - 3.4f * (float) l + 6, ox = x + 14 + 1.4f * (float) l; for (int n = 0; n < 44; ++n) { const float u = (float) n / 43; float v; if (i < 2) { const float kk = warpKnee (c01 (h.live (P_ABend + o) * (1 - 0.06f * (float) l))); v = shape (stepOf (P_AWave + o), warpPhase (wrap01 (u * 2), kk)) * 12; } else { const auto& s = kStrike[stepOf (P_KType)]; const float ring = 0.25f + 3.5f * h.live (P_KRing) * h.live (P_KRing), tt = u * 0.25f + 0.012f * (float) l; v = 0; for (int m = 0; m < 4; ++m) if (s.a[m] > 0) v += s.a[m] * fsin (u * 26 * s.r[m] * (0.7f + 0.08f * (float) l)) * fexp (-tt * 4.6f / (s.t[m] * ring + 0.01f)); v += s.na * 0.5f * fsin (u * 211 + (float) l) * fexp (-tt * 4.6f / (s.nt * 6)); v *= 13; } q[2 * n] = ox + u * 124; q[2 * n + 1] = oy - v * (0.35f + 0.65f * lv); }
                c->poly (q, 44, false, 1.3f, withA (k[i], 255 - 24 * l), withA (k[i], 255 - 24 * l), 0, 0, 1, 0);
            }
            pad (i, x + 8, y + 8, 150, 62, k[i], i == 2 ? "Hard" : "Detune", i == 2 ? "Ring" : "Bend"); c->unclip(); c->text (nm[i], x + 166, y + 20, 70, -1, 14, 1, k[i]); field (i == 2 ? (int) P_KType : P_AWave + o, x + 236, y + 7, i == 2 ? 150 : 178, Ink); if (i == 2) padlock (1, x + 404, y + 21); else if (i == 0) padlock (0, x + 225, y + 21); const float dx = x + 183, dy = y + 56;
            if (i < 2) { dial (P_AUni + o, dx, dy, k[i], "Voices"); dial (P_AWid + o, dx + 63, dy, k[i], "Width"); dial (P_AOct + o, dx + 123, dy, k[i], "Oct"); dial (P_ALev + o, dx + 175, dy, k[i], "Level"); } else { dial (P_KPit, dx, dy, k[i], "Pitch"); dial (P_KLev, dx + 63, dy, k[i], "Level"); dial (P_Noise, dx + 123, dy, Dim, "Noise"); }
        }
    }
    float resp (int t, float hz, float fc) const
    {
        const float rs = h.live (P_Res), r = hz / fc, q = 0.6f + 9 * rs * rs * rs + 1.5f * rs, d = fsqrt ((1 - r * r) * (1 - r * r) + r * r / (q * q)); if (t == 0) return 1 / (d * fsqrt ((1 - r * r) * (1 - r * r) + r * r / 0.42f)); if (t == 1) return 1 / d; if (t == 2) return r / (q * d) * 1.3f; if (t == 3) return r * r / d;
        static const float F[5][3] = { { 320, 800, 2300 }, { 450, 880, 2500 }, { 760, 1250, 2600 }, { 560, 1850, 2550 }, { 310, 2250, 3000 } }; const float vp = clampv (flog2 (fc / 300) * 0.8f, 0.0f, 4.0f); const int a = clampv ((int) vp, 0, 3); const float f = vp - (float) a; float y = 0.08f; for (int k = 0; k < 3; ++k) { const float z = flog2 (hz / (F[a][k] + (F[a + 1][k] - F[a][k]) * f)) * 3.4f; y += fexp (-z * z) * (k ? 0.75f : 1.1f); } return y;
    }
    void shine()
    {
        const float x = 450, y = 274, w = 502; c->rect (x, y, w, 246, 10, Card); c->text ("Shine", x + 14, y + 20, 100, -1, 14, 1, Gold); padlock (2, x + 70, y + 21); field (P_FType, x + w - 146, y + 7, 134, Gold); const float gx = x + 12, gy = y + 40, gw = w - 24, gh = 168; c->rect (gx, gy, gw, gh, 8, Well); c->clip (gx, gy, gw, gh); const int ft = stepOf (P_FType); const float fe = fromNorm (P_FEnv, h.get (P_FEnv)) * 6 * h.src (S_Env), fc = fromNorm (P_Cut, c01 (h.live (P_Cut))), fl = clampv (fc * exp2_ (fe), 30.0f, 20000.0f), af = fromNorm (P_AirF, c01 (h.live (P_AirF))), aa = h.live (P_AirA); if (h.level() > 0.0006f) moves (gx, gy, gw, gh);
        const auto at = [&] (float hz) { return gx + 10 + toNorm (P_Cut, hz) * (gw - 20); }; const auto lift = [&] (float hz) { return aa * 0.9f * c01 ((flog2 (hz / af) + 0.7f) * 0.8f); };
        for (int q = 0; q < 2; ++q) { const int o = q ? OscStride : 0; const float lv = h.live (P_ALev + o), f0 = 110 * exp2_ ((float) stepOf (P_AOct + o) - 2); for (int n = 1; n <= 60; ++n) { const float hz = f0 * (float) n; if (hz > 17500) break; const float am = waveAmp (stepOf (P_AWave + o), n) * lv; if (am < 0.003f) continue; const float hh = gh * 0.82f * fpow (am, 0.42f) * minf (1.25f, fpow (resp (ft, hz, fl), 0.7f) + lift (hz)); if (hh > 1) c->rect (at (hz) - 2 + 4.5f * (float) q, gy + gh - 6 - hh, 4, hh, 2, withA (q ? Gold : Pink, 225)); } }
        float q[2 * 92]; for (int i = 0; i < 90; ++i) { const float n = c01 (((float) i / 89 * gw - 10) / (gw - 20)), hz = fromNorm (P_Cut, n); q[2 * i] = gx + gw * (float) i / 89; q[2 * i + 1] = gy + gh - 8 - minf (gh - 14, gh * 0.5f * clampv (fpow (resp (ft, hz, fl), 0.6f), 0.0f, 2.0f) + gh * 0.5f * lift (hz)); } c->poly (q, 90, false, 2.6f, Gold, Sky, gx + gw * 0.55f, 0, gx + gw, 0);
        { // the brightness dot rides the curve's corner: across for where it opens, up for the peak
            pad (AirPad, gx, gy, gw, gh, Sky, "Air from", "Amount", false); pad (BrightPad, gx, gy, gw, gh, Gold, "Opens to", "Peak", false); const float bx = gx + 10 + h.get (P_Cut) * (gw - 20), by = gy + gh - 10 - h.get (P_Res) * (gh - 20), ax = gx + 10 + h.get (P_AirF) * (gw - 20), ay = gy + gh - 10 - h.get (P_AirA) * (gh - 20); if (! over (K_Pad, BrightPad)) { const bool near_ = fabs_ (ax - bx) < 80 && fabs_ (ay - by) < 34; c->text ("Brightness", near_ ? bx - 102 : bx - 45, near_ ? by : by - 17 < gy + 8 ? by + 17 : by - 17, 90, near_ ? 1 : 0, 12, 1, Ink); }; if (! over (K_Pad, AirPad)) c->text ("Air", ax + 13, ay, 40, -1, 12, 1, Ink); }
        c->unclip(); slide (P_FEnv, gx, y + 214, 234, Plum, "Movement opens it"); slide (P_Track, gx + 244, y + 214, 234, 0x5a5590ff, "Follows the keys");
    }
    void effects()
    {
        const float x = 962, y = 274, w = 302; c->rect (x, y, w, 246, 10, Card); c->text ("Effects", x + 14, y + 18, 100, -1, 14, 1, Ink); padlock (3, x + 80, y + 19);
        static const int p[8] = { P_Shim, P_Echo, P_Chor, P_Driv, P_Crsh, P_Duck, P_Spac, P_LoCut }, s[8] = { -1, P_EchoT, P_ChorR, P_DrivT, P_CrshR, P_DuckR, P_SpacS, -1 };
        for (int i = 0; i < 8; ++i) { const float yy = y + 33 + 26 * (float) i; const float mw = s[i] < 0 ? w - 24 : i == 1 ? 124.0f : 168.0f; slide (p[i], x + 12, yy, mw, i == 7 ? 0x5a5590ff : Plum, nullptr, 23); if (i == 1) { slide (P_EchoF, x + 140, yy, 76, 0x5a5590ff, "Repeats", 23); smallField (P_EchoT, x + 220, yy, 70); } else if (s[i] >= 0) { if (kParams[s[i]].choices) smallField (s[i], x + 184, yy, 106); else slide (s[i], x + 184, yy, 106, 0x5a5590ff, i == 2 ? "Speed" : i == 4 ? "Rate" : "Size", 23); } }
    }
    void smallField (int p, float x, float y, float w) { const bool on = hot.kind == K_Menu && hot.id == p; c->rect (x, y, w, 23, 6, on ? 0x45417aff : 0x1d1b35ff); char t[40]; value (p, t); c->text (t, x + 4, y + 11.5f, w - 8, 0, 12, 1, Ink); zone (K_Menu, p, x, y, w, 23); }
    void macros()
    {
        const float w = (W - 32 - 7 * 8) / 8; for (int m = 0; m < 8; ++m) { const float x = 16 + (w + 8) * (float) m, y = 530, v = h.macro (m); const bool on = over (K_Macro, m); const Col k = m < 4 ? mixc (Pink, Gold, (float) m / 4) : mixc (Gold, Sky, (float) (m - 4) / 3); c->rect (x, y, w, 42, 8, on ? 0x45417aff : Card); if (v > 0.003f) { c->clip (x, y, w, 42); c->rect (x, y + 38, w * v, 4, 0, k); c->unclip(); } c->arc (x + 18, y + 20, 5, 0, 6.2832f, 3, k); c->text (h.macroName (m), x + 32, y + 20, w - 66, -1, 14, 1, Ink); char t[16]; num (t, v * 100, 0); c->text (t, x, y + 20, w - 12, 1, 12.5f, 0, on ? Ink : Dim); zone (K_Macro, m, x, y, w, 42); }
    }

    // ---- along the bottom
    void panel()
    {
        c->rect (16, 580, W - 32, 288, 10, Card); static const char* const tn[5] = { "Phrase", "Hands", "Shape", "LFOs", "Matrix" }; float x = 28; for (int i = 0; i < 5; ++i) { const float w = 78; const bool on = tab == i; c->rect (x, 590, w, 30, 7, on ? Ink : hot.kind == K_Tab && hot.id == i ? 0x45417aff : 0x1d1b35ff); c->text (tn[i], x, 605, w, 0, 13, 1, on ? 0x1d1b35ff : Ink); zone (K_Tab, i, x, 590, w, 30); x += w + 6; }
        switch (tab) { case 0: phraseTab(); break; case 1: handsTab(); break; case 2: shapeTab(); break; case 3: lfoTab(); break; default: matrixTab(); }
    }
    static constexpr float gX = 84, gY = 666, gW = 1168, gH = 146, fY = 818, fH = 40;
    int rowAt (float y) const { return clampv (Rows - (int) ((y - gY) / (gH / Rows)), 1, Rows); } int colAt (float x) const { return clampv ((int) ((x - gX) / (gW / Steps)), 0, Steps - 1); }
    int owner (int s) const { for (int i = s; i >= 0; --i) { const int r = stepOf (P_S1 + i * 3) ; if (r < 1) continue; int l = stepOf (P_L1 + i * 3) + 1; if (l > 8) l -= 8; return i + l > s ? i : -1; } return -1; }
    void cellDown (float x, float y, int mods)
    {
        const int s = colAt (x), r = rowAt (y); const int o = owner (s); cellWas = false; cellMode = 0;
        if (o >= 0 && stepOf (P_S1 + o * 3) == r) { int l = stepOf (P_L1 + o * 3) + 1; const bool sl = l > 8; if (sl) l -= 8; const float right = gX + gW / Steps * (float) (o + l); cellS = o; if (right - x < 14 || (mods & Alt)) { cellMode = 2; cellL = l; cellSlide = sl; } else { cellWas = true; cellMode = 1; } return; }
        if (stepOf (P_S1 + s * 3) < 1) { pick (P_L1 + s * 3, 0); } pick (P_S1 + s * 3, r); cellS = s; cellMode = 1;
    }
    void cellMove (float x, float y)
    {
        if (cellMode == 1) { const int r = rowAt (y); if (moved && r != stepOf (P_S1 + cellS * 3)) { pick (P_S1 + cellS * 3, r); cellWas = false; } return; }
        // pull the end of a note: along to make it longer, up or down to make it slide into the next one
        if (cellMode == 2) { const int l = clampv ((int) ((x - gX) / (gW / Steps) - (float) cellS + 0.7f), 1, 8); const float ny = gY + gH / Rows * ((float) (Rows - stepOf (P_S1 + cellS * 3)) + 0.5f); const bool sl = fabs_ (y - ny) > 16 ? true : fabs_ (y - ny) < 6 && moved ? false : cellSlide; cellSlide = sl; pick (P_L1 + cellS * 3, l - 1 + (sl ? 8 : 0)); }
    }
    void forceAt (float x, float y) { const int s = colAt (x); pickN (P_V1 + s * 3, c01 (1 - (y - fY - 2) / (fH - 4))); }
    void pattern (int k)
    {
        static const signed char N[8][16] = { { 1,2,3,4,5,6,7,8,1,2,3,4,5,6,7,8 }, { 8,7,6,5,4,3,2,1,8,7,6,5,4,3,2,1 }, { 1,2,3,4,5,4,3,2,1,2,3,4,5,4,3,2 }, { 1,4,2,5,3,6,4,7,5,8,6,5,4,3,2,1 }, { 1,0,3,4,0,3,1,0,2,0,4,5,0,4,2,0 }, { 1,0,0,4,0,0,5,0,0,3,0,0,4,0,6,0 }, { 7,5,4,2,6,4,3,1,7,5,4,2,8,6,5,3 }, { 0 } };
        for (int s = 0; s < Steps; ++s) { const int p = P_S1 + s * 3; pick (p, k == 7 ? (rnd() < 0.22f ? 0 : 1 + (int) (rnd() * 6.99f)) : N[k][s]); const bool lng = k == 5 && N[k][s] > 0; pick (p + 1, lng ? 2 : k == 7 && rnd() < 0.2f ? 8 : 0); pickN (p + 2, k == 7 ? 0.35f + 0.65f * rnd() : s % 4 == 0 ? 1.0f : s % 2 ? 0.55f : 0.75f); } pick (P_PLen, Steps - 1); pick (P_Phr, 1);
    }
    void phraseTab()
    {
        padlock (4, 458, 606); flip (P_Phr, "Phrase is on", "Phrase is off", 476, 591, 116); static const char* const pn[8] = { "Up", "Down", "Bounce", "Cross", "Gallop", "Three over", "Falling", "New idea" }; float x = 604; for (int i = 0; i < 8; ++i) { const float w = i == 7 ? 74 : i == 5 ? 84 : i == 1 || i == 0 ? 50 : 66; const bool o = hot.kind == K_Pattern && hot.id == i; c->rect (x, 591, w, 28, 7, i == 7 ? (o ? 0xffd28bff : Gold) : o ? 0x45417aff : 0x1d1b35ff); c->text (pn[i], x, 605, w, 0, 12.5f, 1, i == 7 ? 0x221a10ff : Ink); zone (K_Pattern, i, x, 591, w, 28); x += w + 5; }
        const float y = 628; c->text ("Step", 28, y + 13, 34, -1, 12, 0, Dim); field (P_PRate, 62, y, 92, Ink); slide (P_PLen, 164, y + 1, 130, 0x5a5590ff, "Steps"); slide (P_PSwing, 302, y + 1, 130, Plum); slide (P_PGate, 440, y + 1, 130, Plum); c->text ("Starts with", 586, y + 13, 70, -1, 12, 0, Dim); seg (P_PTrig, 656, y + 1, 130, Gold); flip (P_PLatch, "Keeps playing", "Stops with your hands", 798, y, 168); c->text ("Click to add. Drag an end to hold, or up to slide", 976, y + 13, 276, 1, 11.5f, 0, Dim);
        const bool on = h.get (P_Phr) > 0.5f; const int n = stepOf (P_PLen) + 1; const float cw = gW / Steps, rh = gH / Rows; c->rect (gX, gY, gW, gH, 7, Well); static const char* const rn[4] = { "1st", "2nd", "3rd", "4th" }; for (int r = 1; r <= Rows; r += 1) if (r <= 4) c->text (rn[r - 1], 28, gY + rh * ((float) (Rows - r) + 0.5f), 48, -1, 10.5f, 0, Dim); c->text ("and up", 28, gY + 30, 52, -1, 10.5f, 0, Faint); c->text ("Force", 28, fY + fH / 2, 48, -1, 11, 0, Dim);
        c->clip (gX, gY, gW, gH); for (int s = 0; s <= Steps; ++s) c->rect (gX + cw * (float) s, gY, 1, gH, 0, withA (Ink, s % 4 ? 16 : 46)); for (int r = 1; r < Rows; ++r) c->rect (gX, gY + rh * (float) r, gW, 1, 0, withA (Ink, 9)); if (n < Steps) c->rect (gX + cw * (float) n, gY, gW, gH, 0, 0x262440d0); zone (K_Cell, 0, gX, gY, gW, gH);
        if (hot.kind == K_Cell && ! dragging && owner (colAt (mx)) < 0) c->rect (gX + cw * (float) colAt (mx) + 2, gY + rh * (float) (Rows - rowAt (my)) + 1, cw - 4, rh - 2, 5, withA (Ink, 36));
        for (int s = 0; s < n; ++s) { const int r = stepOf (P_S1 + s * 3); if (r < 1) continue; int l = stepOf (P_L1 + s * 3) + 1; const bool sl = l > 8; if (sl) l -= 8; const float v = h.get (P_V1 + s * 3), nx = gX + cw * (float) s + 2, ny = gY + rh * (float) (Rows - r) + 1, nw = cw * (float) l - 4; const Col k = r > 6 ? Sky : r > 3 ? Gold : Pink; c->rect (nx, ny, nw, rh - 2, 5, withA (k, on ? 110 + (int) (145 * v) : 60 + (int) (60 * v))); c->rect (nx + nw - 5, ny + 2, 2.5f, rh - 6, 1, withA (Ground, 170));
            if (sl) { int m = -1; for (int q = s + l; q < s + l + n; ++q) { const int z = q % n; if (stepOf (P_S1 + z * 3) > 0) { m = q; break; } } if (m >= 0 && m < n) { const float ty = gY + rh * ((float) (Rows - stepOf (P_S1 + m * 3)) + 0.5f), x0 = nx + nw, x1 = gX + cw * (float) m + 4, y0 = ny + rh / 2 - 1; float q[24]; for (int i = 0; i < 12; ++i) { const float u = (float) i / 11, e = u * u * (3 - 2 * u); q[2 * i] = x0 + (x1 - x0 + 10) * u - 5; q[2 * i + 1] = y0 + (ty - y0) * e; } c->poly (q, 12, false, 2.4f, withA (Sky, on ? 230 : 110), withA (Sky, on ? 230 : 110), 0, 0, 1, 0); } } }
        if (on && h.level() > 0.0005f) { moves (gX, gY, gW, gH); c->rect (gX + cw * (float) n * c01 (h.journeyAt()), gY, 2, gH, 0, Ink); } c->unclip(); c->rect (gX, fY, gW, fH, 7, Well); for (int s = 0; s < n; ++s) { const float v = h.get (P_V1 + s * 3); const bool has = stepOf (P_S1 + s * 3) > 0; c->rect (gX + cw * (float) s + 8, fY + fH - 3 - v * (fH - 6), cw - 16, v * (fH - 6), 3, has ? withA (Plum, on ? 255 : 130) : withA (Ink, 20)); } zone (K_Force, 0, gX, fY, gW, fH);
    }
    void well (float x, float y, float w, float hh, const char* t, Col k) { c->rect (x, y, w, hh, 8, 0x1d1b35ff); c->text (t, x + 12, y + 17, w - 20, -1, 13.5f, 1, k); }
    void handsTab()
    {
        const float y = 632, hh = 226; well (28, y, 250, hh, "Vibrato", Pink); { const float x = 38, w = 230, gy = y + 32, gh = 116; c->rect (x, gy, w, gh, 7, Well); c->clip (x, gy, w, gh); float q[160]; const float d = h.live (P_Vib), sp = fromNorm (P_VibR, h.live (P_VibR)), wt = fromNorm (P_VibD, h.get (P_VibD)) * 0.001f; for (int i = 0; i < 80; ++i) { const float u = (float) i / 79, t = u * 2.4f; q[2 * i] = x + u * w; q[2 * i + 1] = gy + gh / 2 - (4 + 40 * d) * c01 ((t - wt) / (0.15f + wt * 0.6f)) * fsin (kTau * sp * t * 0.5f) * (d > 0.004f ? 1.0f : 0.0f); } c->poly (q, 80, false, 2.2f, Pink, Pink, 0, 0, 1, 0); pad (VibPad, x, gy, w, gh, Pink, "Speed", "Depth"); c->unclip(); } slide (P_VibD, 38, y + 158, 230, 0x5a5590ff, "Waits"); c->text ("Your mod wheel adds more", 38, y + 200, 230, 0, 11.5f, 0, Dim);
        well (286, y, 250, hh, "Scoop", Gold); { const float x = 296, w = 230, gy = y + 32, gh = 116; c->rect (x, gy, w, gh, 7, Well); c->clip (x, gy, w, gh); const float a = fromNorm (P_Scoop, h.get (P_Scoop)), t = fromNorm (P_ScoopT, h.get (P_ScoopT)); float q[100]; for (int i = 0; i < 50; ++i) { const float u = (float) i / 49; q[2 * i] = x + 8 + u * (w - 16); q[2 * i + 1] = gy + gh / 2 + a * 4 * fexp (-u * 1600 / t); } c->line (x, gy + gh / 2, x + w, gy + gh / 2, 1, withA (Ink, 40)); c->poly (q, 50, false, 2.4f, Gold, Gold, 0, 0, 1, 0); pad (ScoopPad, x, gy, w, gh, Gold, "Takes", "From"); c->unclip(); } c->text ("Up: falls into the note. Down: rises to it", 286, y + 166, 250, 0, 11.5f, 0, Dim); slide (P_Glide, 296, y + 186, 230, 0x5a5590ff, "Glide between notes");
        well (544, y, 340, hh, "Harmony", Sky); field (P_Harm, 556, y + 34, 316, Sky); c->text ("in", 556, y + 82, 20, -1, 12.5f, 0, Dim); field (P_KeyR, 580, y + 69, 120, Ink); field (P_Scale, 708, y + 69, 164, Ink);
        { const int k = stepOf (P_Harm); for (int o = 0; o < 14; ++o) { const float kx = 560 + 22.2f * (float) o; c->rect (kx, y + 108, 20, 74, 3, 0x8f89b8ff); } for (int o = 0; o < 14; ++o) if (o % 7 != 2 && o % 7 != 6) c->rect (560 + 22.2f * (float) o + 15, y + 108, 12, 44, 2, 0x1d1b35ff); static const int white[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; static const bool blk[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 }; const int root = 12 + stepOf (P_KeyR) % 12; for (int q = 0; q < (k ? 2 : 1); ++q) { int n = root + (q ? Engine::harmony (k, stepOf (P_KeyR), stepOf (P_Scale), root + 48) : 0) - (root >= 12 ? 12 : 0); while (n > 23) n -= 12; while (n < 0) n += 12; const float kx = 560 + 22.2f * (float) (white[n % 12] + 7 * (n / 12)); c->dot (blk[n % 12] ? kx + 21 : kx + 10, blk[n % 12] ? y + 140 : y + 170, 6, q ? Sky : Pink); } } c->text ("Pink is the key you press. Blue is added for you, always in key", 556, y + 203, 320, -1, 11.5f, 0, Dim);
        well (892, y, 360, hh, "Voice", Ink); seg (P_Mode, 904, y + 34, 336, Gold); c->text ("Octave", 904, y + 80, 60, -1, 12, 0, Dim); seg (P_Oct, 964, y + 68, 276, Gold); slide (P_Pitch, 904, y + 102, 336, 0x5a5590ff); slide (P_Bend, 904, y + 132, 336, 0x5a5590ff); slide (P_VelAmt, 904, y + 162, 336, 0x5a5590ff, "Velocity changes level and brightness"); c->text ("Mono restarts every note. Legato slides between joined ones", 904, y + 203, 336, 0, 11.5f, 0, Dim);
    }
    static const int* envP (int e) { static const int q[2][4] = { { P_Atk, P_Dec, P_Sus, P_Rel }, { P_EAtk, P_EDec, P_ESus, P_ERel } }; return q[e]; }
    void shapeTab()
    {
        padlock (5, 458, 606); for (int e = 0; e < 2; ++e)
        {
            const float x = 28 + 616 * (float) e, y = 632, w = 608, hh = 226; const Col k = e ? Sky : Pink; well (x, y, w, hh, e ? "Movement" : "Volume", k); c->text (e ? "Opens the brightness, and anything you pick in the Matrix" : "How each note starts and ends", x + 100, y + 17, w - 112, 1, 11.5f, 0, Dim); const int* pp = envP (e); const float ex = x + 22, ew = w - 44, ey = y + 42, eh = 124; c->rect (x + 12, y + 32, w - 24, eh + 18, 7, Well); const float A = 6 + 140 * h.get (pp[0]), D = 14 + 150 * h.get (pp[1]), S = h.get (pp[2]), R = 14 + 170 * h.get (pp[3]); float q[2 * 30]; int n = 0; const auto pt = [&] (float a, float b) { q[n * 2] = ex + a; q[n * 2 + 1] = ey + eh * (1 - b); ++n; };
            pt (0, 0); pt (A, 1); for (int i = 1; i <= 10; ++i) pt (A + D * (float) i / 10, S + (1 - S) * fexp (-4 * (float) i / 10)); pt (ew - R, S); for (int i = 1; i <= 10; ++i) pt (ew - R + R * (float) i / 10, S * fexp (-4 * (float) i / 10)); const int m = n; pt (ew, 0); pt (0, 0); c->poly (q, n, true, 0, withA (k, 70), withA (k, 4), 0, ey, 0, ey + eh); c->poly (q, m, false, 2.6f, k, k, 0, 0, 1, 0);
            const float nx[4] = { ex + A, ex + A + D, (ex + A + D + ex + ew - R) / 2, ex + ew - R }, ny[4] = { ey, ey + eh * (1 - S), ey + eh * (1 - S), ey + eh * (1 - S) }; for (int i = 0; i < 4; ++i) { const bool o = over (K_Env, e * 4 + i); if (i != 2) { c->dot (nx[i], ny[i], o ? 8 : 6.5f, k); c->dot (nx[i], ny[i], 3, Well); } zone (K_Env, e * 4 + i, nx[i] - 16, ey - 8, 32, eh + 16); }
            for (int i = 0; i < 4; ++i) slide (pp[i], x + 12 + 147 * (float) i, y + 190, 141, i == 2 ? 0x5a5590ff : e ? 0x3a7f9cff : Plum);
        }
    }
    static float lfoAt (int s, float p) { switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: { static const float r[8] = { 0.3f, -0.7f, 0.8f, -0.2f, 0.5f, -0.9f, 0.1f, 0.6f }; return r[(int) (p * 7.99f)]; } default: return 0.6f * fsin (p * kTau) + 0.4f * fsin (p * kTau * 3 + 1); } }
    void lfoTab()
    {
        for (int l = 0; l < 2; ++l)
        {
            const float x = 28 + 616 * (float) l, y = 632, w = 608, hh = 226; const int o = l ? P_L2Shape - P_L1Shape : 0; const Col k = l ? Sky : Gold; well (x, y, w, hh, l ? "LFO 2" : "LFO 1", k); const float gx = x + 12, gy = y + 32, gw = w - 24, gh = 120; c->rect (gx, gy, gw, gh, 7, Well); c->line (gx, gy + gh / 2, gx + gw, gy + gh / 2, 1, withA (Ink, 30)); float q[2 * 120]; for (int i = 0; i < 120; ++i) { const float u = (float) i / 119; q[2 * i] = gx + 8 + (gw - 16) * u; q[2 * i + 1] = gy + gh / 2 - 46 * lfoAt (stepOf (P_L1Shape + o), wrap01 (u * 2)); } c->poly (q, 120, false, 2.4f, k, k, 0, 0, 1, 0); moves (gx, gy, gw, gh); c->dot (gx + 8 + (gw - 16) * 0.5f * c01 (h.lfoPos (l)), gy + gh / 2 - 46 * clampv (h.src (S_L1 + l), -1.0f, 1.0f), 6, Ink);
            field (P_L1Shape + o, x + 12, y + 162, 186, Ink); field (P_L1Sync + o, x + 206, y + 162, 186, Ink); seg (P_L1Trig + o, x + 400, y + 163, 196, k); if (stepOf (P_L1Sync + o) == 0) slide (P_L1Hz + o, x + 12, y + 194, 380, 0x5a5590ff, "Speed"); { int used = 0; char t[120]; t[0] = 0; for (int m = 0; m < NumMods; ++m) if (stepOf (P_Mod1 + m * 3) == S_L1 + l && stepOf (P_Mod1 + m * 3 + 1) > 0) { char d[40]; choice (P_Mod1 + m * 3 + 1, stepOf (P_Mod1 + m * 3 + 1), d); if (used++) cat (t, ", "); else cat (t, "Moves "); if (used < 4) cat (t, d); } c->text (used ? t : "Moves nothing yet. Send it somewhere in the Matrix", x + 400, y + 207, 196, 0, 11.5f, 0, used ? Ink : Dim); }
        }
    }
    void matrixTab()
    {
        for (int m = 0; m < 8; ++m)
        {
            const float x = 28 + 616 * (float) (m / 4), y = 632 + 56 * (float) (m % 4); const int p = P_Mod1 + m * 3; const bool on = stepOf (p) > 0 && stepOf (p + 1) > 0; c->rect (x, y, 608, 50, 8, 0x1d1b35ff); field (p, x + 10, y + 12, 160, on ? Gold : Dim); c->text ("moves", x + 172, y + 25, 50, 0, 12, 0, Dim); field (p + 1, x + 224, y + 12, 160, on ? Ink : Dim); slide (p + 2, x + 394, y + 13, 166, on ? Plum : 0x45417aff, "By");
            if (on) { const bool o = hot.kind == K_Clear && hot.id == m; c->line (x + 579, y + 20, x + 589, y + 30, 2, o ? Ink : Dim); c->line (x + 589, y + 20, x + 579, y + 30, 2, o ? Ink : Dim); zone (K_Clear, m, x + 568, y + 8, 34, 34); }
        }
    }

    // ---- lists
    void popup()
    {
        const int n = (int) (kParams[menu].max - kParams[menu].min) + 1, cols = n > 24 ? 3 : n > 12 ? 2 : 1, rows = (n + cols - 1) / cols; const float cw = 136, w = cw * (float) cols + 12, hh = 25 * (float) rows + 12; float x = minf (menuX, W - w - 10), y = menuY; if (y + hh > H - 8) y = maxf (8.0f, menuY - hh - 34);
        zone (K_None, 0, 0, 0, W, H); c->rect (x - 1, y - 1, w + 2, hh + 2, 11, 0x5a5590ff); c->rect (x, y, w, hh, 10, 0x1d1b35ff); for (int i = 0; i < n; ++i) { const float xx = x + 6 + cw * (float) (i / rows), yy = y + 6 + 25 * (float) (i % rows); const bool on = stepOf (menu) == i, o = hot.kind == K_Item && hot.id == i; if (on || o) c->rect (xx, yy, cw, 25, 6, o ? 0x45417aff : 0x34315aff); char t[40]; if (kParams[menu].choices) choice (menu, i, t); else num (t, kParams[menu].min + (float) i, 0); c->text (t, xx + 10, yy + 12.5f, cw - 14, -1, 12.5f, on, on ? Gold : Ink); zone (K_Item, i, xx, yy, cw, 25); }
    }

    Host& h; Canvas* c = nullptr; Zone zones[420]; int nz = 0; Zone hot, act; bool dragging = false, moved = false, browsing = false, first = true; menu::Menu<Ui> list_ { *this }; mutable int peekI = -1; mutable float peekV[NumParams]; float mx = -1, my = -1, px = 0, py = 0, acc = 0, acc2 = 0, time = 0, menuX = 0, menuY = 0, roll = 0, rest = 0; float ridge[Lines][Cols];
    int menu = -1, tab = 0, cellS = 0, cellMode = 0, cellL = 1; bool cellWas = false, cellSlide = false;
};
} // namespace hil
