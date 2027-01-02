// Lowlife's window. It draws through Canvas and talks through Host, so the plug-in and the browser share every pixel of it.
#pragma once
#include "Macros.h"
#include "gun/Dsp.h"

#include "MatchPanel.h"
#include "PresetMenu.h"

namespace low
{
using Col = unsigned;      // 0xRRGGBBAA
constexpr Col withA (Col c, int a) { return (c & 0xffffff00u) | (Col) a; }
inline Col mixc (Col a, Col b, float t) { Col o = 0; for (int s = 0; s < 32; s += 8) { const float x = (float) ((a >> s) & 255), y = (float) ((b >> s) & 255); o |= (Col) (x + (y - x) * t + 0.5f) << s; } return o; }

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
    virtual const match::View* matching() { return nullptr; }   // making a patch from a sound, where it's offered
    virtual void matchDo (int) {}
    virtual float get (int p) = 0;                    // where a control is set, 0..1
    virtual void set (int p, float n) = 0;
    virtual void grab (int p, bool down) = 0;
    virtual float live (int p) = 0;                   // where it is right now, movement included, 0..1
    virtual float macro (int m) = 0;
    virtual void setMacro (int m, float v) = 0;
    virtual void grabMacro (int m, bool down) = 0;
    virtual const char* macroName (int m) = 0;
    virtual int macroSlot (int m, int s, float& amt) = 0;              // the control in one of its six places, or -1
    virtual void setMacroSlot (int m, int s, int p, float amt) = 0;
    virtual float src (int s) = 0;
    virtual float perfPos() = 0;
    virtual float lfoPos (int l) = 0;
    virtual float level() = 0;
    virtual const float* scope() = 0;
    virtual float* drawn() = 0;
    virtual void drawnChanged() = 0;
    virtual int sounds() = 0;                         // the built-in ones, then yours
    virtual const char* soundName (int i) = 0;
    virtual const char* soundHint (int i) = 0;
    virtual int soundGroup (int i) = 0;               // NumGroups for yours
    virtual int current() = 0;
    virtual void load (int i) = 0;
    virtual bool fav (int) { return false; } virtual void setFav (int, bool) {}       // the hearts in the sound list
    virtual void save() = 0;
    virtual void forget (int i) = 0;
    virtual bool riff() = 0;
    virtual void setRiff (bool on) = 0;
    virtual unsigned random() = 0;
    virtual int builtIn() { return NumSounds; }       // sounds that come with it; the browser has the Reese's alone, and keeps the Stab in a window of its own
    virtual bool layered() { return true; }
    virtual bool canMap() { return true; }            // false where macro maps can't be kept
};

class Ui
{
public:
    float W = 1280, H = 840; bool tall = false;
    explicit Ui (Host& host) : h (host)
    {
        for (int w = 0; w < NumWaves; ++w) for (int d = 0; d < 2; ++d)
        {
            float* t = pic[w][d]; float pk = 0.0001f; const int top = d ? 3 : 36;
            for (int i = 0; i < PicN; ++i) t[i] = 0;
            for (int k = 1; k <= top; ++k) { const float a = waveAmp (w, k) * (1 - 0.6f * (float) k / (float) (top + 1)), f = wavePhase (w, k); if (a > 0.0005f) for (int i = 0; i < PicN; ++i) t[i] += a * fsin (kTau * wrap01 ((float) ((k * i) % PicN) / PicN + f)); }
            for (int i = 0; i < PicN; ++i) pk = maxf (pk, fabs_ (t[i]));
            for (int i = 0; i < PicN; ++i) t[i] /= pk;
        }
        const int pick[NumIcons] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 22, 16, 17, 18, 19, 20, 21 }; for (int i = 0; i < NumIcons; ++i) icon[i] = pick[i];
    }
    // the parts that are moving by themselves, so the plug-in can redraw those and leave the rest
    struct Box { float x, y, w, h; }; Box moving[64]; int nMoving = 0;
    void layout (bool t) { tall = t; W = t ? 520.0f : 1280.0f; H = t ? 1690.0f : 840.0f; }

    // ------------------------------------------------------------ input
    enum { Shift = 1, Alt = 2 };
    bool hit (float x, float y) const { if (mp.at (x, y) >= 0) return mp.at (x, y) > 0; return find (x, y) >= 0; }
    // true where a finger might just as well be scrolling: everything but knobs, drawings, dots and lists
    bool soft (float x, float y) const { const int i = find (x, y); if (i < 0) return true; const int k = zones[i].kind; return k != K_Knob && k != K_Pad && k != K_Perf && k != K_Source && k != K_MacroSource && k != K_Sound && k != K_List && k != K_Slot; }
    // ---- what the sound list asks for
    int mCount() const { return h.sounds(); } const char* mName (int i) const { return h.soundName (i); } const char* mHint (int i) const { return h.soundHint (i); } int mGroup (int i) const { return h.soundGroup (i); } int mGroups() const { return h.layered() ? AllGroups : NumGroups; } const char* mGroupName (int g) const { return groupName (g); } bool mMine (int i) const { return i >= h.builtIn(); } bool mFav (int i) const { return h.fav (i); } void mSetFav (int i, bool o) { h.setFav (i, o); } int mCurrent() const { return h.current(); } void mLoad (int i) { h.load (i); } void mForget (int i) { h.forget (i); }
    int mTags() const { return NumTags; } const char* mTagName (int k) const { return kTags[k]; }
    const float* peek (int i) const { if (peekI != i) { peekI = i; loadPreset (i, peekV); } return peekV; }
    bool mTagged (int i, int k) const
    {
        if (mMine (i)) return false; if (i < NumPresets) return (kPresets[i].tags >> k) & 1; const float* q = peek (i) + P_Gun;
        switch (k) { case 0: return q[gun::P_F1Type] > 0 && q[gun::P_F1Cut] < 1100; case 1: return q[gun::P_F1Type] < 0.5f || q[gun::P_F1Cut] > 6000; case 2: return q[gun::P_Width] > 0.5f; case 3: return q[gun::P_PatPos] != 0 || q[gun::P_PatCut] != 0 || q[gun::P_PatAmp] > 0.3f; case 4: return q[gun::P_Drive] > 14 || q[gun::P_Mangle] > 0.3f; case 5: return q[gun::P_Drive] < 6 && q[gun::P_Crush] < 0.05f; case 6: return q[gun::P_F1Type] == 7 || q[gun::P_F2Type] == 7; case 7: return q[gun::P_Glide] > 20 || q[gun::P_PatPit] != 0; default: return q[gun::P_ATable] == 5 || q[gun::P_Ring] > 0.2f || q[gun::P_F1Type] == 5 || q[gun::P_F1Type] == 6; }
    }
    void mArt (int i, float x, float y, float w, float hh, Col c, bool big)
    {
        float v[2 * 64]; const int n = big ? 64 : 24; if (mMine (i)) { g->dot (x + w / 2, y + hh / 2, big ? 12 : 4, c); return; } const float* q = peek (i); const bool st = i >= NumPresets; const int wv = clampv ((int) q[P_AWave], 0, NumWaves - 1);
        for (int k = 0; k < n; ++k) { const float u = (float) k / (float) (n - 1), a = st ? gun::patternShape ((int) q[P_Gun + gun::P_PatShape], minf (u, 0.999f)) * 2 - 1 : pic[wv][0][((int) (u * (PicN - 1) * (big ? 2 : 1))) & (PicN - 1)]; v[2 * k] = x + u * w; v[2 * k + 1] = y + hh / 2 - clampv (a, -1.0f, 1.0f) * hh * 0.46f; } g->poly (v, n, false, big ? 2.2f : 1.7f, c, c, 0, 0, 1, 0);
    }
    bool mFact (int i, int k, const char*& title, char* o) const
    {
        if (mMine (i)) return false; const float* q = peek (i); const bool st = i >= NumPresets;
        switch (k)
        {
            case 0: title = "Built from"; if (st) { menu::pickFrom (kParams[P_Gun + gun::P_ATable].choices, (int) q[P_Gun + gun::P_ATable], o); if (q[P_Gun + gun::P_BLev] > 0.01f) { menu::add (" and ", o); menu::pickFrom (kParams[P_Gun + gun::P_BTable].choices, (int) q[P_Gun + gun::P_BTable], o); } } else { menu::pickFrom (LOW_WAVES, (int) q[P_AWave], o); if (q[P_BLev] > 0.01f && q[P_BWave] != q[P_AWave]) { menu::add (" and ", o); menu::pickFrom (LOW_WAVES, (int) q[P_BWave], o); } if (q[P_SLev] > 0.05f) menu::add (", with a sub", o); } return true;
            case 1: { title = "What moves"; int n = 0; unsigned long long seen = 0; if (! st) for (int m = 0; m < NumMods && n < 5; ++m) { const int s_ = (int) q[P_Mod1 + m * 3], d = (int) q[P_Mod1 + m * 3 + 1]; if (s_ == 0 || d == 0 || q[P_Mod1 + m * 3 + 2] == 0 || s_ >= S_Vel || ((seen >> d) & 1)) continue; seen |= 1ull << d; if (n++) menu::add (", ", o); menu::pickFrom (LOW_DESTS, d, o); } else { const float* e = q + P_Gun; const float am[6] = { e[gun::P_PatPos], e[gun::P_PatFm], e[gun::P_PatPit], e[gun::P_PatCut], e[gun::P_PatAmp], e[gun::P_HitPit] }; static const char* const nm[6] = { "Table", "FM", "Pitch", "Filter", "Volume", "Pitch on the hit" }; for (int m = 0; m < 6; ++m) if (am[m] != 0) { if (n++) menu::add (", ", o); menu::add (nm[m], o); } } return true; }
            case 2: title = "Macros"; for (int m = 0; m < NumMacros; ++m) { if (m) menu::add (", ", o); menu::add (macroNameOf (i, m), o); } return true;
            case 3: { title = "Character"; int n = 0; for (int t2 = 0; t2 < NumTags; ++t2) if (mTagged (i, t2)) { if (n++) menu::add (", ", o); menu::add (kTags[t2], o); } return true; }
            default: return false;
        }
    }
    void key (int c)       // 6 is Command+F, 1 and 2 are up and down, 27 closes; the rest is typing, once the search box has been clicked
    {
        if (c == 6) { if (! browsing) { browsing = true; toastT = 0; list_.open(); list_.group = -1; } list_.key (6); return; }
        if (c == 1 || c == 2) { step (c == 1 ? -1 : 1); return; } if (c == 27 && ! list_.searching) { if (menu >= 0) menu = -1; else browsing = false; return; } if (browsing) list_.key (c);
    }
    bool wantsKeys() const { return browsing && list_.searching; } bool listOpen() const { return browsing; }
    void hover (float x, float y) { mx = x; my = y; const int i = find (x, y); hot = i < 0 ? Zone {} : zones[i]; }
    void down (float x, float y, int mods, int clicks)
    {
        const int mq = mp.at (x, y); if (mq >= 0) { dragging = false; act = {}; if (mq > 0) h.matchDo (mq); return; } hover (x, y); px = x; py = y; moved = false; dragging = true; act = hot; const int p = act.id;
        if (menu >= 0) { if (act.kind == K_Item) { const int m = menu; h.grab (m, true); h.set (m, kParams[m].max > 0 ? (float) p / (kParams[m].max - kParams[m].min) : 0); h.grab (m, false); } menu = -1; act = {}; return; }
        switch (act.kind)
        {
            case K_Knob: case K_Bar: if (clicks >= 2) { h.grab (p, true); h.set (p, toNorm (p, kParams[p].def)); h.grab (p, false); act = {}; break; } acc = h.get (p); h.grab (p, true); break;
            case K_Macro: if (clicks >= 2) { h.grabMacro (p, true); h.setMacro (p, 0); h.grabMacro (p, false); act = {}; break; } acc = h.macro (p); h.grabMacro (p, true); mac = p; break;
            case K_Slot: { float a; h.macroSlot (mac, p, a); acc = a; break; }
            case K_Hero: accs[0] = h.get (heroX()); accs[1] = h.get (heroY()); h.grab (heroX(), true); h.grab (heroY(), true); break;
            case K_Two: { const int a = twoX (p), b = twoY (p); if (clicks >= 2) { const int ab[2] = { a, b }; for (int q : ab) { h.grab (q, true); h.set (q, toNorm (q, kParams[q].def)); h.grab (q, false); } act = {}; break; } accs[0] = h.get (a); accs[1] = h.get (b); h.grab (a, true); h.grab (b, true); break; }
            case K_Point: { int a, b; point (p, a, b); grabW = pointW[p / 5]; grabH = pointH[p / 5]; accs[0] = a >= 0 ? h.get (a) : 0; accs[1] = b >= 0 ? h.get (b) : 0; if (a >= 0) h.grab (a, true); if (b >= 0) h.grab (b, true); break; }
            case K_Pad: if (p == 2) { acc = h.get (P_NSpr); h.grab (P_NSpr, true); break; } accs[0] = h.get (p ? P_NPos : P_Cut); accs[1] = h.get (p ? P_NAmt : P_Res); h.grab (p ? P_NPos : P_Cut, true); h.grab (p ? P_NAmt : P_Res, true); break;
            case K_Perf: paint (x, y, mods, true); break;
            case K_Toggle: h.grab (p, true); h.set (p, h.get (p) > 0.5f ? 0.0f : 1.0f); h.grab (p, false); break;
            case K_Choice: { const int q = p >> 8, v = p & 255; h.grab (q, true); h.set (q, (float) v / kParams[q].max); h.grab (q, false); break; }
            case K_Step: { const int q = p >> 1, d = p & 1 ? 1 : -1; const float n = kParams[q].max - kParams[q].min, v = h.get (q) * n + (float) d; h.grab (q, true); h.set (q, v < -0.5f ? 1.0f : (v > n + 0.5f ? 0.0f : v / n)); h.grab (q, false); break; }
            case K_Menu: menu = p; menuX = act.x; menuY = act.y + act.h + 4; break;
            case K_Tab: tab = p; break;
            case K_View: view = p; break;
            case K_Lane: lane = p; break;
            case K_Stamp: stamp (icon[p]); break;
            case K_Prev: step (-1); break;
            case K_Next: step (1); break;
            case K_Name: browsing = ! browsing; toastT = 0; if (browsing) list_.open(); break;
            case K_Forget: break;
            case K_Save: h.save(); break; case K_Match: h.matchDo (match::DoPick); break;
            case K_Riff: h.setRiff (! h.riff()); break;
            case K_Dice: for (int m = 0; m < NumMacros; ++m) { const float r = (float) (h.random() % 1000) / 1000; h.grabMacro (m, true); h.setMacro (m, r < 0.45f ? 0.0f : (r - 0.45f) * 1.5f); h.grabMacro (m, false); } say ("Dice threw the macros. Double-click one to put it back", nullptr, nullptr); break;
            case K_Clear: h.grab (P_Mod1 + p * 3, true); h.set (P_Mod1 + p * 3, 0); h.grab (P_Mod1 + p * 3, false); h.set (P_Mod1 + p * 3 + 1, 0); h.set (P_Mod1 + p * 3 + 2, 0.5f); break;
            case K_SlotClear: h.setMacroSlot (mac, p, -1, 0); break;
            case K_PickMacro: mac = p; break;
            default: break;
        }
    }
    void move (float x, float y, int mods)
    {
        const float dx = x - px, dy = y - py; if (! dragging) { hover (x, y); return; }
        mx = x; my = y; moved = moved || fabs_ (dx) + fabs_ (dy) > 3; const float f = mods & Shift ? 0.15f : 1.0f; const int p = act.id;
        switch (act.kind)
        {
            case K_Knob: acc += (dx - dy) / 190 * f; clamp01 (acc); h.set (p, acc); break;
            case K_Bar: acc += dx / act.w * f; clamp01 (acc); h.set (p, acc); break;
            case K_Macro: acc += dx / act.w * f; clamp01 (acc); h.setMacro (p, acc); break;
            case K_Slot: { acc = clampv (acc + dx / act.w * 2 * f, -1.0f, 1.0f); float a; const int q = h.macroSlot (mac, p, a); if (q >= 0) h.setMacroSlot (mac, p, q, acc); break; }
            case K_Hero: accs[0] += dx / act.w * f; accs[1] -= dy / act.h * f; clamp01 (accs[0]); clamp01 (accs[1]); h.set (heroX(), accs[0]); h.set (heroY(), accs[1]); break;
            case K_Two: accs[0] += dx / act.w * f; accs[1] -= dy / act.h * f; clamp01 (accs[0]); clamp01 (accs[1]); h.set (twoX (p), accs[0]); h.set (twoY (p), accs[1]); break;
            case K_Point: { int a, b; point (p, a, b); accs[0] += dx / (grabW * (p % 5 == 1 ? 0.30f : p % 5 == 4 ? 0.12f : 0.25f)) * f; accs[1] -= dy / grabH * f; clamp01 (accs[0]); clamp01 (accs[1]); if (a >= 0) h.set (a, accs[0]); if (b >= 0) h.set (b, accs[1]); break; }
            case K_Pad: if (p == 2) { acc += dx / act.w * 4 * f; clamp01 (acc); h.set (P_NSpr, acc); break; } accs[0] += dx / act.w * f; accs[1] -= dy / act.h * f; clamp01 (accs[0]); clamp01 (accs[1]); h.set (p ? P_NPos : P_Cut, accs[0]); h.set (p ? P_NAmt : P_Res, accs[1]); break;
            case K_Perf: paint (x, y, mods, false); break;
            case K_List: list_.scroll -= dy; break;
            case K_Source: case K_MacroSource: hover (x, y); break;
            default: break;
        }
        px = x; py = y;
    }
    void up (float x, float y)
    {
        if (! dragging) return;
        dragging = false; const Zone a = act; act = {}; const int p = a.id;
        switch (a.kind)
        {
            case K_Knob: case K_Bar: h.grab (p, false); break;
            case K_Macro: h.grabMacro (p, false); break;
            case K_Hero: h.grab (heroX(), false); h.grab (heroY(), false); break;
            case K_Two: h.grab (twoX (p), false); h.grab (twoY (p), false); break;
            case K_Point: { int a2, b2; point (p, a2, b2); if (a2 >= 0) h.grab (a2, false); if (b2 >= 0) h.grab (b2, false); break; }
            case K_Pad: if (p == 2) { h.grab (P_NSpr, false); break; } h.grab (p ? P_NPos : P_Cut, false); h.grab (p ? P_NAmt : P_Res, false); break;
            case K_List: if (! moved) list_.click (x, y); break;
            case K_Source: case K_MacroSource:
            {
                hover (x, y); const int t = hot.kind == K_Two ? (x < hot.x + hot.w / 2 ? twoX (hot.id) : twoY (hot.id)) : target (hot);
                if (t < 0) { if (moved) say ("Drop it on a knob or an effect to make it move", nullptr, nullptr); else if (a.kind == K_MacroSource) { mac = p; tab = T_Macros; } else if (p <= S_P4) lane = p - S_P1; break; }
                if (a.kind == K_Source) connect (p, t); else connectMacro (p, t);
                break;
            }
            default: break;
        }
        hover (x, y);
    }
    void wheel (float x, float y, float d)
    {
        hover (x, y);
        if (browsing && y > headH) { list_.wheel (d * 60); return; }
        if (hot.kind == K_Knob || hot.kind == K_Bar) { const int p = hot.id; const float st = isStepped (p) ? 1 / (kParams[p].max - kParams[p].min) : 0.02f; h.grab (p, true); h.set (p, clampv (h.get (p) + (d > 0 ? st : -st), 0.0f, 1.0f)); h.grab (p, false); }
        else if (hot.kind == K_Macro) { h.grabMacro (hot.id, true); h.setMacro (hot.id, clampv (h.macro (hot.id) + (d > 0 ? 0.02f : -0.02f), 0.0f, 1.0f)); h.grabMacro (hot.id, false); }
    }

    // ------------------------------------------------------------ drawing
    void draw (Canvas& canvas, float dt)
    {
        g = &canvas; zn = 0; nMoving = 0; dt = clampv (dt, 0.0f, 0.1f); t += dt; toastT -= dt;
        slipPh = wrap01 (slipPh + dt * (0.06f + 0.16f * h.live (P_Slip) * 3)); amp += (h.src (S_Amp) - amp) * minf (1.0f, dt * 10);
        g->rect (0, 0, W, H, 0, Bg);
        if (browsing) { headH = tall ? 104 : 56; g->rect (0, 0, W, headH, 0, Deep); header(); static const menu::Look lk { 0x1a262eff, 0x22313bff, 0x3a4d5aff, Ink, Mute, Sun, Well, 0x2e414eff }; const float ly = headH + 4; zone (0, ly, W, H - ly, K_List, 0); list_.draw (canvas, lk, tall ? 6.0f : 16.0f, ly, W - (tall ? 12.0f : 32.0f), H - ly - 12, mx, my, t); if (list_.searching) moves (0, ly, W, 60); }
        else if (tall)
        {
            hero (0, 0, W, 268); headH = 104; header();
            const float x = 8, w = W - 16; card (0, x, 276, w); card (1, x, 382, w); subCard (x, 488, w); filter (x, 594, w, 330); effects (x, 932, w, 318); macros (x, 1258, w, 4, 50); mods (x, 1374, w, 308);
        }
        else
        {
            if (stabPage()) { stabHero (0, 0, W, 158); headH = 56; header(); layers(); stabCards (16, 166, 1248, 366); macros (16, 538, 1248, 8, 50); mods (16, 596, 1248, 236); }
            else {
            hero (0, 0, W, 212); headH = 56; header(); layers();
            card (0, 16, 220, 470); card (1, 16, 326, 470); subCard (16, 432, 470); filter (494, 220, 412, 310); effects (914, 220, 350, 310); macros (16, 538, 1248, 8, 50); mods (16, 596, 1248, 236); }
        }
        if (menu >= 0) drawMenu();
        wires(); bubble(); toast(); { static const match::Theme th { Panel, 0x46596699, Ink, Mute, Sun, Well }; mp.draw (canvas, h.matching(), th, W, H, tall ? 104.0f : 62.0f, mx, my); }
    }

