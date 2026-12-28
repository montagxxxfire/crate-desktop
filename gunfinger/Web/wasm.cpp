// The same engine for the browser. Build: see Web/build.sh
#define GUN_WASM 1
#include "../Source/Curves.h"
extern "C" {
void* memset (void* d, int c, __SIZE_TYPE__ n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) c; return d; }
void* memcpy (void* d, const void* s, __SIZE_TYPE__ n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
}
inline void* operator new (__SIZE_TYPE__, void* p) noexcept { return p; }
alignas (16) static unsigned char store[sizeof (gun::Engine)];
static gun::Engine* e;
static float out[2][128], show[8 + 512];
#define EX(n) extern "C" __attribute__((export_name(n)))
EX("init")   void init_ (float sr) { e = new (store) gun::Engine; e->prepare (sr); }
EX("param")  void param (int p, float v) { e->setParam (p, v); }
EX("snap")   void snap() { e->snapParams(); }
EX("tempo")  void tempo (float b) { e->setTempo (b); }
EX("on")     void on (int n, float v) { e->noteOn (n, v); }
EX("off")    void off (int n) { e->noteOff (n); }
EX("alloff") void alloff() { e->allOff(); }
EX("run")    void run (int n) { e->process (out[0], out[1], n); }
EX("outp")   float* outp() { return out[0]; }
EX("view")   float* view()
{
    show[0] = e->level; show[1] = e->posNow[0]; show[2] = e->posNow[1]; show[3] = e->cutNow[0]; show[4] = e->cutNow[1]; show[5] = e->hitEnv; show[6] = e->patPhase; show[7] = 0;
    for (int i = 0; i < 512; ++i) show[8 + i] = e->scope[(e->scopeAt + i * 2) & 1023];
    return show;
}
// for the pictures, so they always match what you hear
EX("wave")   float wave (int t, float pos, float ph) { return gun::Wavetables::read (gun::Wavetables::get().w[t][2], pos, ph); }
EX("shape")  float shape (int s, float p) { return gun::patternShape (s, p); }
EX("gain")   float gain (int t, float fc, float q, float f) { return gun::filterGain (t, fc, q, f); }
