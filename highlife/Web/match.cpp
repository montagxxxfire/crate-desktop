// Makes a patch from a sound, for the browser: put the sample in, call step() until it says 0, then read the answer
#include "../Source/MatchSynth.h"
extern "C" void* memset (void* d, int v, unsigned long n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
extern "C" void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
#define X __attribute__ ((visibility ("default"))) extern "C"
extern "C" void __wasm_call_ctors(); extern "C" unsigned char __heap_base;
static high::MatchJob job;
X void init() { __wasm_call_ctors(); } X unsigned char* room() { return &__heap_base; }      // the sample goes here: left, then right
X int start (float* l, float* r, int n, float rate, float bpm) { job.syn.Tempo = bpm; return job.start (l, r, n, rate); }
X int step() { return job.step(); } X float progress() { return job.progress(); } X void closer() { job.closer(); } X void another() { job.another(); }
X float* best() { return job.best; } X int from() { return job.from; } X int note() { return job.pitch.note; } X int sure() { return job.pitch.sure; } X float gate() { return job.gate; } X int like() { return job.likeness(); }
