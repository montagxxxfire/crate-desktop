// Lowlife's window for the browser
#include "../Source/Ui.h"
using namespace low; constexpr int N = P_Mod1 + NumMods * 3;
#define X __attribute__ ((visibility ("default"))) extern "C"
extern "C" {
void c_rect (float, float, float, float, float, unsigned); void c_frame (float, float, float, float, float, float, unsigned); void c_poly (const float*, int, int, float, unsigned, unsigned, float, float, float, float);
void c_arc (float, float, float, float, float, float, unsigned); void c_dot (float, float, float, unsigned); void c_text (const char*, int, float, float, float, int, float, int, unsigned); void c_clip (float, float, float, float); void c_unclip();
void on_save(); void on_forget (int); void on_riff (int); void on_load (int); unsigned rnd(); void on_match (int); void on_fav (int, int);
void* memset (void* d, int v, unsigned long n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
void __cxa_pure_virtual() {} int __cxa_atexit (void (*) (void*), void*, void*) { return 0; } }
void operator delete (void*) noexcept {} void operator delete (void*, unsigned long) noexcept {}
struct Web : Canvas
{
    void rect (float x, float y, float w, float h, float r, Col c) override { c_rect (x, y, w, h, r, c); } void frame (float x, float y, float w, float h, float r, float lw, Col c) override { c_frame (x, y, w, h, r, lw, c); }
    void poly (const float* v, int n, bool f, float lw, Col a, Col b, float x0, float y0, float x1, float y1) override { c_poly (v, n, f, lw, a, b, x0, y0, x1, y1); } void arc (float x, float y, float r, float a, float b, float lw, Col c) override { c_arc (x, y, r, a, b, lw, c); }
    void dot (float x, float y, float r, Col c) override { c_dot (x, y, r, c); } void text (const char* s, float x, float y, float w, int al, float z, int b, Col c) override { int n = 0; while (s[n]) ++n; c_text (s, n, x, y, w, al, z, b, c); }
    void clip (float x, float y, float w, float h) override { c_clip (x, y, w, h); } void unclip() override { c_unclip(); }
};
static float nrm[N], real_[N], mac[8], amt[48], view_[N + 533], pts[2048]; static int to[48], cur = 0, flags = 0, nMine = 0; static char mine_[200][40]; static bool riffing = false, maps = true;
static float pushed (int p) { float n = nrm[p]; for (int m = 0; m < 8; ++m) if (mac[m] > 0) for (int s = 0; s < 6; ++s) if (to[m * 6 + s] == p) n += mac[m] * amt[m * 6 + s]; return clampv (n, 0.0f, 1.0f); }
static void wire (int i) { for (int m = 0; m < 8; ++m) { int k = macroOf (i, m, to + m * 6, amt + m * 6); for (; k < 6; ++k) { to[m * 6 + k] = -1; amt[m * 6 + k] = 0; } mac[m] = 0; } }
static void use (int i);
static void use (int i) { float v[low::NumParams]; loadPreset (i, v); for (int p = 0; p < N; ++p) nrm[p] = toNorm (p, v[p]); wire (i); cur = i; flags |= 1; }
static match::View mv; static unsigned char favs_[1200]; static bool canMatch = false;
struct Page : Host
{
    const match::View* matching() override { return canMatch ? &mv : nullptr; } void matchDo (int w) override { on_match (w); }
    float get (int p) override { return p < N ? nrm[p] : toNorm (p, kParams[p].def); } void set (int p, float n) override { if (p < N && n != nrm[p]) { nrm[p] = isStepped (p) ? toNorm (p, fromNorm (p, n)) : clampv (n, 0.0f, 1.0f); flags |= 1; } } void grab (int, bool) override {}
    float live (int p) override { return p < N ? toNorm (p, view_[p]) : toNorm (p, kParams[p].def); } float macro (int m) override { return mac[m]; } void setMacro (int m, float v) override { mac[m] = clampv (v, 0.0f, 1.0f); flags |= 1; } void grabMacro (int, bool) override {}
    const char* macroName (int m) override { return kPresets[cur < NumPresets && cur >= 0 ? cur : 0].macro[m].name; } float src (int s) override { return view_[N + s]; } float perfPos() override { return view_[N + 13]; } const float* scope() override { return view_ + N + 21; } float* drawn() override { return pts; } void drawnChanged() override { flags |= 3; }
    int macroSlot (int m, int s, float& a) override { a = amt[m * 6 + s]; return to[m * 6 + s]; } void setMacroSlot (int m, int s, int p, float a) override { to[m * 6 + s] = p; amt[m * 6 + s] = a; flags |= 1; } bool canMap() override { return maps; } bool layered() override { return false; } int builtIn() override { return NumPresets; } float lfoPos (int l) override { return view_[N + 14 + l]; } float level() override { return view_[N + 16]; }
    int sounds() override { return NumPresets + nMine; } const char* soundName (int i) override { return i < NumPresets ? kPresets[i].name : mine_[i - NumPresets]; } const char* soundHint (int i) override { return i < NumPresets ? kPresets[i].hint : "Yours"; } int soundGroup (int i) override { return i < NumPresets ? kPresets[i].group : NumGroups; }
    int current() override { return mv.made[0] ? -1 : cur; } void load (int i) override { mv.made[0] = 0; if (i < NumPresets) use (i); on_load (i); } void save() override { on_save(); } void forget (int i) override { on_forget (i - NumPresets); } bool riff() override { return riffing; } void setRiff (bool o) override { riffing = o; on_riff (o); } bool fav (int i) override { return favs_[i]; } void setFav (int i, bool o) override { favs_[i] = o; on_fav (i, o); } unsigned random() override { return rnd(); }
};
static Page page; static Web web; alignas (16) static char mem[sizeof (Ui)]; static Ui* ui = nullptr;
inline void* operator new (unsigned long, void* p) noexcept { return p; }
extern "C" void __wasm_call_ctors();
X void init (int map) { __wasm_call_ctors(); maps = map != 0; ui = new (mem) Ui (page); use (0); flags = 0; }
X void layout (int t) { ui->layout (t != 0); } X float width() { return ui->W; } X float height() { return ui->H; } X int hit (float x, float y) { return ui->hit (x, y); } X int soft (float x, float y) { return ui->soft (x, y); } X int keys() { return ui->wantsKeys(); }
X void down (float x, float y, int m, int c) { ui->down (x, y, m, c); } X void move (float x, float y, int m) { ui->move (x, y, m); } X void up (float x, float y) { ui->up (x, y); } X void wheel (float x, float y, float d) { ui->wheel (x, y, d); } X void key (int k) { ui->key (k); } X void draw (float dt) { ui->draw (web, dt); }
X int taken() { const int f = flags; flags = 0; return f; } X void touch() { flags |= 1; } X void preset (int i) { mv.made[0] = 0; use (clampv (i, 0, NumPresets - 1)); }
X float real (int i) { return fromNorm (i, nrm[i]); } X void setreal (int i, float v) { nrm[i] = toNorm (i, v); } X float* outp() { for (int p = 0; p < N; ++p) real_[p] = fromNorm (p, pushed (p)); return real_; }
X float* ptsp() { return pts; } X float* viewp() { return view_; } X float* macp() { return mac; } X int* top() { return to; } X float* amtp() { return amt; } X char* mine (int n) { nMine = n < 200 ? n : 200; return mine_[0]; } X void stopped() { riffing = false; }
// making a patch from a sound: the page does the work and says how it's going. 0 the sample's name, 1 what to say, 2 the patch's name
X void mallow (int o) { canMatch = o != 0; } X void mstate (int s, float p, int playing) { mv.state = s; mv.progress = p; mv.sample = playing != 0; } X char* mbuf (int i) { return i == 0 ? mv.name : i == 1 ? mv.line : mv.made; }
X unsigned char* favp() { return favs_; }
