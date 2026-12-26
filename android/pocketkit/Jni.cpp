// Between PocketKitActivity.java and PocketKit: opens the window in the activity's view,
// passes fingers on, plays the sound, and keeps your beat between visits.
#include "Shell.h"
#include <android/log.h>
#include <jni.h>

namespace
{
struct App
{
    juce::ScopedJuceInitialiser_GUI init;
    pkit::Processor proc;
    juce::AudioDeviceManager audio;
    juce::AudioProcessorPlayer player;
    std::unique_ptr<crate::Shell> shell;
    juce::File state;
    float density = 1; bool playing = false;

    void sound (bool on)
    {
        if (on == playing) return;
        playing = on;
        if (! on) { proc.playButton = false; for (auto& m : juce::MidiInput::getAvailableDevices()) audio.removeMidiInputDeviceCallback (m.identifier, &player); audio.removeAudioCallback (&player); player.setProcessor (nullptr); audio.closeAudioDevice(); return; }
        const auto err = audio.initialiseWithDefaultDevices (0, 2); if (err.isNotEmpty()) __android_log_print (ANDROID_LOG_ERROR, "PocketKit", "audio: %s", err.toRawUTF8());
        player.setProcessor (&proc); audio.addAudioCallback (&player);
        for (auto& m : juce::MidiInput::getAvailableDevices()) { audio.setMidiInputDeviceEnabled (m.identifier, true); audio.addMidiInputDeviceCallback (m.identifier, &player); }
        if (auto* d = audio.getCurrentAudioDevice()) __android_log_print (ANDROID_LOG_INFO, "PocketKit", "audio on: %s %.0f Hz, %d", d->getName().toRawUTF8(), d->getCurrentSampleRate(), d->getCurrentBufferSizeSamples());
    }
    // on leaving, and every few seconds: Android may end the app without a word
    void save() { juce::MemoryBlock m; proc.getStateInformation (m); if (m == saved) return; if (state.replaceWithData (m.getData(), m.getSize())) saved = m; }
    juce::MemoryBlock saved;
    struct Saver : juce::Timer { App& a; explicit Saver (App& x) : a (x) { startTimer (4000); } void timerCallback() override { a.save(); } } saver { *this };
};
std::unique_ptr<App> app;
JavaVM* vm = nullptr; jobject activity = nullptr;

JNIEnv* env() { JNIEnv* e = nullptr; vm->GetEnv ((void**) &e, JNI_VERSION_1_6); return e; }
void call (const char* name) { auto* e = env(); auto c = e->GetObjectClass (activity); e->CallVoidMethod (activity, e->GetMethodID (c, name, "()V")); e->DeleteLocalRef (c); }
void share (const juce::StringArray& f)
{
    auto* e = env(); auto str = e->FindClass ("java/lang/String"); auto a = e->NewObjectArray (f.size(), str, nullptr);
    for (int i = 0; i < f.size(); ++i) { auto s = e->NewStringUTF (f[i].toRawUTF8()); e->SetObjectArrayElement (a, i, s); e->DeleteLocalRef (s); }
    auto c = e->GetObjectClass (activity); e->CallVoidMethod (activity, e->GetMethodID (c, "share", "([Ljava/lang/String;)V"), a);
    e->DeleteLocalRef (c); e->DeleteLocalRef (a); e->DeleteLocalRef (str);
}
juce::String text (JNIEnv* e, jstring s) { if (s == nullptr) return {}; auto* c = e->GetStringUTFChars (s, nullptr); const auto r = juce::String::fromUTF8 (c); e->ReleaseStringUTFChars (s, c); return r; }
}

#define JAVA(type, name) extern "C" JNIEXPORT type JNICALL Java_app_crate_android_PocketKitActivity_##name

// folders: Crate's sample folders, offered in Folders as "Add the folders Crate knows"
JAVA (void, nativeOpen) (JNIEnv* e, jobject self, jobject view, jfloat density, jstring stateFile, jobjectArray places, jobjectArray folders)
{
    if (app != nullptr) return;
    e->GetJavaVM (&vm); activity = e->NewGlobalRef (self);
    juce::Array<juce::File> roots; for (jsize i = 0; i < e->GetArrayLength (places); ++i) roots.add (juce::File (text (e, (jstring) e->GetObjectArrayElement (places, i))));
    juce::Array<juce::var> known; for (jsize i = 0; i < e->GetArrayLength (folders); ++i) { auto* o = new juce::DynamicObject(); o->setProperty ("p", text (e, (jstring) e->GetObjectArrayElement (folders, i)) + "/x"); known.add (juce::var (o)); }
    { auto* o = new juce::DynamicObject(); o->setProperty ("sounds", known); auto f = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Music/Crate/.bridge/library.json"); f.getParentDirectory().createDirectory(); f.replaceWithText (juce::JSON::toString (juce::var (o))); }
    app = std::make_unique<App>(); app->density = density; app->state = juce::File (text (e, stateFile));
    juce::MemoryBlock m; if (app->state.loadFileAsData (m) && m.getSize() > 0) app->proc.setStateInformation (m.getData(), (int) m.getSize());
    crate::share = share;
    app->shell = std::make_unique<crate::Shell> (app->proc, roots, [] { call ("leave"); });
    app->shell->addToDesktop (0, view); app->shell->setVisible (true);
}
JAVA (void, nativeSize) (JNIEnv*, jobject, jint w, jint h) { if (app != nullptr) app->shell->setBounds (0, 0, juce::roundToInt ((float) w / app->density), juce::roundToInt ((float) h / app->density)); }
JAVA (void, nativeTouch) (JNIEnv*, jobject, jint id, jint phase, jfloat x, jfloat y, jlong time) { if (app != nullptr) app->shell->touch (id, (crate::Shell::Phase) phase, { x / app->density, y / app->density }, time); }
JAVA (void, nativeSound) (JNIEnv*, jobject, jboolean on) { if (app != nullptr) app->sound (on); }
JAVA (void, nativeSave) (JNIEnv*, jobject) { if (app != nullptr) app->save(); }
JAVA (jboolean, nativeBack) (JNIEnv*, jobject) { return app != nullptr && app->shell->back(); }
// for the emulator test: what is on screen and whether it makes sound
JAVA (jstring, nativeState) (JNIEnv* e, jobject)
{
    juce::String s ("closed"); if (app != nullptr) { auto* d = app->audio.getCurrentAudioDevice(); s = juce::String ("scale ") + juce::String (app->shell->scale(), 3) + " playing " + juce::String ((int) app->proc.playButton.load()) + " step " + juce::String (app->proc.engine.playStep.load()) + " audio " + juce::String ((int) (d != nullptr && d->isPlaying())) + " sounds " + juce::String ((int) app->proc.library->sounds()->s.size()) + " music " + pkit::Library::musicDir().getFullPathName(); }
    return e->NewStringUTF (s.toRawUTF8());
}
JAVA (void, nativeEnv) (JNIEnv* e, jclass, jstring dir) { setenv ("POCKETKIT_DATA", text (e, dir).toRawUTF8(), 1); }
