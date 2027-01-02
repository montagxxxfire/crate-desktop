// Crate Kick, built into PocketKit
#include <JuceHeader.h>
#include "Design.h"
#undef JucePlugin_Name
#define JucePlugin_Name "Crate Kick"
#define SNARE_PLUGIN 0
#define drum studioKick
#define STUDIO_CLASS KickStudio
#define STUDIO_MAKE makeKickStudio
#include "StudioImpl.h"
