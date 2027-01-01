// Highlife's window. It draws through Canvas and talks through Host, so the plug-in and the browser share every pixel of it.
// The sky at the top is the sound: its shape is the spectrum you're hearing. Drag across to morph, up to open the filter.
#pragma once
#include "Spectrum.h"
#include "Presets.h"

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
    void layout (bool) {}
    enum { Shift = 1, Alt = 2 };
    bool hit (float x, float y) const { return find (x, y) >= 0; }
    bool soft (float x, float y) const { const int i = find (x, y); if (i < 0) return true; const int k = zones[i].kind; return k != K_Knob && k != K_Sky && k != K_Node && k != K_Macro && k != K_List && k != K_Sound && k != K_Env; }
    bool wantsKeys() const { return browsing; }
    void hover (float x, float y) { mx = x; my = y; const int i = find (x, y); hot = i < 0 ? Zone {} : zones[i]; }
    void down (float x, float y, int mods, int clicks)
    {
        (void) mods; hover (x, y); px = x; py = y; moved = false; dragging = true; act = hot; const int p = act.id;
        if (menu >= 0) { if (act.kind == K_Item) pick (menu, p); menu = -1; act = {}; return; }
        switch (act.kind)
        {
            case K_Knob: if (clicks >= 2) { pickN (p, toNorm (p, kParams[p].def)); act = {}; break; } acc = h.get (p); h.grab (p, true); break;
            case K_Macro: if (clicks >= 2) { h.grabMacro (p, true); h.setMacro (p, 0); h.grabMacro (p, false); act = {}; break; } acc = h.macro (p); h.grabMacro (p, true); break;
            case K_Sky: acc = h.get (P_Morph); acc2 = h.get (P_Cut); h.grab (P_Morph, true); h.grab (P_Cut, true); break;
            case K_Node: acc = h.get (P_J1 + p); h.grab (P_J1 + p, true); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; acc = h.get (q[p]); acc2 = h.get (P_Sus); h.grab (q[p], true); if (p == 1) h.grab (P_Sus, true); break; }
            case K_Toggle: pickN (p, h.get (p) > 0.5f ? 0.0f : 1.0f); break;
            case K_Choice: pick (p >> 8, p & 255); break;
            case K_Step: { const int q = p >> 1, d = p & 1 ? 1 : -1, n = (int) (kParams[q].max - kParams[q].min); int v = (int) (h.get (q) * (float) n + 0.5f) + d; const bool round = kParams[q].choices != nullptr; if (v < 0) v = round ? n : 0; if (v > n) v = round ? 0 : n; pick (q, v); break; }
            case K_Menu: menu = p; menuX = act.x; menuY = act.y + act.h + 4; break;
            case K_Tab: tab = p; break;
            case K_Prev: stepSound (-1); break; case K_Next: stepSound (1); break;
            case K_Name: browsing = ! browsing; if (browsing) { group = h.current() >= 0 ? h.soundGroup (h.current()) : -1; scroll = 0; typedN = 0; typed[0] = 0; } break;
            case K_Group: group = p - 1; scroll = 0; typedN = 0; typed[0] = 0; break;
            case K_Save: h.save(); break; case K_Riff: h.setRiff (! h.riff()); break; case K_Forget: h.forget (p); break;
            case K_Dice: dice(); break;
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
            case K_Node: acc = c01 (acc - dy / (jBox[3] - 20) * f); h.set (P_J1 + p, acc); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; if (p == 2) { acc2 = c01 (acc2 - dy / 90 * f); h.set (P_Sus, acc2); } else { acc = c01 (acc + dx / 90 * f); h.set (q[p], acc); if (p == 1) { acc2 = c01 (acc2 - dy / 90 * f); h.set (P_Sus, acc2); } } break; }
            case K_List: case K_Sound: scroll -= dy; if (moved) act.kind = K_List; break;
            default: break;
        }
        px = x; py = y;
    }
    void up (float x, float y)
    {
        if (! dragging) return; dragging = false; const Zone a = act; act = {}; const int p = a.id;
        switch (a.kind)
        {
            case K_Knob: h.grab (p, false); break; case K_Macro: h.grabMacro (p, false); break; case K_Sky: h.grab (P_Morph, false); h.grab (P_Cut, false); break; case K_Node: h.grab (P_J1 + p, false); break;
            case K_Env: { static const int q[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; h.grab (q[p], false); if (p == 1) h.grab (P_Sus, false); break; }
            case K_Sound: if (! moved) h.load (p); break; default: break;
        }
        hover (x, y);
    }
    void wheel (float x, float y, float d) { if (browsing) { scroll -= d * 34; return; } const int i = find (x, y); if (i >= 0 && zones[i].kind == K_Knob) { const int p = zones[i].id; pickN (p, c01 (h.get (p) + d * (isStepped (p) ? 1 / (kParams[p].max - kParams[p].min) : 0.02f))); } }
    void key (int k)
    {
        if (k == 1 || k == 2) { if (browsing) stepIn (k == 1 ? -1 : 1); else stepSound (k == 1 ? -1 : 1); return; } if (! browsing) { if (k == 27) menu = -1; return; }
        if (k == 27) { if (typedN > 0) { typedN = 0; typed[0] = 0; } else browsing = false; } else if (k == 8) { if (typedN > 0) typed[--typedN] = 0; scroll = 0; } else if (k >= 32 && k < 127 && typedN < 30) { typed[typedN++] = (char) k; typed[typedN] = 0; scroll = 0; }
    }

    void draw (Canvas& cv, float dt)
    {
        c = &cv; nz = 0; time += dt; cv.rect (0, 0, W, H, 0, 0x0b0e17ff); header(); if (browsing) browser(); else { skyView (dt); journeyView(); macros(); panel(); } if (menu >= 0) popup();
        if (! dragging && mx >= 0) { const int i = find (mx, my); hot = i < 0 ? Zone {} : zones[i]; }
    }

private:
    enum Kind { K_None, K_Knob, K_Macro, K_Sky, K_Node, K_Env, K_Toggle, K_Choice, K_Step, K_Menu, K_Item, K_Tab, K_Prev, K_Next, K_Name, K_Group, K_Sound, K_List, K_Forget, K_Save, K_Riff, K_Dice, K_Clear, K_Swap };
    struct Zone { int kind = K_None, id = 0; float x = 0, y = 0, w = 0, h = 0; };
    static constexpr Col Ink = 0xeef1f8ff, Dim = 0x8b93abff, Faint = 0x565e78ff, Panel = 0x131826ff, Line = 0x242b3fff, Ice = 0x9fd6ffff, Rose = 0xffa9c6ff, Gold = 0xffd9a1ff, Mint = 0x9ff0cfff;
    static float c01 (float x) { return clampv (x, 0.0f, 1.0f); }
    void zone (int k, int id, float x, float y, float w, float hh) { if (nz < 420) zones[nz++] = { k, id, x, y, w, hh }; }
    int find (float x, float y) const { for (int i = nz; --i >= 0;) { const auto& z = zones[i]; if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) return i; } return -1; }
    bool over (int k, int id) const { return (dragging ? act.kind == k && act.id == id : hot.kind == k && hot.id == id); }
    void pickN (int p, float n) { h.grab (p, true); h.set (p, n); h.grab (p, false); }
    void pick (int p, int v) { pickN (p, kParams[p].max > kParams[p].min ? (float) v / (kParams[p].max - kParams[p].min) : 0); }
    int stepOf (int p) const { return (int) (h.get (p) * (kParams[p].max - kParams[p].min) + 0.5f); }
    void stepSound (int d) { const int n = h.sounds(); int i = h.current(); i = i < 0 ? 0 : (i + d + n) % n; h.load (i); }
    void stepIn (int d) { const int n = h.sounds(); int i = h.current(); for (int k = 0; k < n; ++k) { i = ((i < 0 ? 0 : i) + d + n) % n; if (shown (i)) { h.load (i); return; } } }
    void dice()
    {
        auto r = [this] { return (float) (h.random() % 1000) / 1000; }; pick (P_MatA, (int) (r() * 29.99f)); pick (P_MatB, (int) (r() * 29.99f)); pickN (P_Blur, 0.1f + 0.55f * r()); pickN (P_Strch, r() < 0.75f ? 0.5f : 0.35f + 0.3f * r()); for (int k = 0; k < 8; ++k) pickN (P_J1 + k, r()); pick (P_JMode, (int) (r() * 2.99f)); pick (P_JLen, 1 + (int) (r() * 4.99f));
        pickN (P_Cut, 0.45f + 0.45f * r()); pickN (P_JAmt, 0.5f + 0.5f * r()); pick (P_AirT, (int) (r() * 7.99f)); pickN (P_AirL, r() < 0.5f ? 0.0f : 0.5f * r()); pickN (P_Str, r() < 0.7f ? 0.0f : 0.6f * r()); pickN (P_Shim, r() < 0.5f ? 0.0f : 0.7f * r());
    }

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
    void head (const char* t, float x, float y, float w, float hh, Col col) { c->rect (x, y, w, hh, 10, Panel); c->text (t, x + 14, y + 17, w - 20, -1, 12.5f, 1, col); }
    void button (int k, const char* t, float x, float y, float w, bool on, Col col) { const bool o = hot.kind == k; c->rect (x, y, w, 30, 8, on ? withA (col, 0x40) : o ? 0x222a40ff : 0x171c2bff); c->text (t, x, y + 15, w, 0, 12.5f, 1, on || o ? Ink : 0xc3c9daff); zone (k, 0, x, y, w, 30); }

    void header()
    {
        c->text ("Highlife", 20, 30, 120, -1, 21, 1, Ink); const int i = h.current(); const float x = 250, w = 430; c->rect (x, 12, w, 36, 10, hot.kind == K_Name ? 0x1f263aff : 0x171c2bff); c->text (i >= 0 ? h.soundName (i) : "Your own", x + 40, 23, w - 80, 0, 14.5f, 1, Ink); c->text (i >= 0 ? h.soundHint (i) : "Changed from where it started", x + 40, 39, w - 80, 0, 11, 0, Dim); zone (K_Name, 0, x + 36, 12, w - 72, 36);
        for (int d = 0; d < 2; ++d) { const float ax = d ? x + w - 18 : x + 18, k = d ? 1.0f : -1.0f; const float q[6] = { ax - 3 * k, 24, ax + 3 * k, 30, ax - 3 * k, 36 }; const bool o = hot.kind == (d ? K_Next : K_Prev); c->poly (q, 3, false, 2, o ? Ink : Ice, o ? Ink : Ice, 0, 0, 1, 0); zone (d ? K_Next : K_Prev, 0, d ? x + w - 36 : x, 12, 36, 36); }
        button (K_Riff, h.riff() ? "Stop" : "Play a chord", 696, 15, 108, h.riff(), Mint); button (K_Dice, "Surprise me", 812, 15, 104, false, Gold); button (K_Save, "Save", 924, 15, 60, false, Ice); const float v = h.get (P_Vol); c->text ("Volume", 1000, 30, 52, 1, 11.5f, 0, Dim); c->arc (1080, 31, 13, -2.35f, 2.35f, 2.2f, Line); c->arc (1080, 31, 13, -2.35f, -2.35f + 4.7f * v, 2.6f, over (K_Knob, P_Vol) ? Ink : Ice); char t[24]; value (P_Vol, t); c->text (t, 1100, 31, 66, -1, 11.5f, 0, Dim); zone (K_Knob, P_Vol, 1060, 12, 104, 38);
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
        const float x = 16, y = 306, w = W - 32, hh = 104; c->rect (x, y, w, hh, 10, Panel); c->text ("Journey", x + 14, y + 20, 100, -1, 13.5f, 1, Gold); c->text ("where the morph goes", x + 14, y + 37, 150, -1, 11, 0, Faint); field (P_JLen, x + 12, y + 46, 140, Ink); field (P_JMode, x + 12, y + 74, 140, Ink);
        const float gx = x + 174, gw = w - 174 - 92, gy = y + 10, gh = hh - 20; jBox[0] = gx; jBox[1] = gy; jBox[2] = gw; jBox[3] = gh; for (int i = 0; i < 8; ++i) { const float q = gx + 8 + (gw - 16) * (float) i / 7; c->line (q, gy, q, gy + gh, 1, 0x1d2436ff); }
        float v[8]; for (int i = 0; i < 8; ++i) v[i] = h.get (P_J1 + i); const float cv = h.get (P_JSmo); float q[100 * 2 + 4]; for (int i = 0; i < 100; ++i) { const float t = (float) i / 99; float s = t * 7; const int k = clampv ((int) s, 0, 6); s -= (float) k; const float sm = s * s * (3 - 2 * s); s += (sm - s) * cv; q[i * 2] = gx + 8 + (gw - 16) * t; q[i * 2 + 1] = gy + gh - 10 - (v[k] + (v[k + 1] - v[k]) * s) * (gh - 20); }
        q[200] = gx + gw - 8; q[201] = gy + gh; q[202] = gx + 8; q[203] = gy + gh; c->poly (q, 102, true, 0, withA (Gold, 40), withA (Gold, 2), 0, gy, 0, gy + gh); c->poly (q, 100, false, 2, Gold, Gold, 0, 0, 1, 0);
        const float at = c01 (h.journeyAt()), px2 = gx + 8 + (gw - 16) * at; c->line (px2, gy, px2, gy + gh, 1, withA (Ink, 90)); c->dot (px2, gy + gh - 10 - c01 (h.src (S_Journey)) * (gh - 20), 4, Ink);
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
        if (tab == 0) soundTab (y + 34); else if (tab == 1) moveTab (y + 34); else spaceTab (y + 34);
    }
    void soundTab (float y)
    {
        const float hh = H - y - 14; head ("Body", 16, y, 342, hh, Ice); static const int k1[7] = { P_Blur, P_Strch, P_Width, P_Sub, P_Spread, P_Pitch, P_VelAmt }; for (int i = 0; i < 4; ++i) knob (k1[i], 58 + 86 * (float) i, y + 56, 24, Ice); knob (P_Spread, 58, y + 140, 24, Ice);
        c->text ("Layers", 104, y + 118, 120, -1, 11.5f, 0, Dim); seg (P_Layers, 104, y + 130, 110, Ice); c->text ("Octave", 228, y + 118, 110, -1, 11.5f, 0, Dim); seg (P_Oct, 228, y + 130, 118, Ice);
        c->text ("Play", 104, y + 168, 40, -1, 11.5f, 0, Dim); seg (P_Mode, 138, y + 161, 130, Ice); c->text ("Glide", 272, y + 173, 30, -1, 11, 0, Dim); { const float v = h.get (P_Glide); c->rect (306, y + 171, 40, 4, 2, Line); c->rect (306, y + 171, 40 * v, 4, 2, Ice); c->dot (306 + 40 * v, y + 173, 5, Ink); zone (K_Knob, P_Glide, 268, y + 160, 86, 26); }
        head ("Air", 366, y, 200, hh, Mint); field (P_AirT, 378, y + 32, 176, Mint); knob (P_AirL, 402, y + 102, 24, Mint); knob (P_AirC, 466, y + 102, 24, Mint); knob (P_AirD, 530, y + 102, 24, Mint); { static const char* const d[NumAirs] = { "Breath, tuned to the note", "Gusts that wander", "Drops on glass", "Small bells from the chord", "Embers and old records", "Shortwave hiss", "Voices with no pitch", "A rumble below it all" }; c->text (d[stepOf (P_AirT)], 378, y + 170, 176, 0, 11, 0, Faint); }
        head ("Filter", 574, y, 260, hh, Rose); field (P_FType, 690, y + 8, 132, Rose); knob (P_Cut, 622, y + 78, 27, Rose); knob (P_Res, 704, y + 78, 27, Rose); knob (P_FEnv, 786, y + 78, 27, Rose); knob (P_Track, 622, y + 156, 20, Rose); c->text ("Envelope opens it as the", 660, y + 150, 170, -1, 11, 0, Faint); c->text ("note fades in, or shuts it", 660, y + 165, 170, -1, 11, 0, Faint);
        head ("Shape", 842, y, 322, hh, Gold); const float ex = 858, ew = 290, ey = y + 34, eh = 74; const float A = 12 + 78 * h.get (P_Atk), D = 12 + 66 * h.get (P_Dec), S = h.get (P_Sus), R = 12 + 86 * h.get (P_Rel); const float q[12] = { ex, ey + eh, ex + A, ey, ex + A + D, ey + eh * (1 - S), ex + ew - R, ey + eh * (1 - S), ex + ew, ey + eh, ex, ey + eh }; c->poly (q, 5, true, 0, withA (Gold, 50), withA (Gold, 4), 0, ey, 0, ey + eh); c->poly (q, 5, false, 2, Gold, Gold, 0, 0, 1, 0);
        const float nx[4] = { ex + A, ex + A + D, (ex + A + D + ex + ew - R) / 2, ex + ew - R }, ny[4] = { ey, ey + eh * (1 - S), ey + eh * (1 - S), ey + eh * (1 - S) }; for (int i = 0; i < 4; ++i) { const bool o = over (K_Env, i); if (i != 2) { c->dot (nx[i], ny[i], o ? 7 : 5.5f, Panel); c->frame (nx[i] - 4.5f, ny[i] - 4.5f, 9, 9, 5, 2, o ? Ink : Gold); } zone (K_Env, i, nx[i] - 14, ey - 8, 28, eh + 16); }
        static const int ep[4] = { P_Atk, P_Dec, P_Sus, P_Rel }; for (int i = 0; i < 4; ++i) { const float cx = ex + 36 + 72.5f * (float) i; char t[24]; value (ep[i], t); c->text (t, cx - 36, y + 132, 72, 0, 12.5f, 1, over (K_Knob, ep[i]) || over (K_Env, i) ? Ink : 0xc3c9daff); c->text (kParams[ep[i]].name, cx - 36, y + 149, 72, 0, 11, 0, Dim); zone (K_Knob, ep[i], cx - 36, y + 122, 72, 36); } c->text ("Velocity", 858, y + 174, 50, -1, 11, 0, Dim); { const float v = h.get (P_VelAmt); c->rect (912, y + 172, 90, 4, 2, Line); c->rect (912, y + 172, 90 * v, 4, 2, Gold); c->dot (912 + 90 * v, y + 174, 5, Ink); zone (K_Knob, P_VelAmt, 858, y + 164, 160, 22); } c->text ("Pitch", 1030, y + 174, 34, -1, 11, 0, Dim); { char t[24]; value (P_Pitch, t); c->text (t, 1066, y + 174, 84, -1, 12, 1, over (K_Knob, P_Pitch) ? Ink : 0xc3c9daff); zone (K_Knob, P_Pitch, 1030, y + 164, 120, 22); }
    }
    static float lfoAt (int s, float p) { switch (s) { case 0: return fsin (p * kTau); case 1: return p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < 0.5f ? 1.0f : -1.0f; case 5: { static const float r[8] = { 0.3f, -0.7f, 0.8f, -0.2f, 0.5f, -0.9f, 0.1f, 0.6f }; return r[(int) (p * 7.99f)]; } default: return 0.6f * fsin (p * kTau) + 0.4f * fsin (p * kTau * 3 + 1); } }
    void moveTab (float y)
    {
        const float hh = H - y - 14; for (int l = 0; l < 2; ++l)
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
        head ("Ensemble", 120, y, 150, hh, Ice); knob (P_Ens, 161, y + 78, 27, Ice, "Amount"); knob (P_EnsR, 231, y + 78, 22, Ice); c->text ("three slow copies", 120, y + 148, 150, 0, 11, 0, Faint);
        head ("Resonance", 278, y, 196, hh, Mint); knob (P_Str, 326, y + 78, 27, Mint, "Amount"); knob (P_StrD, 416, y + 78, 22, Mint); c->text ("Tuned to", 290, y + 136, 80, -1, 11, 0, Dim); field (P_StrC, 290, y + 148, 172, Mint);
        head ("Echo", 482, y, 196, hh, Rose); knob (P_Echo, 530, y + 78, 27, Rose, "Amount"); knob (P_EchoF, 620, y + 78, 22, Rose); c->text ("Time", 494, y + 136, 80, -1, 11, 0, Dim); field (P_EchoT, 494, y + 148, 172, Rose);
        head ("Hall", 686, y, 378, hh, Ice); knob (P_Hall, 738, y + 78, 30, Ice, "Amount"); knob (P_HallS, 822, y + 78, 24, Ice); knob (P_Shim, 896, y + 78, 24, Rose); knob (P_HallD, 974, y + 78, 24, Ice); { const bool on = h.get (P_Freeze) > 0.5f, o = hot.kind == K_Toggle; c->rect (700, y + 146, 350, 32, 8, on ? withA (Ice, 0x50) : o ? 0x222a40ff : 0x1a2032ff); c->text (on ? "Frozen. Whatever was in the hall stays there" : "Freeze the hall", 700, y + 162, 350, 0, 12.5f, 1, on ? Ink : 0xc3c9daff); zone (K_Toggle, P_Freeze, 700, y + 146, 350, 32); }
        head ("Low cut", 1072, y, 92, hh, Ink); knob (P_LoCut, 1118, y + 78, 24, 0xc3c9daff, "Below");
    }

    // ---- lists
    bool has (const char* s) const { if (typedN == 0) return true; auto lo = [] (char ch) { return ch >= 'A' && ch <= 'Z' ? (char) (ch + 32) : ch; }; for (; *s; ++s) { int i = 0; while (i < typedN && s[i] && lo (s[i]) == lo (typed[i])) ++i; if (i == typedN) return true; } return false; }
    bool shown (int i) const { if (typedN > 0) return has (h.soundName (i)) || has (h.soundHint (i)); return group < 0 || h.soundGroup (i) == group; }
    void browser()
    {
        const float x = 16, y = 62, hh = H - y - 14; c->rect (x, y, 210, hh, 12, Panel); bool mine = false; for (int i = h.sounds(); --i >= NumPresets;) { mine = true; break; }
        for (int g = -1; g < NumGroups + (mine ? 1 : 0); ++g) { const float yy = y + 12 + 36 * (float) (g + 1); const bool on = group == g && typedN == 0, o = hot.kind == K_Group && hot.id == g + 1; if (on || o) c->rect (x + 8, yy, 194, 32, 8, on ? 0x2a3350ff : 0x1a2032ff); c->text (g < 0 ? "Everything" : g < NumGroups ? kGroups[g].name : "My sounds", x + 20, yy + 16, 180, -1, 13.5f, on, on ? Ink : 0xc3c9daff); zone (K_Group, g + 1, x + 8, yy, 194, 32); }
        c->text (typedN ? "Searching for" : "Type to search", x + 20, y + hh - 44, 180, -1, 11.5f, 0, Faint); if (typedN) c->text (typed, x + 20, y + hh - 24, 180, -1, 14, 1, Gold);
        const float lx = x + 222, lw = W - 32 - 222; c->rect (lx, y, lw, hh, 12, Panel); zone (K_List, 0, lx, y, lw, hh); int n = 0; for (int i = 0; i < h.sounds(); ++i) n += shown (i); const int cols = 3; const float rh = 50, cw = (lw - 20) / cols; const float full = (float) ((n + cols - 1) / cols) * rh + 20; scroll = clampv (scroll, 0.0f, maxf (0.0f, full - hh)); c->clip (lx, y, lw, hh); int k = 0;
        for (int i = 0; i < h.sounds(); ++i) { if (! shown (i)) continue; const float xx = lx + 10 + cw * (float) (k % cols), yy = y + 10 + rh * (float) (k / cols) - scroll; ++k; if (yy < y - rh || yy > y + hh) continue; const bool on = h.current() == i, o = hot.kind == K_Sound && hot.id == i; if (on || o) c->rect (xx + 2, yy + 2, cw - 4, rh - 4, 8, on ? 0x2a3350ff : 0x1a2032ff); c->text (h.soundName (i), xx + 14, yy + 17, cw - 26, -1, 13.5f, 1, on ? Gold : Ink); c->text (h.soundHint (i), xx + 14, yy + 34, cw - 26, -1, 11, 0, Dim); const float zy = maxf (yy, y); zone (K_Sound, i, xx, zy, cw, minf (yy + rh, y + hh) - zy); if (h.soundGroup (i) >= NumGroups) { const float qx = xx + cw - 20, qy = yy + 25; c->line (qx - 4, qy - 4, qx + 4, qy + 4, 1.6f, Faint); c->line (qx + 4, qy - 4, qx - 4, qy + 4, 1.6f, Faint); zone (K_Forget, i, qx - 12, qy - 12, 24, 24); } }
        if (n == 0) c->text ("Nothing by that name", lx, y + 60, lw, 0, 13, 0, Dim); c->unclip();
    }
    void popup()
    {
        const int n = (int) (kParams[menu].max - kParams[menu].min) + 1, cols = n > 24 ? 3 : n > 12 ? 2 : 1, rows = (n + cols - 1) / cols; const float cw = 136, w = cw * (float) cols + 12, hh = 25 * (float) rows + 12; float x = minf (menuX, W - w - 10), y = menuY; if (y + hh > H - 8) y = maxf (8.0f, menuY - hh - 34);
        zone (K_None, 0, 0, 0, W, H); c->rect (x - 1, y - 1, w + 2, hh + 2, 11, 0x3a4464ff); c->rect (x, y, w, hh, 10, 0x171c2bff); for (int i = 0; i < n; ++i) { const float xx = x + 6 + cw * (float) (i / rows), yy = y + 6 + 25 * (float) (i % rows); const bool on = stepOf (menu) == i, o = hot.kind == K_Item && hot.id == i; if (on || o) c->rect (xx, yy, cw, 25, 6, o ? 0x2a3350ff : 0x1f263aff); char t[40]; if (kParams[menu].choices) choice (menu, i, t); else num (t, kParams[menu].min + (float) i, 0); c->text (t, xx + 10, yy + 12.5f, cw - 14, -1, 12.5f, on, on ? Gold : Ink); zone (K_Item, i, xx, yy, cw, 25); }
    }

    Host& h; Canvas* c = nullptr; Zone zones[420]; int nz = 0; Zone hot, act; bool dragging = false, moved = false, browsing = false; float mx = -1, my = -1, px = 0, py = 0, acc = 0, acc2 = 0, scroll = 0, time = 0, hist = 0, glowL = 0, menuX = 0, menuY = 0, jBox[4] = { 0, 0, 1, 100 }, profKey = -1;
    int menu = -1, tab = 0, group = -1, typedN = 0; char typed[32] = {}; float pa[Cols] = {}, pb[Cols] = {}, sky[4][Cols], star[46][3], trail[48] = {};
};
} // namespace high
