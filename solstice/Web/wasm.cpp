// The same engine for the browser. Build: see Web/build.sh
#define SOL_WASM 1
extern "C" { double log2 (double); double pow (double, double); }
#include "../Source/Engine.h"
extern "C" {
void* memset (void* d, int c, __SIZE_TYPE__ n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) c; return d; }
void* memcpy (void* d, const void* s, __SIZE_TYPE__ n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
}
inline void* operator new (__SIZE_TYPE__, void* p) noexcept { return p; }
alignas (16) static unsigned char store[sizeof (sol::Engine)];
static sol::Engine* e;
static float in[128], out[2][128], vals[sol::NumParams], show[36];
#define EX(n) extern "C" __attribute__((export_name(n)))
EX("init")   void init_ (float sr) { e = new (store) sol::Engine; e->prepare (sr); }
EX("param")  void param (int p, float v) { e->setParam (p, v); }
EX("snap")   void snap() { e->snapParams(); }
EX("tempo")  void tempo (float b) { e->setTempo (b); }
EX("on")     void on (int n, float v) { e->noteOn (n, v); }
EX("off")    void off (int n) { e->noteOff (n); }
EX("alloff") void alloff() { e->allOff(); }
EX("run")    void run (int n) { e->process (in, out[0], out[1], n); }
EX("inp")    float* inp() { return in; }
EX("outp")   float* outp() { return out[0]; }
EX("preset") float* preset (int i) { sol::loadPreset (i, vals); return vals; }
EX("view")   float* view() { show[0] = e->vowelNow; show[1] = e->level; show[2] = (float) e->bandCount; for (int b = 0; b < 32; ++b) show[3 + b] = e->gain[b]; return show; }
