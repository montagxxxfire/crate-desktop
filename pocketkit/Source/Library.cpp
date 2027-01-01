#include "Library.h"
#include "Genres.h"
#include "Kits.h"
#include "MapLayout.h"
#include "Produced.h"
#include "Render.h"
#if JUCE_MAC
 #include <pthread.h>
#endif

namespace pkit
{
// listening to your folders is never urgent: it gives way to the DAW's sound and windows
static void stayInBackground()
{
   #if JUCE_MAC
    pthread_set_qos_class_self_np (QOS_CLASS_UTILITY, 0);
   #endif
}
static constexpr int kCacheVersion = 6;

juce::File Library::dataDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    const auto over = juce::SystemStats::getEnvironmentVariable ("POCKETKIT_DATA", {});   // for tests
    d = over.isNotEmpty() ? juce::File (over) : d.getChildFile ("PocketKit");
    d.createDirectory();
    return d;
}
juce::File Library::musicDir()
{
    const auto over = juce::SystemStats::getEnvironmentVariable ("POCKETKIT_DATA", {});
    auto d = over.isNotEmpty() ? juce::File (over).getChildFile ("Music") : juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("PocketKit");
    d.createDirectory();
    return d;
}
juce::AudioFormatManager& Library::formats()
{
    static juce::AudioFormatManager* m = [] { auto* f = new juce::AudioFormatManager(); f->registerBasicFormats(); return f; }();
    return *m;
}
bool Library::isAudio (const juce::File& f)
{
    return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3") && ! f.getFileName().startsWithChar ('.');
}
juce::StringArray Library::crateFolders()
{
    juce::StringArray dirs;
    auto f = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Music/Crate/.bridge/library.json");
    if (! f.existsAsFile()) return dirs;
    const auto v = juce::JSON::parse (f);
    if (auto* a = v.getProperty ("sounds", {}).getArray())
        for (auto& s : *a)
        {
            const auto p = s.getProperty ("p", "").toString();
            if (juce::File::isAbsolutePath (p)) dirs.addIfNotAlreadyThere (juce::File (p).getParentDirectory().getFullPathName());
        }
    // keep only the outermost folders
    dirs.sort (false);
    juce::StringArray out;
    for (auto& d : dirs) { bool in = false; for (auto& o : out) if (juce::File (d).isAChildOf (juce::File (o))) in = true; if (! in && juce::File (d).isDirectory()) out.add (d); }
    return out;
}

Library::Library() : juce::Thread ("PocketKit library")
{
    formats();
    loadSettings();
    startThread (juce::Thread::Priority::low);
}
Library::~Library() { stopThread (20000); }

void Library::loadSettings()
{
    const auto v = juce::JSON::parse (dataDir().getChildFile ("settings.json"));
    if (auto* a = v.getProperty ("folders", {}).getArray()) for (auto& x : *a) roots.add (x.toString());
    if (auto* a = v.getProperty ("favourites", {}).getArray()) for (auto& x : *a) favs.insert (x.toString());
    useFactory = (bool) v.getProperty ("factory", true);
}
void Library::saveSettings()
{
    juce::Array<juce::var> r, fv;
    { const juce::ScopedLock l (lock); for (auto& x : roots) r.add (x); for (auto& x : favs) fv.add (x); }
    auto* o = new juce::DynamicObject();
    o->setProperty ("folders", r); o->setProperty ("favourites", fv); o->setProperty ("factory", useFactory.load());
    dataDir().getChildFile ("settings.json").replaceWithText (juce::JSON::toString (juce::var (o)));
}
void Library::addFolders (const juce::StringArray& a) { { const juce::ScopedLock l (lock); for (auto& p : a) if (juce::File (p).isDirectory()) roots.addIfNotAlreadyThere (p); } saveSettings(); rescan(); }
void Library::removeFolder (const juce::String& p) { { const juce::ScopedLock l (lock); roots.removeString (p); } saveSettings(); rescan(); }
void Library::setFactory (bool b) { useFactory = b; saveSettings(); rescan(); }
void Library::rescan()
{
    again = true;
    notify();
    if (! isThreadRunning()) startThread (juce::Thread::Priority::low);
}
void Library::toggleFav (const juce::String& p) { { const juce::ScopedLock l (lock); if (! favs.erase (p)) favs.insert (p); } saveSettings(); sendChangeMessage(); }

