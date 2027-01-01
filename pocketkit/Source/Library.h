// PocketKit - the sound library: folders you add, listened to in the background and laid out on the map.
// One library is shared by every PocketKit in the project.
#pragma once
#include <JuceHeader.h>
#include "Analysis.h"
#include <map>
#include <set>

namespace pkit
{
struct Sound
{
    juce::String path, name, find;     // 'find' is lower-case text for searching
    juce::int64 mtime = 0, size = 0;
    float length = 0, seconds = 0, bpm = 0;
    int type = tOther;
    bool loop = false, factory = false, skip = false;     // skip: read once, not a drum sound; remembered so it isn't read again
    float f[kFeat] {};
    float x = std::numeric_limits<float>::quiet_NaN(), y = std::numeric_limits<float>::quiet_NaN();
    juce::uint8 peaks[kPeaks] {};
};
struct SoundSet
{
    std::vector<Sound> s;
    std::map<juce::String, int> byPath;
    int find (const juce::String& p) const { auto it = byPath.find (p); return it == byPath.end() ? -1 : it->second; }
};

class Library : public juce::ChangeBroadcaster, private juce::Thread
{
public:
    Library();
    ~Library() override;

    std::shared_ptr<const SoundSet> sounds() const { const juce::ScopedLock l (lock); return set; }
    juce::StringArray folders() const { const juce::ScopedLock l (lock); return roots; }
    void addFolders (const juce::StringArray&);
    void removeFolder (const juce::String&);
    void setFactory (bool);
    bool factoryOn() const { return useFactory; }
    void rescan();

    bool busy() const { return isThreadRunning() && working; }
    float progress() const { return total > 0 ? (float) done / (float) total : 0.0f; }
    int numToDo() const { return total; }
    juce::String status() const { const juce::ScopedLock l (lock); return state; }

    bool isFav (const juce::String& path) const { const juce::ScopedLock l (lock); return favs.count (path) > 0; }
    void toggleFav (const juce::String& path);

    // sounds most like this one, nearest first
    static std::vector<int> similar (const SoundSet&, int index, int count, bool sameType);

    static juce::File dataDir();       // settings, the analysis cache and PocketKit's own sounds
    static juce::File musicDir();      // Music/PocketKit
    static juce::AudioFormatManager& formats();
    static bool isAudio (const juce::File&);
    static juce::StringArray crateFolders();      // folders the Crate app knows, if it's on this computer

private:
    void run() override;
    void loadSettings(); void saveSettings();
    std::vector<Sound> loadCache(); void saveCache (const std::vector<Sound>&);
    void publish (std::vector<Sound>);
    void setState (const juce::String& s) { { const juce::ScopedLock l (lock); state = s; } sendChangeMessage(); }
    void makeFactory (const juce::File& dir);
    static bool analyse (Sound&, Ear&, juce::AudioFormatManager&), hear (Sound&, Ear&, juce::AudioFormatManager&);

    juce::CriticalSection lock;
    std::shared_ptr<const SoundSet> set = std::make_shared<SoundSet>();
    juce::StringArray roots;
    juce::String state;
    std::set<juce::String> favs;
    std::atomic<bool> useFactory { true }, working { false }, again { false };
    std::atomic<int> done { 0 }, total { 0 };
};
} // namespace pkit
