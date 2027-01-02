// Lowlife's engine for the browser
#include "../Source/Engine.h"
constexpr int N = low::P_Mod1 + low::NumMods * 3;
static low::Engine eng; static float out[256], view_[N + 533];
extern "C" void* memset (void* d, int v, unsigned long n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
extern "C" void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
#define X __attribute__ ((visibility ("default"))) extern "C"
extern "C" void __wasm_call_ctors();
X void init (float sr) { __wasm_call_ctors(); eng.prepare (sr); }
X void param (int i, float v) { eng.setParam (i, v); } X void snap() { eng.snap(); } X void tempo (float b) { eng.setTempo (b); } X void seek (float b) { eng.seek (b); }
X void on (int n, float v) { eng.noteOn (n, v); } X void off (int n) { eng.noteOff (n); } X void alloff() { eng.allOff(); } X void bend (float b) { eng.setBend (b); } X void wheel (float w) { eng.setWheel (w); }
X void run (int n) { eng.process (out, out + 128, n); } X float* outp() { return out; } X float* drawp() { return eng.drawnPoints(); } X void drawn() { eng.drawnChanged(); }
X float* view()
{
    int k = 0; for (int i = 0; i < N; ++i) view_[k++] = eng.val[i]; for (int i = 0; i < 13; ++i) view_[k++] = eng.src[i]; view_[k++] = eng.perfPos; view_[k++] = eng.lfoPh[0]; view_[k++] = eng.lfoPh[1]; view_[k++] = eng.level;
    k = N + 21; for (int i = 0; i < 512; ++i) view_[k++] = eng.scope[(eng.scopeAt + i) % low::Engine::ScopeN]; return view_;
}
