// The part of the window for matching a sound: what you see while a file is over it, while it works, and when it's done.
// Lowlife and Highlife share this file.
#pragma once

namespace match
{
enum { Idle, Over, Working, Done, Failed };
enum { DoPick = 1, DoCancel, DoSample, DoPatch, DoCloser, DoAnother, DoUndo, DoClose };
struct View { int state = Idle; float progress = 0; char name[80] = {}, line[160] = {}, made[90] = {}; bool sample = false; };
struct Theme { unsigned panel, line, ink, dim, accent, onAccent; };

struct Panel
{
    struct Btn { int what; float x, y, w, h; } b[8]; int n = 0; float x = 0, y = 0, w = 0, h = 0; bool shown = false;
    // returns what was clicked, 0 for the card itself, -1 for nothing of ours
    int at (float px, float py) const { if (! shown) return -1; for (int i = 0; i < n; ++i) if (px >= b[i].x && px < b[i].x + b[i].w && py >= b[i].y && py < b[i].y + b[i].h) return b[i].what; return px >= x && px < x + w && py >= y && py < y + h ? 0 : -1; }
    template <class C> void draw (C& c, const View* v, const Theme& t, float W, float H, float top, float mx, float my)
    {
        n = 0; shown = v != nullptr && v->state != Idle; if (! shown) return;
        if (v->state == Over)
        {
            x = 0; y = 0; w = W; h = H; c.rect (0, 0, W, H, 0, (t.panel & 0xffffff00u) | 0xe6); c.frame (18, 18, W - 36, H - 36, 18, 3, t.accent);
            c.text ("Drop it here", 0, H * 0.45f, W, 0, 34, 1, t.ink); c.text ("It makes a patch that sounds like your sound. One-shots and single notes work best.", 20, H * 0.45f + 44, W - 40, 0, W < 700 ? 13.0f : 16.0f, 0, t.dim); return;
        }
        const bool narrow = W < 700; w = narrow ? W - 20 : 860; x = (W - w) / 2; y = top; h = v->state == Done ? (narrow ? 148.0f : 104.0f) : 84; c.rect (x - 1, y - 1, w + 2, h + 2, 15, t.line); c.rect (x, y, w, h, 14, t.panel);
        const auto btn = [&] (int what, const char* s, float bx, float by, float bw, bool on) { const bool hot = mx >= bx && mx < bx + bw && my >= by && my < by + 32; c.rect (bx, by, bw, 32, 9, on ? t.accent : t.line); if (hot) c.frame (bx, by, bw, 32, 9, 1.5f, t.ink); c.text (s, bx, by + 16, bw, 0, 14, 1, on ? t.onAccent : t.ink); b[n++] = { what, bx, by, bw, 32 }; };
        if (v->state == Working)
        {
            char s[110]; int k = 0; for (const char* q = "Listening to "; *q; ++q) s[k++] = *q; for (const char* q = v->name; *q && k < 100; ++q) s[k++] = *q; s[k] = 0;
            c.text (s, x + 20, y + 26, w - 150, -1, 17, 1, t.ink); btn (DoCancel, "Stop", x + w - 92, y + 12, 76, false); c.rect (x + 20, y + 56, w - 40, 10, 5, t.line); const float f = v->progress < 0.02f ? 0.02f : v->progress; c.rect (x + 20, y + 56, (w - 40) * f, 10, 5, t.accent); return;
        }
        c.text (v->state == Failed ? v->name : v->made, x + 20, y + 24, w - 130, -1, 17, 1, t.ink); c.text (v->line, x + 20, y + 45, w - 40, -1, narrow ? 12.5f : 14.0f, 0, t.dim); btn (DoClose, v->state == Failed ? "OK" : "Done", x + w - 92, y + 10, 76, v->state == Done); if (v->state == Failed) return;
        float bx = x + 16, by = y + 62; const auto add = [&] (int what, const char* s, float bw, bool on) { if (bx + bw > x + w - 10) { bx = x + 16; by += 40; } btn (what, s, bx, by, bw, on); bx += bw + 8; };
        add (DoSample, v->sample ? "Stop" : "Hear the sample", 136, false); add (DoPatch, "Hear the patch", 128, false); add (DoCloser, "Get closer", 108, false); add (DoAnother, "Try another", 112, false); add (DoUndo, "Undo", 70, false); add (DoPick, "Another sound", 130, false);
    }
};
} // namespace match
