// Crate Snare, built into PocketKit
#include <JuceHeader.h>
#include "Design.h"
#undef JucePlugin_Name
#define JucePlugin_Name "Crate Snare"
#define SNARE_PLUGIN 1
#define drum studioSnare
#define STUDIO_CLASS SnareStudio
#define STUDIO_MAKE makeSnareStudio
#include "StudioImpl.h"