std::vector<int> Library::similar (const SoundSet& set, int index, int count, bool sameType)
{
    std::vector<std::pair<float, int>> d;
    if (index < 0 || index >= (int) set.s.size()) return {};
    const auto& a = set.s[(size_t) index];
    for (int i = 0; i < (int) set.s.size(); ++i)
    {
        const auto& b = set.s[(size_t) i];
        if (i == index || b.loop != a.loop || (sameType && b.type != a.type)) continue;
        d.push_back ({ dist2 (a.f, b.f, kFeat) + (sameType ? 0.0f : typeGap (a.type, b.type)), i });
    }
    const auto k = (size_t) std::min (count, (int) d.size());
    std::partial_sort (d.begin(), d.begin() + (long) k, d.end());
    std::vector<int> out;
    for (size_t i = 0; i < k; ++i) out.push_back (d[i].second);
    return out;
}

// ---- the cache: what each file sounded like, so a folder is only listened to once ----
std::vector<Sound> Library::loadCache()
{
    std::vector<Sound> v;
    juce::FileInputStream in (dataDir().getChildFile ("sounds.cache"));
    if (! in.openedOk() || in.readInt() != 0x504b4954 || in.readInt() != kCacheVersion || in.readInt() != kFeat) return v;
    const int n = in.readInt();
    for (int i = 0; i < n && ! in.isExhausted(); ++i)
    {
        Sound s;
        s.path = in.readString(); s.mtime = in.readInt64(); s.size = in.readInt64();
        s.length = in.readFloat(); s.seconds = in.readFloat(); s.bpm = in.readFloat();
        s.type = juce::jlimit (0, (int) kNumTypes - 1, (int) in.readByte()); s.loop = in.readBool(); s.skip = in.readBool();
        in.read (s.f, (int) sizeof (s.f)); s.x = in.readFloat(); s.y = in.readFloat();
        if (in.read (s.peaks, kPeaks) != kPeaks) break;
        v.push_back (std::move (s));
    }
    return v;
}
void Library::saveCache (const std::vector<Sound>& v)
{
    juce::TemporaryFile tmp (dataDir().getChildFile ("sounds.cache"));
    {
        juce::FileOutputStream o (tmp.getFile());
        if (! o.openedOk()) return;
        o.writeInt (0x504b4954); o.writeInt (kCacheVersion); o.writeInt (kFeat); o.writeInt ((int) v.size());
        for (auto& s : v)
        {
            o.writeString (s.path); o.writeInt64 (s.mtime); o.writeInt64 (s.size);
            o.writeFloat (s.length); o.writeFloat (s.seconds); o.writeFloat (s.bpm);
            o.writeByte ((char) s.type); o.writeBool (s.loop); o.writeBool (s.skip);
            o.write (s.f, sizeof (s.f)); o.writeFloat (s.x); o.writeFloat (s.y);
            o.write (s.peaks, kPeaks);
        }
    }
    tmp.overwriteTargetFileWithTemporary();
}

void Library::publish (std::vector<Sound> v)
{
    auto n = std::make_shared<SoundSet>();
    v.erase (std::remove_if (v.begin(), v.end(), [] (const Sound& s) { return s.skip; }), v.end());
    n->s = std::move (v);
    const auto fac = dataDir().getChildFile ("Sounds").getFullPathName();
    for (int i = 0; i < (int) n->s.size(); ++i)
    {
        auto& s = n->s[(size_t) i];
        const juce::File f (s.path);
        s.name = f.getFileNameWithoutExtension();
        s.factory = s.path.startsWith (fac);
        s.find = (s.name + " " + f.getParentDirectory().getParentDirectory().getFileName() + " " + f.getParentDirectory().getFileName() + " " + typeName (s.type)).toLowerCase();
        n->byPath[s.path] = i;
    }
    { const juce::ScopedLock l (lock); set = n; }
    sendChangeMessage();
}

