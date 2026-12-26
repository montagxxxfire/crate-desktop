// Included before every PocketKit source file in the Android build, so the plug-in's own
// files stay exactly as they are. It swaps the few things a phone does differently:
//   file dialogs           -> Shell's own browser, with rows big enough for a finger
//   dragging into a DAW    -> Android's share sheet
//   menus                  -> rows as tall as a fingertip, whatever size the window is drawn at
//   "show in Finder"       -> Android's share sheet or Files
#pragma once
#ifdef __cplusplus
#include <JuceHeader.h>

namespace crate
{
struct Browse { juce::String title, patterns; juce::File start; int flags = 0; std::function<void (juce::File)> done; };
inline std::function<void (Browse)> browse;
inline std::function<void (const juce::StringArray&)> share;
struct Reveal {}; inline Reveal reveal;
inline void operator>> (const juce::String& path, Reveal) { if (share) share ({ path }); }
}

namespace juce
{
class TouchFileChooser
{
public:
    TouchFileChooser (const String& t, const File& f = {}, const String& p = "*") : title (t), patterns (p), start (f) {}
    void launchAsync (int flags, std::function<void (const TouchFileChooser&)> cb)
    {
        if (! crate::browse) return;
        const WeakReference<TouchFileChooser> self (this);
        crate::browse ({ title, patterns, start, flags, [self, cb] (File f) { if (self != nullptr) { self->result = f; cb (*self); } } });
    }
    File getResult() const { return result; }
private:
    String title, patterns; File start, result;
    JUCE_DECLARE_WEAK_REFERENCEABLE (TouchFileChooser)
};
class TouchDragContainer : public DragAndDropContainer
{
public:
    static bool performExternalDragDropOfFiles (const StringArray& f, bool, Component* = nullptr, std::function<void()> = nullptr) { if (crate::share) crate::share (f); return true; }
};
// JUCE draws a menu at the scale of the button it opens from; here that would be too small to press
inline PopupMenu::Options forFingers (const PopupMenu::Options& o)
{
    auto r = o.withStandardItemHeight (38); if (auto* c = o.getTargetComponent()) r = r.withTargetComponent (nullptr).withTargetScreenArea (c->getScreenBounds()).withMinimumWidth (roundToInt ((float) c->getScreenBounds().getWidth())); return r;
}
class TouchMenu : public PopupMenu
{
public:
    void showMenuAsync (const Options& o, std::function<void (int)> cb) { PopupMenu::showMenuAsync (forFingers (o), std::move (cb)); }
    void showMenuAsync (const Options& o) { PopupMenu::showMenuAsync (forFingers (o)); }
};
class TouchLook : public LookAndFeel_V4
{
public:
    PopupMenu::Options getOptionsForComboBoxPopupMenu (ComboBox& b, Label& l) override { return forFingers (LookAndFeel_V4::getOptionsForComboBoxPopupMenu (b, l)); }
};
}
#define PopupMenu TouchMenu
#define LookAndFeel_V4 TouchLook
#define FileChooser TouchFileChooser
#define DragAndDropContainer TouchDragContainer
#define revealToUser() getFullPathName() >> crate::reveal
#endif