private:
    void moves (float x, float y, float w, float hh) { if (nMoving < 64) moving[nMoving++] = { x, y, w, hh }; }
    match::Panel mp; enum Kind { K_None, K_Search, K_Two, K_Point, K_Match, K_View, K_Knob, K_Bar, K_Macro, K_Slot, K_Hero, K_Pad, K_Perf, K_Toggle, K_Choice, K_Step, K_Menu, K_Item, K_Tab, K_Lane, K_Stamp, K_Prev, K_Next, K_Name, K_Group, K_Sound, K_Forget, K_Save, K_Riff, K_Dice, K_Clear, K_SlotClear, K_PickMacro, K_Source, K_MacroSource, K_List, K_Block };
    enum Tabs { T_Perf, T_L1, T_L2, T_Env, T_Amp, T_Matrix, T_Macros, T_Voice };
    struct Zone { float x = 0, y = 0, w = 0, h = 0; int kind = K_None, id = 0; };
    static constexpr int PicN = 128, MaxZ = 420, NumIcons = 23;
    static constexpr Col Bg = 0x1d2a33ff, Panel = 0x2a3a45ff, Deep = 0x101a21ff, Well = 0x16212aff, Ink = 0xeef3f2ff, Mute = 0xb8c6caff, Mint = 0x52f0b2ff, Peach = 0xff9e68ff, Sky = 0x68beffff, Sun = 0xffd84dff, Pink = 0xff8fb3ff, Rose = 0xa8385fff, Cap = 0x4a5f6dff;
    static Col srcCol (int s) { static const Col c[NumSrcs] = { Mute, 0xffd84dff, 0x7df0d8ff, 0xff9ad5ff, 0xff7a5cff, 0xb9a8ffff, 0x8fd3ffff, 0xc9f05aff, 0xffffffff, 0xd8c8a8ff, 0xd8c8a8ff, 0xd8c8a8ff, 0xd8c8a8ff }; return c[clampv (s, 0, (int) NumSrcs - 1)]; }

    struct Str { char s[120]; int n = 0; Str() { s[0] = 0; } Str& operator<< (const char* q) { while (q && *q && n < 118) s[n++] = *q++; s[n] = 0; return *this; } Str& ch (char c) { if (n < 118) s[n++] = c; s[n] = 0; return *this; }
        Str& num (float v, int dec) { if (v < 0) { ch ('-'); v = -v; } int m = 1; for (int i = 0; i < dec; ++i) m *= 10; int q = (int) (v * (float) m + 0.5f); int a = q / m, b = q % m; char t[12]; int k = 0; do { t[k++] = (char) ('0' + a % 10); a /= 10; } while (a && k < 11); while (k) ch (t[--k]); if (dec) { ch ('.'); for (int d = m / 10; d > 0; d /= 10) ch ((char) ('0' + (b / d) % 10)); } return *this; } };
    static void choice (const char* c, int i, Str& o) { while (i > 0 && *c) { if (*c == '|') --i; ++c; } while (*c && *c != '|') o.ch (*c++); }
    static void value (int p, float n, Str& o)
    {
        const auto& d = kParams[p]; float v = fromNorm (p, n); const char* u = d.unit;
        if (d.choices) { choice (d.choices, (int) v, o); return; }
        if (u[0] == '%') { o.num (v * 100, 0).ch ('%'); return; }
        if (u[0] == 'v' && u[1] == 'o') { static const char* const q[5] = { "oo", "oh", "ah", "eh", "ee" }; o << q[clampv ((int) (v + 0.5f), 0, 4)]; return; }
        if (u[0] == 'H') { if (u[2] == '2') o.num (v, 2) << " Hz"; else if (v < 1000) o.num (v, 0) << " Hz"; else o.num (v / 1000, 1) << " kHz"; return; }
        if (u[0] == 'm') { if (v < 1000) o.num (v, 0) << " ms"; else o.num (v / 1000, 2) << " s"; return; }
        if (u[0] == 'd') { o.num (v, 1) << " dB"; return; }
        if (u[0] == 'c') { o.num (v, 1) << " cents"; return; }
        if (u[0] == 'o') { if (v > 0) { o.ch ('+'); } o.num (v, 0) << " oct"; return; }
        if (u[0] == 's') { if (v > 0.049f) { o.ch ('+'); } o.num (fabs_ (v) < 0.05f ? 0 : v, u[2] ? 0 : 1) << " st"; return; }
        if (u[0] == 'x') { o.num (v, 2).ch ('x'); return; }
        o.num (v, isStepped (p) ? 0 : 2);
    }
    static void clamp01 (float& v) { v = clampv (v, 0.0f, 1.0f); }
    int iv (int p) { return (int) fromNorm (p, h.get (p)); }

    void zone (float x, float y, float w, float hh, int k, int id) { if (zn < MaxZ) zones[zn++] = { x, y, w, hh, k, id }; }
    int find (float x, float y) const { for (int i = zn - 1; i >= 0; --i) if (x >= zones[i].x && y >= zones[i].y && x < zones[i].x + zones[i].w && y < zones[i].y + zones[i].h) return zones[i].kind == K_Block ? -1 : i; return -1; }
    bool isHot (int k, int id) const { return dragging ? act.kind == k && act.id == id : hot.kind == k && hot.id == id; }
    static int target (const Zone& z) { if (z.kind == K_Knob || z.kind == K_Bar) return z.id < P_Mod1 || z.id >= P_Gun ? z.id : -1; if (z.kind == K_Pad) return z.id == 2 ? P_NSpr : z.id ? P_NPos : P_Cut; return -1; }
    void say (const char* a, const char* b, const char* c) { toastS = Str(); toastS << a << (b ? b : "") << (c ? c : ""); toastT = 4; }

    void connect (int s, int p)
    {
        const int d = destOf (p); Str a; choice (LOW_SRCS, s, a);
        if (d == 0) { say (kParams[p].name, " can’t be moved this way. Try a macro", nullptr); return; }
        // the same pair if it is there, then an empty row, then one that does nothing. Rows a macro turns are left alone
        int slot = -1, empty = -1, spare = -1; for (int i = 0; i < NumMods; ++i)
        {
            const int q = P_Mod1 + i * 3; if (iv (q) == s && iv (q + 1) == d) { slot = i; spare = -1; break; }
            if (empty < 0 && iv (q) == 0) empty = i;
            if (spare < 0 && iv (q) != 0 && fabs_ (h.get (q + 2) - 0.5f) < 0.001f) { bool used = false; float am; for (int m = 0; m < NumMacros; ++m) for (int k = 0; k < 6; ++k) used = used || h.macroSlot (m, k, am) == q + 2; if (! used) spare = i; }
        }
        if (slot < 0) slot = empty >= 0 ? empty : spare;
        if (slot < 0) { say ("All sixteen rows of the matrix are in use", nullptr, nullptr); return; }
        const int q = P_Mod1 + slot * 3; h.set (q, toNorm (q, (float) s)); h.set (q + 1, toNorm (q + 1, (float) d)); if (fabs_ (h.get (q + 2) - 0.5f) < 0.01f) h.set (q + 2, p == P_Pitch ? 0.625f : 0.65f);
        Str b; choice (LOW_DESTS, d, b); a << " now moves " << b.s << ". Set how far in Matrix"; say (a.s, nullptr, nullptr); flash = slot; flashT = 3;
    }
    void connectMacro (int m, int p)
    {
        if (! h.canMap()) { say ("Macros can be rewired in the plug-in and on Lowlife’s own page", nullptr, nullptr); return; }
        if (isStepped (p)) { say (kParams[p].name, " moves in steps, so a macro can’t turn it", nullptr); return; }
        int slot = -1; float a; for (int i = 0; i < 6; ++i) { const int q = h.macroSlot (m, i, a); if (q == p) { slot = -2; break; } if (q < 0 && slot < 0) slot = i; }
        mac = m; tab = T_Macros; if (slot >= 0) h.setMacroSlot (m, slot, p, 0.4f);
        Str s; s << h.macroName (m) << (slot == -1 ? " is full: clear a row first" : slot == -2 ? " already moves " : " now moves "); if (slot != -1) s << kParams[p].group << " " << kParams[p].name; say (s.s, nullptr, nullptr);
    }
    void step (int d) { if (browsing) { h.load (list_.step (d)); return; } const int n = h.sounds(); if (n) h.load (((h.current() < 0 ? 0 : h.current()) + d + n) % n); }

    // ---- pieces
    // pictures you drag both ways: across is the first control, up is the second
    static int twoX (int i) { static const int q[5] = { P_ADet, P_BDet, P_SShape, P_Gun + gun::P_F1Cut, P_Gun + gun::P_F2Cut }; return q[i]; }
    static int twoY (int i) { static const int q[5] = { P_AWarp, P_BWarp, P_SDrive, P_Gun + gun::P_F1Res, P_Gun + gun::P_F2Res }; return q[i]; }
    void two (int i, float x, float y, float w, float hh, Col c)
    {
        const bool ht = isHot (K_Two, i); const float m = 9, nx = x + m + h.get (twoX (i)) * (w - 2 * m), ny = y + hh - m - h.get (twoY (i)) * (hh - 2 * m), lx = x + m + h.live (twoX (i)) * (w - 2 * m), ly = y + hh - m - h.live (twoY (i)) * (hh - 2 * m);
        if (fabs_ (lx - nx) + fabs_ (ly - ny) > 1.5f) { g->line (nx, ny, lx, ly, 1.5f, withA (Ink, 120)); g->dot (lx, ly, 3.5f, Ink); moves (x, y, w, hh); }
        g->dot (nx, ny, ht ? 8 : 6.5f, c); g->dot (nx, ny, 2.5f, Well); zone (x, y, w, hh, K_Two, i);
        if (dropping (twoX (i))) for (int k = 0; k < 2; ++k) { const float bx = x + (k ? w / 2 : 0); const bool in = ht && (mx < x + w / 2) == (k == 0); g->rect (bx + 2, y + 2, w / 2 - 4, hh - 4, 6, withA (Well, 215)); g->frame (bx + 2, y + 2, w / 2 - 4, hh - 4, 6, in ? 3.0f : 1.5f, dropCol()); g->text (kParams[k ? twoY (i) : twoX (i)].name, bx, y + hh / 2, w / 2, 0, 12, 1, Ink); }
    }
    // envelopes: which controls a point moves. Five points each: attack, decay and sustain, release, sustain, hold
    enum { E_Amp, E_Mod, E_Stab };
    static void point (int id, int& a, int& b)
    {
        static const int q[3][5] = { { P_AAtk, P_ADec, P_ASus, P_ARel, -1 }, { P_EAtk, P_EDec, P_ESus, P_ERel, -1 }, { P_Gun + gun::P_Attack, P_Gun + gun::P_Decay, P_Gun + gun::P_Sustain, P_Gun + gun::P_Release, P_Gun + gun::P_Hold } };
        const int* e = q[id / 5]; a = b = -1; switch (id % 5) { case 0: a = e[0]; break; case 1: a = e[1]; b = e[2]; break; case 2: a = e[3]; break; case 3: b = e[2]; break; default: a = e[4]; break; }
    }
    void envelope (int which, float x, float y, float w, float hh, Col c, const char* name, float level)
    {
        int atk, dec, sus, rel, hold, no; point (which * 5, atk, no); point (which * 5 + 1, dec, sus); point (which * 5 + 2, rel, no); point (which * 5 + 4, hold, no);
        g->rect (x, y, w, hh, 8, Deep); const float a = h.get (atk) * 0.25f + 0.005f, o = hold >= 0 ? h.get (hold) * 0.12f : 0, d = h.get (dec) * 0.3f + 0.02f, s = h.get (sus), r = h.get (rel) * 0.25f + 0.02f, top = y + 12, bot = y + hh - 8, iw = w - 20; pointW[which] = iw; pointH[which] = bot - top;
        float v[2 * 64]; int n = 0; const float x0 = x + 10; const auto pt = [&] (float q, float l) { v[2 * n] = x0 + q * iw; v[2 * n + 1] = bot - l * (bot - top); ++n; };
        pt (0, 0); pt (a, 1); if (o > 0) pt (a + o, 1); for (int i = 1; i <= 18; ++i) pt (a + o + d * (float) i / 18, s + (1 - s) * fexp (-4.0f * (float) i / 18)); pt (0.72f, s); for (int i = 1; i <= 18; ++i) pt (0.72f + r * (float) i / 18, s * fexp (-4.0f * (float) i / 18)); const int m = n; pt (0.72f + r, 0); pt (0, 0);
        g->poly (v, n, true, 0, withA (c, 90), withA (c, 10), 0, top, 0, bot); g->poly (v, m, false, 2.4f, c, c, 0, 0, 1, 0);
        // where it is right now, riding along the line
        float& was = envWas[which]; if (level > 0.002f || was > 0.002f)
        {
            const bool up_ = level > was + 1.0e-4f && level > s + 0.01f; float q; if (up_ && envGo[which] != 2) envGo[which] = 1; if (level < was - 1.0e-5f) envGo[which] = level >= s - 0.004f && s > 0.0f ? 2 : s <= 0.001f ? 2 : 3; if (level > was + 0.02f) envGo[which] = 1;
            if (envGo[which] == 1) q = a * level; else if (envGo[which] == 3) q = 0.72f + r * clampv (-flog2 (maxf (level / maxf (s, 0.01f), 0.001f)) * 0.1733f, 0.0f, 1.0f); else { const float f = (level - s) / maxf (1 - s, 0.01f); q = f < 0.02f ? 0.5f * (a + o + d + 0.72f) : a + o + d * clampv (-flog2 (maxf (f, 0.001f)) * 0.1733f, 0.0f, 1.0f); }
            g->line (x0 + q * iw, bot, x0 + q * iw, bot - level * (bot - top), 1.5f, withA (Ink, 90)); g->dot (x0 + q * iw, bot - level * (bot - top), 4.5f, Ink); was = level; moves (x, y, w, hh);
        }
        if (name) g->text (name, x + w - 90, y + 11, 82, 1, 12, 1, c);
        const float hx[5] = { a, a + o + d, 0.72f + r, (a + o + d + 0.72f) / 2, a + o }, hy[5] = { 1, s, 0, s, 1 };
        for (int i = 0; i < 5; ++i) { if (i == 4 && hold < 0) continue; const int id = which * 5 + i; const float cx = x0 + hx[i] * iw, cy = bot - hy[i] * (bot - top); const bool ht = isHot (K_Point, id); if (i == 3) { zone (x0 + (a + o + d) * iw + 8, cy - 9, maxf (4.0f, (0.72f - a - o - d) * iw - 16), 18, K_Point, id); zones[zn - 1].w = maxf (4.0f, zones[zn - 1].w); continue; } g->dot (cx, cy, ht ? 7.5f : 5.5f, c); g->dot (cx, cy, 2.2f, Well); zone (cx - 11, cy - 11, 22, 22, K_Point, id); }
    }
    float pointW[3] = { 200, 200, 200 }, pointH[3] = { 60, 60, 60 }, grabW = 200, grabH = 60, envWas[3] = {}; int envGo[3] = {};
    void knob (int p, float cx, float cy, float r, float cw, const char* name, Col c)
    {
        const float n = h.get (p), l = h.live (p), a0 = -2.36f, sp = 4.72f; const bool ht = isHot (K_Knob, p), moving_ = fabs_ (l - n) > 0.004f;
        const bool bi = kParams[p].min < 0 && kParams[p].max > 0 && kParams[p].mid == 0; const float z = bi ? -kParams[p].min / (kParams[p].max - kParams[p].min) : 0.0f;
        g->arc (cx, cy, r, a0, a0 + sp, 3.2f, Deep);
        const float lo = minf (z, n), hi = maxf (z, n); if (hi - lo > 0.004f) g->arc (cx, cy, r, a0 + sp * lo, a0 + sp * hi, 3.2f, c);
        g->dot (cx, cy, r - 4.5f, ht ? 0x62798aff : Cap);
        const float a = a0 + sp * n, s = fsin (a), k = -fcos (a); g->line (cx + s * (r * 0.25f), cy + k * (r * 0.25f), cx + s * (r - 5), cy + k * (r - 5), 2.4f, Ink);
        if (moving_) { moves (cx - r - 8, cy - r - 8, 2 * r + 16, 2 * r + 16); g->arc (cx, cy, r + 4, a0 + sp * minf (n, l), a0 + sp * maxf (n, l), 2, withA (Ink, 120)); const float b = a0 + sp * l; g->dot (cx + fsin (b) * (r + 4), cy - fcos (b) * (r + 4), 2.6f, Ink); }
        if (dropping (p)) g->arc (cx, cy, r + 4, -3.1416f, 3.1416f, 2.5f, dropCol());
        g->text (name, cx - cw / 2, cy + r + 12, cw, 0, 12, 0, ht ? Ink : Mute);
        zone (cx - cw / 2, cy - r - 6, cw, 2 * r + 27, K_Knob, p);
    }
    bool dropping (int p) const { return dragging && ((act.kind == K_Source && destOf (p) > 0) || (act.kind == K_MacroSource && ! isStepped (p))); }
    Col dropCol() const { return act.kind == K_Source ? srcCol (act.id) : Ink; }
    void button (const char* s, float x, float y, float w, float hh, bool on, int k, int id, Col onC = Ink, float size = 13)
    {
        const bool ht = isHot (k, id); g->rect (x, y, w, hh, 7, on ? onC : (ht ? 0x22323dff : Well)); g->text (s, x + 3, y + hh / 2, w - 6, 0, size, 1, on ? Well : Ink); zone (x, y, w, hh, k, id);
    }
    void drop (int p, float x, float y, float w, float hh, const char* before = nullptr)
    {
        Str s; if (before) { s << before; } value (p, h.get (p), s); g->rect (x, y, w, hh, 7, isHot (K_Menu, p) ? 0x22323dff : Well); g->text (s.s, x + 10, y + hh / 2, w - 28, -1, 13, 1, Ink);
        const float ax = x + w - 13, ay = y + hh / 2; const float v[6] = { ax - 4, ay - 2, ax, ay + 2.5f, ax + 4, ay - 2 }; g->poly (v, 3, false, 1.8f, Mute, Mute, 0, 0, 1, 0); zone (x, y, w, hh, K_Menu, p);
    }
    void arrows (int p, float x, float y, float w)
    {
        for (int i = 0; i < 2; ++i) { const float ax = i ? x + w - 12 : x + 12, d = i ? 3.5f : -3.5f; const float v[6] = { ax - d, y - 5, ax + d, y, ax - d, y + 5 }; g->poly (v, 3, false, 2, Ink, Ink, 0, 0, 1, 0); zone (i ? x + w - 28 : x, y - 13, 28, 26, K_Step, p * 2 + i); }
    }
    void bar (int p, float x, float y, float w, float hh, const char* name, Col fill, bool val, float size = 15)
    {
        const float n = h.get (p), l = h.live (p); const bool ht = isHot (K_Bar, p), bi = kParams[p].min < 0;
        g->rect (x, y, w, hh, 7, Well); g->clip (x, y, w, hh); if (bi) { const float a = minf (0.5f, n), b = maxf (0.5f, n); g->rect (x + w * a, y, maxf (2.0f, w * (b - a)), hh, 0, fill); } else if (n > 0.002f) g->rect (x, y, w * n, hh, n > 0.97f ? 7.0f : 4.0f, fill); g->unclip();
        if (fabs_ (l - n) > 0.004f) moves (x, y, w, hh); if (fabs_ (l - n) > 0.004f) g->rect (x + w * l - 1.5f, y + 3, 3, hh - 6, 1.5f, Ink);
        if (dropping (p)) g->frame (x + 1, y + 1, w - 2, hh - 2, 7, 2.5f, dropCol());
        g->text (name, x + 10, y + hh / 2, w - 20, -1, size, 1, Ink);
        if (val) { Str s; value (p, n, s); g->text (s.s, x + 10, y + hh / 2, w - 20, 1, size - 1, 0, ht ? Ink : Mute); }
        zone (x, y, w, hh, K_Bar, p);
    }
    void handle (float x, float y, Col c, int k, int id)
    {
        const bool ht = isHot (k, id); g->dot (x, y, ht ? 8.5f : 7, c); g->dot (x, y, 3, Well); zone (x - 13, y - 13, 26, 26, k, id);
    }

    // ---- the waves
    float wave (int w, float ph, float dull, float knee) const
    {
        ph = wrap01 (ph); ph = ph < knee ? 0.5f * ph / knee : 0.5f + 0.5f * (ph - knee) / (1 - knee);
        const float x = ph * PicN; const int i = (int) x & (PicN - 1), j = (i + 1) & (PicN - 1); const float f = x - (float) (int) x;
        const float a = pic[w][0][i] + f * (pic[w][0][j] - pic[w][0][i]), b = pic[w][1][i] + f * (pic[w][1][j] - pic[w][1][i]); return a + dull * (b - a);
    }
    template <class F> void terrain (float x, float y, float w, float hh, int rows, int pts, float amp_, float near_, F fn, Col c0, Col c1, Col back)
    {
        if (! g->sees (x, y, w, hh)) return; float v[2 * 150];
        for (int j = 0; j < rows; ++j)
        {
            const float u = (float) j / (float) (rows - 1), sc = near_ + (1 - near_) * u, ww = w * sc, xs = x + (w - ww) / 2, yb = y + hh * (0.16f + 0.70f * fpow (u, 1.25f));
            for (int i = 0; i < pts; ++i) { const float q = (float) i / (float) (pts - 1); v[2 * i] = xs + q * ww; v[2 * i + 1] = yb - fn (q, u) * amp_ * sc; }
            v[2 * pts] = xs + ww; v[2 * pts + 1] = yb + amp_ * 1.1f; v[2 * pts + 2] = xs; v[2 * pts + 3] = yb + amp_ * 1.1f;
            g->poly (v, pts + 2, true, 0, withA (back, 190), withA (back, 190), 0, 0, 1, 0);
            const float b = 0.24f + 0.76f * u; const Col a = mixc (back, c0, b), e = mixc (back, c1, b); const float sh = 0.5f + 0.38f * fsin (t * 0.35f + u * 2.6f);
            g->poly (v, pts, false, 0.8f + 1.1f * u, a, e, x + w * (sh - 0.35f), 0, x + w * (sh + 0.35f), 0);
        }
    }
    void hero (float x, float y, float w, float hh)
    {
        if (amp > 0.001f || h.level() > 0.0005f) moves (x, y, w, hh);
        g->rect (x, y, w, hh, 0, Deep); g->clip (x, y, w, hh);
        const int wa = iv (P_AWave), wb = iv (P_BWave); const float la = h.live (P_ALev), lb = h.live (P_BLev), ka = warpKnee (h.live (P_AWarp)), kb = warpKnee (h.live (P_BWarp)), cut = h.live (P_Cut), dull = clampv (1.25f - cut * 1.5f, 0.0f, 1.0f);
        const float oct = exp2_ (clampv ((h.live (P_Pitch) - 0.5f) * 4, -1.0f, 2.0f)), ph = h.get (P_PhOn) > 0.5f ? h.live (P_PhAmt) : 0.0f, gr = h.get (P_GrOn) > 0.5f ? h.live (P_GrAmt) : 0.0f, nt = h.live (P_NAmt), np = h.live (P_NPos), det = 0.3f + 2.2f * h.live (P_BDet) + 1.5f * h.live (P_Slip), cyc = (tall ? 1.9f : 3.3f) * oct, sz = 0.6f + 0.4f * amp, co = h.get (P_CoOn) > 0.5f ? h.live (P_CoAmt) : 0.0f, cr = h.get (P_CrOn) > 0.5f ? h.live (P_CrAmt) : 0.0f;
        const auto fn = [&] (float q, float u) {
            if (cr > 0.03f) { const float k = 110 - 88 * cr; q = (float) (int) (q * k) / k; }
            const float bend = ph * 0.22f * fsin (q * 6 + u * 4 + t * 0.9f) + nt * 0.10f * fsin (q * 15 - np * 11 + u * 5);
            float s = la * wave (wa, q * cyc + bend + (1 - u) * 0.08f, dull, ka) + lb * wave (wb, q * cyc + bend - slipPh - (1 - u) * det * 0.42f, dull, kb);
            s *= 0.58f; if (gr > 0.01f) s = s * (1 - gr) + gr * fsin (s * (1.4f + 3.4f * gr)); if (co > 0.03f) s += co * 0.18f * fsin (q * 60 + t * 2);
            return s * sz * (0.35f + 0.65f * fsin (kPi * clampv (q, 0.0f, 1.0f))); };
        terrain (x - w * 0.10f, y + hh * (tall ? 0.42f : 0.24f), w * 1.20f, hh * (tall ? 0.60f : 0.78f), tall ? 22 : 28, tall ? 90 : 116, hh * (tall ? 0.17f : 0.27f), 0.62f, fn, Mint, Peach, Deep);
        const float sl = h.live (P_SLev), sd = 1 + 5 * h.live (P_SDrive), sy = y + hh - 20; float v[2 * 90]; for (int i = 0; i < 90; ++i) { const float q = (float) i / 89; v[2 * i] = x + q * w; v[2 * i + 1] = sy - tanhA (fsin (kTau * (q * cyc - t * 0.25f)) * sd) * 11 * sl * sz; }
        if (sl > 0.01f) { g->poly (v, 90, false, 9, withA (Sky, 40), withA (Sky, 40), 0, 0, 1, 0); g->poly (v, 90, false, 3.4f, Sky, Sky, 0, 0, 1, 0); }
        g->unclip(); zone (x, y, w, hh, K_Hero, 0);
    }
    // ---- the Stab layer: Gunfinger's engine, every control of it
    int layer() { return iv (P_Layer); } bool stabPage() { const int l = layer(); return l == 1 || (l == 2 && view == 1); }
    int heroX() { return stabPage() ? P_Gun + gun::P_APos : P_Slip; } int heroY() { return stabPage() ? P_Gun + gun::P_F1Cut : P_Cut; }
    void layers()
    {
        if (! h.layered()) return; static const char* const nm[3] = { "Reese", "Stab", "Both" }; const int l = layer(); for (int i = 0; i < 3; ++i) button (nm[i], 172 + 62 * (float) i, 12, 58, 32, l == i, K_Choice, P_Layer * 256 + i, i == 1 ? Pink : Ink);
        if (l == 2) { button ("Show Reese", 172, 52, 92, 26, view == 0, K_View, 0, Mint, 12); button ("Show Stab", 268, 52, 88, 26, view == 1, K_View, 1, Pink, 12); bar (P_Blend, 364, 52, 190, 26, "Reese to Stab", 0x6a5fb0ff, true, 12); }
    }
    void stabHero (float x, float y, float w, float hh)
    {
        g->rect (x, y, w, hh, 0, Deep); g->clip (x, y, w, hh); const float* sc = h.scope(); const float lv = clampv (h.level() * 1.4f, 0.0f, 1.0f); float v[2 * 130]; if (h.level() > 0.0005f) still = 0; else ++still; if (still < 60) moves (x, y, w, hh);
        // its last few moments, one behind the other
        histT += 1; if (histT >= 2) { histT = 0; histAt = (histAt + 1) % HistN; for (int i = 0; i < 128; ++i) hist[histAt][i] = clampv (sc[i * 4], -1.0f, 1.0f); }
        for (int j = 0; j < HistN; ++j) { const float u = (float) j / (HistN - 1); const float* d = hist[(histAt + 1 + j) % HistN]; const float sc2 = 0.72f + 0.28f * u, xs = x + w * (1 - sc2 * 1.06f) / 2, ww = w * sc2 * 1.06f, yb = y + 70 + (hh - 96) * fpow (u, 1.3f); for (int i = 0; i < 128; ++i) { const float q = (float) i / 127; v[2 * i] = xs + q * ww; v[2 * i + 1] = yb - (d[i] * 46 + 4 * fsin (q * 9 + t * 0.7f + u * 5)) * sc2 * (0.3f + 0.7f * fsin (kPi * q)); } const float b = 0.2f + 0.8f * u; g->poly (v, 128, false, 1 + 1.4f * u, mixc (Deep, Pink, b), mixc (Deep, Sun, b), x, 0, x + w, 0); }
        if (lv > 0.01f) g->rect (x, y + hh - 4, w * lv, 4, 0, Pink); g->unclip(); zone (x, y, w, hh, K_Hero, 0);
    }
    // what a Stab filter does to the sound, near enough to draw
    float stabResp (int k, float hz)
    {
        const int t_ = iv (P_Gun + (k ? gun::P_F2Type : gun::P_F1Type)); if (t_ == 0) return 1; const int pc = twoX (3 + k), pr = twoY (3 + k); const float fc = fromNorm (pc, h.live (pc)), rs_ = h.live (pr), r = hz / fc, q = 0.6f + 9 * rs_ * rs_, d = fsqrt ((1 - r * r) * (1 - r * r) + r * r / (q * q));
        switch (t_)
        {
            case 1: return 1 / d; case 2: return r / (q * d) * (0.8f + q * 0.16f); case 3: return r * r / d; case 4: return fabs_ (1 - r * r) / d;
            case 5: case 6: { const float c = fcos (kPi * r), b = 0.3f + 0.65f * rs_; return (1 - b * 0.6f) / fsqrt (1 + b * b - 2 * b * (t_ == 5 ? c * c * 2 - 1 : 1 - 2 * c * c)) ; }
            case 7: { float y = 0.12f; for (int i = 0; i < 3; ++i) { static const float f[3] = { 1, 2.1f, 4.2f }; const float z = flog2 (r * 2 / f[i]) * (2.5f + 4 * rs_); y += fexp (-z * z) * (i ? 0.7f : 1.0f); } return y; }
            case 8: case 9: { float y = 1; for (int i = 0; i < (t_ == 8 ? 3 : 5); ++i) { const float z = flog2 (r / exp2_ ((float) i * 1.1f - 1)) * 3.2f; y *= 1 - (0.5f + 0.5f * rs_) / (1 + z * z * 6); } return y; }
            default: return 1.15f / d * (0.8f + 0.3f * fsin (r * 7));
        }
    }
    void stabFilter (int k, float x, float y, float w, float hh, Col c)
    {
        g->rect (x, y, w, hh, 10, Panel); g->text (k ? "Filter 2" : "Filter 1", x + 10, y + 16, 70, -1, 13, 1, c); drop (P_Gun + (k ? gun::P_F2Type : gun::P_F1Type), x + 72, y + 5, k ? 86 : w - 80, 22); if (k) bar (P_Gun + gun::P_F2Follow, x + 164, y + 5, w - 172, 22, "Follow", 0x2f7a70ff, false, 12);
        const float dx = x + 8, dy = y + 32, dw = w - 16, dh = hh - 40; g->rect (dx, dy, dw, dh, 8, Deep); g->clip (dx, dy, dw, dh); const int N = 90; float v[2 * (N + 2)]; for (int i = 0; i < N; ++i) { const float q = (float) i / (N - 1), m = 9, n = clampv ((q * dw - m) / (dw - 2 * m), 0.0f, 1.0f); v[2 * i] = dx + q * dw; v[2 * i + 1] = maxf (dy + 3, dy + dh - 4 - clampv (fpow (stabResp (k, fromNorm (twoX (3 + k), n) * (q * dw < m ? 0.8f : 1.0f)), 0.6f), 0.0f, 2.2f) * dh * 0.45f); }
        v[2 * N] = dx + dw; v[2 * N + 1] = dy + dh; v[2 * N + 2] = dx; v[2 * N + 3] = dy + dh; g->poly (v, N + 2, true, 0, withA (c, 70), withA (c, 8), 0, dy, 0, dy + dh); g->poly (v, N, false, 2.6f, c, c, 0, 0, 1, 0); two (3 + k, dx, dy, dw, dh, c); g->unclip(); if (fabs_ (h.live (twoX (3 + k)) - h.get (twoX (3 + k))) > 0.004f) moves (dx, dy, dw, dh);
    }
    void stabCards (float x, float y, float w, float hh)
    {
        struct Cd { const char* name; int row; Col c; }; static const Cd C[9] = { { "Osc A", 0, 0x52f0b2ff }, { "Osc B", 0, 0xff9e68ff }, { "FM", 0, 0xb9a8ffff }, { "Filth", 2, 0xff7aa8ff }, { "Tear", 2, 0xff7aa8ff }, { "Output", 2, 0xeef3f2ff }, { "Weight", 3, 0x68beffff }, { "Voice", 3, 0xeef3f2ff }, { "", 9, 0 } };
        const float rh = 70, vh = hh - 3 * rh; for (int r = 0; r < 4; ++r)
        {
            if (r == 1) continue; const float cy = r == 0 ? y : y + rh * (float) (r - 1) + vh;
            int n = 0, cards_ = 0; for (auto& c : C) if (c.row == r) { ++cards_; for (int p = 0; p < gun::NumParams; ++p) n += same (gun::kParams[p].group, c.name) ? (gun::kParams[p].choices ? 3 : 2) : 0; } const float gap = 8, u = (w - gap * (float) (cards_ - 1) - 12 * (float) cards_) / (float) n; float cx = x;
            for (auto& c : C)
            {
                if (c.row != r) continue; int k = 0; for (int p = 0; p < gun::NumParams; ++p) k += same (gun::kParams[p].group, c.name) ? (gun::kParams[p].choices ? 3 : 2) : 0; const float cw = (float) k * u + 12; g->rect (cx, cy, cw, rh - 6, 10, Panel); g->text (c.name, cx + 10, cy + 11, cw - 14, -1, 12, 1, c.c); float kx = cx + 6;
                for (int p = 0; p < gun::NumParams; ++p) { if (! same (gun::kParams[p].group, c.name)) continue; const int q = P_Gun + p; if (gun::kParams[p].choices) { drop (q, kx + 2, cy + 22, u * 3 - 4, 24); g->text (gun::kParams[p].name, kx, cy + 55, u * 3, 0, 11, 0, Mute); kx += u * 3; } else { knob (q, kx + u, cy + 33, 12.5f, u * 2, gun::kParams[p].name, c.c); kx += u * 2; } }
                cx += cw + gap;
            }
        }
        // the row of pictures: two filters, the volume, the hit and the pattern
        const float py_ = y + rh, ph = vh - 6, cw = (w - 32) / 5; const auto cx = [&] (int i) { return x + (cw + 8) * (float) i; }; stabFilter (0, cx (0), py_, cw, ph, Sun); stabFilter (1, cx (1), py_, cw, ph, 0x7df0d8ff);
        { const float bx = cx (2); g->rect (bx, py_, cw, ph, 10, Panel); g->text ("Volume", bx + 10, py_ + 16, 100, -1, 13, 1, Sky); g->text ("Drag the points", bx + 90, py_ + 16, cw - 100, 1, 12, 0, Mute); envelope (E_Stab, bx + 8, py_ + 32, cw - 16, ph - 40, Sky, nullptr, 0); }
        {
            const float bx = cx (3); const int dq = P_Gun + gun::P_HitDec; g->rect (bx, py_, cw, ph, 10, Panel); g->text ("Hit", bx + 10, py_ + 16, 60, -1, 13, 1, Sun); Str s; value (dq, h.get (dq), s); g->text (s.s, bx + 60, py_ + 16, cw - 70, 1, 12, 0, Mute);
            const float dx = bx + 8, dy = py_ + 32, dw = cw - 16, dh = ph - 40 - 54; g->rect (dx, dy, dw, dh, 8, Deep); float v[2 * 42]; const float len = 0.06f + 0.9f * h.get (dq); for (int i = 0; i < 40; ++i) { const float q = (float) i / 39; v[2 * i] = dx + 6 + q * (dw - 12); v[2 * i + 1] = dy + dh - 5 - fexp (-4 * q / len) * (dh - 12); } v[80] = dx + dw - 6; v[81] = dy + dh - 5; v[82] = dx + 6; v[83] = dy + dh - 5; g->poly (v, 42, true, 0, withA (Sun, 80), withA (Sun, 8), 0, dy, 0, dy + dh); g->poly (v, 40, false, 2.4f, Sun, Sun, 0, 0, 1, 0); zone (dx, dy, dw, dh, K_Bar, dq);
            static const int id[4] = { gun::P_HitPos, gun::P_HitFm, gun::P_HitPit, gun::P_HitCut }; static const char* const nm[4] = { "Table", "FM", "Pitch", "Filter" }; const float bw = (dw - 6) / 2; for (int i = 0; i < 4; ++i) bar (P_Gun + id[i], dx + (bw + 6) * (float) (i % 2), dy + dh + 6 + 25 * (float) (i / 2), bw, 21, nm[i], 0x8a7524ff, false, 12);
        }
        {
            const float bx = cx (4); const Col c = 0x8ff06aff; g->rect (bx, py_, cw, ph, 10, Panel); const float q3 = (cw - 24) / 3; drop (P_Gun + gun::P_PatShape, bx + 8, py_ + 5, q3 + 10, 22); drop (P_Gun + gun::P_PatRate, bx + 22 + q3, py_ + 5, q3 - 14, 22); drop (P_Gun + gun::P_PatLoop, bx + 12 + 2 * q3, py_ + 5, q3 + 4, 22);
            const float dx = bx + 8, dy = py_ + 32, dw = cw - 16, dh = ph - 40 - 54; g->rect (dx, dy, dw, dh, 8, Deep); const int sh = iv (P_Gun + gun::P_PatShape); float v[2 * 98]; const float reps = iv (P_Gun + gun::P_PatLoop) ? 2.0f : 1.0f; for (int i = 0; i < 96; ++i) { const float q = (float) i / 95; v[2 * i] = dx + 6 + q * (dw - 12); v[2 * i + 1] = dy + dh - 5 - gun::patternShape (sh, minf (wrap01 (q * reps * 0.999f), 0.999f)) * (dh - 12); } v[192] = dx + dw - 6; v[193] = dy + dh - 5; v[194] = dx + 6; v[195] = dy + dh - 5; g->poly (v, 98, true, 0, withA (c, 70), withA (c, 8), 0, dy, 0, dy + dh); g->poly (v, 96, false, 2.2f, c, c, 0, 0, 1, 0);
            static const int id[6] = { gun::P_PatPos, gun::P_PatFm, gun::P_PatPit, gun::P_PatCut, gun::P_PatAmp, gun::P_PatDrive }; static const char* const nm[6] = { "Table", "FM", "Pitch", "Filter", "Volume", "Drive" }; const float bw = (dw - 12) / 3; for (int i = 0; i < 6; ++i) bar (P_Gun + id[i], dx + (bw + 6) * (float) (i % 3), dy + dh + 6 + 25 * (float) (i / 3), bw, 21, nm[i], 0x4a7a3aff, false, 12);
        }
    }
    static bool same (const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
    static constexpr int HistN = 20; float hist[HistN][128] = {}; int histAt = 0, histT = 0, view = 0, still = 99;
    void header()
    {
        g->text ("lowlife", tall ? 14 : 20, 30, 150, -1, 30, 1, Ink);
        const float bw = tall ? W - 28 : 400, bx = tall ? 14 : 460, by = tall ? 58 : 9, bh = 38;
        g->rect (bx, by, bw, bh, 19, withA (Panel, 235)); const int c = h.current();
        arrowButton (bx, by, bh, -1, K_Prev); arrowButton (bx + bw - bh, by, bh, 1, K_Next);
        g->text (c >= 0 ? h.soundName (c) : h.matching() && h.matching()->made[0] ? h.matching()->made : "New sound", bx + 44, by + 13, bw - 88, 0, 16, 1, Ink); g->text (c >= 0 ? groupName (h.soundGroup (c)) : "", bx + 44, by + 28, bw - 88, 0, 12, 0, browsing ? Sun : Mute);
        zone (bx + 40, by, bw - 80, bh, K_Name, 0);
        float x = W - (tall ? 14 : 20); const float y = tall ? 12 : 11;
        const auto pill = [&] (const char* s, float w, int k, bool on) { x -= w; g->rect (x, y, w, 34, 17, on ? Sun : withA (isHot (k, 0) ? 0x3a4d5aff : Panel, 235)); g->text (s, x, y + 17, w, 0, 14, 1, on ? Well : Ink); zone (x, y, w, 34, k, 0); x -= 8; };
        pill (h.riff() ? "Stop" : "Play riff", 84, K_Riff, h.riff()); pill ("Dice", 58, K_Dice, false); pill ("Save", 58, K_Save, false); const bool can = h.matching() != nullptr; if (can) pill (tall ? "Match" : "Match a sound", tall ? 66 : 122, K_Match, h.matching()->state > match::Over);
        if (! tall) { x -= 4; const float w = can ? 40.0f : 84.0f, l = clampv (h.level() * 1.6f, 0.0f, 1.0f); x -= w; g->rect (x, 24, w, 8, 4, Well); if (l > 0.02f) g->rect (x, 24, w * l, 8, 4, l > 0.92f ? Peach : Mint); }
        else { const float l = clampv (h.level() * 1.6f, 0.0f, 1.0f); g->rect (14, 50, 110, 4, 2, Well); if (l > 0.02f) g->rect (14, 50, 110 * l, 4, 2, l > 0.92f ? Peach : Mint); }
    }
    void arrowButton (float x, float y, float s, int d, int k) { const float cx = x + s / 2, cy = y + s / 2, e = 4.0f * (float) d; const float v[6] = { cx - e, cy - 7, cx + e, cy, cx - e, cy + 7 }; g->poly (v, 3, false, 2.6f, Ink, Ink, 0, 0, 1, 0); zone (x, y, s, s, k, 0); }

    void card (int o, float x, float y, float w)
    {
        const int q = o * OscStride; const Col c = o ? Peach : Mint; g->rect (x, y, w, 98, 12, Panel);
        const float dw = 206, dx = x + 8, dy = y + 8; g->rect (dx, dy, dw, 82, 8, Deep); g->clip (dx, dy, dw, 82); if (h.src (S_Amp) > 0.001f) moves (dx, dy, dw, 82);
        const int wv = iv (P_AWave + q); const float kn = warpKnee (h.live (P_AWarp + q)), lv = 0.25f + 0.75f * h.live (P_ALev + q), dt_ = h.live (P_ADet + q) * 1.6f, sp = o ? -slipPh : slipPh * 0.4f, fm = o ? 0.0f : h.live (P_Fm); const int n = iv (P_AUni + q);
        terrain (dx + 2, dy - 4, dw - 4, 74, 13, 56, 13, 0.66f, [&] (float a, float u) { return lv * wave (wv, a * 1.6f + sp + (1 - u) * (0.15f + dt_ * (n > 1 ? 1.0f : 0.15f)) + fm * 0.25f * fsin (a * 20 + t), 0, kn); }, c, c, Deep);
        g->unclip(); Str s; choice (LOW_WAVES, wv, s); g->rect (dx + 28, dy + 61, dw - 56, 18, 6, withA (Deep, 205)); g->text (s.s, dx + 28, dy + 70, dw - 56, 0, 13, 1, Ink); two (o, dx, dy, dw, 60, c); zone (dx + 28, dy + 60, dw - 56, 22, K_Menu, P_AWave + q); arrows (P_AWave + q, dx, dy + 70, dw);
        const float kx = dx + dw + 6, kw = (x + w - 6 - kx) / 5; g->text (o ? "Saw B" : "Saw A", kx + 8, y + 17, 90, -1, 16, 1, c);
        static const int id[5] = { P_AUni, P_AWid, P_AOct, P_ASemi, P_ALev }; static const char* const nm[5] = { "Voices", "Width", "Octave", "Pitch", "Level" };
        for (int i = 0; i < 5; ++i) knob (id[i] + q, kx + kw * ((float) i + 0.5f), y + 54, 15, kw, nm[i], c);
    }
    void subCard (float x, float y, float w)
    {
        g->rect (x, y, w, 98, 12, Panel); const float dw = 206, dx = x + 8, dy = y + 8; g->rect (dx, dy, dw, 82, 8, Deep); g->clip (dx, dy, dw, 82); if (h.src (S_Amp) > 0.001f) moves (dx, dy, dw, 82);
        const float sh = h.live (P_SShape), dr = 1 + 6 * h.live (P_SDrive), lv = h.live (P_SLev);
        terrain (dx + 2, dy + 2, dw - 4, 80, 13, 56, 15, 0.66f, [&] (float a, float u) { const float p = wrap01 (a * 1.5f - t * 0.25f + (1 - u) * 0.3f + 4), tr = p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); const float s0 = fsin (kTau * p); return lv * tanhA ((s0 + sh * (tanhA (tr * 2.2f) - s0)) * dr) * 0.95f; }, Sky, Sky, Deep);
        two (2, dx, dy, dw, 82, Sky); g->unclip();
        const float kx = dx + dw + 6, kw = (x + w - 6 - kx) / 6; g->text ("Sub", kx + 8, y + 17, 90, -1, 16, 1, Sky); g->text ("Between the saws", kx + kw * 3 + 6, y + 17, kw * 3 - 6, -1, 13, 1, Ink); g->rect (kx + kw * 3, y + 12, 1.5f, 74, 0, withA (Ink, 40));
        static const int id[6] = { P_Split, P_SOct, P_SLev, P_Slip, P_Fm, P_Noise }; static const char* const nm[6] = { "Split", "Oct", "Level", "Slip", "FM", "Noise" };
        for (int i = 0; i < 6; ++i) knob (id[i], kx + kw * ((float) i + 0.5f), y + 54, 14, kw, nm[i], i < 3 ? Sky : Ink);
    }
    float respAt (float hz) const
    {
        const float r = hz / maxf (20.0f, rc), q = 0.55f + 11 * rr * rr * rr + 1.6f * rr, d = fsqrt ((1 - r * r) * (1 - r * r) + r * r / (q * q)); float y;
        if (rt == 0) y = 1 / (d * fsqrt ((1 - r * r) * (1 - r * r) + r * r / 0.36f)); else if (rt == 1) y = 1 / d; else if (rt == 2) y = r / (q * d) * 1.2f; else y = r * r / d;
        for (int i = 0; i < rn; ++i) { const float f = rp * fpow (rs, (float) i - 0.5f * (float) (rn - 1)), z = hz / f - f / hz; y *= 1 - ra * (1 / (1 + z * z * 1.21f)); }
        const float s = hz / rsplit; y *= s * s / fsqrt (1 + s * s * s * s); return y;
    }
    void filter (float x, float y, float w, float hh)
    {
        g->rect (x, y, w, hh, 12, Panel); g->text ("Filter and notches", x + 14, y + 19, 200, -1, 16, 1, Sun); drop (P_FType, x + w - 104, y + 7, 94, 24);
        const float dx = x + 8, dy = y + 37, dw = w - 16, dh = hh - 37 - 36 - 86; g->rect (dx, dy, dw, dh, 8, Deep); g->clip (dx, dy, dw, dh);
        rc = fromNorm (P_Cut, h.live (P_Cut)); rr = h.live (P_Res); rt = iv (P_FType); rp = fromNorm (P_NPos, h.live (P_NPos)); ra = h.live (P_NAmt); rn = iv (P_NCnt); const float ns = h.live (P_NSpr); rs = 1.16f + 1.9f * ns * ns + 0.5f * ns; rsplit = fromNorm (P_Split, h.live (P_Split));
        const auto hzAt = [] (float q) { return 25 * exp2_ (q * 9.4f); }; const auto xAt = [&] (float hz) { return dx + dw * flog2 (hz / 25) / 9.4f; }; const float base = dy + dh - 4;
        const float f0 = 43.65f * exp2_ (fromNorm (P_Pitch, h.live (P_Pitch)) / 12); const int wa = iv (P_AWave), wb = iv (P_BWave); const float la = h.live (P_ALev), lb = h.live (P_BLev);
        for (int n = 1; n < 120; ++n)
        {
            const float hz = f0 * (float) n, bx = xAt (hz); if (bx > dx + dw) break; const float be = 0.3f + 0.7f * fabs_ (fcos (kPi * slipPh * (float) n + 0.4f * (float) n));
            const float a = fpow (waveAmp (wa, n) * la + waveAmp (wb, n) * lb, 0.45f) * be * minf (1.25f, respAt (hz)) * dh * 0.62f; const Col c = n & 1 ? Mint : Peach; const float bw = n < 9 ? 4.0f : 2.2f; if (a > 0.6f) g->rect (bx - bw / 2, base - a, bw, a, 1, withA (c, 215));
        }
        const float sb = h.live (P_SLev) * dh * 0.72f, sx = xAt (f0 * exp2_ ((float) iv (P_SOct))); if (sb > 1) g->rect (sx - 3.5f, base - sb, 7, sb, 2, Sky);
        const int N = 130; float v[2 * (N + 2)]; for (int i = 0; i < N; ++i) { const float q = (float) i / (N - 1); v[2 * i] = dx + q * dw; v[2 * i + 1] = maxf (dy + 3, base - clampv (fpow (respAt (hzAt (q)), 0.6f), 0.0f, 2.2f) * dh * 0.56f); }
        v[2 * N] = dx + dw; v[2 * N + 1] = dy + dh; v[2 * N + 2] = dx; v[2 * N + 3] = dy + dh; g->poly (v, N + 2, true, 0, withA (Sun, 70), withA (Sun, 8), 0, dy, 0, dy + dh); g->poly (v, N, false, 3, Sun, Sun, 0, 0, 1, 0);
        // two handles
        const float hz[2] = { fromNorm (P_Cut, h.get (P_Cut)), fromNorm (P_NPos, h.get (P_NPos)) }, lv_[2] = { h.get (P_Res), h.get (P_NAmt) }; zone (dx, dy, dw, dh, K_Pad, 0);
        for (int i = 1; i >= 0; --i) { const float cx = clampv (xAt (hz[i]), dx + 12, dx + dw - 12), cy = dy + dh - 16 - lv_[i] * (dh - 34); const bool ht = isHot (K_Pad, i); g->dot (cx, cy, ht ? 10.0f : 8.5f, i ? Deep : Sun); if (i) g->arc (cx, cy, ht ? 9.5f : 8, -3.1416f, 3.1416f, 2.6f, Ink); const char* nm = i ? "Notches" : "Cutoff"; const bool left = cx > dx + dw - 80; g->text (nm, left ? cx - 74 : cx + 14, cy, 60, left ? 1 : -1, 12, 1, Ink); zone (cx - 20, cy - 20, 40, 40, K_Pad, i); }
        g->unclip();
        // the notches' spread: pull the little handle beside them
        { const float cx = clampv (xAt (fromNorm (P_NPos, h.get (P_NPos)) * rs), dx + 16, dx + dw - 10), cy = minf (dy + dh - 12, dy + dh + 4 - h.get (P_NAmt) * (dh - 34)); if (h.get (P_NAmt) > 0.01f) { const bool ht = isHot (K_Pad, 2); g->rect (cx - 2.5f, cy - 9, 5, 18, 2.5f, ht ? Ink : withA (Ink, 150)); zone (cx - 9, cy - 13, 18, 26, K_Pad, 2); } }
        static const int id[5] = { P_Res, P_FDrive, P_Track, P_NAmt, P_NSpr }; static const char* const nm[5] = { "Peak", "Drive", "Track", "Depth", "Spread" };
        const float bw = (dw - 20 - 66) / 5, by = dy + dh + 6; for (int i = 0; i < 5; ++i) bar (id[i], dx + (bw + 4) * (float) i, by, bw, 24, nm[i], i < 3 ? 0x8a7524ff : 0x2f7a70ff, false, 12);
        { const float cx = dx + dw - 66; g->rect (cx, by, 66, 24, 7, Well); Str s; s.num ((float) iv (P_NCnt), 0); s << (iv (P_NCnt) == 1 ? " notch" : ""); g->text (s.s, cx, by + 12, 66, 0, 12, 1, Ink); arrows (P_NCnt, cx, by + 12, 66); }
        const float ey = by + 31, ew = (dw - 8) / 2, eh = y + hh - 8 - ey; envelope (E_Amp, dx, ey, ew, eh, srcCol (S_Amp), "Volume", h.src (S_Amp)); envelope (E_Mod, dx + ew + 8, ey, ew, eh, srcCol (S_Env), "Movement", h.src (S_Env));
        if (fabs_ (h.live (P_Cut) - h.get (P_Cut)) + fabs_ (h.live (P_Res) - h.get (P_Res)) + fabs_ (h.live (P_NPos) - h.get (P_NPos)) + fabs_ (h.live (P_NAmt) - h.get (P_NAmt)) > 0.004f || h.src (S_Amp) > 0.001f) moves (dx, dy, dw, dh);
    }
    void effects (float x, float y, float w, float hh)
    {
        g->rect (x, y, w, hh, 12, Panel); g->text ("Effects", x + 14, y + 19, 200, -1, 16, 1, Ink);
        static const int on[8] = { P_CoOn, P_PhOn, P_GrOn, P_VoOn, P_CrOn, P_SqOn, P_WiOn, P_SpOn }, ex[8] = { P_CoTune, P_PhRate, P_GrType, P_VoPos, P_CrRate, P_SqTilt, P_WiRate, P_SpSize }; static const char* const nm[8] = { "Comb", "Phase", "Grit", "Vowel", "Crush", "Squash", "Wide", "Space" }, * const en[8] = { "Tune", "Rate", "", "Shape", "Rate", "Tilt", "Rate", "Size" };
        const float rh = (hh - 42) / 8;
        for (int i = 0; i < 8; ++i)
        {
            const float ry = y + 35 + rh * (float) i, bh = rh - 5; const bool o = h.get (on[i]) > 0.5f; const float ew = w * 0.27f;
            g->rect (x + 8, ry, 36, bh, 7, Well); g->dot (x + 26, ry + bh / 2, 7, o ? Pink : Cap); zone (x + 8, ry, 36, bh, K_Toggle, on[i]);
            bar (on[i] + 1, x + 50, ry, w - 58 - ew - 6, bh, nm[i], o ? Rose : 0x3a4a55ff, true);
            if (ex[i] == P_GrType) drop (P_GrType, x + w - 8 - ew, ry, ew, bh); else bar (ex[i], x + w - 8 - ew, ry, ew, bh, en[i], o ? 0x5a4058ff : 0x33424dff, false, 13);
        }
    }
    void macros (float x, float y, float w, int cols, float hh)
    {
        const float gap = 8, bw = (w - gap * (float) (cols - 1)) / (float) cols;
        for (int m = 0; m < NumMacros; ++m)
        {
            const float bx = x + (bw + gap) * (float) (m % cols), by = y + (hh + gap) * (float) (m / cols), n = h.macro (m); const bool ht = isHot (K_Macro, m);
            g->rect (bx, by, bw, hh, 10, Panel); g->clip (bx, by, bw, hh); if (n > 0.002f) g->rect (bx, by, bw * n, hh, n > 0.97f ? 10.0f : 4.0f, mixc (0x2f8f78ff, 0xc2633dff, (float) m / 7)); g->unclip(); if (tab == T_Macros && mac == m) g->frame (bx + 1, by + 1, bw - 2, hh - 2, 10, 2, Ink);
            zone (bx, by, bw, hh, K_Macro, m); handle (bx + 17, by + hh / 2, mixc (0x52f0b2ff, 0xff9e68ff, (float) m / 7), K_MacroSource, m);
            g->text (h.macroName (m), bx + 31, by + (tall ? 17 : hh / 2), bw - 38, -1, 16, 1, Ink); Str s; s.num (n * 100, 0); g->text (s.s, bx + 31, by + (tall ? 36 : hh / 2), bw - 42, tall ? -1 : 1, 14, 0, ht ? Ink : Mute);
        }
    }

    // ---- what moves
    float laneAt (int l, int i) { const int p = iv (P_PPat); return p == 0 ? h.drawn()[l * LanePts + i] : patternAt (p, l, i); }
    void own()       // drawing on a built-in pattern makes it yours
    {
        const int p = iv (P_PPat); if (p == 0) return; float* d = h.drawn(); for (int l = 0; l < Lanes; ++l) for (int i = 0; i < LanePts; ++i) d[l * LanePts + i] = patternAt (p, l, i);
        h.grab (P_PPat, true); h.set (P_PPat, 0); h.grab (P_PPat, false);
    }
    int bars() { return 1 << iv (P_PBars); }
    void paint (float x, float y, int mods_, bool first)
    {
        own(); const int n = bars() * BarPts; float* d = h.drawn() + lane * LanePts;
        int i = clampv ((int) ((x - act.x) / act.w * (float) n), 0, n - 1); float v = clampv (1 - (y - act.y - 8) / (act.h - 16), 0.0f, 1.0f); if (v < 0.03f) v = 0; if (v > 0.97f) v = 1;
        if (first) { li = i; lvv = v; selBar = i / BarPts; }
        if (mods_ & Shift) { const int a = i / 2 * 2; for (int k = a; k < a + 2; ++k) d[k] = v; }
        else { const int a = li < i ? li : i, b = li < i ? i : li; for (int k = a; k <= b; ++k) d[k] = i == li ? v : lvv + (v - lvv) * (float) (k - li) / (float) (i - li); }
        li = i; lvv = v; h.drawnChanged();
    }
    void stamp (int s) { own(); const int b = selBar < bars() ? selBar : bars() - 1; float* d = h.drawn() + lane * LanePts + b * BarPts; for (int i = 0; i < BarPts; ++i) d[i] = shapeAt (s, (float) i / BarPts); h.drawnChanged(); }
    void goesTo (int s, Str& o) { int n = 0; for (int i = 0; i < NumMods; ++i) if (iv (P_Mod1 + i * 3) == s && iv (P_Mod1 + i * 3 + 1) > 0 && fabs_ (h.get (P_Mod1 + i * 3 + 2) - 0.5f) > 0.002f) { if (n++) o << ", "; choice (LOW_DESTS, iv (P_Mod1 + i * 3 + 1), o); } if (! n) o << "Drag the dot"; }

    void mods (float x, float y, float w, float hh)
    {
        g->rect (x, y, w, hh, 12, Panel); static const char* const nm[8] = { "Performer", "LFO 1", "LFO 2", "Mod env", "Amp env", "Matrix", "Macros", "Voice" }; static const int sc[8] = { 0, S_L1, S_L2, S_Env, S_Amp, 0, 0, 0 };
        const int cols = tall ? 4 : 8; const float gap = 6, tw = tall ? (w - 16 - gap * 3) / 4 : 104;
        for (int i = 0; i < 8; ++i) { const float bx = x + 8 + (tw + gap) * (float) (i % cols), by = y + 8 + 34 * (float) (i / cols); const bool s = sc[i] > 0; button (s ? "" : nm[i], bx, by, tw, 28, tab == i, K_Tab, i); if (s) { g->text (nm[i], bx + 24, by + 14, tw - 28, 0, 13, 1, tab == i ? Well : Ink); handle (bx + 15, by + 14, srcCol (sc[i]), K_Source, sc[i]); } }
        const float top = y + (tall ? 80.0f : 44.0f), ih = y + hh - 8 - top, ix = x + 8, iw = w - 16;
        if (tab == T_Perf) performer (ix, top, iw, ih); else if (tab == T_L1 || tab == T_L2) lfo (tab - T_L1, ix, top, iw, ih); else if (tab == T_Env || tab == T_Amp) env (tab == T_Amp, ix, top, iw, ih); else if (tab == T_Matrix) matrix (ix, top, iw, ih); else if (tab == T_Macros) macroPage (ix, top, iw, ih); else voicePage (ix, top, iw, ih);
    }
    void performer (float x, float y, float w, float hh)
    {
        float cx = x; const float bh = 28; drop (P_PPat, cx, y, tall ? 140 : 148, bh); cx += tall ? 146 : 154;
        static const char* const bn[5] = { "1", "2", "4", "8", "16" }; for (int i = 0; i < 5; ++i) { button (bn[i], cx, y, 30, bh, iv (P_PBars) == i, K_Choice, P_PBars * 256 + i); cx += 33; } g->text (tall ? "bars" : "bars", cx + 2, y + bh / 2, 34, -1, 13, 0, Mute); cx += 40;
        drop (P_PTrig, cx, y, 74, bh); cx += 80; if (! tall) { bar (P_PSmo, cx, y, 90, bh, "Smooth", 0x4a5f6dff, false, 13); cx += 98; }
        const float sx = tall ? x : cx, sy = tall ? y + 34 : y, sw = (x + w - sx) / (tall ? 12 : NumIcons);
        for (int i = 0; i < NumIcons; ++i)
        {
            const float bx = sx + sw * (float) (i % (tall ? 12 : 99)), by = sy + (tall ? 26.0f * (float) (i / 12) : 0), ww = sw - 3, q = tall ? 23 : bh; g->rect (bx, by, ww, q, 5, isHot (K_Stamp, i) ? 0x33485600 | 0xff : Well);
            float v[2 * 25]; for (int k = 0; k < 25; ++k) { const float u = (float) k / 24; v[2 * k] = bx + 4 + u * (ww - 8); v[2 * k + 1] = by + q - 5 - shapeAt (icon[i], minf (u, 0.999f)) * (q - 10); } g->poly (v, 25, false, 1.6f, srcCol (S_P1 + lane), srcCol (S_P1 + lane), 0, 0, 1, 0); zone (bx, by, sw, q, K_Stamp, i);
        }
        const float ty = tall ? y + 90 : y + 36, th = y + hh - ty, lw = tall ? 92 : 148, lh = (th - 9) / 4;
        for (int l = 0; l < Lanes; ++l)
        {
            const float by = ty + (lh + 3) * (float) l; const bool on = lane == l; const Col c = srcCol (S_P1 + l); g->rect (x, by, lw, lh, 7, on ? mixc (Well, c, 0.28f) : Well); if (on) g->frame (x + 1, by + 1, lw - 2, lh - 2, 7, 1.6f, c); zone (x, by, lw, lh, K_Lane, l); handle (x + 16, by + lh / 2, c, K_Source, S_P1 + l); Str s; goesTo (S_P1 + l, s); g->text (s.s, x + 31, by + lh / 2, lw - 36, -1, 13, 1, Ink);
        }
        const float px_ = x + lw + 8, pw = w - lw - 8; const int nb = bars(), n = nb * BarPts; g->rect (px_, ty, pw, th, 8, Deep); g->clip (px_, ty, pw, th); const float bw = pw / (float) nb; const int sb = selBar < nb ? selBar : nb - 1;
        g->rect (px_ + bw * (float) sb, ty, bw, th, 0, 0x1c2c37ff); const int div = nb <= 4 ? 16 : (nb == 8 ? 4 : 2); for (int b = 0; b < nb; ++b) { for (int q = 0; q < div; ++q) g->rect (px_ + bw * ((float) b + (float) q / (float) div), ty, 1, th, 0, q == 0 ? withA (Ink, 60) : withA (Ink, q % 4 == 0 ? 28 : 12)); Str s; s.num ((float) (b + 1), 0); g->text (s.s, px_ + bw * (float) b + 6, ty + 10, 30, -1, 12, 1, Mute); }
        const int stepN = n > 256 ? 2 : 1, cnt = n / stepN; static float v[2 * (512 + 6)];
        for (int k = 1; k <= Lanes; ++k)
        {
            const int l = (lane + k) % Lanes; const bool on = l == lane; const Col c = srcCol (S_P1 + l);
            for (int i = 0; i < cnt; ++i) { v[2 * i] = px_ + pw * (float) i / (float) cnt; v[2 * i + 1] = ty + th - 8 - laneAt (l, i * stepN) * (th - 16); } v[2 * cnt] = px_ + pw; v[2 * cnt + 1] = v[2 * cnt - 1];
            if (on) { v[2 * cnt + 2] = px_ + pw; v[2 * cnt + 3] = ty + th; v[2 * cnt + 4] = px_; v[2 * cnt + 5] = ty + th; g->poly (v, cnt + 3, true, 0, withA (c, 150), withA (c, 18), 0, ty, 0, ty + th); }
            g->poly (v, cnt + 1, false, on ? 2.6f : 1.4f, withA (c, on ? 255 : 90), withA (c, on ? 255 : 90), 0, 0, 1, 0);
        }
        const float hx = px_ + pw * h.perfPos(); moves (hx - 16, ty, 80, th); if (h.perfPos() > 0.9f) moves (px_, ty, 80, th); g->rect (hx - 1, ty, 2, th, 0, Ink); g->dot (hx, ty + th - 8 - h.src (S_P1 + lane) * (th - 16), 5, Ink); g->unclip(); zone (px_, ty, pw, th, K_Perf, 0);
    }
    static float lfoPic (int s, float p) { static const float r[9] = { 0.3f, -0.7f, 0.9f, -0.2f, 0.5f, -0.95f, 0.1f, 0.7f, 0.3f }; p = wrap01 (p); switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: return r[(int) (p * 8)]; default: { const int i = (int) (p * 8); const float f = p * 8 - (float) i, q = f * f * (3 - 2 * f); return r[i] + (r[i + 1] - r[i]) * q; } } }
    void lfo (int l, float x, float y, float w, float hh)
    {
        const int o = l * (P_L2Shape - P_L1Shape); const Col c = srcCol (S_L1 + l); const float rw = tall ? w : 420, dw = tall ? w : w - rw - 12, dh = tall ? hh - 100 : hh; g->rect (x, y, dw, dh, 8, Deep);
        float v[2 * 162]; const int s = iv (P_L1Shape + o); for (int i = 0; i < 160; ++i) { const float q = (float) i / 159; v[2 * i] = x + 10 + q * (dw - 20); v[2 * i + 1] = y + dh / 2 - lfoPic (s, minf (q * 2, 1.9999f)) * (dh / 2 - 12); } g->poly (v, 160, false, 3, c, c, 0, 0, 1, 0);
        moves (x, y, dw, dh); const float ph = h.lfoPos (l); g->dot (x + 10 + ph * 0.5f * (dw - 20), y + dh / 2 - h.src (S_L1 + l) * (dh / 2 - 12), 6, Ink);
        const float rx = tall ? x : x + dw + 12, ry = tall ? y + dh + 8 : y + 4; const float cw = tall ? (w - 16) / 3 : 132; drop (P_L1Shape + o, rx, ry, cw, 32); drop (P_L1Sync + o, rx + cw + 8, ry, cw, 32); drop (P_L1Trig + o, rx + (cw + 8) * 2, ry, cw, 32, "Starts: ");
        bar (P_L1Hz + o, rx, ry + 42, tall ? cw * 2 + 8 : 272, 32, "Free rate", iv (P_L1Sync + o) == 0 ? 0x6a5fb0ff : 0x3a4a55ff, true, 14); if (! tall) { Str t2; t2 << "Moves: "; goesTo (S_L1 + l, t2); g->text (t2.s, rx, ry + 100, rw, -1, 14, 0, Mute); g->text ("Drag the dot on the tab onto any knob", rx, ry + 124, rw, -1, 14, 0, Mute); }
    }
    void env (bool isAmp, float x, float y, float w, float hh)
    {
        const int b = isAmp ? P_AAtk : P_EAtk; const Col c = srcCol (isAmp ? S_Amp : S_Env); const float rw = tall ? w : 300, dw = tall ? w : w - rw - 16, dh = tall ? hh - 84 : hh; envelope (isAmp ? E_Amp : E_Mod, x, y, dw, dh, c, nullptr, h.src (isAmp ? S_Amp : S_Env));
        static const char* const nm[4] = { "Attack", "Decay", "Sustain", "Release" }; const float rx = tall ? x : x + dw + 16, bw = (rw - 8) / 2, ry = tall ? y + dh + 8 : y; for (int i = 0; i < 4; ++i) bar (b + i, rx + (bw + 8) * (float) (i % 2), ry + 38 * (float) (i / 2), bw, 32, nm[i], mixc (Well, c, 0.4f), true, 13);
        if (! tall) { Str t2; t2 << (isAmp ? "Also moves: " : "Moves: "); goesTo (isAmp ? S_Amp : S_Env, t2); g->text (t2.s, rx, y + 96, rw, -1, 14, 0, Mute); g->text ("Drag the points", rx, y + 120, rw, -1, 14, 0, Mute); }
    }
    void matrix (float x, float y, float w, float hh)
    {
        const int cols = 2, rows = 8; const float cw = (w - 12) / cols, rh = hh / rows; flashT -= 0.03f;
        for (int i = 0; i < NumMods; ++i)
        {
            const float bx = x + (cw + 12) * (float) (i / rows), by = y + rh * (float) (i % rows), bh = rh - 3; const int q = P_Mod1 + i * 3, s = iv (q); const Col c = srcCol (s); const float sw = tall ? 0.30f : 0.24f, a = h.get (q + 2);
            cell (q, bx, by, cw * sw, bh, s ? c : Mute); cell (q + 1, bx + cw * sw + 4, by, cw * sw, bh, iv (q + 1) ? Ink : Mute); const float ax = bx + cw * sw * 2 + 8, aw = cw - (cw * sw * 2 + 8) - 28;
            g->rect (ax, by, aw, bh, 5, Well); const float lo = minf (0.5f, a), hi = maxf (0.5f, a); if (s) g->rect (ax + aw * lo, by, maxf (1.5f, aw * (hi - lo)), bh, 2, mixc (Well, c, 0.6f)); g->rect (ax + aw / 2, by, 1, bh, 0, withA (Ink, 70)); if (flash == i && flashT > 0) g->frame (ax, by, aw, bh, 5, 2, Ink);
            if (s) { Str v; v.num ((a * 2 - 1) * 100, 0).ch ('%'); g->text (v.s, ax + 6, by + bh / 2, aw - 12, 1, 12, 0, Ink); } zone (ax, by, aw, bh, K_Bar, q + 2);
            cross (bx + cw - 12, by + bh / 2, K_Clear, i, s > 0);
        }
    }
    void cross (float cx, float cy, int k, int id, bool on) { const Col c = on ? (isHot (k, id) ? Ink : Mute) : withA (Mute, 50); g->line (cx - 4, cy - 4, cx + 4, cy + 4, 1.8f, c); g->line (cx - 4, cy + 4, cx + 4, cy - 4, 1.8f, c); if (on) zone (cx - 11, cy - 11, 22, 22, k, id); }
    void cell (int p, float x, float y, float w, float hh, Col c) { Str s; value (p, h.get (p), s); g->rect (x, y, w, hh, 5, isHot (K_Menu, p) ? 0x22323dff : Well); g->text (s.s, x + 7, y + hh / 2, w - 12, -1, 12, 1, c); zone (x, y, w, hh, K_Menu, p); }
    void macroPage (float x, float y, float w, float hh)
    {
        Str s; s << h.macroName (mac) << " moves these. Drag a macro’s dot onto any knob to add one"; g->text (s.s, x + 2, y + 10, w, -1, 14, 1, Ink); const int cols = tall ? 1 : 2; const float cw = (w - 12 * (float) (cols - 1)) / (float) cols, rh = (hh - 26) / (float) (6 / cols);
        for (int i = 0; i < 6; ++i)
        {
            const float bx = x + (cw + 12) * (float) (i / (6 / cols)), by = y + 26 + rh * (float) (i % (6 / cols)), bh = rh - 6; float a; const int p = h.macroSlot (mac, i, a); g->rect (bx, by, cw - 30, bh, 7, Well); Str n; if (p >= 0) n << kParams[p].group << ": " << (p >= P_Mod1 ? "amount" : kParams[p].name); else n << "Empty"; 
            if (p >= 0) { const float m = bx + (cw - 30) / 2, e = a * (cw - 30) / 2; g->rect (minf (m, m + e), by, maxf (2.0f, fabs_ (e)), bh, 2, mixc (0x2f8f78ff, 0xc2633dff, (float) mac / 7)); zone (bx, by, cw - 30, bh, K_Slot, i); Str v; v.num (a * 100, 0).ch ('%'); g->text (v.s, bx + 10, by + bh / 2, cw - 50, 1, 14, 0, Ink); }
            g->text (n.s, bx + 12, by + bh / 2, cw - 100, -1, 14, 1, p >= 0 ? Ink : Mute); cross (bx + cw - 13, by + bh / 2, K_SlotClear, i, p >= 0);
        }
    }
    void voicePage (float x, float y, float w, float hh)
    {
        static const char* const md[3] = { "Mono", "Legato", "Poly" }; for (int i = 0; i < 3; ++i) button (md[i], x + 82 * (float) i, y + 4, 78, 32, iv (P_Mode) == i, K_Choice, P_Mode * 256 + i, Ink, 14);
        static const char* const say_[3] = { "Every note starts again", "Joined notes slide, and keep the movement going", "Up to six notes at once" }; g->text (say_[iv (P_Mode)], x + (tall ? 0 : 258), y + (tall ? 52 : 20), 360, -1, 14, 0, Mute);
        static const int id[6] = { P_Glide, P_Pitch, P_Drift, P_Bend, P_VelAmt, P_Vol }; static const char* const nm[6] = { "Glide", "Pitch", "Drift", "Bend range", "Velocity", "Volume" }; const float kw = w / 6; for (int i = 0; i < 6; ++i) knob (id[i], x + kw * ((float) i + 0.5f), y + (tall ? 116 : 96), tall ? 24.0f : 27.0f, kw, nm[i], Ink); (void) hh;
    }

    // ---- on top of everything
    void drawMenu()
    {
        const int n = (int) kParams[menu].max + 1, cur = iv (menu), per = n > 14 ? 12 : n, cols = (n + per - 1) / per; const float cw = tall ? 124 : 138, rh = 28, w = cw * (float) cols + 12, hh = rh * (float) per + 12; float x = clampv (menuX, 6.0f, W - w - 6), y = menuY; if (y + hh > H - 6) y = maxf (6.0f, H - hh - 6);
        zone (0, 0, W, H, K_None, 0); g->rect (x - 2, y + 3, w + 4, hh + 2, 12, 0x00000066); g->rect (x, y, w, hh, 11, 0x33485600 | 0xff);
        for (int i = 0; i < n; ++i) { Str s; choice (kParams[menu].choices, i, s); const float bx = x + 6 + cw * (float) (i / per), by = y + 6 + rh * (float) (i % per); if (i == cur || isHot (K_Item, i)) g->rect (bx, by, cw - 2, rh - 2, 7, i == cur ? Sun : 0x45606fff); g->text (s.s, bx + 10, by + rh / 2 - 1, cw - 18, -1, 14, i == cur, i == cur ? Well : Ink); zone (bx, by, cw - 2, rh - 1, K_Item, i); }
    }
    void wires()
    {
        if (! dragging || (act.kind != K_Source && act.kind != K_MacroSource)) return; const float x0 = act.x + act.w / 2, y0 = act.y + act.h / 2; float v[2 * 21]; for (int i = 0; i <= 20; ++i) { const float q = (float) i / 20; v[2 * i] = x0 + (mx - x0) * q; v[2 * i + 1] = y0 + (my - y0) * q + fsin (q * kPi) * 26; }
        g->poly (v, 21, false, 3, dropCol(), dropCol(), 0, 0, 1, 0); g->dot (mx, my, 7, dropCol());
    }
    void bubble()
    {
        const Zone z = dragging ? act : hot; if (z.kind != K_Knob && ! (z.kind == K_Bar && dragging && ! rowOf (z.id)) && ! (z.kind == K_Bar && (z.w < 125 || z.id == P_Gun + gun::P_HitDec) && ! rowOf (z.id)) && z.kind != K_Point && z.kind != K_Two && ! (dragging && (z.kind == K_Hero || z.kind == K_Pad))) return; Str s;
        if (z.kind == K_Hero) { s << "Slip "; value (P_Slip, h.get (P_Slip), s); s << "   Cutoff "; value (P_Cut, h.get (P_Cut), s); } else if (z.kind == K_Two) { s << kParams[twoX (z.id)].name << " "; value (twoX (z.id), h.get (twoX (z.id)), s); s << "   " << kParams[twoY (z.id)].name << " "; value (twoY (z.id), h.get (twoY (z.id)), s); } else if (z.kind == K_Point) { int a, b; point (z.id, a, b); if (a >= 0) { s << kParams[a].name << " "; value (a, h.get (a), s); } if (b >= 0) { s << (a >= 0 ? "   " : "") << kParams[b].name << " "; value (b, h.get (b), s); } } else if (z.kind == K_Pad && z.id == 2) { s << "Spread "; value (P_NSpr, h.get (P_NSpr), s); } else if (z.kind == K_Pad) { value (z.id ? P_NPos : P_Cut, h.get (z.id ? P_NPos : P_Cut), s); s << "   "; value (z.id ? P_NAmt : P_Res, h.get (z.id ? P_NAmt : P_Res), s); } else value (z.id, h.get (z.id), s);
        const float w = 22 + 7.6f * (float) s.n, big = z.kind == K_Hero || z.kind == K_Pad; float x = (big ? mx : z.x + z.w / 2) - w / 2, y = (big ? my - 40 : z.y - 22); x = clampv (x, 4.0f, W - w - 4); y = maxf (y, 4.0f); g->rect (x, y, w, 24, 12, Ink); g->text (s.s, x, y + 12, w, 0, 13, 1, Well);
    }
    static bool rowOf (int p) { return p >= P_Mod1 && p < P_Mod1 + NumMods * 3; }
    void toast() { if (toastT <= 0) return; const float w = 40 + 7.6f * (float) toastS.n, x = (W - w) / 2, y = tall ? 226 : 168; g->rect (x, y, w, 32, 16, Ink); g->text (toastS.s, x, y + 16, w, 0, 14, 1, Well); }

    Host& h; Canvas* g = nullptr; Zone zones[MaxZ]; int zn = 0; Zone hot, act;
    float mx = 0, my = 0, px = 0, py = 0, acc = 0, accs[2] = {}; bool dragging = false, moved = false;
    float t = 3, slipPh = 0.2f, amp = 0, headH = 56; int tab = 0, lane = 0, selBar = 0, mac = 0, menu = -1, li = 0; float lvv = 0, menuX = 0, menuY = 0;
    bool browsing = false; menu::Menu<Ui> list_ { *this }; mutable int peekI = -1; mutable float peekV[NumParams]; Str toastS; float toastT = 0; int flash = -1; float flashT = 0; int icon[NumIcons];
    float rc = 1000, rr = 0, rp = 600, ra = 0, rs = 1.3f, rsplit = 90; int rt = 0, rn = 3; float pic[NumWaves][2][PicN];
};
} // namespace low
