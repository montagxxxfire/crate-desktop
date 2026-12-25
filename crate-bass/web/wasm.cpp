#include "../engine/bass.h"
using namespace rp;
extern "C" void* memset(void* d, int c, __SIZE_TYPE__ n) { char* p = (char*)d; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = (char)c; __asm__ volatile(""); } return d; }
extern "C" void* memcpy(void* d, const void* s, __SIZE_TYPE__ n) { char* p = (char*)d; const char* q = (const char*)s; for (__SIZE_TYPE__ i = 0; i < n; i++) { p[i] = q[i]; __asm__ volatile(""); } return d; }
#define X extern "C" __attribute__((visibility("default")))
static const int CAP = 48000 * 24;
static float A[2][CAP], B[2][CAP], io[2][2048]; static char txt[4096]; static Engine eng; static Rack prn; static State st; static Sample smp; static float effv[NPARAM];
X int cap() { return CAP; }
X float* buf(int which, int c) { return which == 0 ? A[c] : which == 1 ? B[c] : io[c]; }
X char* text() { return txt; }
X void prepare(float sr) { eng.rack.sr = sr; eng.rack.reset(); st.init(); smp = Sample{ A[0], A[1], 0, sr, 8 }; }
X void setSample(int len, float sr, float beats) { smp.len = len; smp.sr = sr; smp.beats = beats; }
X int setPatch() { return parsePatch(txt, st); }
X int getPatch() { return writePatch(st, txt, 4096); }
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
X int meta(int what, int i) { Txt t(txt, 4096); switch (what) { case 0: t.s(moduleName(i)); return 0; case 1: t.s(pinfo(i).name); return (int)(pinfo(i).def * 10000); case 2: t.s(sourceName(i)); return 0; case 3: { State q; loadPresetState(i, q); writePatch(q, txt, 4096); return presetGroup(i) * 1000 + preset(i).drums * 100 + preset(i).source; } case 4: return NPRESET; case 5: t.s(macroPreset(i).name).ch('|').s(macroPreset(i).tip); return macroPreset(i).mom; case 6: return moduleGroup(i); case 7: t.s(groupName(i)); return 0; default: return 0; } }
X void macroLoad(int k, int which) { if (which < 0) clearMacro(st, k); else loadMacro(st, k, which); }
X void macroSet(int which) { loadMacroSet(st, which); }