bool Library::analyse (Sound& s, Ear& ear, juce::AudioFormatManager& fm)
{
    try { return hear (s, ear, fm); } catch (...) { return false; }      // one damaged file must not take the DAW with it
}
bool Library::hear (Sound& s, Ear& ear, juce::AudioFormatManager& fm)
{
    const juce::File file (s.path);
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (file));
    if (r == nullptr || r->sampleRate < 4000 || r->lengthInSamples < 32) return false;
    s.seconds = (float) ((double) r->lengthInSamples / r->sampleRate);
    if (s.seconds > 60.0f) return false;     // songs and stems aren't drum sounds
    const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (4.0 * r->sampleRate)), ch = std::min (2, (int) r->numChannels);
    juce::AudioBuffer<float> b (ch, n);
    if (! r->read (&b, 0, n, 0, true, ch > 1)) return false;
    if (ch > 1) { b.addFrom (0, 0, b, 1, 0, n); b.applyGain (0, 0, n, 0.5f); }

    const auto name = file.getFileNameWithoutExtension();
    const auto lower = name.toLowerCase(), folder = file.getParentDirectory().getFileName().toLowerCase();
    // a tempo in the name, like "120bpm" or "Top Loop 128"
    for (auto& w : words (name.toStdString())) { const int v = juce::String (w).getIntValue(); if (v >= 60 && v <= 200 && (lower.contains ("bpm") || lower.contains ("loop"))) s.bpm = (float) v; }
    s.loop = s.seconds > 0.9f && (lower.contains ("loop") || lower.contains ("bpm") || (folder.contains ("loop") && ! lower.contains ("shot")));

    int nt = typeFromName (name.toStdString(), s.seconds);
    if (nt < 0) nt = typeFromName (file.getParentDirectory().getFileName().toStdString(), s.seconds);
    const auto l = ear.listen (b.getReadPointer (0), n, r->sampleRate, nt);
    if (! l.ok) return false;
    if (! s.loop && s.seconds > 12.0f) return false;
    s.type = l.type; s.length = l.length;
    std::memcpy (s.f, l.f, sizeof (s.f)); std::memcpy (s.peaks, l.peaks, sizeof (s.peaks));
    return true;
}

