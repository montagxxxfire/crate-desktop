// PocketKit's own sound code for Crate's page: brand-new drum samples, the kick and snare designers, the acoustic drummer,
// beats in every style, percussion loops and breaks. The same headers the plug-in is built from, as WebAssembly.
// The page writes numbers into in(), calls something, and reads audio from left()/right() or words from text().
#include "../Source/Drummer.h"
#define X __attribute__ ((visibility ("default"))) extern "C"
using namespace pkit;

// ---- the little of a C library that's needed ----------------------------------------------------------------
extern "C" unsigned char __heap_base;
namespace { struct Block { size_t n; Block* next; }; Block* bins[32]; unsigned char* top_ = nullptr; size_t end_ = 0;
int binOf (size_t n) { int b = 5; while (((size_t) 1 << b) < n) ++b; return b; } }
extern "C" {
void* malloc (size_t n)
{
    const int b = binOf (n + 16); if (auto* q = bins[b]) { bins[b] = q->next; return (unsigned char*) q + 16; }
    if (top_ == nullptr) { top_ = (unsigned char*) (((size_t) &__heap_base + 15) & ~(size_t) 15); end_ = (size_t) __builtin_wasm_memory_size (0) << 16; }
    const size_t want = (size_t) 1 << b; if ((size_t) top_ + want > end_) { const size_t pages = (((size_t) top_ + want - end_) >> 16) + 64; if (__builtin_wasm_memory_grow (0, pages) == (size_t) -1) __builtin_trap(); end_ += pages << 16; }
    auto* q = (Block*) top_; top_ += want; q->n = (size_t) b; return (unsigned char*) q + 16;
}
void free (void* p) { if (p == nullptr) return; auto* q = (Block*) ((unsigned char*) p - 16); q->next = bins[q->n]; bins[q->n] = q; }
void* memset (void* d, int v, size_t n) { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
void* memcpy (void* __restrict d, const void* __restrict s, size_t n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
void* memmove (void* d, const void* s, size_t n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; if (p < q) while (n--) *p++ = *q++; else while (n--) p[n] = q[n]; return d; }
int memcmp (const void* a, const void* b, size_t n) { auto* p = (const unsigned char*) a; auto* q = (const unsigned char*) b; for (; n--; ++p, ++q) if (*p != *q) return *p - *q; return 0; }
const void* my_memchr (const void* a, int c, size_t n) __asm__ ("memchr"); const void* my_memchr (const void* a, int c, size_t n) { auto* p = (unsigned char*) a; for (; n--; ++p) if (*p == (unsigned char) c) return p; return nullptr; }
size_t strlen (const char* s) { size_t n = 0; while (s[n]) ++n; return n; }
int strcmp (const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return (unsigned char) *a - (unsigned char) *b; }
const char* my_strchr (const char* s, int c) __asm__ ("strchr"); const char* my_strchr (const char* s, int c) { for (;; ++s) { if (*s == (char) c) return (char*) s; if (! *s) return nullptr; } }
void abort() { __builtin_trap(); } int __cxa_atexit (void (*) (void*), void*, void*) { return 0; }
}
void* operator new (size_t n) { return malloc (n); } void operator delete (void* p) noexcept { free (p); } void operator delete (void* p, size_t) noexcept { free (p); } void* operator new[] (size_t n) { return malloc (n); } void operator delete[] (void* p) noexcept { free (p); } void operator delete[] (void* p, size_t) noexcept { free (p); }
template class std::basic_string<char>;
extern "C" { static int err_; int* __errno_location() noexcept { return &err_; } long my_strtol (const char* s, char** e, int) __asm__ ("__isoc23_strtol"); long my_strtol (const char* s, char** e, int) { const char* a = s; bool n = false; long v = 0; if (*s == '-') { n = true; ++s; } while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); if (e) *e = (char*) (s == a + n ? a : s); return n ? -v : v; } float __powisf2 (float a, int b) { const bool r = b < 0; float o = 1; for (unsigned k = (unsigned) (r ? -b : b); k; k >>= 1, a *= a) if (k & 1) o *= a; return r ? 1 / o : o; } }
namespace std { void __throw_invalid_argument (const char*) { __builtin_trap(); } void __throw_length_error (const char*) { __builtin_trap(); } void __throw_logic_error (const char*) { __builtin_trap(); } void __throw_out_of_range (const char*) { __builtin_trap(); } void __throw_out_of_range_fmt (const char*, ...) { __builtin_trap(); } void __throw_bad_alloc() { __builtin_trap(); } void __throw_bad_array_new_length() { __builtin_trap(); } void __throw_bad_function_call() { __builtin_trap(); }
// std::map's tree: kept in order, without the balancing, which a few hundred random keys don't need
void _Rb_tree_insert_and_rebalance (const bool left, _Rb_tree_node_base* x, _Rb_tree_node_base* p, _Rb_tree_node_base& h) throw() { x->_M_parent = p; x->_M_left = x->_M_right = nullptr; x->_M_color = _S_black; if (left) { p->_M_left = x; if (p == &h) { h._M_parent = x; h._M_right = x; } else if (p == h._M_left) h._M_left = x; } else { p->_M_right = x; if (p == h._M_right) h._M_right = x; } h._M_color = _S_red; }
_Rb_tree_node_base* _Rb_tree_increment (_Rb_tree_node_base* x) throw() { if (x->_M_right) { x = x->_M_right; while (x->_M_left) x = x->_M_left; return x; } auto* y = x->_M_parent; while (x == y->_M_right) { x = y; y = y->_M_parent; } if (x->_M_right != y) x = y; return x; }
const _Rb_tree_node_base* _Rb_tree_increment (const _Rb_tree_node_base* x) throw() { return _Rb_tree_increment (const_cast<_Rb_tree_node_base*> (x)); }
_Rb_tree_node_base* _Rb_tree_decrement (_Rb_tree_node_base* x) throw() { if (x->_M_color == _S_red && x->_M_parent->_M_parent == x) return x->_M_right; if (x->_M_left) { x = x->_M_left; while (x->_M_right) x = x->_M_right; return x; } auto* y = x->_M_parent; while (x == y->_M_left) { x = y; y = y->_M_parent; } return y; }
}

// ---- passing things across -----------------------------------------------------------------------------------
static float in_[16384]; static juce::AudioBuffer<float> out_; static std::string text_; static std::vector<juce::AudioBuffer<float>> own (8); static DrumSpec drum; static HitCache cache; static StrikeCache strikes;
X float* in() { return in_; } X const float* left() { return out_.getReadPointer (0); } X const float* right() { return out_.getReadPointer (std::min (1, out_.getNumChannels() - 1)); } X const char* text() { return text_.c_str(); } X int styleCount() { return (int) styles().size(); }
static int done (juce::AudioBuffer<float>&& b) { out_ = std::move (b); return out_.getNumSamples(); } static int safe (int s) { return juce::jlimit (0, (int) styles().size() - 1, s); }
static void q (const char* s) { text_ += '"'; for (; *s; ++s) { if (*s == '"' || *s == '\\') text_ += '\\'; text_ += *s; } text_ += '"'; } static void num (double v) { text_ += juce::String (v, 4).s; }
static void presets (const char* id, const std::vector<Preset>& v) { text_ += ",\""; text_ += id; text_ += "\":["; for (size_t i = 0; i < v.size(); ++i) { if (i) text_ += ','; text_ += '['; q (v[i].name); text_ += ','; q (v[i].about); text_ += ']'; } text_ += ']'; }

// everything there is to choose from, as JSON
X void info()
{
    text_ = "{\"genres\":["; for (int g = 0; g < pk::kNumGenres; ++g) { if (g) text_ += ','; q (pk::genreProfile (g).name); }
    text_ += "],\"styles\":["; for (size_t i = 0; i < styles().size(); ++i) { const auto& s = styles()[i]; if (i) text_ += ','; text_ += '['; num (s.genre); text_ += ','; q (s.name); text_ += ','; q (s.about); text_ += ','; num (flavourOf (s)); text_ += ','; num (s.bpmLo); text_ += ','; num (s.bpmHi); text_ += ','; num (familyFor (s.genre, s.name)); text_ += ']'; }
    text_ += "],\"families\":["; for (size_t i = 0; i < families().size(); ++i) { const auto& f = families()[i]; if (i) text_ += ','; text_ += '['; q (f.name); text_ += ','; q (f.about); text_ += ','; num (f.group); text_ += ']'; } text_ += "],\"groups\":["; for (int i = 0; i < kGrooveGroups; ++i) { if (i) text_ += ','; q (grooveGroups()[i]); } text_ += ']'; presets ("kits", kitPresets()); presets ("tapes", tapePresets());
    text_ += ",\"dp\":["; for (int i = 0; i < kNumDP; ++i) { const auto& p = drummerParams()[i]; if (i) text_ += ','; text_ += '['; q (p.id); text_ += ','; q (p.name); for (float v : { p.lo, p.hi, p.def }) { text_ += ','; num (v); } text_ += ','; q (p.unit); text_ += ','; num (p.tab); text_ += ','; q (p.tip); text_ += ']'; } text_ += ']';
    text_ += ",\"inst\":["; for (size_t i = 0; i < instruments().size(); ++i) { if (i) text_ += ','; text_ += '['; q (instruments()[i].name); text_ += ','; num ((int) instruments()[i].body); text_ += ']'; } text_ += ']';
    for (int sn = 0; sn < 2; ++sn)
    {
        text_ += sn ? ",\"snareP\":[" : ",\"kickP\":["; for (int i = 0; i < numDesignParams (sn == 1); ++i) { const auto& p = designParams (sn == 1)[i]; if (i) text_ += ','; text_ += '['; q (p.id); text_ += ','; q (p.name); for (float v : { p.lo, p.hi, p.def, p.mid }) { text_ += ','; num (v); } text_ += ','; q (p.unit); text_ += ']'; } text_ += ']';
        text_ += sn ? ",\"snares\":[" : ",\"kicks\":["; const auto& v = sn ? snarePresets() : kickPresets(); for (size_t i = 0; i < v.size(); ++i) { if (i) text_ += ','; q (v[i].name.toRawUTF8()); } text_ += ']';
    }
    text_ += ",\"fills\":["; for (int i = 0; i < kNumFills; ++i) { const auto& f = fillStyles()[(size_t) i]; if (i) text_ += ','; text_ += '['; q (f.name); text_ += ','; q (f.group); text_ += ','; q (f.about); text_ += ']'; } text_ += "]}";
}
// a beat: bars, tempo, swing, looseness, 8 nudges, then loudness and repeats as [4 bars][8 pads][16 steps]
X void beat (int style, unsigned seed) { pk::Rng r ((juce::uint64) seed * 0x9E3779B97F4A7C15ull + 7); const auto b = makeBeat (styles()[(size_t) safe (style)], r); in_[0] = (float) b.bars; in_[1] = b.bpm; in_[2] = b.swing; in_[3] = b.human; for (int i = 0; i < 8; ++i) in_[4 + i] = b.nudge[i]; int k = 12; for (auto& x : b.v) for (auto& y : x) for (float z : y) in_[k++] = z; for (auto& x : b.rep) for (auto& y : x) for (int z : y) in_[k++] = (float) z; }
X int hit (int style, int pad, unsigned seed) { auto m = makeSample (styles()[(size_t) safe (style)], pad & 7, seed); text_ = m.what.s; return done (std::move (m.audio)); }
X int brk (int style, float bpm, int bars, unsigned seed) { return done (makeBreak (safe (style), bpm, juce::jlimit (1, 4, bars), seed)); }

// designs: [0] snare?, [1..21] the settings, then for each curve how many points and ms, value, bend for each
static void put (const Design& d) { text_ = d.name.s; in_[0] = d.snare; for (int i = 0; i < kMaxDesignP; ++i) in_[1 + i] = d.p[i]; int k = 22; for (int e = 0; e < Design::numEnvs (d.snare); ++e) { in_[k++] = (float) d.env[e].p.size(); for (auto& p : d.env[e].p) { in_[k++] = p.ms; in_[k++] = p.v; in_[k++] = p.curve; } } }
static Design take() { Design d; d.snare = in_[0] > 0.5f; for (int i = 0; i < numDesignParams (d.snare); ++i) { const auto& s = designParams (d.snare)[i]; d.p[i] = juce::jlimit (s.lo, s.hi, in_[1 + i]); } int k = 22; for (int e = 0; e < Design::numEnvs (d.snare); ++e) { const int n = juce::jlimit (0, 16, (int) in_[k++]); for (int i = 0; i < n; ++i, k += 3) d.env[e].p.push_back ({ juce::jlimit (0.0f, 3000.0f, in_[k]), in_[k + 1], juce::jlimit (-1.0f, 1.0f, in_[k + 2]) }); } return d; }
X void preset (int snare, int i) { const auto& v = snare ? snarePresets() : kickPresets(); put (v[(size_t) juce::jlimit (0, (int) v.size() - 1, i)]); }
X void randomise (int snare, unsigned seed) { juce::Random r ((juce::int64) seed * 7919 + 1); for (int i = 0; i < 3; ++i) r.nextInt(); put (randomDesign (snare != 0, r)); }
X float* ownAudio (int slot, int n) { auto& b = own[(size_t) (slot & 7)]; b = juce::AudioBuffer<float> (1, std::max (0, n)); return n > 0 ? b.getWritePointer (0) : nullptr; }      // a sample of yours, mono: slot 0 is the designers' click and what Match listens to
X int design (float clickRate) { const auto d = take(); const bool has = clickRate > 1000 && own[0].getNumSamples() > 0; return done (renderDesign (d, has ? &own[0] : nullptr, has ? clickRate : 48000.0)); }
X void match (float rate) { put (matchDesign (take(), own[0], rate)); }

// the drummer: [0] bars, way of playing, kit, tape, fill, seed (low, high), kit seed (low, high), tempo, then the settings, strokes and how they're hit
constexpr int kHead = 10;
static void putDrum() { const auto& d = drum; const float h[kHead] = { (float) d.bars, (float) d.family, (float) d.kit, (float) d.tape, (float) d.fill, (float) (d.seed & 0xffff), (float) (d.seed >> 16), (float) (d.kitSeed & 0xffff), (float) (d.kitSeed >> 16), (float) d.bpm }; int k = 0; for (float x : h) in_[k++] = x; for (float x : d.p) in_[k++] = x; for (auto& l : d.v) for (float x : l) in_[k++] = x; for (auto& l : d.art) for (auto x : l) in_[k++] = x; }
static void takeDrum() { auto& d = drum; d.bars = juce::jlimit (1, 4, (int) in_[0]); d.family = juce::jlimit (0, (int) families().size() - 1, (int) in_[1]); d.kit = (int) in_[2]; d.tape = (int) in_[3]; d.fill = juce::jlimit (-1, kNumFills - 1, (int) in_[4]); d.seed = (juce::uint32) in_[5] | (juce::uint32) in_[6] << 16; d.kitSeed = (juce::uint32) in_[7] | (juce::uint32) in_[8] << 16; d.bpm = juce::jlimit (40.0, 240.0, (double) in_[9]); int k = kHead; for (int i = 0; i < kNumDP; ++i) { const auto& p = drummerParams()[i]; d.p[i] = juce::jlimit (p.lo, p.hi, in_[k++]); } for (auto& l : d.v) for (float& x : l) x = juce::jlimit (0.0f, 1.0f, in_[k++]); for (auto& l : d.art) for (auto& x : l) x = (juce::uint8) juce::jlimit (0, kNumArts - 1, (int) in_[k++]); }
// the parts being kept: 1 kick, 2 snare, 4 hats, 8 toms. holding() is called with the old take in in(), before asking for another player or groove
static DrumSpec was; static int kept = 0; static void keepThem() { for (int p = 0; p < 4; ++p) if ((kept >> p) & 1) takePart (drum, was, p); kept = 0; }
X void holding (int k) { takeDrum(); was = drum; kept = k & 15; }
X void drummer (int family, int bars, float bpm, unsigned seed) { drum = makeDrummer (family, juce::jlimit (1, 4, bars), bpm, seed); keepThem(); putDrum(); }
X void retake (int k) { takeDrum(); drum.keep = k & 15; compose (drum); drum.keep = 0; putDrum(); }
X void groove (int i, float bpm) { drum = grooveSpec (grooves()[(size_t) juce::jlimit (0, (int) grooves().size() - 1, i)], bpm); keepThem(); putDrum(); }
X void borrow (int part, int family, unsigned seed) { takeDrum(); takePart (drum, makeDrummer (family, drum.bars, drum.bpm, seed), part & 3); putDrum(); }
X void lane (int l, int bar, int tool, unsigned seed) { takeDrum(); laneTool (drum, juce::jlimit (0, kNumLanes - 1, l), bar, tool, seed); putDrum(); }
X void sameBar (int from) { takeDrum(); for (int b = 0; b < drum.bars; ++b) if (b != from) copyBar (drum, juce::jlimit (0, 3, from), b); putDrum(); }
// every groove: its name, who plays it, what it's like, and its first bar as four rows of sixteen letters
X void grooveList() { text_ = "["; bool first = true; for (auto& z : grooves()) { const auto c = grooveCard (grooveSpec (z, 120)); if (! first) text_ += ','; first = false; text_ += '['; q (z.name); text_ += ','; num (z.family); text_ += ','; num (c.tags); text_ += ",\""; for (auto& r : c.v) for (auto v : r) text_ += (char) (v ? 'a' + v / 11 : '.'); text_ += "\"]"; } text_ += ']'; }
X void drumPreset (int kit, int i) { takeDrum(); usePreset (drum, kit != 0, i); putDrum(); }
X int playDrummer() { takeDrum(); auto p = play (drum, cache); in_[0] = (float) p.cuts.size(); for (size_t i = 0; i < p.cuts.size() && i < 200; ++i) in_[1 + i] = p.cuts[i]; return done (std::move (p.audio)); }
X int drumHit (int lane, int art, float vel, int take) { takeDrum(); return done (padHit (drum, cache, pieceFor (lane, art), vel, take)); }

// percussion loops: [0] how many layers, bars, style, swing, looseness, room, dirt, tone, complexity, seed (low, high), then for each layer instrument, own sample (slot, or -1), seed (low, high), level, pan, tune, decay, late, on, 64 steps
static LoopSpec loop_; static void putLoop() { const auto& s = loop_; const float h[11] = { (float) s.layers.size(), (float) s.bars, (float) s.style, s.swing, s.human, s.room, s.dirt, s.tone, s.complexity, (float) (s.seed & 0xffff), (float) (s.seed >> 16) }; int k = 0; for (float x : h) in_[k++] = x; for (auto& l : s.layers) { const float a[10] = { (float) l.inst, -1, (float) (l.seed & 0xffff), (float) (l.seed >> 16), l.vol, l.pan, l.tune, l.decay, l.late, (float) l.on }; for (float x : a) in_[k++] = x; for (float x : l.v) in_[k++] = x; } text_ = s.name.s; }
static void takeLoop() { LoopSpec s; const int n = juce::jlimit (0, kMaxLayers, (int) in_[0]); s.bars = juce::jlimit (1, 4, (int) in_[1]); s.style = safe ((int) in_[2]); s.swing = juce::jlimit (0.0f, 0.5f, in_[3]); s.human = juce::jlimit (0.0f, 1.0f, in_[4]); s.room = juce::jlimit (0.0f, 1.0f, in_[5]); s.dirt = juce::jlimit (0.0f, 1.0f, in_[6]); s.tone = juce::jlimit (0.0f, 1.0f, in_[7]); s.complexity = in_[8]; s.seed = (juce::uint32) in_[9] | (juce::uint32) in_[10] << 16; int k = 11; for (int i = 0; i < n; ++i) { Layer l; l.inst = juce::jlimit (0, (int) instruments().size() - 1, (int) in_[k]); if (in_[k + 1] >= 0) l.path = juce::String ((int) in_[k + 1]); l.seed = (juce::uint32) in_[k + 2] | (juce::uint32) in_[k + 3] << 16; l.vol = juce::jlimit (0.0f, 1.0f, in_[k + 4]); l.pan = juce::jlimit (-1.0f, 1.0f, in_[k + 5]); l.tune = juce::jlimit (-24.0f, 24.0f, in_[k + 6]); l.decay = juce::jlimit (0.2f, 3.0f, in_[k + 7]); l.late = juce::jlimit (-40.0f, 40.0f, in_[k + 8]); l.on = in_[k + 9] > 0.5f; k += 10; for (float& x : l.v) x = juce::jlimit (0.0f, 1.0f, in_[k++]); s.layers.push_back (l); } loop_ = s; }
X void newLoop (int style, int bars, float complexity, unsigned seed) { loop_ = makeLoop (safe (style), bars, complexity, seed); putLoop(); }
X int playLoop (float bpm) { takeLoop(); return done (renderLoopSpec (loop_, bpm, [] (const juce::String& p) { const auto& b = own[(size_t) (p.getIntValue() & 7)]; return Mono (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); }, &strikes)); }
