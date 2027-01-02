// Crate XY for the page: the same engine the plug-in runs, with shorter memories
#define CXY_RB 17
#define COR_DB 17
#include "../engine/corners.h"
extern "C" void* memset(void* d, int c, __SIZE_TYPE__ n) { char* p = (char*)d; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = (char)c; __asm__ volatile(""); } return d; }
extern "C" void* memcpy(void* d, const void* s, __SIZE_TYPE__ n) { char* p = (char*)d; const char* q = (const char*)s; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = q[i]; __asm__ volatile(""); } return d; }
#define X extern "C" __attribute__((visibility("default")))
static cor::Engine eng; static cor::Patch pat; static float io[2][4096], pic[5000]; static char txt[40000];
X float* buf(int c) { return io[c]; }
X char* text() { return txt; }
X void init(float sr) { eng.prepare(sr); pat.init(); }
X float* load() { cor::parse(txt, pat); return pat.v; }
X int count() { return cor::NP; }
X void on(int v) { pat.on = v; }
X void run(int n, double beat, double bpm) { eng.process(pat, io[0], io[1], n, beat, bpm); }
X float* see() { pic[0] = eng.px; pic[1] = eng.py; for (int i = 0; i < 4; i++) pic[2 + i] = eng.am[i]; return pic; }
X float amt(int c, float x, float y) { return cor::amount(c, x, y); }
// where the dot is at beat b, for drawing its path
X float* path(float mv, float amt, float x, float y, double b) { static cor::Patch q; q.init(); q.v[cor::MV] = mv; q.v[cor::MR] = 3 / 8.f; q.v[cor::MA] = amt; q.v[cor::X_] = x; q.v[cor::Y_] = y; static cxy::Engine* e = &eng.u[0].core; const float ev = e->env, a = e->px, c = e->py; const long long j = e->jAt; cxy::Patch m; m.init(); m.v[cxy::M_SHAPE] = mv; m.v[cxy::M_RATE] = 3 / 8.f; m.v[cxy::M_AMT] = amt; m.v[cxy::X_] = x; m.v[cxy::Y_] = y; e->jAt = -99; e->motion(m, b); pic[0] = e->px; pic[1] = e->py; e->env = ev; e->px = a; e->py = c; e->jAt = j; return pic; }
X int draw(int f, float a, float b, float amt, float t, float w, float h) { return cor::draw(f, a, b, amt, t, w, h, pic, 5000); }
X float* picture() { return pic; }
static float fld[9000];
X int field(float px, float py, float t, float w, float h, int f, float a0, float a1, float a2, float a3) { const int k[4] = { f & 31, f >> 5 & 31, f >> 10 & 31, f >> 15 & 31 }; const float am[4] = { a0, a1, a2, a3 }; return cor::field(k, am, px, py, t, w, h, fld, 9000); }
X float* mesh() { return fld; }
X void fmt(int f, int s, float v) { rp::Txt t(txt, 64); cor::fmt(f, s, v, t); }
// everything there is to choose from: effects, then sounds, then ways to move and how fast
X int about() { rp::Txt t(txt, 40000); for (int i = 0; i < cor::NFX; i++) { auto& q = cor::fx(i); t.s(q.code).ch('\t').s(q.name).ch('\t').s(q.group).ch('\t').s(q.ax).ch('\t').s(q.up).ch('\t').s(q.about).ch('\t').i((int)q.col).ch('\t').f(q.a, 2).ch('\t').f(q.b, 2).ch('\n'); } t.ch('\f'); int n; auto* p = cor::presets(n); for (int i = 0; i < n; i++) t.s(p[i].name).ch('\t').s(p[i].group).ch('\t').s(p[i].text).ch('\t').f(p[i].x, 2).ch('\t').f(p[i].y, 2).ch('\t').s(p[i].hint).ch('\n'); t.ch('\f').s(cor::MOVES).ch('\f').s(cor::RATES); return t.n; }
// the convolution's sounds, for Crate's own effect
static float ir[2][1 << 19], tmp[33000];
X float* irbuf(int c) { return ir[c]; }
X int irmake(int w, float stretch, int back, float sr) { const int n = rir::make(w, stretch, back, sr, ir[0], ir[1], 1 << 19, tmp); rir::level(ir[0], ir[1], n, sr); return n; }
X void irlevel(int n, float sr) { rir::level(ir[0], ir[1], n, sr); }
X int irlist() { rp::Txt t(txt, 8192); for (int i = 0; i < rir::count(); i++) t.s(rir::ir(i).name).ch('\t').s(rir::ir(i).group).ch('\n'); return t.n; }
