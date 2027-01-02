// Longlight's engine for the browser
#include "../Source/Engine.h"
static high::Bank bank; static high::Engine eng; static float out[256], view_[high::NumParams + 533], pts[2048]; static float rate = 48000;
extern "C" void* memset (void* d, int v, unsigned long n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
extern "C" void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
#define X __attribute__ ((visibility ("default"))) extern "C"
static void fresh() { const auto r = eng.recipe(); if (! (r == bank.r)) bank.start (r, rate); }
extern "C" void __wasm_call_ctors();
X void init (float sr) { __wasm_call_ctors(); rate = sr; eng.prepare (sr); bank.start (eng.recipe(), sr); eng.bank = &bank; eng.lazy = true; }
X void param (int i, float v) { eng.setParam (i, v); }
X void tempo (float b) { eng.setTempo (b); } X void snap() { eng.snap(); } X void seek (float b) { eng.seek (b); }
X void on (int n, float v) { fresh(); eng.noteOn (n, v); } X void off (int n) { eng.noteOff (n); } X void alloff() { eng.allOff(); }
X void run (int n) { fresh(); eng.process (out, out + 128, n); }
X float* outp() { return out; } X float* drawp() { return pts; } X void drawn() {}
X float* view() { int k = 0; for (int i = 0; i < high::NumParams; ++i) view_[k++] = eng.val[i]; for (int i = 0; i < 13; ++i) view_[k++] = i < high::NumSrcs ? eng.src[i] : 0; view_[k++] = eng.journeyAt; view_[k++] = eng.lfoPh[0]; view_[k++] = eng.lfoPh[1]; view_[k++] = eng.level; return view_; }
