#include "../engine/bass.h"
using namespace rp;
extern "C" void* memset(void* d, int c, __SIZE_TYPE__ n) { char* p = (char*)d; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = (char)c; __asm__ volatile(""); } return d; }
extern "C" void* memcpy(void* d, const void* s, __SIZE_TYPE__ n) { char* p = (char*)d; const char* q = (const char*)s; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = q[i]; __asm__ volatile(""); } return d; }
#define X extern "C" __attribute__((visibility("default")))
static const int CAP = 48000 * 24;
static float A[2][CAP], B[2][CAP], io[2][2048]; static char txt[20000]; static Engine eng; static Rack prn; static State st; static Sample smp; static float effv[NPARAM];
X int cap() { return CAP; }
X float* buf(int which, int c) { return which == 0 ? A[c] : which == 1 ? B[c] : io[c]; }
X char* text() { return txt; }
X void prepare(float sr) { eng.rack.sr = sr; eng.rack.reset(); st.init(); smp = Sample{ A[0], A[1], 0, sr, 8 }; }
X void setSample(int len, float sr, float beats) { smp.len = len; smp.sr = sr; smp.beats = beats; }
X int setPatch() { return parsePatch(txt, st); }
X int getPatch() { return writePatch(st, txt, 20000); }
X void setMacro(int k, float v) { st.macro[k] = v; }
X void setBase(int p, float v) { st.base[p] = v; }
X void cmd(int c, int a) { switch (c) { case 0: eng.stop(); break; case 1: eng.playLoop(); break; case 2: eng.noteOn(a); break; case 3: eng.sliceOn(a); break; case 4: eng.noteOff(a); break; case 5: eng.monitorPrint = a; } }
X void process(int n, float bpm) { for (int i = 0; i < n; i++) io[0][i] = io[1][i] = 0; eng.process(st, smp, io[0], io[1], n, bpm); }
X float phase() { return eng.mode == STOPPED ? -1 : eng.mode == SLICE ? (eng.slice + (float)(eng.spos / smp.len * 16)) / 16 : (float)eng.ph; }
X float peak() { return eng.peak; }
X int print(int pass, float drift, float repitch, int seed) { int n = printPass(prn, st, smp, B[0], B[1], CAP, pass, drift, repitch, (uint32_t)seed); smp.beats *= pass ? 1 : st.base[G_LEN] * (1 - st.base[G_START]); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) A[c][i] = B[c][i]; smp.len = n; return n; }
X float beats() { return smp.beats; }
X int source(int k, float sr) { float b; int n = makeSource(k, A[0], A[1], CAP, sr, &b); smp.len = n; smp.beats = b; smp.sr = sr; return n; }
X float seal(int len, float sr) { sealEdges(A[0], A[1], len, sr); return guessBeats(len, sr); }
X void format(int p, float v) { formatParam(p, v, txt, 4096); }
X void flip(float amt, int seed) { st.flip(amt, (uint32_t)seed); }
X int meta(int what, int i) { Txt t(txt, 4096); switch (what) { case 0: t.s(moduleName(i)); return 0; case 1: t.s(pinfo(i).name); return (int)(pinfo(i).def * 10000); case 2: t.s(sourceName(i)); return 0; case 3: { State q; loadPresetState(i, q); writePatch(q, txt, 20000); return presetGroup(i) * 1000 + preset(i).drums * 100 + preset(i).source; } case 4: return i == 1 ? NMOD : i == 2 ? NPARAM : i == 3 ? NGROUP : NPRESET; case 8: return modBase(i) * 100 + modCount(i); case 9: return modOf(i); case 5: t.s(macroPreset(i).name).ch('|').s(macroPreset(i).tip); return macroPreset(i).mom; case 6: return moduleGroup(i); case 7: t.s(groupName(i)); return 0; default: return 0; } }
X void macroLoad(int k, int which) { if (which < 0) clearMacro(st, k); else loadMacro(st, k, which); }
X void macroSet(int which) { loadMacroSet(st, which); }

// ---- one effect: its presets, the dice, and its picture as a list of drawing steps
X int fxp(int i) { Txt t(txt, 4096); t.s(fxPreset(i).name); return fxPreset(i).mod; }
X int fxpCount() { return NFXP; }
X void useFx(int i) { useFxPreset(st, i); }
X int whichFx(int m) { return whichFxPreset(st, m); }
X void roll(int m, int seed) { rollFx(st, m, (uint32_t)seed); }
static float now_[NPARAM], macNow[NMACRO], rec[16000]; static int rn = 0;
struct Rec { void o(float a) { if (rn < 15990) rec[rn++] = a; } void tint(float a) { o(0); o(a); } void ink(float a) { o(1); o(a); } void dark() { o(2); } void begin() { o(3); } void pt(float x, float y) { o(4); o(x); o(y); } void stroke(float w, bool g) { o(5); o(w); o(g); } void fill() { o(6); } void rect(float x, float y, float w, float h) { o(7); o(x); o(y); o(w); o(h); } void dot(float x, float y, float r) { o(8); o(x); o(y); o(r); } void ring(float x, float y, float a, float b) { o(9); o(x); o(y); o(a); o(b); } void text(float x, float y, const char* s) { o(10); o(x); o(y); int n = 0; while (s[n]) n++; o((float)n); for (int i = 0; i < n; i++) o((float)s[i]); } };
X float* nowBuf() { return now_; } X float* macBuf() { return macNow; } X float* recBuf() { return rec; }
// every setting at a moment, with macros and modulators added
X void live(double beat, float bpm, float level) { st.effective(now_); float dm[NMACRO] = {}; for (int i = 0; i < st.nMods; i++) { const Mod& q = st.mods[i]; if (!q.on) continue; float y = modOut(q, modRaw(q, beat, 0, bpm, level)) * modFade(q, beat, 0, bpm); for (int g = 0; g < q.ntg; g++) if (q.tg[g].p < 0) dm[-1 - q.tg[g].p] += y * q.tg[g].amt; else now_[q.tg[g].p] += y * q.tg[g].amt; } for (int k = 0; k < NMACRO; k++) { macNow[k] = clampF(st.macro[k] + dm[k], 0, 1); dm[k] = macNow[k] - st.macro[k]; } for (int i = 0; i < st.nMaps; i++) if (dm[st.maps[i].macro] != 0 && canMove(st.maps[i].param)) now_[st.maps[i].param] += st.maps[i].depth * dm[st.maps[i].macro]; for (int p = 0; p < NPARAM; p++) now_[p] = clampF(now_[p], 0, 1); }
X int pic(int m, float W, float H, double t, double beat, float bpm, float env) { rn = 0; Rec g; drawFx(g, m, now_ + modBase(m), W, H, t, beat, bpm, env); return rn; }
X int moves(int m) { return picMoves(m); }
X double beatNow() { return eng.rack.cBeat; }
