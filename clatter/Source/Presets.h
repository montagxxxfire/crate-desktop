// Written by Presets/gen.py
#pragma once
#include "Engine.h"
namespace cl
{
struct Sound { const char* name; const char* hint; int group; float trim; const float* set; };      // set: which setting, its value, and so on, then -1
struct Lane { int sound; const char* steps; const float* set; }; struct Kit { const char* name; const char* hint; int group; float trim; int rate; float swing; float rec[3]; const float* glo; const float* mac; Lane l[Pads]; };
static const char* const kSoundGroup[] = { "Skins", "Woods", "Metals", "Glass", "Shakers", "Claps and snaps", "Bells and bars", "Clicks and ticks", "Zaps and blips", "Odd objects", "Acoustic hands", "Acoustic shakers and sticks" }; constexpr int SoundGroups = 12;
static const char* const kKitGroup[] = { "Jungle hands", "Latin hands", "Afro-Caribbean", "Funk hands", "House hands", "Round the table", "Shakers and tops", "House and garage", "Trap and drill", "Breaks and footwork", "Metal and machines", "Strange and slow", "Melodic" }; constexpr int KitGroups = 13;
static const float s0[] = { 1, 0, 2, 50, 3, 0.5f, 4, 0.3f, 5, 0.3f, 6, 0.35f, 8, 0.12f, 18, 0.12f, 20, 0.35f, 23, 0.12f, -1 };
static const float s1[] = { 1, 0, 2, 57, 3, 0.46f, 4, 0.34f, 5, 0.35f, 6, 0.42f, 8, 0.1f, 18, 0.12f, 20, 0.42f, 23, 0.1f, -1 };
static const float s2[] = { 1, 0, 2, 60, 3, 0.26f, 4, 0.75f, 5, 0.85f, 6, 0.85f, 37, 0.35f, 18, 0.4f, 20, 0.68f, 21, 0.8f, 23, 0.14f, -1 };
static const float s3[] = { 1, 0, 2, 55, 3, 0.16f, 4, 0.35f, 5, 0.5f, 6, 0.4f, 18, 0.18f, 20, 0.35f, 23, 0.1f, -1 };
static const float s4[] = { 1, 0, 2, 69, 3, 0.34f, 4, 0.5f, 5, 0.4f, 6, 0.62f, 18, 0.15f, 20, 0.55f, 23, 0.1f, -1 };
static const float s5[] = { 1, 0, 2, 63, 3, 0.38f, 4, 0.45f, 5, 0.35f, 6, 0.55f, 18, 0.14f, 20, 0.5f, 23, 0.1f, -1 };
static const float s6[] = { 1, 0, 2, 39, 3, 0.5f, 4, 0.15f, 5, 0.05f, 6, 0.2f, 8, 0.2f, 10, 0.35f, 12, 39, 13, 7, 15, 0.45f, -1 };
static const float s7[] = { 1, 0, 2, 56, 3, 0.42f, 4, 0.55f, 5, 0.7f, 6, 0.6f, 18, 0.1f, 20, 0.5f, 23, 0.12f, -1 };
static const float s8[] = { 1, 0, 2, 54, 3, 0.55f, 4, 0.3f, 5, 0.3f, 6, 0.4f, 8, -0.55f, 9, 0.62f, -1 };
static const float s9[] = { 1, 0, 2, 45, 3, 0.56f, 4, 0.2f, 5, 0.25f, 6, 0.25f, 18, 0.2f, 19, 1, 20, 0.3f, 23, 0.3f, -1 };
static const float s10[] = { 1, 7, 2, 61, 3, 0.34f, 4, 0.5f, 5, 0.55f, 6, 0.75f, 18, 0.15f, 20, 0.7f, 23, 0.05f, -1 };
static const float s11[] = { 1, 0, 2, 41, 3, 0.55f, 4, 0.12f, 5, 0.1f, 6, 0.25f, 8, -0.45f, 9, 0.58f, -1 };
static const float s12[] = { 1, 0, 2, 64, 3, 0.5f, 4, 0.8f, 5, 0.6f, 6, 0.82f, 7, 0.12f, 18, 0.15f, 19, 5, 20, 0.6f, 23, 0.25f, -1 };
static const float s13[] = { 1, 0, 2, 52, 3, 0.2f, 4, 0.2f, 6, 0.5f, 18, 0.5f, 19, 2, 20, 0.6f, 23, 0.3f, 26, 0.5f, -1 };
static const float s14[] = { 1, 8, 2, 48, 3, 0.28f, 4, 0.2f, 5, 0.4f, 6, 0.35f, 18, 0.2f, 19, 1, 20, 0.35f, 23, 0.12f, -1 };
static const float s15[] = { 1, 1, 2, 90, 3, 0.36f, 4, 0.55f, 5, 0.5f, 6, 0.85f, -1 };
static const float s16[] = { 1, 1, 2, 78, 3, 0.28f, 4, 0.4f, 5, 0.45f, 6, 0.7f, -1 };
static const float s17[] = { 1, 1, 2, 67, 3, 0.3f, 4, 0.35f, 5, 0.5f, 6, 0.6f, -1 };
static const float s18[] = { 1, 4, 2, 70, 3, 0.3f, 4, 0.2f, 5, 0.4f, 6, 0.5f, -1 };
static const float s19[] = { 1, 1, 2, 52, 3, 0.5f, 4, 0.15f, 5, 0.5f, 6, 0.35f, -1 };
static const float s20[] = { 1, 1, 2, 60, 3, 0.58f, 4, 0.3f, 5, 0.5f, 6, 0.3f, -1 };
static const float s21[] = { 1, 1, 2, 84, 3, 0.1f, 4, 0.7f, 6, 1, 18, 0.6f, 19, 2, 20, 0.75f, 23, 0.16f, -1 };
static const float s22[] = { 1, 1, 2, 73, 3, 0.18f, 4, 0.7f, 5, 0.8f, 6, 0.95f, 37, 0.4f, 18, 0.2f, 20, 0.7f, 23, 0.06f, -1 };
static const float s23[] = { 1, 8, 2, 53, 3, 0.24f, 4, 0.25f, 5, 0.6f, 6, 0.6f, 18, 0.15f, 19, 1, 20, 0.3f, 23, 0.1f, -1 };
static const float s24[] = { 1, 8, 2, 42, 3, 0.42f, 4, 0.12f, 5, 0.2f, 6, 0.25f, 10, 0.3f, 12, 42, 13, 6, 15, 0.35f, -1 };
static const float s25[] = { 1, 8, 2, 60, 3, 0.24f, 4, 0.6f, 5, 0.8f, 6, 0.8f, 18, 0.5f, 19, 0, 20, 0.62f, 23, 0.2f, -1 };
static const float s26[] = { 1, 1, 2, 58, 3, 0.3f, 4, 0.5f, 0, 0.3f, 18, 0.7f, 19, 2, 20, 0.4f, 23, 0.45f, 24, 4, 25, 0.5f, 26, 0.85f, -1 };
static const float s27[] = { 1, 4, 2, 76, 3, 0.26f, 4, 0.45f, 5, 0.6f, 6, 0.7f, 46, 0.5f, 18, 0.12f, 20, 0.6f, 23, 0.08f, -1 };
static const float s28[] = { 1, 1, 2, 92, 3, 0.08f, 4, 0.6f, 6, 0.9f, 18, 0.2f, 20, 0.75f, 23, 0.04f, -1 };
static const float s29[] = { 1, 5, 2, 73, 3, 0.28f, 4, 0.5f, 5, 0.4f, 6, 0.75f, 10, 0.25f, 11, 3, 12, 78, 13, 0, 15, 0.3f, -1 };
static const float s30[] = { 1, 9, 2, 84, 3, 0.28f, 4, 0.5f, 5, 0.4f, 6, 0.8f, -1 };
static const float s31[] = { 1, 9, 2, 77, 3, 0.3f, 4, 0.5f, 5, 0.4f, 6, 0.8f, -1 };
static const float s32[] = { 1, 2, 2, 86, 3, 0.62f, 4, 0.95f, 5, 0.3f, 6, 0.95f, -1 };
static const float s33[] = { 1, 2, 2, 86, 3, 0.2f, 4, 0.9f, 5, 0.3f, 6, 0.95f, -1 };
static const float s34[] = { 1, 5, 2, 75, 3, 0.5f, 4, 0.95f, 5, 0.6f, 6, 1, 37, 0.3f, -1 };
static const float s35[] = { 1, 5, 2, 66, 3, 0.44f, 4, 0.75f, 5, 0.5f, 6, 0.9f, -1 };
static const float s36[] = { 1, 2, 2, 65, 3, 0.48f, 4, 0.7f, 5, 0.35f, 6, 0.85f, -1 };
static const float s37[] = { 1, 5, 2, 69, 3, 0.22f, 4, 0.8f, 5, 0.7f, 6, 0.8f, 7, -0.15f, 18, 0.25f, 19, 5, 20, 0.55f, 23, 0.15f, -1 };
static const float s38[] = { 1, 2, 2, 81, 3, 0.34f, 4, 0.85f, 5, 0.6f, 6, 1, 18, 0.3f, 19, 5, 20, 0.7f, 23, 0.12f, 24, 2, 25, 0.8f, -1 };
static const float s39[] = { 1, 5, 2, 46, 3, 0.62f, 4, 0.7f, 5, 0.5f, 6, 0.6f, 8, -0.3f, 9, 0.8f, -1 };
static const float s40[] = { 1, 7, 2, 72, 3, 0.44f, 4, 0.4f, 5, 0.45f, 6, 0.45f, 8, 0.05f, -1 };
static const float s41[] = { 1, 5, 2, 43, 3, 0.78f, 4, 0.45f, 5, 0.25f, 6, 0.25f, 8, -0.12f, 9, 0.7f, 44, 0.35f, -1 };
static const float s42[] = { 1, 2, 2, 74, 3, 0.3f, 4, 0.7f, 6, 0.8f, 0, 0.4f, 18, 0.7f, 19, 0, 20, 0.6f, 23, 0.1f, 24, 6, 25, 0.62f, 26, 0.9f, -1 };
static const float s43[] = { 1, 2, 2, 88, 3, 0.16f, 4, 0.9f, 0, 0.3f, 18, 0.8f, 19, 2, 20, 0.75f, 23, 0.5f, 26, 0.8f, 7, 0.3f, -1 };
static const float s44[] = { 1, 3, 2, 83, 3, 0.6f, 4, 0.6f, 5, 0.4f, 6, 0.7f, -1 };
static const float s45[] = { 1, 3, 2, 71, 3, 0.34f, 4, 0.3f, 5, 0.4f, 6, 0.55f, -1 };
static const float s46[] = { 1, 4, 2, 57, 3, 0.5f, 4, 0.1f, 0, 0, 18, 1, 19, 4, 20, 0.35f, 22, 0.35f, 23, 0.5f, 26, 0.95f, -1 };
static const float s47[] = { 1, 3, 2, 77, 3, 0.2f, 4, 0.4f, 5, 0.5f, 6, 0.75f, 18, 0.2f, 19, 5, 20, 0.6f, 23, 0.1f, -1 };
static const float s48[] = { 1, 3, 2, 90, 3, 0.28f, 4, 0.9f, 0, 0.3f, 18, 0.9f, 19, 2, 20, 0.8f, 23, 0.55f, 26, 0.9f, 7, 0.25f, -1 };
static const float s49[] = { 1, 3, 2, 94, 3, 0.24f, 4, 0.7f, 5, 0.6f, 6, 0.9f, 18, 0.2f, 19, 2, 20, 0.8f, 23, 0.2f, 24, 3, 25, 0.7f, -1 };
static const float s50[] = { 1, 3, 2, 96, 3, 0.12f, 4, 0.8f, 6, 1, 18, 0.5f, 20, 0.85f, 23, 0.14f, -1 };
static const float s51[] = { 1, 5, 2, 62, 3, 0.2f, 4, 0.35f, 5, 0.5f, 6, 0.6f, 7, 0.1f, -1 };
static const float s52[] = { 0, 0.15f, 1, 6, 2, 84, 3, 0.2f, 10, 0.8f, 11, 0, 12, 74, 13, -14, 14, 0.38f, 15, 0.24f, 44, 0.3f, -1 };
static const float s53[] = { 1, 3, 2, 88, 3, 0.16f, 4, 0.6f, 6, 0.95f, 0, 0.5f, 18, 0.6f, 19, 0, 20, 0.8f, 23, 0.04f, 24, 5, 25, 0.85f, 26, 0.9f, -1 };
static const float s54[] = { 0, 0, 18, 0.8f, 19, 3, 20, 0.82f, 21, 0.6f, 22, 0.28f, 23, 0.24f, -1 };
static const float s55[] = { 0, 0, 18, 0.85f, 19, 3, 20, 0.74f, 21, 0.4f, 22, 0.2f, 23, 0.2f, -1 };
static const float s56[] = { 0, 0, 18, 0.8f, 19, 5, 20, 0.85f, 21, 0.7f, 22, 0.24f, 23, 0.24f, -1 };
static const float s57[] = { 0, 0, 1, 1, 2, 80, 3, 0.2f, 18, 0.8f, 19, 2, 20, 0.7f, 21, 0.9f, 22, 0.5f, 23, 0.82f, 26, 0.5f, 44, 0.3f, -1 };
static const float s58[] = { 1, 2, 2, 94, 3, 0.22f, 4, 0.95f, 0, 0.15f, 18, 0.8f, 19, 5, 20, 0.82f, 21, 0.6f, 23, 0.34f, 24, 2, 25, 0.45f, -1 };
static const float s59[] = { 1, 2, 2, 95, 3, 0.34f, 4, 1, 0, 0.1f, 18, 0.8f, 19, 3, 20, 0.85f, 23, 0.4f, 26, 0.75f, 7, 0.2f, -1 };
static const float s60[] = { 0, 0, 18, 0.7f, 19, 0, 20, 0.66f, 21, 0.35f, 22, 0.42f, 23, 0.3f, -1 };
static const float s61[] = { 0, 0, 1, 8, 2, 76, 3, 0.14f, 18, 0.9f, 19, 3, 20, 0.6f, 21, 0.6f, 22, 0.1f, 23, 0.16f, 26, 0.45f, -1 };
static const float s62[] = { 0, 0, 1, 5, 2, 82, 3, 0.16f, 4, 0.8f, 18, 0.9f, 19, 3, 20, 0.8f, 22, 0.16f, 23, 0.26f, 26, 0.5f, -1 };
static const float s63[] = { 0, 0, 18, 0.7f, 19, 3, 20, 0.9f, 21, 0.3f, 22, 0.5f, 23, 0.5f, -1 };
static const float s64[] = { 1, 2, 2, 92, 3, 0.18f, 4, 0.9f, 0, 0.2f, 18, 0.8f, 19, 2, 20, 0.85f, 23, 0.34f, 24, 3, 25, 0.6f, 26, 0.6f, -1 };
static const float s65[] = { 0, 0, 18, 0.7f, 19, 1, 20, 0.6f, 21, 0.9f, 22, 0.36f, 23, 0.36f, -1 };
static const float s66[] = { 0, 0, 18, 0.9f, 19, 0, 20, 0.52f, 21, 0.35f, 23, 0.2f, 24, 3, 25, 0.3f, -1 };
static const float s67[] = { 0, 0, 18, 0.9f, 19, 0, 20, 0.55f, 21, 0.5f, 23, 0.34f, 24, 6, 25, 0.36f, 44, 0.25f, -1 };
static const float s68[] = { 1, 4, 2, 72, 3, 0.1f, 0, 0.4f, 6, 0.8f, 18, 0.8f, 20, 0.58f, 21, 0.3f, 23, 0.12f, 24, 2, 25, 0.22f, 37, 0.3f, -1 };
static const float s69[] = { 1, 4, 2, 86, 3, 0.14f, 4, 0.4f, 6, 0.9f, 0, 0.7f, 18, 0.45f, 20, 0.7f, 21, 0.3f, 23, 0.1f, -1 };
static const float s70[] = { 1, 4, 2, 84, 3, 0.14f, 4, 0.4f, 6, 0.9f, 0, 0.5f, 18, 0.6f, 20, 0.7f, 21, 0.35f, 23, 0.14f, 24, 3, 25, 0.4f, 44, 0.35f, -1 };
static const float s71[] = { 1, 0, 2, 62, 3, 0.1f, 6, 0.8f, 0, 0.4f, 18, 0.9f, 20, 0.5f, 21, 0.6f, 23, 0.14f, 37, 0.4f, -1 };
static const float s72[] = { 1, 8, 2, 45, 3, 0.16f, 6, 0.4f, 18, 0.7f, 19, 1, 20, 0.45f, 21, 0.8f, 23, 0.2f, 37, 0.3f, -1 };
static const float s73[] = { 0, 0, 18, 1, 19, 0, 20, 0.72f, 21, 0.6f, 22, 0.34f, 23, 0.12f, 24, 2, 25, 0.9f, 37, 0.2f, -1 };
static const float s74[] = { 0, 0, 18, 0.9f, 19, 1, 20, 0.42f, 21, 0.7f, 23, 0.16f, 24, 3, 25, 0.72f, -1 };
static const float s75[] = { 0, 0, 18, 0.8f, 19, 6, 20, 0.6f, 21, 0.6f, 23, 0.24f, 24, 4, 25, 0.3f, -1 };
static const float s76[] = { 1, 8, 2, 38, 3, 0.3f, 4, 0.1f, 6, 0.2f, 18, 0.5f, 19, 1, 20, 0.35f, 23, 0.14f, 24, 2, 25, 0.3f, -1 };
static const float s77[] = { 1, 1, 2, 72, 3, 0.9f, 4, 0.55f, 5, 0.5f, 6, 0.3f, -1 };
static const float s78[] = { 1, 2, 2, 91, 3, 0.5f, 4, 0.6f, 5, 0.4f, 6, 0.75f, -1 };
static const float s79[] = { 1, 9, 2, 60, 3, 0.72f, 4, 0.5f, 5, 0.3f, 6, 0.6f, 44, 0.3f, -1 };
static const float s80[] = { 1, 9, 2, 79, 3, 0.5f, 4, 0.6f, 5, 0.35f, 6, 0.7f, -1 };
static const float s81[] = { 1, 6, 2, 62, 3, 0.72f, 4, 0.4f, 5, 0.3f, 6, 0.3f, -1 };
static const float s82[] = { 1, 6, 2, 77, 3, 0.55f, 4, 0.5f, 5, 0.35f, 6, 0.5f, -1 };
static const float s83[] = { 1, 1, 2, 69, 3, 0.52f, 4, 0.2f, 5, 0.45f, 6, 0.5f, 18, 0.1f, 19, 5, 20, 0.5f, 23, 0.1f, -1 };
static const float s84[] = { 1, 2, 2, 84, 3, 0.42f, 4, 0.35f, 5, 0.4f, 6, 0.6f, 44, 0.25f, -1 };
static const float s85[] = { 1, 2, 2, 86, 3, 0.6f, 4, 0.7f, 6, 0.6f, 0, 0.5f, 18, 0.5f, 20, 0.8f, 23, 0.05f, 24, 5, 25, 0.95f, 26, 0.95f, 46, 0.8f, 44, 0.35f, -1 };
static const float s86[] = { 1, 2, 2, 67, 3, 0.58f, 4, 0.45f, 5, 0.3f, 6, 0.55f, 7, -0.12f, -1 };
static const float s87[] = { 1, 7, 2, 67, 3, 0.5f, 4, 0.6f, 5, 0.2f, 6, 0.7f, -1 };
static const float s88[] = { 1, 7, 2, 48, 3, 0.5f, 4, 0.6f, 5, 0.25f, 6, 0.65f, 7, 0.35f, -1 };
static const float s89[] = { 1, 2, 2, 77, 3, 0.34f, 4, 0.4f, 5, 0.5f, 6, 0.8f, 7, -0.08f, -1 };
static const float s90[] = { 1, 1, 2, 93, 3, 0.1f, 4, 0.9f, 6, 1, 0, 0.7f, -1 };
static const float s91[] = { 0, 0, 18, 0.8f, 20, 0.8f, 21, 0.9f, 23, 0.01f, 37, 0.5f, -1 };
static const float s92[] = { 0, 0, 18, 0.7f, 20, 0.66f, 21, 0.4f, 23, 0.06f, -1 };
static const float s93[] = { 1, 5, 2, 77, 3, 0.1f, 4, 0.7f, 6, 1, 0, 0.6f, 18, 0.5f, 19, 5, 20, 0.6f, 23, 0.08f, 24, 2, 25, 0.55f, -1 };
static const float s94[] = { 1, 8, 2, 72, 3, 0.08f, 0, 0.4f, 18, 0.8f, 19, 5, 20, 0.7f, 21, 0.5f, 23, 0.08f, 24, 2, 25, 0.8f, -1 };
static const float s95[] = { 1, 1, 2, 79, 3, 0.12f, 4, 0.7f, 0, 0.2f, 18, 0.9f, 20, 0.7f, 23, 0.05f, 24, 8, 25, 0.5f, 26, 0.7f, -1 };
static const float s96[] = { 0, 0, 18, 0.9f, 19, 2, 20, 0.6f, 21, 0.9f, 23, 0.45f, -1 };
static const float s97[] = { 1, 2, 2, 90, 3, 0.08f, 4, 0.6f, 6, 1, 0, 0.5f, 18, 0.4f, 19, 6, 20, 0.8f, 23, 0.03f, -1 };
static const float s98[] = { 1, 4, 2, 75, 3, 0.16f, 4, 0.2f, 5, 0.3f, 6, 0.7f, 8, -0.3f, 9, 0.2f, -1 };
static const float s99[] = { 1, 4, 2, 67, 3, 0.2f, 4, 0.1f, 6, 0.6f, 8, -0.6f, 9, 0.15f, 18, 0.2f, 19, 4, 20, 0.5f, 23, 0.14f, -1 };
static const float s100[] = { 0, 0, 18, 1, 19, 2, 20, 0.85f, 21, 0.3f, 23, 0.6f, 37, 0.2f, -1 };
static const float s101[] = { 0, 0, 10, 0.9f, 11, 0, 12, 48, 13, 52, 14, 0.28f, 15, 0.24f, -1 };
static const float s102[] = { 0, 0, 10, 0.9f, 11, 2, 12, 42, 13, 50, 14, 0.55f, 15, 0.45f, 33, 0.75f, -1 };
static const float s103[] = { 0, 0, 10, 0.8f, 11, 3, 12, 84, 13, 0, 15, 0.12f, -1 };
static const float s104[] = { 0, 0, 10, 0.9f, 11, 0, 12, 72, 13, -20, 14, 0.4f, 15, 0.26f, -1 };
static const float s105[] = { 0, 0, 10, 1, 11, 1, 12, 48, 13, 16, 14, 0.4f, 15, 0.46f, 18, 0.15f, 20, 0.5f, 23, 0.1f, -1 };
static const float s106[] = { 0, 0, 10, 0.95f, 11, 0, 12, 60, 13, 3, 14, 0.2f, 15, 0.34f, -1 };
static const float s107[] = { 0, 0, 10, 0.7f, 11, 0, 12, 81, 13, 0, 15, 0.62f, 43, 0.4f, 44, 0.5f, -1 };
static const float s108[] = { 0, 0, 10, 0.8f, 11, 0, 12, 66, 13, 8, 14, 0.2f, 15, 0.24f, 16, 0.7f, -1 };
static const float s109[] = { 0, 0, 10, 0.4f, 11, 4, 12, 78, 15, 0.1f, 16, 0.8f, 18, 0.7f, 19, 6, 20, 0.5f, 23, 0.14f, 24, 4, 25, 0.4f, -1 };
static const float s110[] = { 0, 0, 10, 0.9f, 11, 5, 12, 72, 13, 12, 14, 0.12f, 15, 0.5f, -1 };
static const float s111[] = { 1, 8, 2, 50, 3, 0.3f, 0, 0, 10, 0.9f, 11, 5, 12, 52, 13, -3, 14, 0.4f, 15, 0.4f, 17, 0.5f, -1 };
static const float s112[] = { 0, 0, 10, 0.7f, 11, 4, 12, 74, 13, 0, 15, 0.5f, 16, 0.2f, 33, 0.8f, -1 };
static const float s113[] = { 0, 0, 10, 0.8f, 11, 3, 12, 54, 13, 40, 14, 0.2f, 15, 0.2f, 43, 0.55f, -1 };
static const float s114[] = { 1, 8, 2, 40, 3, 0.62f, 4, 0.55f, 5, 0.4f, 6, 0.5f, 7, 0.1f, 44, 0.4f, -1 };
static const float s115[] = { 1, 5, 2, 36, 3, 0.5f, 4, 0.3f, 6, 0.35f, 10, 0.25f, 11, 1, 12, 35, 13, 0, 15, 0.6f, -1 };
static const float s116[] = { 1, 7, 2, 55, 3, 0.62f, 4, 0.7f, 5, 0.3f, 6, 0.7f, 7, 0.7f, 8, -0.25f, 9, 0.6f, -1 };
static const float s117[] = { 1, 7, 2, 43, 3, 0.42f, 4, 0.6f, 5, 0.1f, 6, 0.6f, 8, -0.7f, 9, 0.5f, 7, -0.2f, -1 };
static const float s118[] = { 1, 6, 2, 38, 3, 0.85f, 4, 0.25f, 6, 0.2f, 8, 0.15f, 9, 0.9f, 44, 0.6f, -1 };
static const float s119[] = { 1, 4, 2, 52, 3, 0.5f, 4, 0.75f, 5, 0.7f, 6, 0.8f, 18, 0.15f, 19, 5, 20, 0.5f, 23, 0.2f, 26, 0.6f, -1 };
static const float s120[] = { 0, 0, 18, 0.9f, 19, 1, 20, 0.5f, 21, 0.8f, 22, 0.3f, 23, 0.2f, 24, 2, 25, 0.95f, -1 };
static const float s121[] = { 1, 2, 2, 93, 3, 0.24f, 4, 0.8f, 6, 0.9f, 0, 0.4f, 18, 0.7f, 20, 0.85f, 23, 0.04f, 24, 8, 25, 0.68f, 26, 0.95f, -1 };
static const float s122[] = { 0, 0, 18, 0.8f, 19, 4, 20, 0.55f, 21, 0.5f, 22, 0.4f, 23, 0.4f, -1 };
static const float s123[] = { 1, 4, 2, 45, 3, 0.5f, 4, 0.2f, 0, 0, 18, 1, 19, 2, 20, 0.35f, 23, 0.55f, 26, 0.95f, 8, 0.3f, 9, 0.7f, -1 };
static const float s124[] = { 1, 0, 2, 49, 3, 0.3f, 4, 0.5f, 5, 0.5f, 6, 0.7f, 7, -0.25f, 18, 0.2f, 20, 0.5f, 23, 0.1f, -1 };
static const float s125[] = { 1, 1, 2, 86, 3, 0.14f, 4, 0.5f, 6, 0.9f, 0, 0.7f, 18, 0.4f, 20, 0.75f, 23, 0.03f, 24, 3, 25, 0.55f, 26, 0.6f, -1 };
static const float s126[] = { 1, 0, 2, 54, 3, 0.1f, 4, 0.2f, 6, 0.2f, 0, 0.5f, 18, 0.15f, 19, 1, 20, 0.4f, 23, 0.06f, 38, 0.5f, -1 };
static const float s127[] = { 1, 0, 2, 46, 3, 0.68f, 4, 0.24f, 5, 0.32f, 6, 0.34f, 8, 0.1f, 9, 0.2f, 18, 0.06f, 20, 0.35f, 23, 0.1f, 47, 0.5f, 46, 0.25f, -1 };
static const float s128[] = { 1, 0, 2, 52, 3, 0.64f, 4, 0.3f, 5, 0.34f, 6, 0.4f, 8, 0.08f, 9, 0.18f, 18, 0.06f, 20, 0.42f, 23, 0.09f, 47, 0.5f, 46, 0.25f, -1 };
static const float s129[] = { 1, 0, 2, 58, 3, 0.6f, 4, 0.36f, 5, 0.38f, 6, 0.48f, 8, 0.07f, 9, 0.16f, 18, 0.07f, 20, 0.5f, 23, 0.08f, 47, 0.45f, 46, 0.25f, -1 };
static const float s130[] = { 1, 0, 2, 71, 3, 0.46f, 4, 0.45f, 5, 0.5f, 6, 0.6f, 18, 0.08f, 20, 0.6f, 23, 0.06f, 47, 0.4f, 46, 0.25f, -1 };
static const float s131[] = { 1, 0, 2, 64, 3, 0.52f, 4, 0.4f, 5, 0.42f, 6, 0.52f, 18, 0.07f, 20, 0.5f, 23, 0.07f, 47, 0.45f, 46, 0.25f, -1 };
static const float s132[] = { 1, 0, 2, 54, 3, 0.56f, 4, 0.42f, 5, 0.55f, 6, 0.5f, 8, 0.1f, 9, 0.15f, 18, 0.08f, 20, 0.5f, 23, 0.08f, 47, 0.55f, 46, 0.25f, -1 };
static const float s133[] = { 1, 0, 2, 36, 3, 0.7f, 4, 0.16f, 5, 0.1f, 6, 0.3f, 8, 0.16f, 9, 0.25f, 10, 0.22f, 12, 36, 13, 5, 15, 0.42f, 47, 0.6f, 46, 0.15f, -1 };
static const float s134[] = { 1, 0, 2, 48, 3, 0.58f, 4, 0.2f, 5, 0.12f, 6, 0.34f, 8, 0.14f, 9, 0.2f, 47, 0.6f, 46, 0.2f, -1 };
static const float s135[] = { 1, 0, 2, 74, 3, 0.36f, 4, 0.8f, 5, 0.92f, 6, 0.85f, 18, 0.12f, 20, 0.75f, 23, 0.05f, 47, 0.35f, 46, 0.25f, -1 };
static const float s136[] = { 1, 0, 2, 44, 3, 0.52f, 4, 0.2f, 5, 0.35f, 6, 0.42f, 8, 0.1f, 18, 0.1f, 19, 1, 20, 0.4f, 23, 0.12f, 47, 0.65f, 46, 0.3f, -1 };
static const float s137[] = { 1, 8, 2, 43, 3, 0.44f, 4, 0.14f, 5, 0.25f, 6, 0.3f, 10, 0.18f, 12, 43, 13, 5, 15, 0.28f, 47, 0.75f, 46, 0.2f, -1 };
static const float s138[] = { 1, 8, 2, 62, 3, 0.18f, 4, 0.6f, 5, 0.85f, 6, 0.75f, 18, 0.38f, 19, 0, 20, 0.6f, 23, 0.14f, 47, 0.5f, 46, 0.25f, -1 };
static const float s139[] = { 1, 4, 2, 45, 3, 0.54f, 4, 0.08f, 5, 0.3f, 6, 0.25f, 8, -0.35f, 9, 0.32f, 47, 0.35f, 46, 0.25f, -1 };
static const float s140[] = { 1, 0, 2, 50, 3, 0.06f, 4, 0.2f, 0, 0.35f, 18, 0.8f, 19, 1, 20, 0.52f, 21, 0.8f, 23, 0.12f, 47, 0.6f, 46, 0.35f, -1 };
static const float s141[] = { 1, 0, 2, 33, 3, 0.74f, 4, 0.1f, 5, 0.08f, 6, 0.2f, 8, 0.1f, 10, 0.3f, 12, 33, 13, 3, 15, 0.5f, 47, 0.5f, 46, 0.12f, -1 };
static const float s142[] = { 1, 0, 2, 67, 3, 0.44f, 4, 0.75f, 5, 0.7f, 6, 0.8f, 7, 0.1f, 18, 0.1f, 19, 5, 20, 0.6f, 23, 0.1f, 47, 0.45f, 46, 0.25f, -1 };
static const float s143[] = { 1, 0, 2, 80, 3, 0.24f, 4, 0.75f, 5, 0.7f, 6, 0.95f, 37, 0.3f, 18, 0.12f, 20, 0.75f, 23, 0.04f, 47, 0.35f, 46, 0.25f, -1 };
static const float s144[] = { 1, 0, 2, 56, 3, 0.4f, 4, 0.35f, 5, 0.4f, 6, 0.5f, 18, 0.55f, 19, 5, 20, 0.84f, 21, 0.6f, 23, 0.2f, 47, 0.5f, 46, 0.3f, -1 };
static const float s145[] = { 1, 5, 2, 83, 3, 0.12f, 4, 0.75f, 5, 0.6f, 6, 0.95f, 18, 0.12f, 19, 5, 20, 0.7f, 23, 0.05f, 47, 0.2f, 46, 0.2f, -1 };
static const float s146[] = { 1, 0, 2, 65, 3, 0.62f, 4, 0.8f, 5, 0.5f, 6, 0.88f, 7, 0.1f, 18, 0.12f, 19, 5, 20, 0.6f, 23, 0.14f, 47, 0.5f, 46, 0.15f, -1 };
static const float s147[] = { 0, 0.5f, 1, 4, 2, 69, 3, 0.2f, 4, 0.2f, 10, 0.7f, 11, 1, 12, 69, 13, -10, 14, 0.3f, 15, 0.3f, 18, 0.12f, 19, 4, 20, 0.5f, 23, 0.2f, 46, 0.35f, -1 };
static const float s148[] = { 0, 0, 18, 0.85f, 19, 3, 20, 0.8f, 21, 0.62f, 22, 0.26f, 23, 0.2f, 46, 0.35f, 47, 0.06f, -1 };
static const float s149[] = { 0, 0.12f, 1, 4, 2, 82, 3, 0.1f, 4, 0.4f, 18, 0.85f, 19, 3, 20, 0.74f, 21, 0.5f, 22, 0.16f, 23, 0.16f, 26, 0.3f, 46, 0.35f, -1 };
static const float s150[] = { 1, 0, 2, 55, 0, 0.3f, 3, 0.16f, 4, 0.3f, 6, 0.5f, 18, 0.85f, 19, 3, 20, 0.78f, 21, 0.7f, 22, 0.08f, 23, 0.26f, 47, 0.4f, 46, 0.35f, -1 };
static const float s151[] = { 0, 0.08f, 1, 2, 2, 95, 3, 0.2f, 4, 0.95f, 18, 0.85f, 19, 5, 20, 0.86f, 21, 0.55f, 22, 0.14f, 23, 0.22f, 46, 0.35f, -1 };
static const float s152[] = { 0, 0.2f, 1, 2, 2, 94, 3, 0.24f, 4, 0.95f, 18, 0.9f, 19, 5, 20, 0.82f, 21, 0.7f, 23, 0.34f, 24, 2, 25, 0.3f, 47, 0.35f, 46, 0.25f, -1 };
static const float s153[] = { 0, 0.1f, 1, 1, 2, 80, 3, 0.1f, 18, 0.9f, 19, 0, 20, 0.7f, 21, 0.4f, 23, 0.05f, 24, 4, 25, 0.34f, 26, 0.5f, 46, 0.25f, -1 };
static const float s154[] = { 0, 0.08f, 1, 1, 2, 78, 3, 0.1f, 18, 0.9f, 19, 0, 20, 0.68f, 21, 0.4f, 23, 0.06f, 24, 8, 25, 0.46f, 26, 0.5f, 46, 0.25f, -1 };
static const float s155[] = { 1, 1, 2, 86, 3, 0.14f, 4, 0.6f, 5, 0.5f, 6, 0.9f, 47, 0.12f, 46, 0.2f, -1 };
static const float s156[] = { 1, 1, 2, 69, 3, 0.16f, 4, 0.55f, 5, 0.7f, 6, 0.9f, 18, 0.14f, 20, 0.6f, 23, 0.06f, 47, 0.45f, 46, 0.2f, -1 };
static const float s157[] = { 1, 4, 2, 80, 3, 0.16f, 4, 0.42f, 5, 0.45f, 6, 0.78f, 47, 0.16f, 46, 0.2f, -1 };
static const float s158[] = { 1, 2, 2, 90, 3, 0.1f, 4, 0.7f, 5, 0.5f, 6, 0.9f, 0, 0.7f, 18, 0.3f, 20, 0.8f, 23, 0.04f, 24, 2, 25, 0.24f, 47, 0.25f, 46, 0.35f, -1 };
static const float s159[] = { 1, 1, 2, 89, 3, 0.12f, 4, 0.65f, 5, 0.6f, 6, 0.95f, 18, 0.12f, 20, 0.75f, 23, 0.03f, 24, 2, 25, 0.14f, 46, 0.3f, -1 };
static const float s160[] = { 0, 0, 1, 2, 18, 0.9f, 19, 5, 20, 0.84f, 21, 0.7f, 23, 0.1f, 33, 0.95f, 46, 0.2f, 47, 0.05f, -1 };
static const float s161[] = { 0, 0.08f, 1, 2, 2, 92, 3, 0.12f, 4, 0.9f, 6, 0.9f, 18, 0.9f, 19, 5, 20, 0.9f, 21, 0.6f, 23, 0.1f, 46, 0.25f, -1 };
static const float s162[] = { 1, 9, 2, 83, 3, 0.5f, 4, 0.85f, 5, 0.4f, 6, 0.85f, 18, 0.2f, 19, 5, 20, 0.85f, 23, 0.5f, 46, 0.15f, -1 };
static const float s163[] = { 1, 5, 2, 86, 3, 0.56f, 4, 0.95f, 5, 0.7f, 6, 0.95f, 0, 0.35f, 18, 0.5f, 19, 5, 20, 0.88f, 21, 0.8f, 23, 0.52f, 46, 0.2f, -1 };
static const float s164[] = { 0, 0, 18, 0.9f, 19, 0, 20, 0.62f, 21, 0.7f, 23, 0.14f, 24, 2, 25, 0.1f, 47, 0.3f, 46, 0.3f, -1 };
static const float s165[] = { 0, 0, 18, 0.8f, 19, 0, 20, 0.6f, 21, 0.5f, 22, 0.6f, 23, 0.42f, 46, 0.3f, -1 };
static const float s166[] = { 1, 0, 2, 56, 0, 0.5f, 3, 0.16f, 4, 0.4f, 6, 0.5f, 18, 0.75f, 19, 0, 20, 0.66f, 21, 0.8f, 23, 0.12f, 47, 0.4f, 46, 0.3f, -1 };
static const float s167[] = { 1, 0, 2, 57, 0, 0.8f, 3, 0.3f, 4, 0.8f, 5, 0.8f, 6, 0.95f, 37, 0.3f, 18, 0.85f, 19, 0, 20, 0.66f, 21, 0.9f, 23, 0.24f, 47, 0.55f, 46, 0.15f, -1 };
static const float s168[] = { 0, 0, 18, 0.9f, 19, 0, 20, 0.54f, 21, 0.42f, 23, 0.26f, 24, 4, 25, 0.26f, 47, 0.3f, 44, 0.3f, 46, 0.35f, -1 };
static const float s169[] = { 1, 5, 2, 71, 3, 0.3f, 4, 0.55f, 5, 0.3f, 6, 0.72f, 7, -0.08f, 47, 0.14f, 46, 0.15f, -1 };
static const float s170[] = { 1, 9, 2, 76, 3, 0.34f, 4, 0.5f, 5, 0.4f, 6, 0.7f, 47, 0.08f, 46, 0.15f, -1 };
static const float s171[] = { 1, 2, 2, 95, 3, 0.56f, 4, 0.9f, 5, 0.3f, 6, 0.8f, 0, 0.7f, 46, 0.15f, -1 };
static const float s172[] = { 0, 0.05f, 1, 1, 2, 84, 3, 0.12f, 18, 0.95f, 19, 2, 20, 0.72f, 21, 0.35f, 23, 0.56f, 26, 0.5f, 47, 0.2f, -1 };
static const Sound kSound[] = {
    { "Low conga", "Open palm, deep and round", 0, 1.494f, s0 },
    { "High conga", "The smaller drum, open", 0, 1.632f, s1 },
    { "Conga slap", "Flat hand, all crack", 0, 0.453f, s2 },
    { "Muted conga", "Held down with the other hand", 0, 1.889f, s3 },
    { "Bongo high", "Tight little skin", 0, 1.539f, s4 },
    { "Bongo low", "Its bigger twin", 0, 1.504f, s5 },
    { "Djembe bass", "The whole drum moving", 0, 1.043f, s6 },
    { "Djembe tone", "Edge of the skin, singing", 0, 1.127f, s7 },
    { "Talking drum", "Squeezed while it rings", 0, 1.196f, s8 },
    { "Frame drum", "Wide, thin and soft", 0, 1.375f, s9 },
    { "Tabla na", "A ring with a click on it", 0, 1.301f, s10 },
    { "Tabla ge", "The low one, bending up", 0, 1.112f, s11 },
    { "Timbale", "Metal shell, tight head", 0, 1.048f, s12 },
    { "Paper drum", "Not built to last", 0, 1.555f, s13 },
    { "Hand on a table", "Knuckles, then palm", 0, 2.081f, s14 },
    { "Claves", "Two hard sticks", 1, 2.128f, s15 },
    { "Woodblock", "Hollow and dry", 1, 2.487f, s16 },
    { "Low woodblock", "The one at the end of the row", 1, 2.330f, s17 },
    { "Temple block", "Carved round, with a mouth", 1, 2.070f, s18 },
    { "Log drum", "A tongue cut in a tree", 1, 1.730f, s19 },
    { "Marimba note", "Soft mallet on rosewood", 1, 1.037f, s20 },
    { "Dry twig", "Snaps underfoot", 1, 1.758f, s21 },
    { "Rim on wood", "Stick laid across the shell", 1, 1.320f, s22 },
    { "Knock at the door", "Somebody is out there", 1, 2.057f, s23 },
    { "Cajon bass", "Sitting on the box", 1, 1.445f, s24 },
    { "Cajon slap", "Top corner, wires buzzing", 1, 1.301f, s25 },
    { "Creaking board", "Third stair from the top", 1, 1.356f, s26 },
    { "Bamboo", "Hollow stems knocking", 1, 2.388f, s27 },
    { "Pencil", "Tapped on the desk", 1, 2.218f, s28 },
    { "Cowbell", "The classic clonk", 2, 1.464f, s29 },
    { "Agogo high", "Cone of thin steel", 2, 1.251f, s30 },
    { "Agogo low", "Its partner", 2, 1.097f, s31 },
    { "Triangle", "Left to ring", 2, 0.564f, s32 },
    { "Triangle shut", "Held in the hand", 2, 1.334f, s33 },
    { "Anvil", "Hammer coming down", 2, 0.719f, s34 },
    { "Brake drum", "From under a truck", 2, 0.992f, s35 },
    { "Pipe", "Scaffolding, dropped", 2, 0.573f, s36 },
    { "Tin can", "Empty, kicked once", 2, 1.269f, s37 },
    { "Spanner", "On a concrete floor", 2, 0.780f, s38 },
    { "Sheet metal", "Bends as it rings", 2, 0.989f, s39 },
    { "Steel pan", "A dent that sings", 2, 0.943f, s40 },
    { "Gong", "Small, and a long way off", 2, 1.069f, s41 },
    { "Railings", "A stick run along them", 2, 0.767f, s42 },
    { "Chain", "Dropped in a pile", 2, 0.467f, s43 },
    { "Wine glass", "Flicked at the rim", 3, 0.602f, s44 },
    { "Bottle", "Tapped, half full", 3, 0.915f, s45 },
    { "Bottle blown", "Across the top", 3, 0.161f, s46 },
    { "Jam jar", "With the lid on", 3, 1.330f, s47 },
    { "Shards", "Swept across tiles", 3, 0.626f, s48 },
    { "Ice", "In a cold glass", 3, 1.207f, s49 },
    { "Light bulb", "Thin, and gone", 3, 1.566f, s50 },
    { "Window tap", "One knuckle", 3, 1.767f, s51 },
    { "Water drop", "Into a full bucket", 3, 1.087f, s52 },
    { "Marble", "Dropped and bouncing", 3, 0.836f, s53 },
    { "Egg shaker", "Small and even", 4, 0.267f, s54 },
    { "Maraca", "Seeds in a gourd", 4, 0.417f, s55 },
    { "Cabasa", "Beads round a drum", 4, 0.898f, s56 },
    { "Rainstick", "Turned over slowly", 4, 0.726f, s57 },
    { "Tambourine", "Jingles and a tap", 4, 0.799f, s58 },
    { "Jingle", "One shake of small bells", 4, 0.078f, s59 },
    { "Sandpaper", "One stroke", 4, 2.434f, s60 },
    { "Matchbox", "Shaken by the ear", 4, 0.273f, s61 },
    { "Rice in a tin", "Dinner, possibly", 4, 0.336f, s62 },
    { "Snake", "Keep your distance", 4, 0.196f, s63 },
    { "Keys", "In a coat pocket", 4, 1.616f, s64 },
    { "Broom", "Across a wooden stage", 4, 1.448f, s65 },
    { "Dry clap", "One person, close", 5, 5.020f, s66 },
    { "Crowd clap", "Not quite together", 5, 1.855f, s67 },
    { "Flamenco", "Cupped hands, hard", 5, 2.972f, s68 },
    { "Finger snap", "Thumb and middle finger", 5, 2.890f, s69 },
    { "Wide snap", "A room full of cool people", 5, 3.713f, s70 },
    { "Slap", "Skin on skin", 5, 1.071f, s71 },
    { "Book shut", "End of the conversation", 5, 1.097f, s72 },
    { "Whip", "Air, then crack", 5, 1.347f, s73 },
    { "Cloth flap", "A sheet in the wind", 5, 1.615f, s74 },
    { "Digital clap", "Made of numbers", 5, 1.099f, s75 },
    { "Stamp", "Boots on a floor", 5, 2.732f, s76 },
    { "Vibraphone bar", "Soft, and it lasts", 6, 0.623f, s77 },
    { "Glockenspiel", "Bright little bar", 6, 0.636f, s78 },
    { "Church bell", "Across the valley", 6, 0.546f, s79 },
    { "Hand bell", "Dinner is ready", 6, 0.724f, s80 },
    { "Singing bowl", "Struck, not stroked", 6, 0.353f, s81 },
    { "Small bowl", "Cupped in one hand", 6, 0.418f, s82 },
    { "Kalimba", "Thumb on a steel tongue", 6, 1.242f, s83 },
    { "Music box", "Wound up last winter", 6, 0.600f, s84 },
    { "Wind chime", "Nobody touched it", 6, 1.148f, s85 },
    { "Gamelan", "Tuned to itself", 6, 0.466f, s86 },
    { "Dulcimer", "Hammer on wires", 6, 0.972f, s87 },
    { "Prepared piano", "A bolt between the strings", 6, 1.155f, s88 },
    { "Toy piano", "Steel rods, small hands", 6, 0.789f, s89 },
    { "Clock", "Second hand", 7, 3.108f, s90 },
    { "Click", "Almost nothing", 7, 0.977f, s91 },
    { "Soft tick", "For under everything", 7, 5.206f, s92 },
    { "Typewriter", "A letter that matters", 7, 1.809f, s93 },
    { "Camera", "Shutter, old one", 7, 1.306f, s94 },
    { "Ratchet", "Turned by hand", 7, 2.075f, s95 },
    { "Needle", "Dust in the groove", 7, 0.431f, s96 },
    { "Relay", "Inside the machine", 7, 2.165f, s97 },
    { "Tongue", "Against the roof of the mouth", 7, 2.369f, s98 },
    { "Cork", "Out of the bottle", 7, 2.610f, s99 },
    { "Geiger", "Best leave now", 7, 0.955f, s100 },
    { "Zap", "Top to bottom", 8, 0.958f, s101 },
    { "Long zap", "Takes its time", 8, 0.922f, s102 },
    { "Blip", "A dot", 8, 1.850f, s103 },
    { "Bubble", "On its way up", 8, 1.080f, s104 },
    { "Electric tom", "Chest first", 8, 0.624f, s105 },
    { "Analog conga", "A circuit pretending", 8, 0.701f, s106 },
    { "Sonar", "Something out there", 8, 0.408f, s107 },
    { "Robot tap", "Ripples when it lands", 8, 1.006f, s108 },
    { "Glitch", "A file that never opened", 8, 1.002f, s109 },
    { "Laser harp", "Plucked light", 8, 0.858f, s110 },
    { "Rubber band", "Stretched over a drawer", 8, 0.370f, s111 },
    { "Old phone", "Nobody answers", 8, 0.810f, s112 },
    { "Laser bounce", "Off three walls", 8, 1.416f, s113 },
    { "Oil drum", "Empty warehouse", 9, 1.396f, s114 },
    { "Fridge", "Kicked, still humming", 9, 1.298f, s115 },
    { "Spring", "Bounced in a tank", 9, 0.708f, s116 },
    { "Ruler", "Twanged off a desk", 9, 1.150f, s117 },
    { "Hollow moon", "Struck from orbit", 9, 1.346f, s118 },
    { "Radiator", "Third floor, January", 9, 1.470f, s119 },
    { "Umbrella", "Opened indoors", 9, 1.680f, s120 },
    { "Coin", "Spinning to a stop", 9, 0.646f, s121 },
    { "Breath", "Close to the mic", 9, 1.281f, s122 },
    { "Drain", "Something going down it", 9, 0.857f, s123 },
    { "Plastic bucket", "Busker, tube station", 9, 0.907f, s124 },
    { "Bones", "Two of them", 9, 2.806f, s125 },
    { "Ghost note", "You only notice it gone", 9, 5.960f, s126 },
    { "Tumba", "The biggest conga, palm in the middle", 10, 1.120f, s127 },
    { "Conga", "The one the tune is played on", 10, 1.109f, s128 },
    { "Quinto", "The small one that answers", 10, 1.066f, s129 },
    { "Macho", "The high bongo, fingertips", 10, 1.332f, s130 },
    { "Hembra", "The low bongo", 10, 1.173f, s131 },
    { "Djembe", "Bass, tone and slap in one skin", 10, 1.059f, s132 },
    { "Dunun", "A barrel hit with a stick", 10, 0.736f, s133 },
    { "Darbuka dum", "Middle of the goblet", 10, 1.116f, s134 },
    { "Darbuka tek", "Rim of the goblet, a crack", 10, 1.135f, s135 },
    { "Bodhran", "Tipper and a hand behind it", 10, 0.912f, s136 },
    { "Cajon", "Low, with the whole box", 10, 1.039f, s137 },
    { "Cajon corner", "Fingers on the top edge", 10, 1.584f, s138 },
    { "Udu", "A clay pot with a hole in it", 10, 1.605f, s139 },
    { "Lap slap", "Hands on jeans", 10, 1.713f, s140 },
    { "Surdo", "The heartbeat at the back of the parade", 10, 0.760f, s141 },
    { "Repinique", "Tin shell, stick and a hand", 10, 1.017f, s142 },
    { "Tamborim", "A tiny drum with a big mouth", 10, 0.695f, s143 },
    { "Pandeiro", "Skin and jingles, thumb and heel", 10, 0.681f, s144 },
    { "Timbale shell", "Stick on the side of it", 10, 1.647f, s145 },
    { "Timbale head", "Stick in the middle of it", 10, 0.830f, s146 },
    { "Cuica", "A drum that laughs", 10, 1.244f, s147 },
    { "Shaker", "Forward and back, like a person", 11, 0.273f, s148 },
    { "Caxixi", "Basket, seeds, a gourd floor", 11, 0.440f, s149 },
    { "Shekere", "Beads slapping a gourd", 11, 0.207f, s150 },
    { "Tambourine shake", "Arm moving, never stopping", 11, 1.108f, s151 },
    { "Tambourine hit", "Off the heel of the hand", 11, 0.650f, s152 },
    { "Guiro short", "One quick scrape", 11, 4.716f, s153 },
    { "Guiro long", "The whole length of it", 11, 3.201f, s154 },
    { "Stick click", "Count them in", 11, 2.645f, s155 },
    { "Cross-stick", "Butt of the stick on the rim", 11, 1.836f, s156 },
    { "Woodblock, real", "Dry as a biscuit", 11, 2.256f, s157 },
    { "Spoons", "Two of them, on a knee", 11, 1.754f, s158 },
    { "Castanets", "Two shells, one click", 11, 2.976f, s159 },
    { "Hat with a foot", "Just the pedal closing", 11, 1.380f, s160 },
    { "Hat with a stick", "Tight and papery", 11, 1.562f, s161 },
    { "Ride cup", "The bell of the cymbal", 11, 0.651f, s162 },
    { "Ride tip", "Tick, and a wash behind it", 11, 0.684f, s163 },
    { "Brush tap", "Wires on a snare", 11, 1.989f, s164 },
    { "Brush sweep", "Round and round the head", 11, 1.162f, s165 },
    { "Snare ghost", "The left hand, barely", 11, 1.182f, s166 },
    { "Snare rim", "Everything at once", 11, 0.360f, s167 },
    { "Room clap", "Four people round one mic", 11, 2.670f, s168 },
    { "Cowbell, open", "Stick on the mouth", 11, 1.576f, s169 },
    { "Gankogui", "Two bells joined at the handle", 11, 1.001f, s170 },
    { "Finger cymbals", "Brass, edge to edge", 11, 0.816f, s171 },
    { "Vibraslap", "A jaw full of teeth", 11, 1.996f, s172 },
}; constexpr int NumSounds = 173;
static const float g0[] = { 8, 0.28f, 10, 0.55f, 9, 0.5f, 11, 0.45f, -1 };
static const float m0[] = { 7, 0.25f, -1 };
static const float k0_0[] = { 39, -0.2f, 38, 0.85f, -1 };
static const float k0_1[] = { 39, 0.12f, 38, 0.8f, -1 };
static const float k0_2[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k0_3[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k0_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k0_5[] = { 39, 0, 38, 0.6f, -1 };
static const float k0_6[] = { 39, 0.45f, 38, 0.25f, -1 };
static const float k0_7[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float g1[] = { 8, 0.25f, 10, 0.5f, 9, 0.5f, 11, 0.45f, -1 };
static const float m1[] = { 7, 0.2f, -1 };
static const float k1_0[] = { 39, 0.3f, 38, 0.7f, -1 };
static const float k1_1[] = { 39, 0.1f, 38, 0.75f, -1 };
static const float k1_2[] = { 39, -0.2f, 38, 0.85f, -1 };
static const float k1_3[] = { 39, -0.4f, 38, 0.55f, -1 };
static const float k1_4[] = { 39, 0, 38, 0.6f, -1 };
static const float k1_5[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k1_6[] = { 39, -0.55f, 38, 0.45f, -1 };
static const float k1_7[] = { 39, 0.55f, 38, 0.35f, -1 };
static const float g2[] = { 8, 0.32f, 10, 0.6f, 9, 0.45f, 11, 0.55f, -1 };
static const float m2[] = { 7, 0.3f, -1 };
static const float k2_0[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k2_1[] = { 39, 0, 38, 0.75f, -1 };
static const float k2_2[] = { 39, 0.05f, 38, 0.65f, -1 };
static const float k2_3[] = { 39, -0.1f, 38, 0.9f, -1 };
static const float k2_4[] = { 39, 0.25f, 38, 0.65f, -1 };
static const float k2_5[] = { 39, -0.4f, 38, 0.45f, -1 };
static const float k2_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k2_7[] = { 39, 0.45f, 38, 0.5f, -1 };
static const float g3[] = { 8, 0.35f, 10, 0.6f, 9, 0.4f, 11, 0.5f, -1 };
static const float m3[] = { 7, 0.2f, -1 };
static const float k3_0[] = { 39, 0, 38, 0.9f, -1 };
static const float k3_1[] = { 39, 0.2f, 38, 0.7f, -1 };
static const float k3_2[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k3_3[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k3_4[] = { 39, 0.45f, 38, 0.5f, -1 };
static const float k3_5[] = { 39, 0.5f, 38, 0.28f, -1 };
static const float k3_6[] = { 39, 0, 38, 0.55f, -1 };
static const float k3_7[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float g4[] = { 8, 0.4f, 10, 0.65f, 9, 0.5f, 11, 0.5f, -1 };
static const float m4[] = { 7, 0.2f, -1 };
static const float k4_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k4_1[] = { 39, 0.25f, 38, 0.55f, -1 };
static const float k4_2[] = { 39, -0.35f, 38, 0.42f, -1 };
static const float k4_3[] = { 39, 0.45f, 38, 0.5f, -1 };
static const float k4_4[] = { 39, 0, 38, 0.6f, -1 };
static const float k4_5[] = { 39, 0.1f, 38, 0.45f, -1 };
static const float k4_6[] = { 39, -0.5f, 38, 0.28f, -1 };
static const float k4_7[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float g5[] = { 8, 0.35f, 10, 0.55f, 9, 0.5f, 11, 0.45f, -1 };
static const float m5[] = { 7, 0.25f, -1 };
static const float k5_0[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k5_1[] = { 39, -0.35f, 38, 0.35f, -1 };
static const float k5_2[] = { 39, -0.1f, 38, 0.85f, -1 };
static const float k5_3[] = { 39, 0.2f, 38, 0.7f, -1 };
static const float k5_4[] = { 39, 0.45f, 38, 0.3f, -1 };
static const float k5_5[] = { 39, 0, 38, 0.6f, -1 };
static const float k5_6[] = { 39, 0.5f, 38, 0.45f, -1 };
static const float k5_7[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float g6[] = { 8, 0.6f, 10, 0.85f, 9, 0.55f, 11, 0.4f, -1 };
static const float m6[] = { 7, 0.35f, -1 };
static const float k6_0[] = { 39, -0.2f, 38, 0.8f, -1 };
static const float k6_1[] = { 39, 0.2f, 38, 0.65f, -1 };
static const float k6_2[] = { 39, 0, 38, 0.6f, -1 };
static const float k6_3[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k6_4[] = { 39, 0, 38, 0.6f, -1 };
static const float k6_5[] = { 39, 0.3f, 38, 0.35f, -1 };
static const float k6_6[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k6_7[] = { 39, -0.55f, 38, 0.25f, -1 };
static const float g7[] = { 8, 0.22f, 10, 0.45f, 9, 0.5f, 11, 0.45f, -1 };
static const float m7[] = { 7, 0.2f, -1 };
static const float k7_0[] = { 39, -0.4f, 38, 0.6f, -1 };
static const float k7_1[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k7_2[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k7_3[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k7_4[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float k7_5[] = { 39, 0, 38, 0.45f, -1 };
static const float k7_6[] = { 39, 0.55f, 38, 0.4f, -1 };
static const float k7_7[] = { 39, -0.15f, 38, 0.45f, -1 };
static const float g8[] = { 8, 0.35f, 10, 0.55f, 9, 0.5f, 11, 0.45f, -1 };
static const float m8[] = { 7, 0.25f, -1 };
static const float k8_0[] = { 39, 0.05f, 38, 0.8f, -1 };
static const float k8_1[] = { 39, -0.25f, 38, 0.85f, -1 };
static const float k8_2[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k8_3[] = { 39, 0.45f, 38, 0.42f, -1 };
static const float k8_4[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k8_5[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float k8_6[] = { 39, 0.4f, 38, 0.3f, -1 };
static const float k8_7[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float g9[] = { 8, 0.3f, 10, 0.5f, 9, 0.5f, 11, 0.45f, -1 };
static const float m9[] = { 7, 0.25f, -1 };
static const float k9_0[] = { 39, 0.3f, 38, 0.7f, -1 };
static const float k9_1[] = { 39, 0.2f, 38, 0.75f, -1 };
static const float k9_2[] = { 39, -0.2f, 38, 0.65f, -1 };
static const float k9_3[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k9_4[] = { 39, -0.45f, 38, 0.45f, -1 };
static const float k9_5[] = { 39, 0.1f, 38, 0.25f, -1 };
static const float k9_6[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float k9_7[] = { 39, -0.3f, 38, 0.75f, -1 };
static const float g10[] = { 8, 0.35f, 10, 0.55f, 9, 0.5f, 11, 0.45f, -1 };
static const float m10[] = { 7, 0.2f, -1 };
static const float k10_0[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k10_1[] = { 39, -0.2f, 38, 0.55f, -1 };
static const float k10_2[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k10_3[] = { 39, 0.1f, 38, 0.7f, -1 };
static const float k10_4[] = { 39, -0.1f, 38, 0.75f, -1 };
static const float k10_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k10_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k10_7[] = { 39, 0.15f, 38, 0.35f, -1 };
static const float g11[] = { 8, 0.35f, 10, 0.6f, 9, 0.5f, 11, 0.45f, -1 };
static const float m11[] = { 7, 0.35f, -1 };
static const float k11_0[] = { 39, -0.3f, 38, 0.85f, -1 };
static const float k11_1[] = { 39, 0.1f, 38, 0.75f, -1 };
static const float k11_2[] = { 39, 0.35f, 38, 0.6f, -1 };
static const float k11_3[] = { 39, 0.5f, 38, 0.42f, -1 };
static const float k11_4[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float k11_5[] = { 39, -0.2f, 38, 0.45f, -1 };
static const float k11_6[] = { 39, 0, 38, 0.6f, -1 };
static const float k11_7[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float g12[] = { 8, 0.45f, 10, 0.6f, 9, 0.5f, 11, 0.45f, -1 };
static const float m12[] = { 7, 0.25f, -1 };
static const float k12_0[] = { 39, 0, 38, 0.9f, -1 };
static const float k12_1[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k12_2[] = { 39, -0.25f, 38, 0.5f, -1 };
static const float k12_3[] = { 39, 0.2f, 38, 0.5f, -1 };
static const float k12_4[] = { 39, -0.45f, 38, 0.32f, -1 };
static const float k12_5[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k12_6[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k12_7[] = { 39, 0.1f, 38, 0.45f, -1 };
static const float g13[] = { 8, 0.4f, 10, 0.6f, 9, 0.5f, 11, 0.35f, -1 };
static const float m13[] = { 7, 0.3f, -1 };
static const float k13_0[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k13_1[] = { 39, 0, 38, 0.65f, -1 };
static const float k13_2[] = { 39, -0.2f, 38, 0.4f, -1 };
static const float k13_3[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k13_4[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k13_5[] = { 39, 0.5f, 38, 0.25f, -1 };
static const float k13_6[] = { 39, 0.25f, 38, 0.5f, -1 };
static const float k13_7[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float g14[] = { 8, 0.5f, 10, 0.7f, 9, 0.5f, 11, 0.45f, -1 };
static const float m14[] = { 7, 0.3f, -1 };
static const float k14_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k14_1[] = { 39, 0.15f, 38, 0.6f, -1 };
static const float k14_2[] = { 39, -0.25f, 38, 0.5f, -1 };
static const float k14_3[] = { 39, 0.35f, 38, 0.45f, -1 };
static const float k14_4[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k14_5[] = { 39, -0.1f, 38, 0.55f, -1 };
static const float k14_6[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k14_7[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float g15[] = { 8, 0.45f, 10, 0.65f, 9, 0.5f, 11, 0.45f, -1 };
static const float m15[] = { 7, 0.35f, -1 };
static const float k15_0[] = { 39, 0, 38, 0.9f, -1 };
static const float k15_1[] = { 39, 0.2f, 38, 0.75f, -1 };
static const float k15_2[] = { 39, -0.25f, 38, 0.6f, -1 };
static const float k15_3[] = { 39, 0.5f, 38, 0.32f, -1 };
static const float k15_4[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k15_5[] = { 39, 0.45f, 38, 0.4f, -1 };
static const float k15_6[] = { 39, -0.1f, 38, 0.35f, -1 };
static const float k15_7[] = { 39, -0.5f, 38, 0.45f, -1 };
static const float g16[] = { 8, 0.4f, 10, 0.6f, 9, 0.5f, 11, 0.45f, -1 };
static const float m16[] = { 7, 0.3f, -1 };
static const float k16_0[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k16_1[] = { 39, 0.15f, 38, 0.75f, -1 };
static const float k16_2[] = { 39, 0, 38, 0.9f, -1 };
static const float k16_3[] = { 39, -0.25f, 38, 0.65f, -1 };
static const float k16_4[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k16_5[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k16_6[] = { 39, -0.15f, 38, 0.35f, -1 };
static const float k16_7[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float g17[] = { 8, 0.35f, 10, 0.5f, 9, 0.5f, 11, 0.45f, -1 };
static const float m17[] = { 7, 0.3f, -1 };
static const float k17_0[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k17_1[] = { 39, 0.25f, 38, 0.7f, -1 };
static const float k17_2[] = { 39, -0.3f, 38, 0.8f, -1 };
static const float k17_3[] = { 39, 0.45f, 38, 0.4f, -1 };
static const float k17_4[] = { 39, 0.5f, 38, 0.28f, -1 };
static const float k17_5[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float k17_6[] = { 39, 0.1f, 38, 0.45f, -1 };
static const float k17_7[] = { 39, 0, 38, 0.7f, -1 };
static const float g18[] = { 8, 0.45f, 10, 0.6f, 1, 0.5f, 0, 5, 11, 0.4f, -1 };
static const float m18[] = { 7, 0.3f, 5, 0.15f, -1 };
static const float k18_0[] = { 39, 0, 38, 0.95f, -1 };
static const float k18_1[] = { 39, 0.2f, 38, 0.65f, -1 };
static const float k18_2[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k18_3[] = { 39, -0.4f, 38, 0.45f, -1 };
static const float k18_4[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k18_5[] = { 39, 0.05f, 38, 0.5f, -1 };
static const float k18_6[] = { 39, 0.5f, 38, 0.25f, -1 };
static const float k18_7[] = { 39, -0.5f, 38, 0.45f, -1 };
static const float g19[] = { 8, 0.3f, 10, 0.45f, 9, 0.5f, 11, 0.45f, -1 };
static const float m19[] = { 7, 0.2f, -1 };
static const float k19_0[] = { 39, 0.35f, 38, 0.38f, -1 };
static const float k19_1[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k19_2[] = { 39, 0.15f, 38, 0.7f, -1 };
static const float k19_3[] = { 39, 0, 38, 0.8f, -1 };
static const float k19_4[] = { 39, -0.5f, 38, 0.45f, -1 };
static const float k19_5[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k19_6[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k19_7[] = { 39, -0.25f, 38, 0.4f, -1 };
static const float g20[] = { 8, 0.4f, 10, 0.6f, 9, 0.5f, 11, 0.45f, -1 };
static const float m20[] = { 7, 0.3f, -1 };
static const float k20_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k20_1[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k20_2[] = { 39, -0.35f, 38, 0.5f, -1 };
static const float k20_3[] = { 39, 0.5f, 38, 0.25f, -1 };
static const float k20_4[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k20_5[] = { 39, -0.1f, 38, 0.35f, -1 };
static const float k20_6[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k20_7[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float g21[] = { 8, 0.25f, 10, 0.45f, 9, 0.5f, 11, 0.5f, -1 };
static const float m21[] = { 7, 0.3f, -1 };
static const float k21_0[] = { 39, 0.15f, 38, 0.75f, -1 };
static const float k21_1[] = { 39, -0.2f, 38, 0.8f, -1 };
static const float k21_2[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k21_3[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k21_4[] = { 39, 0.45f, 38, 0.3f, -1 };
static const float k21_5[] = { 39, 0, 38, 0.5f, -1 };
static const float k21_6[] = { 39, -0.1f, 38, 0.35f, -1 };
static const float k21_7[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float g22[] = { 8, 0.3f, 10, 0.5f, 9, 0.5f, 11, 0.5f, -1 };
static const float m22[] = { 7, 0.3f, -1 };
static const float k22_0[] = { 39, 0.35f, 38, 0.55f, -1 };
static const float k22_1[] = { 39, -0.15f, 38, 0.75f, -1 };
static const float k22_2[] = { 39, 0.25f, 38, 0.5f, -1 };
static const float k22_3[] = { 39, -0.25f, 38, 0.8f, -1 };
static const float k22_4[] = { 39, 0.5f, 38, 0.28f, -1 };
static const float k22_5[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float k22_6[] = { 39, 0, 38, 0.35f, -1 };
static const float k22_7[] = { 39, -0.55f, 38, 0.35f, -1 };
static const float g23[] = { 8, 0.2f, 10, 0.4f, 9, 0.4f, 11, 0.5f, -1 };
static const float m23[] = { 7, 0.35f, -1 };
static const float k23_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k23_1[] = { 39, 0.1f, 38, 0.65f, -1 };
static const float k23_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k23_3[] = { 39, 0.25f, 38, 0.55f, -1 };
static const float k23_4[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k23_5[] = { 39, -0.35f, 38, 0.4f, -1 };
static const float k23_6[] = { 39, 0, 38, 0.35f, -1 };
static const float k23_7[] = { 39, -0.55f, 38, 0.35f, -1 };
static const float g24[] = { 8, 0.4f, 10, 0.6f, 9, 0.5f, 11, 0.45f, -1 };
static const float m24[] = { 7, 0.4f, -1 };
static const float k24_0[] = { 39, 0, 38, 0.8f, -1 };
static const float k24_1[] = { 39, 0.05f, 38, 0.6f, -1 };
static const float k24_2[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k24_3[] = { 39, -0.4f, 38, 0.32f, -1 };
static const float k24_4[] = { 39, -0.15f, 38, 0.35f, -1 };
static const float k24_5[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k24_6[] = { 39, 0.2f, 38, 0.45f, -1 };
static const float k24_7[] = { 39, -0.55f, 38, 0.35f, -1 };
static const float g25[] = { 8, 0.15f, 10, 0.35f, 9, 0.4f, 11, 0.45f, -1 };
static const float m25[] = { 7, 0.45f, -1 };
static const float k25_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k25_1[] = { 39, 0.05f, 38, 0.75f, -1 };
static const float k25_2[] = { 39, 0.35f, 38, 0.42f, -1 };
static const float k25_3[] = { 39, -0.2f, 38, 0.35f, -1 };
static const float k25_4[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k25_5[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k25_6[] = { 39, -0.35f, 38, 0.35f, -1 };
static const float k25_7[] = { 39, 0, 38, 0.35f, -1 };
static const float g26[] = { 8, 0.3f, 10, 0.5f, 9, 0.5f, 11, 0.45f, -1 };
static const float m26[] = { 7, 0.3f, -1 };
static const float k26_0[] = { 39, 0.1f, 38, 0.75f, -1 };
static const float k26_1[] = { 39, 0, 38, 0.8f, -1 };
static const float k26_2[] = { 39, -0.35f, 38, 0.45f, -1 };
static const float k26_3[] = { 39, 0.45f, 38, 0.42f, -1 };
static const float k26_4[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float k26_5[] = { 39, 0, 38, 0.4f, -1 };
static const float k26_6[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k26_7[] = { 39, -0.4f, 38, 0.45f, -1 };
static const float g27[] = { 8, 0.3f, 10, 0.5f, 9, 0.5f, 11, 0.45f, -1 };
static const float m27[] = { 7, 0.2f, -1 };
static const float k27_0[] = { 39, 0.15f, 38, 0.75f, -1 };
static const float k27_1[] = { 39, -0.25f, 38, 0.75f, -1 };
static const float k27_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k27_3[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k27_4[] = { 39, 0, 38, 0.45f, -1 };
static const float k27_5[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k27_6[] = { 39, -0.55f, 38, 0.35f, -1 };
static const float k27_7[] = { 39, 0.45f, 38, 0.3f, -1 };
static const float g28[] = { 8, 0.25f, 10, 0.5f, 9, 0.35f, 11, 0.5f, -1 };
static const float m28[] = { 7, 0.2f, -1 };
static const float k28_0[] = { 39, 0.3f, 38, 0.65f, -1 };
static const float k28_1[] = { 39, 0.1f, 38, 0.7f, -1 };
static const float k28_2[] = { 39, -0.35f, 38, 0.55f, -1 };
static const float k28_3[] = { 39, 0.35f, 38, 0.4f, -1 };
static const float k28_4[] = { 39, 0, 38, 0.7f, -1 };
static const float k28_5[] = { 39, -0.1f, 38, 0.45f, -1 };
static const float k28_6[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k28_7[] = { 39, -0.5f, 38, 0.45f, -1 };
static const float g29[] = { 8, 0.2f, 10, 0.4f, 9, 0.5f, 11, 0.5f, -1 };
static const float m29[] = { 7, 0.15f, -1 };
static const float k29_0[] = { 39, -0.4f, 38, 0.55f, -1 };
static const float k29_1[] = { 39, 0, 38, 0.55f, -1 };
static const float k29_2[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k29_3[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k29_4[] = { 39, -0.2f, 38, 0.75f, -1 };
static const float k29_5[] = { 39, 0.3f, 38, 0.45f, -1 };
static const float k29_6[] = { 39, -0.45f, 38, 0.4f, -1 };
static const float k29_7[] = { 39, -0.55f, 38, 0.35f, -1 };
static const float g30[] = { 8, 0.7f, 10, 0.7f, 0, 6, 1, 0.5f, 11, 0.45f, -1 };
static const float m30[] = { 7, 0.2f, 5, 0.12f, -1 };
static const float k30_0[] = { 39, 0, 38, 0.85f, -1 };
static const float k30_1[] = { 39, 0.25f, 38, 0.5f, -1 };
static const float k30_2[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k30_3[] = { 39, 0.45f, 38, 0.42f, -1 };
static const float k30_4[] = { 39, -0.5f, 38, 0.28f, -1 };
static const float k30_5[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k30_6[] = { 39, -0.35f, 38, 0.4f, -1 };
static const float k30_7[] = { 39, 0.1f, 38, 0.45f, -1 };
static const float g31[] = { 8, 0.35f, 10, 0.7f, -1 };
static const float m31[] = { -1 };
static const float k31_0[] = { 39, -0.2f, -1 };
static const float k31_1[] = { 39, 0.15f, -1 };
static const float k31_2[] = { 39, 0.1f, -1 };
static const float k31_3[] = { 39, -0.1f, -1 };
static const float k31_4[] = { 39, 0.5f, 38, 0.55f, -1 };
static const float k31_5[] = { 39, -0.5f, 38, 0.5f, 40, 0.4f, 41, 3, -1 };
static const float k31_6[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k31_7[] = { 39, -0.35f, 38, 0.3f, -1 };
static const float g32[] = { 8, 0.45f, -1 };
static const float m32[] = { -1 };
static const float k32_0[] = { -1 };
static const float k32_1[] = { 39, 0.2f, -1 };
static const float k32_2[] = { 39, -0.15f, 38, 0.6f, -1 };
static const float k32_3[] = { 39, 0.4f, -1 };
static const float k32_4[] = { 39, 0.55f, 38, 0.4f, -1 };
static const float k32_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k32_6[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k32_7[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float g33[] = { 8, 0.4f, -1 };
static const float m33[] = { -1 };
static const float k33_0[] = { -1 };
static const float k33_1[] = { 39, -0.2f, -1 };
static const float k33_2[] = { 39, 0.2f, -1 };
static const float k33_3[] = { 39, 0.1f, -1 };
static const float k33_4[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k33_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k33_6[] = { 39, -0.3f, -1 };
static const float k33_7[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float g34[] = { 8, 0.5f, 10, 0.8f, -1 };
static const float m34[] = { -1 };
static const float k34_0[] = { 39, -0.2f, -1 };
static const float k34_1[] = { 39, 0.2f, -1 };
static const float k34_2[] = { 39, 0.1f, -1 };
static const float k34_3[] = { -1 };
static const float k34_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k34_5[] = { 39, -0.4f, 38, 0.35f, 44, 0.5f, -1 };
static const float k34_6[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k34_7[] = { 39, 0.4f, -1 };
static const float g35[] = { 8, 0.2f, 10, 0.5f, -1 };
static const float m35[] = { -1 };
static const float k35_0[] = { -1 };
static const float k35_1[] = { 39, 0.15f, -1 };
static const float k35_2[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k35_3[] = { 39, -0.4f, 38, 0.45f, -1 };
static const float k35_4[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k35_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k35_6[] = { 39, 0.3f, 38, 0.3f, -1 };
static const float k35_7[] = { 39, -0.1f, -1 };
static const float g36[] = { 8, 0.3f, -1 };
static const float m36[] = { -1 };
static const float k36_0[] = { -1 };
static const float k36_1[] = { 39, 0.1f, -1 };
static const float k36_2[] = { 39, 0, 38, 0.5f, -1 };
static const float k36_3[] = { 39, -0.2f, -1 };
static const float k36_4[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k36_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k36_6[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float k36_7[] = { 39, 0, 38, 0.5f, -1 };
static const float g37[] = { 10, 0.4f, -1 };
static const float m37[] = { -1 };
static const float k37_0[] = { 39, -0.3f, 40, 0.6f, 41, 4, -1 };
static const float k37_1[] = { 39, 0.3f, 40, 0.5f, 41, 3, 42, 1, -1 };
static const float k37_2[] = { 39, 0.5f, -1 };
static const float k37_3[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k37_4[] = { 39, -0.5f, -1 };
static const float k37_5[] = { 39, 0, 38, 0.4f, 40, 0.8f, 41, 6, -1 };
static const float k37_6[] = { 39, 0.2f, -1 };
static const float k37_7[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float g38[] = { 10, 0.4f, -1 };
static const float m38[] = { -1 };
static const float k38_0[] = { 39, 0, 38, 0.6f, -1 };
static const float k38_1[] = { 39, -0.3f, -1 };
static const float k38_2[] = { 39, 0.4f, 38, 0.6f, 40, 0.5f, 41, 4, -1 };
static const float k38_3[] = { 39, 0, 38, 0.5f, -1 };
static const float k38_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k38_5[] = { 39, 0, 38, 0.5f, -1 };
static const float k38_6[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k38_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g39[] = { 10, 0.5f, -1 };
static const float m39[] = { -1 };
static const float k39_0[] = { 39, -0.4f, -1 };
static const float k39_1[] = { 39, 0.4f, 38, 0.6f, -1 };
static const float k39_2[] = { 39, 0.1f, -1 };
static const float k39_3[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k39_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k39_5[] = { 39, 0.2f, 38, 0.35f, -1 };
static const float k39_6[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k39_7[] = { 39, 0, 38, 0.35f, 40, 0.9f, 41, 7, -1 };
static const float g40[] = { 8, 0.6f, 10, 0.8f, 1, 0.5f, -1 };
static const float m40[] = { 7, 0.4f, -1 };
static const float k40_0[] = { 39, 0, 38, 0.6f, 40, 0.7f, 41, 1, -1 };
static const float k40_1[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k40_2[] = { 39, -0.5f, 38, 0.4f, 12, 81, -1 };
static const float k40_3[] = { 39, 0.2f, 38, 0.5f, -1 };
static const float k40_4[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k40_5[] = { 39, 0.4f, 38, 0.35f, -1 };
static const float k40_6[] = { 39, -0.1f, 38, 0.4f, -1 };
static const float k40_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g41[] = { 8, 0.3f, 0, 6, 1, 0.5f, 4, 4, -1 };
static const float m41[] = { -1 };
static const float k41_0[] = { 39, -0.2f, -1 };
static const float k41_1[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k41_2[] = { -1 };
static const float k41_3[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k41_4[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k41_5[] = { 39, 0.5f, 38, 0.3f, 43, 0.5f, -1 };
static const float k41_6[] = { 39, 0.1f, -1 };
static const float k41_7[] = { 39, -0.5f, 38, 0.3f, 43, 0.6f, -1 };
static const float g42[] = { 8, 0.25f, 0, 7, -1 };
static const float m42[] = { -1 };
static const float k42_0[] = { -1 };
static const float k42_1[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k42_2[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k42_3[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k42_4[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k42_5[] = { 39, 0.5f, 38, 0.4f, 43, 0.4f, -1 };
static const float k42_6[] = { 39, -0.1f, -1 };
static const float k42_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g43[] = { 8, 0.35f, -1 };
static const float m43[] = { -1 };
static const float k43_0[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float k43_1[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k43_2[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k43_3[] = { 39, -0.2f, 38, 0.7f, -1 };
static const float k43_4[] = { 38, 0.6f, -1 };
static const float k43_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k43_6[] = { 39, 0, 38, 0.6f, -1 };
static const float k43_7[] = { 39, -0.5f, 38, 0.2f, -1 };
static const float g44[] = { 0, 5, 1, 0.65f, 2, 0.35f, 3, 0.5f, 4, 8, 5, 50, 8, 0.45f, -1 };
static const float m44[] = { -1 };
static const float k44_0[] = { 38, 0.6f, 43, 0.2f, -1 };
static const float k44_1[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k44_2[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k44_3[] = { 39, 0.4f, 38, 0.5f, 43, 0.7f, -1 };
static const float k44_4[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k44_5[] = { 39, -0.1f, 38, 0.4f, -1 };
static const float k44_6[] = { 39, -0.4f, 38, 0.35f, 43, 0.7f, -1 };
static const float k44_7[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float g45[] = { 13, 0.9f, -1 };
static const float m45[] = { -1 };
static const float k45_0[] = { 40, 1, 41, 3, 42, 0, 38, 0.6f, -1 };
static const float k45_1[] = { 40, 0.9f, 41, 6, 42, 2, 38, 0.5f, -1 };
static const float k45_2[] = { 40, 1, 42, 3, 38, 0.35f, -1 };
static const float k45_3[] = { 40, 1, 41, 2, 42, 4, 38, 0.35f, -1 };
static const float k45_4[] = { 38, 0.6f, -1 };
static const float k45_5[] = { 40, 0.7f, 41, 4, 42, 1, -1 };
static const float k45_6[] = { 40, 1, 41, 5, 38, 0.5f, -1 };
static const float k45_7[] = { 40, 1, 42, 3, 38, 0.5f, -1 };
static const float g46[] = { 8, 0.3f, -1 };
static const float m46[] = { -1 };
static const float k46_0[] = { -1 };
static const float k46_1[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k46_2[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k46_3[] = { 39, 0.45f, 38, 0.5f, -1 };
static const float k46_4[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k46_5[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k46_6[] = { 38, 0.6f, -1 };
static const float k46_7[] = { 39, 0.1f, 38, 0.25f, -1 };
static const float g47[] = { 8, 0.5f, 0, 6, -1 };
static const float m47[] = { -1 };
static const float k47_0[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k47_1[] = { 39, -0.3f, 38, 0.35f, -1 };
static const float k47_2[] = { -1 };
static const float k47_3[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k47_4[] = { 39, -0.2f, 38, 0.7f, -1 };
static const float k47_5[] = { 39, 0, 38, 0.5f, -1 };
static const float k47_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k47_7[] = { 39, 0.2f, 38, 0.5f, 43, 0.5f, -1 };
static const float g48[] = { 8, 0.3f, -1 };
static const float m48[] = { -1 };
static const float k48_0[] = { -1 };
static const float k48_1[] = { 38, 0.7f, -1 };
static const float k48_2[] = { 39, 0.3f, 38, 0.35f, -1 };
static const float k48_3[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k48_4[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k48_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k48_6[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k48_7[] = { 39, 0, 38, 0.6f, -1 };
static const float g49[] = { 8, 0.55f, 10, 0.7f, -1 };
static const float m49[] = { -1 };
static const float k49_0[] = { -1 };
static const float k49_1[] = { 38, 0.7f, -1 };
static const float k49_2[] = { 39, 0.2f, -1 };
static const float k49_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k49_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k49_5[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k49_6[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k49_7[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float g50[] = { 11, 0.5f, 12, 0.2f, -1 };
static const float m50[] = { -1 };
static const float k50_0[] = { -1 };
static const float k50_1[] = { 39, 0.05f, -1 };
static const float k50_2[] = { 39, 0.2f, 38, 0.7f, -1 };
static const float k50_3[] = { 39, -0.1f, -1 };
static const float k50_4[] = { 39, -0.2f, -1 };
static const float k50_5[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k50_6[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k50_7[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float g51[] = { 11, 0.5f, 8, 0.3f, -1 };
static const float m51[] = { -1 };
static const float k51_0[] = { 39, -0.2f, -1 };
static const float k51_1[] = { 39, 0.2f, -1 };
static const float k51_2[] = { -1 };
static const float k51_3[] = { -1 };
static const float k51_4[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k51_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k51_6[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k51_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g52[] = { 11, 0.5f, 8, 0.2f, -1 };
static const float m52[] = { -1 };
static const float k52_0[] = { -1 };
static const float k52_1[] = { 39, 0.25f, 38, 0.7f, -1 };
static const float k52_2[] = { 38, 0.8f, -1 };
static const float k52_3[] = { 39, -0.2f, 38, 0.4f, -1 };
static const float k52_4[] = { 39, 0.4f, 38, 0.35f, -1 };
static const float k52_5[] = { 39, -0.4f, 38, 0.35f, -1 };
static const float k52_6[] = { 39, -0.1f, 38, 0.5f, -1 };
static const float k52_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g53[] = { 11, 0.45f, -1 };
static const float m53[] = { -1 };
static const float k53_0[] = { -1 };
static const float k53_1[] = { 38, 0.8f, -1 };
static const float k53_2[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k53_3[] = { 39, -0.4f, 38, 0.6f, -1 };
static const float k53_4[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k53_5[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k53_6[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k53_7[] = { -1 };
static const float g54[] = { 8, 0.35f, -1 };
static const float m54[] = { -1 };
static const float k54_0[] = { -1 };
static const float k54_1[] = { 38, 0.9f, -1 };
static const float k54_2[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k54_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k54_4[] = { 39, -0.4f, 38, 0.3f, -1 };
static const float k54_5[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k54_6[] = { 39, 0.1f, -1 };
static const float k54_7[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float g55[] = { 8, 0.6f, 10, 0.7f, 12, 0.3f, 11, 0.5f, 4, 5, 5, 48, -1 };
static const float m55[] = { -1 };
static const float k55_0[] = { -1 };
static const float k55_1[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k55_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k55_3[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k55_4[] = { 39, -0.2f, 38, 0.35f, 43, 0.4f, -1 };
static const float k55_5[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k55_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k55_7[] = { 38, 0.5f, -1 };
static const float g56[] = { 12, 0.35f, 11, 0.5f, 8, 0.4f, -1 };
static const float m56[] = { -1 };
static const float k56_0[] = { 38, 0.6f, -1 };
static const float k56_1[] = { 39, 0.35f, 38, 0.6f, -1 };
static const float k56_2[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k56_3[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k56_4[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k56_5[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k56_6[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k56_7[] = { -1 };
static const float g57[] = { 4, 2, 5, 72, 3, 0.7f, 0, 8, 1, 0.6f, -1 };
static const float m57[] = { -1 };
static const float k57_0[] = { 39, -0.3f, -1 };
static const float k57_1[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k57_2[] = { 39, 0.1f, 38, 0.5f, 40, 0.9f, 41, 7, 42, 2, -1 };
static const float k57_3[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k57_4[] = { 38, 0.7f, -1 };
static const float k57_5[] = { 39, 0.5f, 38, 0.25f, 43, 0.5f, -1 };
static const float k57_6[] = { 38, 0.6f, -1 };
static const float k57_7[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float g58[] = { 8, 0.3f, -1 };
static const float m58[] = { -1 };
static const float k58_0[] = { 39, -0.3f, -1 };
static const float k58_1[] = { 39, 0.4f, 2, 88, 38, 0.5f, -1 };
static const float k58_2[] = { 39, 0.6f, 38, 0.25f, -1 };
static const float k58_3[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k58_4[] = { 39, 0.2f, 38, 0.35f, -1 };
static const float k58_5[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k58_6[] = { 39, -0.1f, 38, 0.3f, -1 };
static const float k58_7[] = { 38, 0.6f, -1 };
static const float g59[] = { 8, 0.7f, 10, 0.8f, 9, 0.3f, -1 };
static const float m59[] = { -1 };
static const float k59_0[] = { 38, 0.9f, -1 };
static const float k59_1[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k59_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k59_3[] = { 39, 0.3f, 38, 0.35f, -1 };
static const float k59_4[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k59_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k59_6[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k59_7[] = { 39, 0, 38, 0.4f, -1 };
static const float g60[] = { 8, 0.95f, 10, 1, 9, 0.3f, 0, 4, 1, 0.6f, 4, 6, 5, 62, 3, 0.6f, -1 };
static const float m60[] = { 6, 0.25f, -1 };
static const float k60_0[] = { 39, 0.4f, 38, 0.5f, 43, 0.5f, -1 };
static const float k60_1[] = { 38, 0.5f, -1 };
static const float k60_2[] = { 39, -0.4f, 38, 0.35f, -1 };
static const float k60_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k60_4[] = { 38, 0.4f, -1 };
static const float k60_5[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k60_6[] = { 38, 0.7f, -1 };
static const float k60_7[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float g61[] = { 8, 0.85f, 10, 0.9f, 9, 0.4f, 0, 3, 1, 0.5f, -1 };
static const float m61[] = { -1 };
static const float k61_0[] = { 40, 0.9f, 41, 0, 38, 0.5f, -1 };
static const float k61_1[] = { 38, 0.8f, -1 };
static const float k61_2[] = { 39, 0.3f, 38, 0.35f, 40, 0.5f, 41, 1, -1 };
static const float k61_3[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k61_4[] = { 39, 0.1f, 38, 0.35f, -1 };
static const float k61_5[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k61_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k61_7[] = { 38, 0.6f, -1 };
static const float g62[] = { 8, 0.5f, 9, 0.15f, -1 };
static const float m62[] = { -1 };
static const float k62_0[] = { 33, 0.45f, -1 };
static const float k62_1[] = { 33, 0.5f, 38, 0.7f, -1 };
static const float k62_2[] = { 39, -0.3f, 33, 0.5f, -1 };
static const float k62_3[] = { 39, 0.3f, 38, 0.5f, 33, 0.5f, -1 };
static const float k62_4[] = { 38, 0.7f, -1 };
static const float k62_5[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k62_6[] = { 39, -0.4f, 38, 0.6f, -1 };
static const float k62_7[] = { 38, 0.5f, -1 };
static const float g63[] = { 8, 0.45f, 4, 3, 5, 84, 3, 0.7f, -1 };
static const float m63[] = { 7, 0.3f, -1 };
static const float k63_0[] = { 39, -0.5f, 38, 0.5f, 2, 88, -1 };
static const float k63_1[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k63_2[] = { 39, 0.2f, 38, 0.4f, 40, 0.8f, 41, 3, 42, 4, -1 };
static const float k63_3[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k63_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k63_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k63_6[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k63_7[] = { 39, 0, 38, 0.35f, 40, 1, 41, 8, 42, 5, -1 };
static const float g64[] = { 8, 0.55f, 10, 0.7f, 4, 7, 5, 57, -1 };
static const float m64[] = { -1 };
static const float k64_0[] = { 38, 0.6f, -1 };
static const float k64_1[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k64_2[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k64_3[] = { 38, 0.7f, -1 };
static const float k64_4[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k64_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k64_6[] = { 38, 0.7f, -1 };
static const float k64_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g65[] = { 8, 0.55f, 10, 0.7f, -1 };
static const float m65[] = { -1 };
static const float k65_0[] = { 39, -0.3f, 38, 0.45f, -1 };
static const float k65_1[] = { 39, 0.3f, 38, 0.4f, 2, 70, -1 };
static const float k65_2[] = { 39, 0.1f, 38, 0.4f, 2, 74, -1 };
static const float k65_3[] = { 38, 0.4f, -1 };
static const float k65_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k65_5[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k65_6[] = { 39, 0.2f, 38, 0.5f, -1 };
static const float k65_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g66[] = { 8, 0.35f, 0, 7, 1, 0.4f, -1 };
static const float m66[] = { -1 };
static const float k66_0[] = { 39, -0.2f, 38, 0.55f, 2, 57, -1 };
static const float k66_1[] = { 39, 0.2f, 38, 0.5f, 2, 64, -1 };
static const float k66_2[] = { 39, 0.35f, 38, 0.45f, 2, 69, -1 };
static const float k66_3[] = { 39, -0.35f, 38, 0.4f, 2, 72, -1 };
static const float k66_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k66_5[] = { 38, 0.7f, -1 };
static const float k66_6[] = { 38, 0.5f, -1 };
static const float k66_7[] = { 39, 0, 38, 0.4f, 2, 76, -1 };
static const float g67[] = { 8, 0.4f, 0, 6, -1 };
static const float m67[] = { -1 };
static const float k67_0[] = { 39, -0.2f, 38, 0.5f, 2, 60, -1 };
static const float k67_1[] = { 39, 0.25f, 38, 0.45f, 2, 67, -1 };
static const float k67_2[] = { 39, 0.1f, 38, 0.45f, 2, 76, -1 };
static const float k67_3[] = { 39, -0.15f, -1 };
static const float k67_4[] = { 39, 0.15f, 38, 0.7f, -1 };
static const float k67_5[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k67_6[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k67_7[] = { 39, 0.4f, 38, 0.15f, -1 };
static const float g68[] = { 8, 0.7f, 10, 0.8f, 4, 3, 5, 69, 1, 0.5f, -1 };
static const float m68[] = { -1 };
static const float k68_0[] = { 39, -0.4f, 38, 0.35f, 2, 76, -1 };
static const float k68_1[] = { 39, 0.4f, 38, 0.25f, 2, 88, -1 };
static const float k68_2[] = { 39, 0.1f, 38, 0.35f, 2, 69, -1 };
static const float k68_3[] = { 39, -0.2f, 38, 0.35f, 2, 81, -1 };
static const float k68_4[] = { 39, 0.5f, 38, 0.4f, 12, 76, -1 };
static const float k68_5[] = { 39, 0, 38, 0.4f, -1 };
static const float k68_6[] = { 38, 0.35f, 2, 57, -1 };
static const float k68_7[] = { 39, -0.5f, 38, 0.4f, 2, 64, -1 };
static const float g69[] = { 8, 0.3f, -1 };
static const float m69[] = { -1 };
static const float k69_0[] = { 2, 45, -1 };
static const float k69_1[] = { 2, 48, -1 };
static const float k69_2[] = { 39, 0.2f, 2, 52, 38, 0.7f, -1 };
static const float k69_3[] = { 38, 0.6f, -1 };
static const float k69_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k69_5[] = { 39, -0.35f, 38, 0.5f, -1 };
static const float k69_6[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k69_7[] = { 38, 0.6f, -1 };
static const float g70[] = { -1 };
static const float m70[] = { -1 };
static const float k70_0[] = { -1 };
static const float k70_1[] = { -1 };
static const float k70_2[] = { -1 };
static const float k70_3[] = { -1 };
static const float k70_4[] = { -1 };
static const float k70_5[] = { -1 };
static const float k70_6[] = { -1 };
static const float k70_7[] = { -1 };
static const Kit kKit[] = {
    { "Conga break", "A conga player who has heard every break there is", 0, 0.817f, 1, 1e-09f, { 4, 0.45f, 0.3f }, g0, m0, { { 127, "8......i..8..i..8.....i...8.8...", k0_0 }, { 128, "..mi8.m.i.8.m.8...mi8.m.i.8.m8.8", k0_1 }, { 129, "....S..s....S..s....S..s..s.S.Ss", k0_2 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8mSm", k0_3 }, { 169, "7.......5.......7.......5..5....", k0_4 }, { 166, "....7..3.3..7..3....7..3.3..7.33", k0_5 }, { 162, "6...6...6...6...6...6...6...6...", k0_6 }, { 160, "....5.......5.......5.......5...", k0_7 } } },
    { "Bongo roller", "Fingertips at a hundred and seventy", 0, 0.928f, 1, 1e-09f, { 3, 0.4f, 0.25f }, g1, m1, { { 130, "8i6i8i66.i6i8i6S8i6i8i66.i6i8F6S", k1_0 }, { 131, "..........8.......8.....8.8.....", k1_1 }, { 127, "8.........8.....8......8..8.....", k1_2 }, { 148, "7i8i7i8i7i8i7i8i7i8i7i8i7i8i7iSi", k1_3 }, { 156, "....7.......7.......7.......7..5", k1_4 }, { 163, "7..57..57..57..57..57..57..57..5", k1_5 }, { 151, "....8.......8.......8.......8...", k1_6 }, { 157, "......6.......6.......6...6.....", k1_7 } } },
    { "Amen corner", "Ride, ghosts and a hand drum leaning in", 0, 0.838f, 1, 1e-09f, { 5, 0.55f, 0.4f }, g2, m2, { { 163, "8.8.8.8.8.8.8.8.8.8.8.8.8.8.8.8.", k2_0 }, { 167, "....8.......8.......8.........8.", k2_1 }, { 166, ".......4.4.....4.......4.4.4....", k2_2 }, { 127, "8.8.......88....8.8.......8.....", k2_3 }, { 128, "......m8..i...m8......m8..i.8...", k2_4 }, { 152, "............7...............7...", k2_5 }, { 148, "m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6", k2_6 }, { 162, "..............................8.", k2_7 } } },
    { "Dubplate hands", "Djembe and darbuka through an old sampler", 0, 1.019f, 1, 1e-09f, { 5, 0.4f, 0.55f }, g3, m3, { { 133, "8.........8...........8...8.....", k3_0 }, { 132, "..8.m.8S.8m.8.m...8.m.8S.8m.8S.F", k3_1 }, { 135, "8..8..8.8..8..8.8..8..8.8.8.8.t.", k3_2 }, { 134, "....8.......8.......8.......8...", k3_3 }, { 149, "8m8m8m8m8m8m8m8m8m8m8m8m8m8m8mSm", k3_4 }, { 170, "7..7..7...7..7..7..7..7...7..7..", k3_5 }, { 166, "....6..3.3..6..3....6..3.3..6.3.", k3_6 }, { 171, "8...............................", k3_7 } } },
    { "Warehouse parade", "A samba school that took a wrong turn", 0, 0.830f, 1, 1e-09f, { 3, 0.5f, 0.35f }, g4, m4, { { 141, "8.......8..8....8.......8.8.....", k4_0 }, { 142, "8iS8iS8i8iS8iS8i8iS8iS8i8iS8SStS", k4_1 }, { 143, "8.8.88.8.8.88.8.8.8.88.8.8.88.8.", k4_2 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m", k4_3 }, { 167, "....8.......8.......8.......8...", k4_4 }, { 166, "33.3.33.33.3.33.33.3.33.33.3.33.", k4_5 }, { 170, "7..5..7.7..5..7.7..5..7.7..5..7.", k4_6 }, { 162, "8...............8...............", k4_7 } } },
    { "Late sway", "Timbales falling down the stairs at the end of the bar", 0, 0.878f, 1, 1e-09f, { 4, 0.4f, 0.3f }, g5, m5, { { 146, "..............................Ft", k5_0 }, { 145, "8.8.88.8.88.8.8.8.8.88.8.88.8.8.", k5_1 }, { 127, "8.....8...8.....8.....8...8..8..", k5_2 }, { 128, "..m.8.mi.8m.8.mi..m.8.mi.8m.8.88", k5_3 }, { 169, "8...6...8...6...8...6...8...6...", k5_4 }, { 166, "....8..3.3..8..3....8..3.3..8..3", k5_5 }, { 148, "6m8m6m8m6m8m6m8m6m8m6m8m6m8m6mSm", k5_6 }, { 172, "8...............................", k5_7 } } },
    { "Rainy pressure", "Soft hands under a big cold break", 0, 1.343f, 1, 1e-09f, { 2, 0.35f, 0.15f }, g6, m6, { { 127, "7.........7.....7.......7.......", k6_0 }, { 128, "....m..m8...m.......m..m8...m.8.", k6_1 }, { 136, "8..i..8...i.8...8..i..8...i.8.i.", k6_2 }, { 148, "5m5m5m5m5m5m5m5m5m5m5m5m5m5m5m5m", k6_3 }, { 164, "....8.......8.......8.......8..4", k6_4 }, { 165, "8.......8.......8.......8.......", k6_5 }, { 163, "6...6.6.6...6.6.6...6.6.6...6.6.", k6_6 }, { 171, "............6...................", k6_7 } } },
    { "Tear-out tops", "Only the top half: put your own drums under it", 0, 1.490f, 1, 1e-09f, { 3, 0.35f, 0.3f }, g7, m7, { { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6mSmSm", k7_0 }, { 151, "8.6.8.6.8.6.8.6.8.6.8.6.8.6.8.6.", k7_1 }, { 130, "..8i..8i8...8i....8i..8i8...8i.t", k7_2 }, { 131, "........8...............8.8.....", k7_3 }, { 162, "8.....8.....8...8.....8.....8...", k7_4 }, { 156, ".......7.........7.....7........", k7_5 }, { 153, "..............8...............8.", k7_6 }, { 161, "8686868686868686868686868686868t", k7_7 } } },
    { "Tumbao", "The conga part every other conga part comes from", 1, 1.521f, 1, 1e-09f, { 0, 0, 0 }, g8, m8, { { 128, "m.i.S.i.m.i.8.8.m.i.S.i.m.i.8.8.", k8_0 }, { 127, "........................8.......", k8_1 }, { 129, "................................", k8_2 }, { 15, "8.....8.....8.......8...8.......", k8_3 }, { 154, "8.......8.......8.......8.......", k8_4 }, { 153, "....8.8.....8.8.....8.8.....8.8.", k8_5 }, { 169, "8...8...8...8...8...8...8...8...", k8_6 }, { 148, "8.m.8.m.8.m.8.m.8.m.8.m.8.m.8.m.", k8_7 } } },
    { "Martillo", "Bongos, bell and a tres player waiting outside", 1, 1.493f, 1, 1e-09f, { 0, 0, 0 }, g9, m9, { { 130, "8.i.S.i.8.i.S.i.8.i.S.i.8.i.S.i.", k9_0 }, { 131, "............8...............8...", k9_1 }, { 128, "m.i.S.i.m.i.8.8.m.i.S.i.m.i.8.8.", k9_2 }, { 15, "....8...8.......8.....8.....8...", k9_3 }, { 149, "8.m.8.m.8.m.8.m.8.m.8.m.8.m.8.m.", k9_4 }, { 169, "8.5.8.5.8.5.8.5.8.5.8.5.8.5.8.5.", k9_5 }, { 154, "8...............8...............", k9_6 }, { 127, "............8...............8...", k9_7 } } },
    { "Cascara", "Sticks on the shell, bell on the chorus", 1, 1.514f, 1, 1e-09f, { 0, 0, 0 }, g10, m10, { { 145, "8.8.88.8.88.8.8.8.8.88.8.88.8.8.", k10_0 }, { 146, "..............................Ft", k10_1 }, { 169, "8.......8.......8.......8.......", k10_2 }, { 128, "m.i.S.i.m.i.8.8.m.i.S.i.m.i.8.8.", k10_3 }, { 127, "............8...........8.......", k10_4 }, { 15, "8.....8.....8.......8...8.......", k10_5 }, { 148, "8.6.8.6.8.6.8.6.8.6.8.6.8.6.8.6.", k10_6 }, { 156, "......6.......6.......6.......6.", k10_7 } } },
    { "Guaguanco", "Three drums talking over each other, politely", 1, 1.288f, 1, 1e-09f, { 0, 0, 0 }, g11, m11, { { 127, "8.......8.......8.......8.......", k11_0 }, { 128, "......8.......8.......8.......8.", k11_1 }, { 129, "..S..i8.S.i.8.S...Si.8.S.i8.SS.F", k11_2 }, { 15, "8.....8.......8.....8...8.......", k11_3 }, { 157, "8.88.8.88.8.88.88.88.8.88.8.88.8", k11_4 }, { 149, "8...8...8...8...8...8...8...8...", k11_5 }, { 137, "8...............8...............", k11_6 }, { 158, "................................", k11_7 } } },
    { "Batucada", "The street, in February", 1, 1.308f, 1, 0.12f, { 0, 0, 0 }, g12, m12, { { 141, "m.......8.......m.......8.......", k12_0 }, { 143, "8.8.8.88.8.88.8.8.8.8.88.8.88.8.", k12_1 }, { 142, "8iiS8iiS8iiS8iiS8iiS8iiS8iiS8StS", k12_2 }, { 144, "8iiS8iiS8iiS8iiS8iiS8iiS8iiS8iiS", k12_3 }, { 147, "..7...5...7..5....7...5...7.5...", k12_4 }, { 170, "8.6.8.66.8.66.8.8.6.8.66.8.66.8.", k12_5 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m", k12_6 }, { 166, "5335533553355335533553355335533t", k12_7 } } },
    { "Bossa afternoon", "Brushes, a shaker and somebody else doing the washing up", 1, 1.822f, 1, 1e-09f, { 0, 0, 0 }, g13, m13, { { 156, "8.....8.....8.......8.....8.....", k13_0 }, { 141, "6.....566.....566.....566.....56", k13_1 }, { 165, "8...8...8...8...8...8...8...8...", k13_2 }, { 148, "5m7m5m7m5m7m5m7m5m7m5m7m5m7m5m7m", k13_3 }, { 144, "..i...i...i...i...i...i...i...i.", k13_4 }, { 171, "............................5...", k13_5 }, { 128, "..............m8..............m8", k13_6 }, { 140, "................................", k13_7 } } },
    { "Flamenco floor", "Palms, heels and a box", 1, 1.411f, 1, 1e-09f, { 0, 0, 0 }, g14, m14, { { 137, "8.....8..8..8.....8..8..", k14_0 }, { 138, "..i8i..i..i..i8i..i..iSS", k14_1 }, { 168, "8..8..8.8.8.8..8..8.8.8.", k14_2 }, { 68, "..6..6.6.6.6..6..6.6.6.6", k14_3 }, { 159, "................t.....F.", k14_4 }, { 76, "8...........8.....8.....", k14_5 }, { 140, "...i.i.....i...i.i.....i", k14_6 }, { 158, "........................", k14_7 } } },
    { "Djembe circle", "Two djembes, a dunun and no clock in the room", 2, 0.959f, 1, 0.1f, { 0, 0, 0 }, g15, m15, { { 133, "8.......8..8....8.......8..8....", k15_0 }, { 132, "8.S.88S.8.S.88SS8.S.88S.8.S.88SF", k15_1 }, { 134, "....8.i....i8.i.....8.i....i8.i.", k15_2 }, { 170, "8.8.88.8.8.88.8.8.8.88.8.8.88.8.", k15_3 }, { 150, "8...6...8...6...8...6...8...6...", k15_4 }, { 149, "..m...m...m...m...m...m...m...m.", k15_5 }, { 168, "............8...............8...", k15_6 }, { 139, "..........7...............7..7..", k15_7 } } },
    { "Six-eight bell", "The bell pattern half the world is built on", 2, 0.737f, 2, 1e-09f, { 0, 0, 0 }, g16, m16, { { 170, "8.8.88.8.8.88.8.88.8.8.8", k16_0 }, { 132, "8..S.88..S.88..S.88..S.F", k16_1 }, { 133, "8.....8.....8.....8..8..", k16_2 }, { 128, "..m8..m.8...m8..m.8...m8", k16_3 }, { 150, "8..6..8..6..8..6..8..6..", k16_4 }, { 149, "8m88m88m88m88m88m88m88m8", k16_5 }, { 168, "......8...........8.....", k16_6 }, { 140, "...i.....i.....i.....i..", k16_7 } } },
    { "Lagos traffic", "Shekere in front, everyone else in between", 2, 1.003f, 1, 1e-09f, { 0, 0, 0 }, g17, m17, { { 150, "8.668.668.668.668.668.668.668.6S", k17_0 }, { 128, "..m8..m.8.m8..m...m8..m.8.m8.88.", k17_1 }, { 127, "8.......8..8....8.......8..8..8.", k17_2 }, { 15, "8..8..8...8.8...8..8..8...8.8...", k17_3 }, { 155, "8.8.88.8.88.8.8.8.8.88.8.88.8.8.", k17_4 }, { 170, "8..5..8...5.8...8..5..8...5.8...", k17_5 }, { 156, "....6..6.6..6.......6..6.6..6...", k17_6 }, { 133, "8.....8.......8.8.....8.......8.", k17_7 } } },
    { "Kingston yard", "Nyabinghi heartbeat with the sun going down", 2, 1.119f, 1, 0.2f, { 0, 0, 0 }, g18, m18, { { 133, "88......88......88......88......", k18_0 }, { 128, "..8.i8....8.i8....8.i8..8.8.i8.S", k18_1 }, { 129, "......Si......Si......Si..S...SS", k18_2 }, { 148, "8.m.8.m.8.m.8.m.8.m.8.m.8.m.8.m.", k18_3 }, { 152, "........8...............8.......", k18_4 }, { 156, "........8...............8.......", k18_5 }, { 169, "......5.......5.......5.......5.", k18_6 }, { 139, "............7...............7.7.", k18_7 } } },
    { "Soca wagon", "Iron, bells and a whistle somewhere", 2, 1.089f, 1, 1e-09f, { 0, 0, 0 }, g19, m19, { { 170, "8.668.668.668.668.668.668.668.66", k19_0 }, { 35, "..8..8....8..8....8..8....8..8..", k19_1 }, { 132, "8..S..8...S.8S..8..S..8...S.8SS.", k19_2 }, { 133, "8...8...8...8...8...8...8...8...", k19_3 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m", k19_4 }, { 169, "8...8...8...8...8...8...8...8...", k19_5 }, { 166, "...7..7....7..7....7..7....7..7.", k19_6 }, { 151, "..8...8...8...8...8...8...8...8.", k19_7 } } },
    { "Goblet", "Darbuka, riq and a lot of fingers", 2, 1.702f, 1, 1e-09f, { 0, 0, 0 }, g20, m20, { { 134, "8.......8.......8.......8.......", k20_0 }, { 135, "..8iii8i..8ii.8i..8iii8i..8i8i8t", k20_1 }, { 144, "8.i.8.i.8.i.8.i.8.i.8.i.8.i.8.iS", k20_2 }, { 171, "8..8..8.8..8..8.8..8..8.8..8..8.", k20_3 }, { 136, "8..i..8.....8...8..i..8.....8...", k20_4 }, { 168, "....8.......8.......8.......8...", k20_5 }, { 139, "......7...............7.........", k20_6 }, { 148, "m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6", k20_7 } } },
    { "Funk congas", "Wah guitar not included", 3, 0.885f, 1, 0.1f, { 0, 0.35f, 0.1f }, g21, m21, { { 128, "m.8.S.i8.im.S.88m.8.S.i8.im.S8.8", k21_0 }, { 127, "8.......8.......8.........8.....", k21_1 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m", k21_2 }, { 152, "....8.......8.......8.......8...", k21_3 }, { 169, "8...5...8...5...8...5...8...5...", k21_4 }, { 166, ".......3.3.....3.......3.3.3...3", k21_5 }, { 156, "..........6...............6.....", k21_6 }, { 161, "8.5.8.5.8.5.8.5.8.5.8.5.8.5.8.5.", k21_7 } } },
    { "Blaxploitation", "A car chase with a tambourine", 3, 0.637f, 1, 1e-09f, { 0, 0.5f, 0.15f }, g22, m22, { { 151, "8i6i8i6i8i6i8i6i8i6i8i6i8i6i8i6i", k22_0 }, { 128, "8.im8.Si.8im8.S.8.im8.Si.8im8.SF", k22_1 }, { 130, "....i8....i8....i.8...i8....8i8t", k22_2 }, { 127, "8.........8.....8.........8..8..", k22_3 }, { 162, "8...8...8...8...8...8...8...8...", k22_4 }, { 172, "8...............................", k22_5 }, { 168, "....7.......7.......7.......7...", k22_6 }, { 153, "..........8...............8.....", k22_7 } } },
    { "Dusty crate", "A percussion break off the end of side two", 3, 0.991f, 1, 0.22f, { -2, 0.65f, 0.4f }, g23, m23, { { 137, "8.........8.....8......8..8.....", k23_0 }, { 138, "....8..i.i..8..i....8..i.i..8.i.", k23_1 }, { 148, "8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m", k23_2 }, { 128, "..m...m8......m...m...m8....8.m.", k23_3 }, { 157, "......7.......7.......7.......7.", k23_4 }, { 152, "............7...............7...", k23_5 }, { 96, "8...............8...............", k23_6 }, { 158, "..6...6...6...6...6...6...6...6.", k23_7 } } },
    { "Second line", "Following a brass band that has already turned the corner", 3, 1.175f, 1, 0.3f, { 0, 0, 0 }, g24, m24, { { 141, "8..8..8...8.8...8..8..8...8.8...", k24_0 }, { 166, "5.3553.5.35.5.355.3553.5.35.5.3t", k24_1 }, { 151, "8.6.8.6.8.6.8.6.8.6.8.6.8.6.8.6.", k24_2 }, { 169, "8..8..8...8.8...8..8..8...8.8...", k24_3 }, { 168, "....6.......6.......6.......6...", k24_4 }, { 155, "........................8.8.8...", k24_5 }, { 136, "..i..i..i..i..i...i..i..i..i..i.", k24_6 }, { 158, "..8..8..8..8..8...8..8..8..8..8.", k24_7 } } },
    { "Hip-hop kitchen", "Lap, table, spoons, tape recorder", 3, 1.340f, 1, 0.34f, { -1, 0.7f, 0.45f }, g25, m25, { { 14, "8.....8...8.....8......8..8.....", k25_0 }, { 140, "....8.......8..i....8.......8.i.", k25_1 }, { 158, "8.5.8.5.8.5.8.5.8.5.8.5.8.5.8.58", k25_2 }, { 168, "....6.......6.......6.......6...", k25_3 }, { 45, "..........7...............7.....", k25_4 }, { 149, "m5m5m5m5m5m5m5m5m5m5m5m5m5m5m5m5", k25_5 }, { 28, "..3...3...3...33..3...3...3...33", k25_6 }, { 96, "8...............8...............", k25_7 } } },
    { "Breakbeat hands", "What a hand drummer plays over somebody else’s break", 3, 1.094f, 1, 0.08f, { 2, 0.4f, 0.2f }, g26, m26, { { 132, "8.i.S.i.8.8.S.i.8.i.S.i88.8.S.iS", k26_0 }, { 133, "8.........8.....8.........8.....", k26_1 }, { 150, "8...8...8...8...8...8...8...8...", k26_2 }, { 148, "m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6m6", k26_3 }, { 169, "......7.......7.......7.......7.", k26_4 }, { 156, "....6.......6.......6.......6...", k26_5 }, { 129, "..........S.i8............S.i88F", k26_6 }, { 152, "............................8...", k26_7 } } },
    { "Terrace congas", "Open air, four to the floor, no hurry", 4, 1.118f, 1, 0.12f, { 0, 0, 0 }, g27, m27, { { 128, "..m8..m.8.m8..8...m8..m.8.m8.S8.", k27_0 }, { 127, "8......8....8...8......8....8...", k27_1 }, { 148, "6m8m6m8m6m8m6m8m6m8m6m8m6m8m6m8m", k27_2 }, { 151, "..8...8...8...8...8...8...8...8.", k27_3 }, { 168, "....8.......8.......8.......8...", k27_4 }, { 169, "..............6...............6.", k27_5 }, { 153, "..........8...............8.....", k27_6 }, { 162, "................................", k27_7 } } },
    { "Basement bongos", "Low ceiling, one bulb, two bongos", 4, 1.331f, 1, 0.18f, { 0, 0, 0 }, g28, m28, { { 130, "8.i8.i8.8.i8.i8.8.i8.i8.8.i8.S8.", k28_0 }, { 131, "......8.......8.......8......8..", k28_1 }, { 148, "..8...8...8...8...8...8...8...8.", k28_2 }, { 161, "8.6.8.6.8.6.8.6.8.6.8.6.8.6.8.6.", k28_3 }, { 137, "8...8...8...8...8...8...8...8...", k28_4 }, { 156, "....7..5....7.......7..5....7.5.", k28_5 }, { 15, "......7.....7.........7.....7...", k28_6 }, { 139, "..............8...............8.", k28_7 } } },
    { "Skippy hands", "Garage shuffle, played rather than programmed", 4, 1.455f, 1, 0.42f, { 0, 0, 0 }, g29, m29, { { 148, "8m.68m.68m.68m.68m.68m.68m.68m.S", k29_0 }, { 156, "....8.......8..5....8.......8...", k29_1 }, { 128, ".......8..m8.......m...8..m8..8.", k29_2 }, { 157, "...6..6....6.......6..6....6..6.", k29_3 }, { 127, "8.........8.....8.........8.....", k29_4 }, { 161, "..8...8...8...8...8...8...8...8t", k29_5 }, { 152, "............7...............7...", k29_6 }, { 158, ".......5.......5.......5.......5", k29_7 } } },
    { "Desert techno", "Frame drums and a long way to the next light", 4, 1.385f, 1, 1e-09f, { 0, 0, 0 }, g30, m30, { { 9, "8...8...8...8...8...8...8...8...", k30_0 }, { 135, "..8..i8...8.i.8...8..i8...8.i8i8", k30_1 }, { 134, "......8.......8.......8......8..", k30_2 }, { 149, "m8m8m8m8m8m8m8m8m8m8m8m8m8m8m8m8", k30_3 }, { 171, "........8...............8.......", k30_4 }, { 139, "............7...............7...", k30_5 }, { 150, "....8.......8.......8.......8...", k30_6 }, { 136, "i.i.i.i.i.i.i.i.i.i.i.i.i.i.i.i.", k30_7 } } },
    { "Courtyard", "Congas, bongos and a shaker, all in one circle", 5, 1.755f, 1, 1e-09f, { 0, 0, 0 }, g31, m31, { { 0, "..............7.", k31_0 }, { 1, "....7.......7.7.", k31_1 }, { 2, "..6.......6..6..", k31_2 }, { 3, "4..4.4..4..4....", k31_3 }, { 4, "6.454.56.454.545", k31_4 }, { 54, "8364836483648365", k31_5 }, { 15, "8..8..8...8.8...", k31_6 }, { 29, "7...7...7...7...", k31_7 } } },
    { "Night market", "Djembes and bells, leaning forward", 5, 1.561f, 1, 0.2f, { 0, 0, 0 }, g32, m32, { { 6, "8.....8...8.....", k32_0 }, { 7, "...7.7...7.7..7.", k32_1 }, { 71, "....7.......7..5", k32_2 }, { 8, "..........7.....", k32_3 }, { 30, "8.5.8.55", k32_4 }, { 31, "..7...7.", k32_5 }, { 55, "64646464", k32_6 }, { 68, "............6.6.", k32_7 } } },
    { "Six by eight", "Rolls round in threes", 5, 0.889f, 2, 1e-09f, { 0, 0, 0 }, g33, m33, { { 6, "8.....5.....", k33_0 }, { 0, "..7..7..7.57", k33_1 }, { 1, "....6.6...6.", k33_2 }, { 2, "...8.....8..", k33_3 }, { 30, "8.8.88.8.8.8", k33_4 }, { 56, "844844844844", k33_5 }, { 14, "......6.....", k33_6 }, { 27, ".5?.5?.5?.5?", k33_7 } } },
    { "Tabla circle", "Fast fingers, two drums", 5, 1.214f, 1, 1e-09f, { 0, 0, 0 }, g34, m34, { { 11, "8.....6.8...6...", k34_0 }, { 10, "..8.8..8..8.8t8.", k34_1 }, { 126, ".4.4.44..4.4..44", k34_2 }, { 9, "8...............", k34_3 }, { 69, "............6...", k34_4 }, { 82, "7...............................", k34_5 }, { 55, "..5...5...5...5.", k34_6 }, { 15, "................", k34_7 } } },
    { "Kitchen table", "Whatever was in reach", 5, 2.323f, 1, 0.3f, { 0, 0, 0 }, g35, m35, { { 14, "8..5..8...5.....", k35_0 }, { 23, "....8.......8...", k35_1 }, { 45, "..6...6..6...6..", k35_2 }, { 28, "535353535353535r", k35_3 }, { 62, "6.4.6.4.6.4.6.4.", k35_4 }, { 47, ".......6.......6", k35_5 }, { 44, "8...............", k35_6 }, { 72, "........8.......", k35_7 } } },
    { "Campfire", "Claps, a box and somebody humming", 5, 1.760f, 1, 0.15f, { 0, 0, 0 }, g36, m36, { { 24, "8.....8...8.....", k36_0 }, { 25, "....8.......8..4", k36_1 }, { 67, "....6.......6...", k36_2 }, { 126, "..4..4...4.4..4.", k36_3 }, { 54, "7474747474747474", k36_4 }, { 69, "..........6.....", k36_5 }, { 83, "6.......5..4....", k36_6 }, { 76, "8.......8.......", k36_7 } } },
    { "Seed and bead", "Nothing but shakers, moving", 6, 1.643f, 1, 1e-09f, { 0, 0, 0 }, g37, m37, { { 54, "8364836483648364", k37_0 }, { 56, "..7...7...7...7.", k37_1 }, { 55, "4.4.4.4.4.4.4.4.", k37_2 }, { 58, "....7.......7...", k37_3 }, { 61, "6..6..6.6..6..6.", k37_4 }, { 92, "888888888888888t", k37_5 }, { 60, ".......6.......6", k37_6 }, { 59, "8...............", k37_7 } } },
    { "Tops for anything", "Ticks and shakes that stay out of the way", 6, 2.438f, 1, 1e-09f, { 0, 0, 0 }, g38, m38, { { 92, "858585858585858r", k38_0 }, { 54, "..7...7...7...7.", k38_1 }, { 91, "8..8..8...8.8...", k38_2 }, { 70, "....8.......8...", k38_3 }, { 90, ".5.5.5.5.5.5.5.5", k38_4 }, { 96, "8...............", k38_5 }, { 63, "............7...", k38_6 }, { 97, "......5.......5.", k38_7 } } },
    { "Five against four", "Every lane is its own length", 6, 1.818f, 1, 1e-09f, { 0, 0, 0 }, g39, m39, { { 55, "8.4.5", k39_0 }, { 54, "74547454", k39_1 }, { 92, "8..", k39_2 }, { 27, "7..5..4", k39_3 }, { 33, "8....5.", k39_4 }, { 15, "8.....8....", k39_5 }, { 125, "7.........7..", k39_6 }, { 92, "8585", k39_7 } } },
    { "Rain on the roof", "Loose, light and everywhere", 6, 3.604f, 1, 1e-09f, { 0, 0, 0 }, g40, m40, { { 57, "8...............................", k40_0 }, { 52, "..5...4....6..", k40_1 }, { 52, "...5....3...6...", k40_2 }, { 96, "6...6...", k40_3 }, { 92, "??5??5??", k40_4 }, { 49, "..........6.....", k40_5 }, { 60, "....5.......5...", k40_6 }, { 51, "7.....6.........", k40_7 } } },
    { "Warehouse one", "Rolling, with metal round the edges", 7, 1.532f, 1, 0.15f, { 0, 0, 0 }, g41, m41, { { 106, "..7..7....7..7..", k41_0 }, { 17, "......7.......7.", k41_1 }, { 66, "....8.......8...", k41_2 }, { 54, "8385838583858385", k41_3 }, { 56, "..8...8...8...8.", k41_4 }, { 36, "...........6....", k41_5 }, { 126, ".4..4..4.4..4..4", k41_6 }, { 103, ".......7........", k41_7 } } },
    { "Two step", "Skips where you expect it to land", 7, 2.500f, 1, 0.55f, { 0, 0, 0 }, g42, m42, { { 69, "....8.......8...", k42_0 }, { 22, "...7..7....7..7.", k42_1 }, { 54, "8.48.48.48.48.4.", k42_2 }, { 92, "..8...8...8..r8.", k42_3 }, { 16, ".......6......6.", k42_4 }, { 45, "..........6.....", k42_5 }, { 126, "4..4.....4..4...", k42_6 }, { 99, "......7.........", k42_7 } } },
    { "Sunday disco", "Cowbell, tambourine, congas", 7, 1.428f, 1, 1e-09f, { 0, 0, 0 }, g43, m43, { { 29, "8.5.8.55.5.58.5.", k43_0 }, { 58, "..8...8...8...8.", k43_1 }, { 1, "7..7..7.7.7..7.7", k43_2 }, { 0, "......7.......77", k43_3 }, { 67, "....8.......8...", k43_4 }, { 54, "8484848484848484", k43_5 }, { 105, "..............7r", k43_6 }, { 32, "8.......5.......", k43_7 } } },
    { "Basement", "Low light, dub echo", 7, 2.523f, 1, 0.25f, { 0, 0, 0 }, g44, m44, { { 66, "....7.......7...", k44_0 }, { 18, "7..7..7...7.7...", k44_1 }, { 55, "..6...6...6...6.", k44_2 }, { 37, "..........7.....", k44_3 }, { 98, ".5...5...5.5...5", k44_4 }, { 92, "7474747474747474", k44_5 }, { 40, "7.....................5.........", k44_6 }, { 26, "............5...", k44_7 } } },
    { "Sliding doors", "Auto pan doing the work", 7, 1.519f, 1, 1e-09f, { 0, 0, 0 }, g45, m45, { { 56, "8585858585858585", k45_0 }, { 16, "8..8..8...8.8...", k45_1 }, { 103, "..6...6...6...6.", k45_2 }, { 107, "8...............", k45_3 }, { 66, "....8.......8...", k45_4 }, { 106, "7....7....7..7..", k45_5 }, { 63, "......7.......7.", k45_6 }, { 104, "..........6...5.", k45_7 } } },
    { "Corner store", "Snaps, blocks and bottle taps", 8, 2.006f, 1, 1e-09f, { 0, 0, 0 }, g46, m46, { { 70, "........8.......", k46_0 }, { 22, "......7....7..r.", k46_1 }, { 17, "7..7..7.....7...", k46_2 }, { 45, "....6.....6...6.", k46_3 }, { 92, "8.8.8.t.8.8.8.8q", k46_4 }, { 98, "...6.........6..", k46_5 }, { 76, "8.........8.....", k46_6 }, { 79, "8...............................", k46_7 } } },
    { "Ice cold", "Glass percussion at half time", 8, 1.791f, 1, 1e-09f, { 0, 0, 0 }, g47, m47, { { 49, "8.5.8..58.5.8.r.", k47_0 }, { 44, "8.......5.......", k47_1 }, { 66, "........8.......", k47_2 }, { 50, "......7......7..", k47_3 }, { 51, "7..7..7...7.....", k47_4 }, { 91, "88888t8888888q88", k47_5 }, { 48, "............6...", k47_6 }, { 52, "..........6.....", k47_7 } } },
    { "Block party", "Buckets, claps and a cowbell in triplets", 8, 1.598f, 1, 1e-09f, { 0, 0, 0 }, g48, m48, { { 124, "8..8..8.8...8.t.", k48_0 }, { 67, "....8.......8...", k48_1 }, { 29, "8..5..8..5..8.5.", k48_2 }, { 37, "...6.....6.....6", k48_3 }, { 3, "5.55.55.5.55.5t5", k48_4 }, { 64, "..7...7...7...7.", k48_5 }, { 73, ".......7........", k48_6 }, { 105, "............7.77", k48_7 } } },
    { "Halftime ghosts", "Mostly space", 8, 1.976f, 1, 1e-09f, { 0, 0, 0 }, g49, m49, { { 23, "8.....5.........", k49_0 }, { 75, "........8.......", k49_1 }, { 126, "...4.4.....4.4r.", k49_2 }, { 97, "8.8.8.8t8.8.8.8q", k49_3 }, { 122, "....6.......6...", k49_4 }, { 88, "7.........5.....", k49_5 }, { 99, "..........7.....", k49_6 }, { 43, "..............7.", k49_7 } } },
    { "Amen in the attic", "A break made of boxes and boards", 9, 1.368f, 1, 0.1f, { 0, 0, 0 }, g50, m50, { { 24, "8.8.......88....", k50_0 }, { 25, "....8..5.5..8..5", k50_1 }, { 92, "8.8.8.8.8.8.8.8.", k50_2 }, { 126, ".5.5.5..5.5..5.5", k50_3 }, { 72, "...........8....", k50_4 }, { 42, "..............7.", k50_5 }, { 16, "..6.....6.......", k50_6 }, { 26, "8...............................", k50_7 } } },
    { "Jungle floor", "Congas chopped at speed", 9, 0.881f, 1, 1e-09f, { 0, 0, 0 }, g51, m51, { { 0, "8..7..7.8..7.7.7", k51_0 }, { 1, "..7.7..7..7.7r7.", k51_1 }, { 2, "....8.......8..r", k51_2 }, { 6, "8.........8.....", k51_3 }, { 55, "8484848484848484", k51_4 }, { 12, "..............7t", k51_5 }, { 31, "7..7..7.........", k51_6 }, { 27, ".5?.5?..5?.5?..5", k51_7 } } },
    { "Battle feet", "Footwork: toms and claps tumbling in threes", 9, 0.970f, 1, 1e-09f, { 0, 0, 0 }, g52, m52, { { 105, "8..8..8..8..8.8.", k52_0 }, { 106, "..7..7..7..7..77", k52_1 }, { 66, "........8.......", k52_2 }, { 97, "8888888888888888", k52_3 }, { 101, "......6.......6.", k52_4 }, { 103, "...6..6..6......", k52_5 }, { 3, "8.88.88.8.88.88.", k52_6 }, { 70, "....6.......6..6", k52_7 } } },
    { "Broken stairs", "Falls down them, lands on its feet", 9, 1.675f, 1, 0.35f, { 0, 0, 0 }, g53, m53, { { 14, "8...8.......8...", k53_0 }, { 71, "....8.......8...", k53_1 }, { 53, "8.............7.", k53_2 }, { 125, "..7..7....7..7..", k53_3 }, { 92, "8r8.8.8r8.8.8r8.", k53_4 }, { 26, "......6.........", k53_5 }, { 121, "..............7.", k53_6 }, { 76, "..........8.....", k53_7 } } },
    { "Footprints", "Brushes, boots and breath, very fast", 9, 1.483f, 1, 1e-09f, { 0, 0, 0 }, g54, m54, { { 76, "8.....8...8.....", k54_0 }, { 65, "....8.......8...", k54_1 }, { 60, "..6...6...6...6.", k54_2 }, { 92, "8585858585858585", k54_3 }, { 122, "8.......8.......", k54_4 }, { 74, "..........7..7..", k54_5 }, { 126, ".4.4..4..4.4..44", k54_6 }, { 64, "..............6.", k54_7 } } },
    { "Night shift", "A factory keeping time", 10, 1.195f, 1, 1e-09f, { 0, 0, 0 }, g55, m55, { { 114, "8.........8.....", k55_0 }, { 35, "....7.......7...", k55_1 }, { 95, "........7.......", k55_2 }, { 97, "8585858585858585", k55_3 }, { 34, "..............7.", k55_4 }, { 119, "..6..6....6..6..", k55_5 }, { 36, ".......6........", k55_6 }, { 115, "8...............", k55_7 } } },
    { "Scrapyard", "Everything is a drum if you hit it", 10, 1.116f, 1, 1e-09f, { 0, 0, 0 }, g56, m56, { { 39, "8...............", k56_0 }, { 37, "..7..7....7.7...", k56_1 }, { 38, "....8.......8...", k56_2 }, { 42, "..............7.", k56_3 }, { 43, "8.......8.......", k56_4 }, { 35, "7..7......7..7..", k56_5 }, { 93, ".5.55.5..5.55.5r", k56_6 }, { 124, "8.....8.8.......", k56_7 } } },
    { "Server room", "Relays, data and a hum", 10, 1.263f, 1, 1e-09f, { 0, 0, 0 }, g57, m57, { { 97, "8.88.8.88.88.8q.", k57_0 }, { 109, "......7.....7...", k57_1 }, { 91, "8888888888888t8q", k57_2 }, { 108, "8..7..7...8.....", k57_3 }, { 75, "....8.......8...", k57_4 }, { 112, "..........6.....", k57_5 }, { 115, "8.......8.......", k57_6 }, { 100, "....6...........", k57_7 } } },
    { "Clockmaker", "A hundred clocks, one of them right", 10, 3.582f, 1, 1e-09f, { 0, 0, 0 }, g58, m58, { { 90, "8.5.8.5.8.5.8.5.", k58_0 }, { 90, "7..5..7..5..", k58_1 }, { 33, "8....", k58_2 }, { 95, "............7...", k58_3 }, { 84, "6..5..4...5.....", k58_4 }, { 28, ".4.4.4.4", k58_5 }, { 116, "8...............................", k58_6 }, { 23, "8.......6.......", k58_7 } } },
    { "Steam", "Breath and pressure, slow pistons", 10, 1.245f, 1, 1e-09f, { 0, 0, 0 }, g59, m59, { { 115, "8.......8.......", k59_0 }, { 122, "....8.......8...", k59_1 }, { 63, "..6...6...6...6.", k59_2 }, { 34, "............8...", k59_3 }, { 99, "..........7..7..", k59_4 }, { 119, "7..7..7.........", k59_5 }, { 123, "........8.......", k59_6 }, { 97, "8.8.8.8.8.8.8.8r", k59_7 } } },
    { "Cave", "Drops and bowls in a very large hole", 11, 0.658f, 1, 1e-09f, { 0, 0, 0 }, g60, m60, { { 52, "8.....5...4.....", k60_0 }, { 118, "8...............................", k60_1 }, { 82, "........6.......", k60_2 }, { 125, "....6.....5.....", k60_3 }, { 41, "................8...............", k60_4 }, { 122, "..........5.....", k60_5 }, { 6, "8......6........", k60_6 }, { 48, "..............5.", k60_7 } } },
    { "Slow weather", "Long shapes that drift across", 11, 2.054f, 1, 1e-09f, { 0, 0, 0 }, g61, m61, { { 57, "8...............................", k61_0 }, { 9, "8.........5.....", k61_1 }, { 85, "8...................6...........", k61_2 }, { 46, "........7.......", k61_3 }, { 81, "8...............", k61_4 }, { 65, "....5.......5...", k61_5 }, { 120, "..............5.", k61_6 }, { 126, "..5..5....5..5..", k61_7 } } },
    { "Through the wall", "Next door is having a better time", 11, 1.227f, 1, 1e-09f, { 0, 0, 0 }, g62, m62, { { 76, "8...8...8...8...", k62_0 }, { 66, "....8.......8...", k62_1 }, { 0, "..7..7....7.7...", k62_2 }, { 114, "..........7.....", k62_3 }, { 96, "8...............", k62_4 }, { 26, "......5.........", k62_5 }, { 23, "............5.5.", k62_6 }, { 115, "8.......8.......", k62_7 } } },
    { "Insect choir", "Small, dry and everywhere at once", 11, 1.939f, 1, 1e-09f, { 0, 0, 0 }, g63, m63, { { 95, "8....5..", k63_0 }, { 100, "6.....", k63_1 }, { 63, "..7....", k63_2 }, { 98, "7..5.", k63_3 }, { 97, "8.5.5.5", k63_4 }, { 99, ".....6...", k63_5 }, { 104, "6..........", k63_6 }, { 92, "555", k63_7 } } },
    { "Inside the piano", "Strings, bolts and the lid", 11, 1.753f, 1, 1e-09f, { 0, 0, 0 }, g64, m64, { { 88, "8.....6...5.....", k64_0 }, { 87, "..5..7....5.....", k64_1 }, { 116, "........7.......", k64_2 }, { 72, "....7.......7...", k64_3 }, { 117, "..............7.", k64_4 }, { 28, "7.5.7.55.7.5.7.5", k64_5 }, { 126, ".5.5..5..5.5..5.", k64_6 }, { 111, "......6.........", k64_7 } } },
    { "Gamelan hour", "Bars that answer each other", 12, 1.758f, 1, 1e-09f, { 0, 0, 0 }, g65, m65, { { 86, "8...5...8...5...", k65_0 }, { 86, "..7...7...7.7...", k65_1 }, { 86, ".....6.......6..", k65_2 }, { 41, "8...............................", k65_3 }, { 82, "..........5.....", k65_4 }, { 19, "8..6..8...6.....", k65_5 }, { 18, "....7.......7...", k65_6 }, { 55, "..5...5...5...5.", k65_7 } } },
    { "Thumb piano", "A little tune that never quite ends", 12, 2.266f, 1, 1e-09f, { 0, 0, 0 }, g66, m66, { { 83, "8.....6.....", k66_0 }, { 83, "..7.....6...", k66_1 }, { 83, "....7..6..", k66_2 }, { 83, ".....6......7...", k66_3 }, { 54, "84848484", k66_4 }, { 14, "8.....8...8.....", k66_5 }, { 69, "....7.......7...", k66_6 }, { 83, "........................7...5...", k66_7 } } },
    { "Steel sunrise", "Pans and congas by the water", 12, 1.615f, 1, 0.1f, { 0, 0, 0 }, g67, m67, { { 40, "8..6..8...6..6..", k67_0 }, { 40, "..7..7....7.7...", k67_1 }, { 40, "......6.......6.", k67_2 }, { 0, "8.....7...7.....", k67_3 }, { 1, "...6.6.....6.6..", k67_4 }, { 56, "8485848584858485", k67_5 }, { 15, "8..8..8...8.8...", k67_6 }, { 32, "..8...8...8...8.", k67_7 } } },
    { "Glass garden", "Bells, bowls and glass in one key", 12, 3.267f, 1, 1e-09f, { 0, 0, 0 }, g68, m68, { { 44, "8.......6.......", k68_0 }, { 78, "..6..5....6.....", k68_1 }, { 82, "....7.......5...", k68_2 }, { 84, "......5..4.5....", k68_3 }, { 52, "..........6.....", k68_4 }, { 92, "75757575", k68_5 }, { 81, "8...............................", k68_6 }, { 45, "....5.......5..5", k68_7 } } },
    { "Log line", "Log drums with a walking bass", 12, 1.275f, 1, 0.2f, { 0, 0, 0 }, g69, m69, { { 19, "8..7..8.........", k69_0 }, { 19, "..........8..7..", k69_1 }, { 19, "......7.......7.", k69_2 }, { 22, "....8.......8...", k69_3 }, { 55, "8484848484848484", k69_4 }, { 18, "..6..6....6.....", k69_5 }, { 27, ".......6.......6", k69_6 }, { 126, ".4..4..4.4..4..4", k69_7 } } },
    { "Blank table", "Eight plain sounds and no loop, to start from", 5, 1.000f, 1, 1e-09f, { 0, 0, 0 }, g70, m70, { { 0, "........", k70_0 }, { 4, "........", k70_1 }, { 16, "........", k70_2 }, { 29, "........", k70_3 }, { 54, "........", k70_4 }, { 66, "........", k70_5 }, { 32, "........", k70_6 }, { 101, "........", k70_7 } } },
}; constexpr int NumKits = 71;

inline void setName (char* to, const char* n) { int i = 0; for (; n[i] && i < 23; ++i) to[i] = n[i]; for (; i < 24; ++i) to[i] = 0; }
inline void useSound (State& s, int pad, int i) { const Sound& q = kSound[clampi (i, 0, NumSounds - 1)]; const float lv = s.v[pad][Level], pn = s.v[pad][Pan]; for (int k = 0; k < NP; ++k) s.v[pad][k] = kPar[k].def; s.v[pad][Level] = lv; s.v[pad][Pan] = pn; s.body[pad] = 0; for (const float* f = q.set; f[0] >= 0; f += 2) { if ((int) f[0] == NP) s.body[pad] = f[1]; else s.v[pad][(int) f[0]] = f[1]; } s.trim[pad] = q.trim; setName (s.name[pad], q.name); }
inline Step stepOf (char c) { Step q; if (c >= '1' && c <= '9') q.vel = (unsigned char) ((c - '0') * 14); else if (c == 'r' || c == 't' || c == 'q') { q.vel = 96; q.roll = c == 'r' ? 2 : c == 't' ? 3 : 4; } else if (c == '?') { q.vel = 62; q.chance = 50; } else if (c == 'S' || c == 's') { q.vel = c == 'S' ? 112 : 74; q.art = StSlap; } else if (c == 'M' || c == 'm') { q.vel = c == 'M' ? 104 : 78; q.art = StMuted; } else if (c == 'i') { q.vel = 84; q.art = StTip; } else if (c == 'F' || c == 'f') { q.vel = c == 'F' ? 112 : 80; q.roll = 2; q.art = StSlap; } return q; }
inline void useKit (State& s, int i) { const Kit& q = kKit[clampi (i, 0, NumKits - 1)]; s = State(); for (int p = 0; p < Pads; ++p) { const Lane& l = q.l[p]; useSound (s, p, l.sound); for (const float* f = l.set; f[0] >= 0; f += 2) { if ((int) f[0] == NP) s.body[p] = f[1]; else s.v[p][(int) f[0]] = f[1]; } int n = 0; for (; l.steps[n] && n < Steps; ++n) s.p.s[p][n] = stepOf (l.steps[n]); s.p.len[p] = (unsigned char) (n ? n : 16); } for (const float* f = q.glo; f[0] >= 0; f += 2) s.g[(int) f[0]] = f[1]; for (const float* f = q.mac; f[0] >= 0; f += 2) s.m[(int) f[0]] = f[1]; for (int p = 0; p < Pads; ++p) s.trim[p] *= q.trim; s.p.rate = q.rate; s.p.swing = q.swing; for (int k = 0; k < 3; ++k) s.rec[k] = q.rec[k]; s.p.seed = (unsigned) i + 1; }
} // namespace cl