// PocketKit's own sounds as files, so there's a map to play with before any folder is added
void Library::makeFactory (const juce::File& dir)
{
    // .v1 is what 1.x left behind: it only needs the kits of the genres that came with 2.0
    const auto mark = dir.getChildFile (".v5"); const bool had4 = dir.getChildFile (".v4").existsAsFile();
    if (mark.existsAsFile()) return;
    const int from = had4 || dir.getChildFile (".v3").existsAsFile() ? pk::kNumGenres : dir.getChildFile (".v2").existsAsFile() ? 19 : dir.getChildFile (".v1").existsAsFile() ? 17 : 0; const bool upgrade = from > 0;       // .v2: before Dubstep
    setState ("Making PocketKit's own sounds");
    auto write = [&] (const juce::String& folder, const juce::String& name, const juce::AudioBuffer<float>& b, double rate) {
        writeWav (dir.getChildFile (folder).getChildFile (juce::File::createLegalFileName (name) + ".wav"), b, rate, 16);
    };
    auto hit = [&] (const juce::String& kit, int v, const pk::VoiceParams& p) { write (kit, kit + " " + pk::voiceName (v), synthHit (v, p, 44100.0, true), 44100.0); };
    for (int g = from; g < pk::kNumGenres && ! threadShouldExit(); ++g)
        for (int k = 0; k < 2; ++k)
        {
            pk::Rng rng ((std::uint64_t) (g * 100 + k + 7) * 0x9E3779B97F4A7C15ull);
            pk::VoiceParams p[pk::kNumVoices];
            pk::generateKit (pk::genreProfile (g), rng, p);
            for (int v = 0; v < pk::kNumVoices; ++v) hit (juce::String (pk::genreProfile (g).name) + (k ? " B" : " A"), v, p[v]);
        }
    constexpr size_t oldDesigns = 10;      // .v3: before the neuro kicks and snares
    for (size_t i = upgrade ? oldDesigns : 0; i < kickPresets().size() && ! threadShouldExit(); ++i) write ("Designed", kickPresets()[i].name + " kick", renderDesign (kickPresets()[i]), kDesignRate);
    for (size_t i = upgrade ? oldDesigns : 0; i < snarePresets().size() && ! threadShouldExit(); ++i) write ("Designed", snarePresets()[i].name + " snare", renderDesign (snarePresets()[i]), kDesignRate);
    // real-sounding drums for acoustic kits and modern bass music, new in 2.3
    static const char* pads[7] = { "kick", "snare", "clap", "closed hat", "open hat", "tom", "rim" }; static const int many[7] = { 6, 8, 2, 3, 2, 3, 2 };
    for (int f = 1; f < kNumFlavours; ++f) for (int v = 0; v < 7; ++v) for (int k = 0; k < many[v] && ! threadShouldExit(); ++k) write ("Studio", juce::String (flavourName (f)).replace ("&", "and") + " " + pads[v] + " " + juce::String (k + 1), producedHit (f, v, (juce::uint64) (k + 1)), kMakeRate);
    if (upgrade) { if (! threadShouldExit()) mark.replaceWithText ("5"); return; }
    for (int c = 0; c < kNumClassicKits && ! threadShouldExit(); ++c)
        for (int v = 0; v < pk::kNumVoices; ++v) hit (classicKit (c).name, v, classicVoice (c, v));
    if (! threadShouldExit()) mark.replaceWithText ("5");
}

