// The preset menu: a search box and character chips across the top, groups with counts down the left, every sound under its heading with a
// small picture and a heart, and the one you're pointing at described on the right. Laid out like Cinderblock's. Lowlife, Longlight and
// Updraft share this file. No framework: it draws through the window's own Canvas.
#pragma once

namespace menu
{
struct Look { unsigned bg, bar, line, ink, dim, accent, onAccent, hot; };

inline void pickFrom (const char* list, int i, char* o) { int n = 0; while (o[n]) ++n; while (list && i > 0 && *list) { if (*list == '|') --i; ++list; } while (list && *list && *list != '|' && n < 150) o[n++] = *list++; o[n] = 0; }
inline void add (const char* a, char* o) { int n = 0; while (o[n]) ++n; while (a && *a && n < 150) o[n++] = *a++; o[n] = 0; }

// S supplies: mCount(), mName(i), mHint(i), mGroup(i), mGroups(), mGroupName(g), mMine(i), mFav(i), mSetFav(i, on), mTags() (how many), mTagName(k), mTagged(i, k),
// mCurrent(), mLoad(i), mForget(i), mArt(i, x, y, w, h, colour, big), mFact(i, k, title, text) (fills text, false when there are no more)
template <class S> struct Menu
{
    S& s; explicit Menu (S& o) : s (o) {}
    bool searching = false; int group = -1, typedN = 0, over = -1; char typed[32] = {}; unsigned tags = 0; float scroll = 0;      // group: -1 all, -2 favorites, -3 yours
    enum { None, Search, Group, Item, Heart, Chip, Bin, Body };
    struct Z { int kind, id; float x, y, w, h; }; Z z[560]; int nz = 0; float X = 0, Y = 0, W = 0, H = 0, listY = 0, listH = 0, full = 0;

    void open() { searching = false; typedN = 0; typed[0] = 0; tags = 0; scroll = 0; over = -1; const int c = s.mCurrent(); group = c < 0 ? -1 : s.mMine (c) ? -3 : s.mGroup (c); }
    const Z* find (float x, float y) const { for (int i = nz; --i >= 0;) if (x >= z[i].x && x < z[i].x + z[i].w && y >= z[i].y && y < z[i].y + z[i].h) return &z[i]; return nullptr; }
    static char low (char c) { return c >= 'A' && c <= 'Z' ? (char) (c + 32) : c; }
    bool has (const char* t) const { for (; t && *t; ++t) { int k = 0; while (typed[k] && low (t[k]) == low (typed[k])) ++k; if (! typed[k]) return true; } return false; }
    bool shown (int i) const
    {
        for (int k = 0; k < 32 && (tags >> k); ++k) if (((tags >> k) & 1) && ! s.mTagged (i, k)) return false;
        if (typedN) return has (s.mName (i)) || has (s.mHint (i)) || (! s.mMine (i) && has (s.mGroupName (s.mGroup (i)))); return group == -1 || (group == -2 ? s.mFav (i) : group == -3 ? s.mMine (i) : ! s.mMine (i) && s.mGroup (i) == group);
    }
    int step (int d) const { const int n = s.mCount(); int c = s.mCurrent(); if (c < 0) c = d > 0 ? -1 : n; for (int k = 0; k < n; ++k) { c = (c + d + n) % n; if (shown (c)) return c; } return s.mCurrent(); }
    void key (int c)       // 6 is Command+F, 8 is delete, 13 leaves the search, 27 clears it
    {
        if (c == 6) { searching = true; return; } if (c == 13) { searching = false; return; } if (c == 27) { searching = false; typedN = 0; typed[0] = 0; return; } if (! searching) return;
        if (c == 8) { if (typedN > 0) typed[--typedN] = 0; } else if (c >= 32 && c < 127 && typedN < 30) { typed[typedN++] = (char) c; typed[typedN] = 0; } scroll = 0;
    }
    void wheel (float d) { scroll -= d; }
    // a press that isn't a drag. Returns false when it wasn't on the menu
    bool click (float x, float y)
    {
        const Z* q = find (x, y); if (q == nullptr) return false; const int id = q->id;
        switch (q->kind)
        {
            case Search: searching = true; break; case Group: group = id; scroll = 0; searching = false; typedN = 0; typed[0] = 0; break; case Chip: tags ^= 1u << id; scroll = 0; break;
            case Item: searching = false; s.mLoad (id); break; case Heart: s.mSetFav (id, ! s.mFav (id)); break; case Bin: s.mForget (id); break; default: searching = false; break;
        }
        return true;
    }
    template <class C> void draw (C& c, const Look& k, float x, float y, float w, float h, float mx, float my, float time, float size = 1)
    {
        nz = 0; X = x; Y = y; W = w; H = h; c.rect (x, y, w, h, 12, k.bg); z[nz++] = { Body, 0, x, y, w, h }; const Z* under = nullptr; const auto add = [&] (int kind, int id, float a, float b, float ww, float hh) { const bool o = mx >= a && mx < a + ww && my >= b && my < b + hh; if (nz < 560) z[nz++] = { kind, id, a, b, ww, hh }; return o; }; (void) under;
        const bool small = w < 700; const float top = small ? 46.0f : 54.0f, lw = small ? 132.0f : 184.0f, rw = w < 980 ? 0.0f : 232.0f; c.rect (x, y, w, top, 12, k.bar); c.rect (x, y + top - 14, w, 14, 0, k.bar); const float f = 14 * size;
        // search
        { const float a = x + 10, b = y + (top - 34) / 2, ww = small ? 150.0f : 230.0f; const bool o = add (Search, 0, a, b, ww, 34); c.rect (a, b, ww, 34, 6, k.bg); if (searching || o) c.frame (a, b, ww, 34, 6, searching ? 2.0f : 1.0f, searching ? k.accent : k.line); char t[40]; int n = 0; for (int i = 0; typed[i]; ++i) t[n++] = typed[i]; if (searching && ((int) (time * 2) & 1)) t[n++] = '|'; t[n] = 0; c.text (typedN || searching ? t : "Search", a + 12, b + 17, ww - 20, -1, f, 0, typedN || searching ? k.ink : k.dim); }
        // character
        { float a = x + (small ? 170.0f : 252.0f); for (int i = 0; i < s.mTags(); ++i) { const char* t = s.mTagName (i); int n = 0; while (t[n]) ++n; const float ww = 20 + 7.4f * (float) n; if (a + ww > x + w - 10) break; const bool on = (tags >> i) & 1, o = add (Chip, i, a, y + (top - 30) / 2, ww, 30); c.rect (a, y + (top - 30) / 2, ww, 30, 6, on ? k.accent : o ? k.hot : k.bg); c.text (t, a, y + top / 2, ww, 0, 13, 1, on ? k.onAccent : k.ink); a += ww + 6; } }
        // groups, with how many are in each
        const int all = s.mCount(), G = s.mGroups(); const float gy = y + top + 8; const float gh = (h - top - 16) / (float) (G + 3) < 36 ? (h - top - 16) / (float) (G + 3) : 36; for (int i = 0; i < G + 3; ++i)
        {
            const int id = i == 0 ? -1 : i == 1 ? -2 : i == 2 ? -3 : i - 3; int n = 0; for (int q = 0; q < all; ++q) n += id == -1 ? 1 : id == -2 ? s.mFav (q) : id == -3 ? s.mMine (q) : ! s.mMine (q) && s.mGroup (q) == id; const float b = gy + gh * (float) i; const bool on = group == id && typedN == 0, o = add (Group, id, x + 8, b, lw - 16, gh - 2);
            if (on || o) c.rect (x + 8, b, lw - 16, gh - 2, 5, on ? k.ink : k.hot); char t[12]; num (t, n); c.text (id == -1 ? "All" : id == -2 ? "Favorites" : id == -3 ? "Mine" : s.mGroupName (id), x + 18, b + gh / 2 - 1, lw - 60, -1, f, on, on ? k.onAccent : k.ink); c.text (t, x + 18, b + gh / 2 - 1, lw - 36, 1, 12, 0, on ? k.onAccent : k.dim);
        }
        c.rect (x + lw, y + top, 1, h - top, 0, k.line); if (rw > 0) c.rect (x + w - rw, y + top, 1, h - top, 0, k.line);
        // the sounds
        const float lx = x + lw + 8, llw = w - lw - rw - 16; int cols = (int) (llw / 196); cols = cols < 1 ? 1 : cols > 4 ? 4 : cols; const float cw = llw / (float) cols, rh = 38; listY = y + top + 4; listH = h - top - 8; const bool heads = group < 0 || typedN > 0; float yy = 0; int found = 0;
        if (scroll > full - listH) scroll = full - listH; if (scroll < 0) scroll = 0; c.clip (x + lw + 1, listY, w - lw - rw - 2, listH); int now = -1; const int N = G + 1;
        for (int g = 0; g < N; ++g)
        {
            int col = 0; bool head = false; for (int i = 0; i < all; ++i)
            {
                const bool mine = s.mMine (i); if ((mine ? G : s.mGroup (i)) != g || ! shown (i)) continue; ++found; if (! head) { head = true; if (heads) { const float b = listY + yy - scroll; if (b > listY - 30 && b < listY + listH) c.text (mine ? "Mine" : s.mGroupName (g), lx + 6, b + 16, llw, -1, 13, 1, k.dim); yy += 28; } }
                const float b = listY + yy - scroll, a = lx + cw * (float) col; if (b > listY - rh && b < listY + listH)
                {
                    const float vy = b < listY ? listY : b, vh = b + rh - 2 > listY + listH ? listY + listH - vy : b + rh - 2 - vy; const bool on = i == s.mCurrent(), o = add (Item, i, a, vy, cw - 4, vh); if (o) now = i; if (on || o) c.rect (a, b, cw - 4, rh - 2, 5, on ? k.accent : k.hot); const unsigned ink = on ? k.onAccent : k.ink; s.mArt (i, a + 8, b + 8, 28, rh - 18, on ? k.onAccent : k.dim, false); c.text (s.mName (i), a + 44, b + rh / 2 - 1, cw - 78 - (mine ? 18.0f : 0), -1, f, on, ink);
                    const bool fv = s.mFav (i); if (fv || on || o) { const float hx = a + cw - 20, hy = b + rh / 2 - 1; heart (c, hx, hy, fv, ink); add (Heart, i, hx - 12, vy, 24, vh); } if (mine && (on || o)) { const float hx = a + cw - 44, hy = b + rh / 2 - 1; c.line (hx - 4, hy - 4, hx + 4, hy + 4, 1.8f, ink); c.line (hx - 4, hy + 4, hx + 4, hy - 4, 1.8f, ink); add (Bin, i, hx - 10, vy, 20, vh); }
                }
                if (++col == cols) { col = 0; yy += rh; }
            }
            if (col) yy += rh; if (head && heads) yy += 4;
        }
        full = yy + 10; if (found == 0) { c.text (group == -2 && ! typedN ? "No favorites yet. Press the heart beside a sound to keep it here." : group == -3 && ! typedN ? "Nothing saved yet. Press Save to keep your own." : "Nothing matches.", lx + 6, listY + 24, llw - 12, -1, 14, 0, k.dim); }
        c.unclip(); if (full > listH) { const float bh = listH * listH / full, by = listY + (listH - bh) * scroll / (full - listH); c.rect (x + w - rw - 7, by, 4, bh, 2, k.line); } over = now;
        // what it is
        const int d = over >= 0 ? over : s.mCurrent(); if (rw > 0 && d >= 0)
        {
            const float dx = x + w - rw + 16, dw = rw - 32; float b = y + top + 16; c.rect (dx, b, dw, 92, 8, k.bar); s.mArt (d, dx + 10, b + 12, dw - 20, 68, k.accent, true); b += 116; c.text (s.mName (d), dx, b, dw, -1, 19, 1, k.ink); b += 22; c.text (s.mMine (d) ? "Mine" : s.mGroupName (s.mGroup (d)), dx, b, dw, -1, 13, 0, k.dim); b += 26; b = wrap (c, s.mHint (d), dx, b, dw, 13.5f, k.ink, 4) + 8;
            char t[160]; const char* title = ""; for (int i = 0; i < 8; ++i) { t[0] = 0; if (! s.mFact (d, i, title, t)) break; if (t[0] == 0) continue; if (b > y + h - 44) break; c.text (title, dx, b, dw, -1, 12.5f, 1, k.dim); b = wrap (c, t, dx, b + 18, dw, 13.5f, k.ink, 4) + 8; }
        }
    }
    template <class C> static float wrap (C& c, const char* t, float x, float y, float w, float size, unsigned col, int most)      // words onto lines
    {
        const int per = (int) (w / (size * 0.51f)); char o[90]; int n = 0, lines = 0; while (*t && lines < most) { int wd = 0; while (t[wd] && t[wd] != ' ') ++wd; if (n && n + 1 + wd > per) { o[n] = 0; c.text (o, x, y, w + 8, -1, size, 0, col); y += size * 1.35f; n = 0; ++lines; if (lines >= most) return y; } if (n) o[n++] = ' '; for (int i = 0; i < wd && n < 86; ++i) o[n++] = t[i]; t += wd; while (*t == ' ') ++t; } if (n) { o[n] = 0; c.text (o, x, y, w + 8, -1, size, 0, col); y += size * 1.35f; } return y;
    }
    template <class C> static void heart (C& c, float x, float y, bool full_, unsigned k)
    {
        static const float q[] = { 0, 6, -3, 3.4f, -6, 0, -6.4f, -2.6f, -5, -4.6f, -2.8f, -4.9f, -1, -3.9f, 0, -2.2f, 1, -3.9f, 2.8f, -4.9f, 5, -4.6f, 6.4f, -2.6f, 6, 0, 3, 3.4f, 0, 6 }; float v[30]; for (int i = 0; i < 15; ++i) { v[2 * i] = x + q[2 * i]; v[2 * i + 1] = y + q[2 * i + 1]; } c.poly (v, 15, full_, 1.4f, k, k, 0, 0, 1, 0);
    }
    static void num (char* o, int n) { char t[10]; int k = 0; do { t[k++] = (char) ('0' + n % 10); n /= 10; } while (n && k < 9); int j = 0; while (k) o[j++] = t[--k]; o[j] = 0; }
    static void cat (char* o, const char* a) { int n = 0; while (o[n]) ++n; while (*a && n < 155) o[n++] = *a++; o[n] = 0; }
};
} // namespace menu