void Library::run()
{
    stayInBackground();
    while (! threadShouldExit())
    {
        again = false;
        working = true;
        const auto stop = [this] { return threadShouldExit() || again.load(); };

        const auto fac = dataDir().getChildFile ("Sounds");
        if (useFactory) makeFactory (fac);

        auto known = loadCache();
        std::map<juce::String, int> at;
        for (int i = 0; i < (int) known.size(); ++i) at[known[(size_t) i].path] = i;

        // what's on disk now
        setState ("Looking through your folders");
        juce::StringArray where = folders();
        for (auto* own : { "Designed", "Generated", "Loops", "Breaks" }) { const auto d = musicDir().getChildFile (own); if (d.isDirectory()) where.add (d.getFullPathName()); }
        if (useFactory) where.add (fac.getFullPathName());
        std::vector<Sound> have, fresh;
        std::set<juce::String> seen;
        for (auto& w : where)
        {
            if (stop()) break;
            if (! juce::File (w).isDirectory()) continue;
            for (const auto& e : juce::RangedDirectoryIterator (juce::File (w), true, "*", juce::File::findFiles, juce::File::FollowSymlinks::noCycles))
            {
                if (stop() || seen.size() >= 80000) break;
                const auto f = e.getFile();
                if (! isAudio (f) || ! seen.insert (f.getFullPathName()).second) continue;
                Sound s; s.path = f.getFullPathName(); s.mtime = e.getModificationTime().toMilliseconds(); s.size = e.getFileSize();
                auto it = at.find (s.path);
                if (it != at.end() && known[(size_t) it->second].mtime == s.mtime && known[(size_t) it->second].size == s.size) have.push_back (known[(size_t) it->second]);
                else fresh.push_back (std::move (s));
            }
        }
        if (stop()) continue;
        const bool changed = ! fresh.empty() || have.size() != known.size();
        if (! have.empty()) publish (have);

        total = (int) fresh.size(); done = 0;
        const int cores = juce::jlimit (1, 4, juce::SystemStats::getNumCpus() / 2);
        size_t from = 0;
        bool mapDirty = changed;
        while ((from < fresh.size() || mapDirty) && ! stop())
        {
            // listen in batches, so the map fills in as it goes
            const size_t to = std::min (fresh.size(), from + std::max<size_t> (2000, have.size() / 2));
            setState ("Listening to your sounds");
            std::vector<char> good (to - from, 0);
            std::atomic<size_t> next { from };
            auto work = [&] {
                stayInBackground(); Ear ear; juce::AudioFormatManager fm; fm.registerBasicFormats();
                for (;;) { const size_t i = next.fetch_add (1); if (i >= to || stop()) return; good[i - from] = analyse (fresh[i], ear, fm) ? 1 : 0; if (++done % 50 == 0) sendChangeMessage(); }
            };
            std::vector<std::thread> ts;
            for (int t = 1; t < cores; ++t) ts.emplace_back (work);
            work();
            for (auto& t : ts) t.join();
            if (stop()) break;
            for (size_t i = from; i < to; ++i) { fresh[i].skip = ! good[i - from]; have.push_back (fresh[i]); }
            from = to;

            setState ("Arranging the map");
            std::vector<int> idx; std::vector<float> f, st; std::vector<std::uint8_t> ty;
            for (int i = 0; i < (int) have.size(); ++i)
            {
                const auto& s = have[(size_t) i];
                if (s.loop || s.skip) continue;
                idx.push_back (i); f.insert (f.end(), s.f, s.f + kFeat); ty.push_back ((std::uint8_t) s.type); st.push_back (s.x); st.push_back (s.y);
            }
            MapInput in; in.n = (int) idx.size(); in.dims = kFeat; in.f = f.data(); in.type = ty.data(); in.start = st.data();
            // a handful of new sounds: slot each in beside the ones most like it and leave the rest of the map alone
            std::vector<float> pos; int unplaced = 0; for (size_t i = 0; i < idx.size(); ++i) unplaced += std::isnan (st[i * 2]);
            if (idx.size() > 60 && unplaced <= std::max (24, (int) idx.size() / 25))
            {
                pos = st; juce::Random jit (7);
                for (int i = 0; i < in.n; ++i)
                {
                    if (! std::isnan (st[(size_t) i * 2])) continue;
                    std::vector<std::pair<float, int>> d; for (int j = 0; j < in.n; ++j) if (! std::isnan (st[(size_t) j * 2])) d.push_back ({ dist2 (in.f + (size_t) i * kFeat, in.f + (size_t) j * kFeat, kFeat) + typeGap (ty[(size_t) i], ty[(size_t) j]), j });
                    const size_t k = std::min<size_t> (3, d.size()); std::partial_sort (d.begin(), d.begin() + (long) k, d.end());
                    const float room = 0.5f / std::sqrt ((float) in.n), a = jit.nextFloat() * 6.283f; const int j = d[0].second;       // next to the closest, leaning toward the other two
                    float mx = 0, my = 0; for (size_t q = 0; q < k; ++q) { mx += st[(size_t) d[q].second * 2] / (float) k; my += st[(size_t) d[q].second * 2 + 1] / (float) k; }
                    pos[(size_t) i * 2] = juce::jlimit (0.0f, 1.0f, st[(size_t) j * 2] * 0.8f + mx * 0.2f + std::cos (a) * room); pos[(size_t) i * 2 + 1] = juce::jlimit (0.0f, 1.0f, st[(size_t) j * 2 + 1] * 0.8f + my * 0.2f + std::sin (a) * room);
                }
            }
            else pos = layoutMap (in, cores, stop);
            if (pos.size() != idx.size() * 2 || stop()) break;
            for (size_t i = 0; i < idx.size(); ++i) { have[(size_t) idx[i]].x = pos[i * 2]; have[(size_t) idx[i]].y = pos[i * 2 + 1]; }
            mapDirty = false;
            saveCache (have);
            publish (have);
        }
        if (stop()) continue;
        if (have.empty()) publish ({});
        working = false; total = 0;
        setState ({});
        wait (-1);
    }
}
} // namespace pkit
