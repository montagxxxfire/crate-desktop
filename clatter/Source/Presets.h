// Written by Presets/gen.py
#pragma once
#include "Engine.h"
namespace cl
{
struct Sound { const char* name; const char* hint; int group; float trim; const float* set; };      // set: which setting, its value, and so on, then -1
struct Lane { int sound; const char* steps; const float* set; }; struct Kit { const char* name; const char* hint; int group; float trim; int rate; float swing; const float* glo; const float* mac; Lane l[Pads]; };
static const char* const kSoundGroup[] = { "Skins", "Woods", "Metals", "Glass", "Shakers", "Claps and snaps", "Bells and bars", "Clicks and ticks", "Zaps and blips", "Odd objects" }; constexpr int SoundGroups = 10;
static const char* const kKitGroup[] = { "Hands", "Shakers and tops", "House and garage", "Trap and drill", "Breaks and footwork", "Metal and machines", "Strange and slow", "Melodic" }; constexpr int KitGroups = 8;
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
}; constexpr int NumSounds = 127;
static const float g0[] = { 8, 0.35f, 10, 0.7f, -1 };
static const float m0[] = { -1 };
static const float k0_0[] = { 39, -0.2f, -1 };
static const float k0_1[] = { 39, 0.15f, -1 };
static const float k0_2[] = { 39, 0.1f, -1 };
static const float k0_3[] = { 39, -0.1f, -1 };
static const float k0_4[] = { 39, 0.5f, 38, 0.55f, -1 };
static const float k0_5[] = { 39, -0.5f, 38, 0.5f, 40, 0.4f, 41, 3, -1 };
static const float k0_6[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k0_7[] = { 39, -0.35f, 38, 0.3f, -1 };
static const float g1[] = { 8, 0.45f, -1 };
static const float m1[] = { -1 };
static const float k1_0[] = { -1 };
static const float k1_1[] = { 39, 0.2f, -1 };
static const float k1_2[] = { 39, -0.15f, 38, 0.6f, -1 };
static const float k1_3[] = { 39, 0.4f, -1 };
static const float k1_4[] = { 39, 0.55f, 38, 0.4f, -1 };
static const float k1_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k1_6[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k1_7[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float g2[] = { 8, 0.4f, -1 };
static const float m2[] = { -1 };
static const float k2_0[] = { -1 };
static const float k2_1[] = { 39, -0.2f, -1 };
static const float k2_2[] = { 39, 0.2f, -1 };
static const float k2_3[] = { 39, 0.1f, -1 };
static const float k2_4[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k2_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k2_6[] = { 39, -0.3f, -1 };
static const float k2_7[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float g3[] = { 8, 0.5f, 10, 0.8f, -1 };
static const float m3[] = { -1 };
static const float k3_0[] = { 39, -0.2f, -1 };
static const float k3_1[] = { 39, 0.2f, -1 };
static const float k3_2[] = { 39, 0.1f, -1 };
static const float k3_3[] = { -1 };
static const float k3_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k3_5[] = { 39, -0.4f, 38, 0.35f, 44, 0.5f, -1 };
static const float k3_6[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k3_7[] = { 39, 0.4f, -1 };
static const float g4[] = { 8, 0.2f, 10, 0.5f, -1 };
static const float m4[] = { -1 };
static const float k4_0[] = { -1 };
static const float k4_1[] = { 39, 0.15f, -1 };
static const float k4_2[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k4_3[] = { 39, -0.4f, 38, 0.45f, -1 };
static const float k4_4[] = { 39, 0.35f, 38, 0.5f, -1 };
static const float k4_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k4_6[] = { 39, 0.3f, 38, 0.3f, -1 };
static const float k4_7[] = { 39, -0.1f, -1 };
static const float g5[] = { 8, 0.3f, -1 };
static const float m5[] = { -1 };
static const float k5_0[] = { -1 };
static const float k5_1[] = { 39, 0.1f, -1 };
static const float k5_2[] = { 39, 0, 38, 0.5f, -1 };
static const float k5_3[] = { 39, -0.2f, -1 };
static const float k5_4[] = { 39, 0.4f, 38, 0.45f, -1 };
static const float k5_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k5_6[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float k5_7[] = { 39, 0, 38, 0.5f, -1 };
static const float g6[] = { 10, 0.4f, -1 };
static const float m6[] = { -1 };
static const float k6_0[] = { 39, -0.3f, 40, 0.6f, 41, 4, -1 };
static const float k6_1[] = { 39, 0.3f, 40, 0.5f, 41, 3, 42, 1, -1 };
static const float k6_2[] = { 39, 0.5f, -1 };
static const float k6_3[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k6_4[] = { 39, -0.5f, -1 };
static const float k6_5[] = { 39, 0, 38, 0.4f, 40, 0.8f, 41, 6, -1 };
static const float k6_6[] = { 39, 0.2f, -1 };
static const float k6_7[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float g7[] = { 10, 0.4f, -1 };
static const float m7[] = { -1 };
static const float k7_0[] = { 39, 0, 38, 0.6f, -1 };
static const float k7_1[] = { 39, -0.3f, -1 };
static const float k7_2[] = { 39, 0.4f, 38, 0.6f, 40, 0.5f, 41, 4, -1 };
static const float k7_3[] = { 39, 0, 38, 0.5f, -1 };
static const float k7_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k7_5[] = { 39, 0, 38, 0.5f, -1 };
static const float k7_6[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k7_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g8[] = { 10, 0.5f, -1 };
static const float m8[] = { -1 };
static const float k8_0[] = { 39, -0.4f, -1 };
static const float k8_1[] = { 39, 0.4f, 38, 0.6f, -1 };
static const float k8_2[] = { 39, 0.1f, -1 };
static const float k8_3[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k8_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k8_5[] = { 39, 0.2f, 38, 0.35f, -1 };
static const float k8_6[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k8_7[] = { 39, 0, 38, 0.35f, 40, 0.9f, 41, 7, -1 };
static const float g9[] = { 8, 0.6f, 10, 0.8f, 1, 0.5f, -1 };
static const float m9[] = { 7, 0.4f, -1 };
static const float k9_0[] = { 39, 0, 38, 0.6f, 40, 0.7f, 41, 1, -1 };
static const float k9_1[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k9_2[] = { 39, -0.5f, 38, 0.4f, 12, 81, -1 };
static const float k9_3[] = { 39, 0.2f, 38, 0.5f, -1 };
static const float k9_4[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k9_5[] = { 39, 0.4f, 38, 0.35f, -1 };
static const float k9_6[] = { 39, -0.1f, 38, 0.4f, -1 };
static const float k9_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g10[] = { 8, 0.3f, 0, 6, 1, 0.5f, 4, 4, -1 };
static const float m10[] = { -1 };
static const float k10_0[] = { 39, -0.2f, -1 };
static const float k10_1[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k10_2[] = { -1 };
static const float k10_3[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k10_4[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k10_5[] = { 39, 0.5f, 38, 0.3f, 43, 0.5f, -1 };
static const float k10_6[] = { 39, 0.1f, -1 };
static const float k10_7[] = { 39, -0.5f, 38, 0.3f, 43, 0.6f, -1 };
static const float g11[] = { 8, 0.25f, 0, 7, -1 };
static const float m11[] = { -1 };
static const float k11_0[] = { -1 };
static const float k11_1[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k11_2[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k11_3[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k11_4[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k11_5[] = { 39, 0.5f, 38, 0.4f, 43, 0.4f, -1 };
static const float k11_6[] = { 39, -0.1f, -1 };
static const float k11_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g12[] = { 8, 0.35f, -1 };
static const float m12[] = { -1 };
static const float k12_0[] = { 39, 0.3f, 38, 0.4f, -1 };
static const float k12_1[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k12_2[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k12_3[] = { 39, -0.2f, 38, 0.7f, -1 };
static const float k12_4[] = { 38, 0.6f, -1 };
static const float k12_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k12_6[] = { 39, 0, 38, 0.6f, -1 };
static const float k12_7[] = { 39, -0.5f, 38, 0.2f, -1 };
static const float g13[] = { 0, 5, 1, 0.65f, 2, 0.35f, 3, 0.5f, 4, 8, 5, 50, 8, 0.45f, -1 };
static const float m13[] = { -1 };
static const float k13_0[] = { 38, 0.6f, 43, 0.2f, -1 };
static const float k13_1[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k13_2[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k13_3[] = { 39, 0.4f, 38, 0.5f, 43, 0.7f, -1 };
static const float k13_4[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k13_5[] = { 39, -0.1f, 38, 0.4f, -1 };
static const float k13_6[] = { 39, -0.4f, 38, 0.35f, 43, 0.7f, -1 };
static const float k13_7[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float g14[] = { 13, 0.9f, -1 };
static const float m14[] = { -1 };
static const float k14_0[] = { 40, 1, 41, 3, 42, 0, 38, 0.6f, -1 };
static const float k14_1[] = { 40, 0.9f, 41, 6, 42, 2, 38, 0.5f, -1 };
static const float k14_2[] = { 40, 1, 42, 3, 38, 0.35f, -1 };
static const float k14_3[] = { 40, 1, 41, 2, 42, 4, 38, 0.35f, -1 };
static const float k14_4[] = { 38, 0.6f, -1 };
static const float k14_5[] = { 40, 0.7f, 41, 4, 42, 1, -1 };
static const float k14_6[] = { 40, 1, 41, 5, 38, 0.5f, -1 };
static const float k14_7[] = { 40, 1, 42, 3, 38, 0.5f, -1 };
static const float g15[] = { 8, 0.3f, -1 };
static const float m15[] = { -1 };
static const float k15_0[] = { -1 };
static const float k15_1[] = { 39, 0.25f, 38, 0.6f, -1 };
static const float k15_2[] = { 39, -0.3f, 38, 0.6f, -1 };
static const float k15_3[] = { 39, 0.45f, 38, 0.5f, -1 };
static const float k15_4[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k15_5[] = { 39, -0.45f, 38, 0.5f, -1 };
static const float k15_6[] = { 38, 0.6f, -1 };
static const float k15_7[] = { 39, 0.1f, 38, 0.25f, -1 };
static const float g16[] = { 8, 0.5f, 0, 6, -1 };
static const float m16[] = { -1 };
static const float k16_0[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k16_1[] = { 39, -0.3f, 38, 0.35f, -1 };
static const float k16_2[] = { -1 };
static const float k16_3[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k16_4[] = { 39, -0.2f, 38, 0.7f, -1 };
static const float k16_5[] = { 39, 0, 38, 0.5f, -1 };
static const float k16_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k16_7[] = { 39, 0.2f, 38, 0.5f, 43, 0.5f, -1 };
static const float g17[] = { 8, 0.3f, -1 };
static const float m17[] = { -1 };
static const float k17_0[] = { -1 };
static const float k17_1[] = { 38, 0.7f, -1 };
static const float k17_2[] = { 39, 0.3f, 38, 0.35f, -1 };
static const float k17_3[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k17_4[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k17_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k17_6[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k17_7[] = { 39, 0, 38, 0.6f, -1 };
static const float g18[] = { 8, 0.55f, 10, 0.7f, -1 };
static const float m18[] = { -1 };
static const float k18_0[] = { -1 };
static const float k18_1[] = { 38, 0.7f, -1 };
static const float k18_2[] = { 39, 0.2f, -1 };
static const float k18_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k18_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k18_5[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k18_6[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k18_7[] = { 39, -0.5f, 38, 0.35f, -1 };
static const float g19[] = { 11, 0.5f, 12, 0.2f, -1 };
static const float m19[] = { -1 };
static const float k19_0[] = { -1 };
static const float k19_1[] = { 39, 0.05f, -1 };
static const float k19_2[] = { 39, 0.2f, 38, 0.7f, -1 };
static const float k19_3[] = { 39, -0.1f, -1 };
static const float k19_4[] = { 39, -0.2f, -1 };
static const float k19_5[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k19_6[] = { 39, -0.4f, 38, 0.4f, -1 };
static const float k19_7[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float g20[] = { 11, 0.5f, 8, 0.3f, -1 };
static const float m20[] = { -1 };
static const float k20_0[] = { 39, -0.2f, -1 };
static const float k20_1[] = { 39, 0.2f, -1 };
static const float k20_2[] = { -1 };
static const float k20_3[] = { -1 };
static const float k20_4[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k20_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k20_6[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k20_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g21[] = { 11, 0.5f, 8, 0.2f, -1 };
static const float m21[] = { -1 };
static const float k21_0[] = { -1 };
static const float k21_1[] = { 39, 0.25f, 38, 0.7f, -1 };
static const float k21_2[] = { 38, 0.8f, -1 };
static const float k21_3[] = { 39, -0.2f, 38, 0.4f, -1 };
static const float k21_4[] = { 39, 0.4f, 38, 0.35f, -1 };
static const float k21_5[] = { 39, -0.4f, 38, 0.35f, -1 };
static const float k21_6[] = { 39, -0.1f, 38, 0.5f, -1 };
static const float k21_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g22[] = { 11, 0.45f, -1 };
static const float m22[] = { -1 };
static const float k22_0[] = { -1 };
static const float k22_1[] = { 38, 0.8f, -1 };
static const float k22_2[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k22_3[] = { 39, -0.4f, 38, 0.6f, -1 };
static const float k22_4[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k22_5[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k22_6[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k22_7[] = { -1 };
static const float g23[] = { 8, 0.35f, -1 };
static const float m23[] = { -1 };
static const float k23_0[] = { -1 };
static const float k23_1[] = { 38, 0.9f, -1 };
static const float k23_2[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k23_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k23_4[] = { 39, -0.4f, 38, 0.3f, -1 };
static const float k23_5[] = { 39, 0.3f, 38, 0.6f, -1 };
static const float k23_6[] = { 39, 0.1f, -1 };
static const float k23_7[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float g24[] = { 8, 0.6f, 10, 0.7f, 12, 0.3f, 11, 0.5f, 4, 5, 5, 48, -1 };
static const float m24[] = { -1 };
static const float k24_0[] = { -1 };
static const float k24_1[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k24_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k24_3[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k24_4[] = { 39, -0.2f, 38, 0.35f, 43, 0.4f, -1 };
static const float k24_5[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k24_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k24_7[] = { 38, 0.5f, -1 };
static const float g25[] = { 12, 0.35f, 11, 0.5f, 8, 0.4f, -1 };
static const float m25[] = { -1 };
static const float k25_0[] = { 38, 0.6f, -1 };
static const float k25_1[] = { 39, 0.35f, 38, 0.6f, -1 };
static const float k25_2[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k25_3[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k25_4[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k25_5[] = { 39, 0.1f, 38, 0.6f, -1 };
static const float k25_6[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k25_7[] = { -1 };
static const float g26[] = { 4, 2, 5, 72, 3, 0.7f, 0, 8, 1, 0.6f, -1 };
static const float m26[] = { -1 };
static const float k26_0[] = { 39, -0.3f, -1 };
static const float k26_1[] = { 39, 0.4f, 38, 0.5f, -1 };
static const float k26_2[] = { 39, 0.1f, 38, 0.5f, 40, 0.9f, 41, 7, 42, 2, -1 };
static const float k26_3[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k26_4[] = { 38, 0.7f, -1 };
static const float k26_5[] = { 39, 0.5f, 38, 0.25f, 43, 0.5f, -1 };
static const float k26_6[] = { 38, 0.6f, -1 };
static const float k26_7[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float g27[] = { 8, 0.3f, -1 };
static const float m27[] = { -1 };
static const float k27_0[] = { 39, -0.3f, -1 };
static const float k27_1[] = { 39, 0.4f, 2, 88, 38, 0.5f, -1 };
static const float k27_2[] = { 39, 0.6f, 38, 0.25f, -1 };
static const float k27_3[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k27_4[] = { 39, 0.2f, 38, 0.35f, -1 };
static const float k27_5[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k27_6[] = { 39, -0.1f, 38, 0.3f, -1 };
static const float k27_7[] = { 38, 0.6f, -1 };
static const float g28[] = { 8, 0.7f, 10, 0.8f, 9, 0.3f, -1 };
static const float m28[] = { -1 };
static const float k28_0[] = { 38, 0.9f, -1 };
static const float k28_1[] = { 39, 0.2f, 38, 0.6f, -1 };
static const float k28_2[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k28_3[] = { 39, 0.3f, 38, 0.35f, -1 };
static const float k28_4[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k28_5[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k28_6[] = { 39, -0.3f, 38, 0.5f, -1 };
static const float k28_7[] = { 39, 0, 38, 0.4f, -1 };
static const float g29[] = { 8, 0.95f, 10, 1, 9, 0.3f, 0, 4, 1, 0.6f, 4, 6, 5, 62, 3, 0.6f, -1 };
static const float m29[] = { 6, 0.25f, -1 };
static const float k29_0[] = { 39, 0.4f, 38, 0.5f, 43, 0.5f, -1 };
static const float k29_1[] = { 38, 0.5f, -1 };
static const float k29_2[] = { 39, -0.4f, 38, 0.35f, -1 };
static const float k29_3[] = { 39, -0.2f, 38, 0.5f, -1 };
static const float k29_4[] = { 38, 0.4f, -1 };
static const float k29_5[] = { 39, 0.5f, 38, 0.35f, -1 };
static const float k29_6[] = { 38, 0.7f, -1 };
static const float k29_7[] = { 39, -0.5f, 38, 0.3f, -1 };
static const float g30[] = { 8, 0.85f, 10, 0.9f, 9, 0.4f, 0, 3, 1, 0.5f, -1 };
static const float m30[] = { -1 };
static const float k30_0[] = { 40, 0.9f, 41, 0, 38, 0.5f, -1 };
static const float k30_1[] = { 38, 0.8f, -1 };
static const float k30_2[] = { 39, 0.3f, 38, 0.35f, 40, 0.5f, 41, 1, -1 };
static const float k30_3[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k30_4[] = { 39, 0.1f, 38, 0.35f, -1 };
static const float k30_5[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k30_6[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k30_7[] = { 38, 0.6f, -1 };
static const float g31[] = { 8, 0.5f, 9, 0.15f, -1 };
static const float m31[] = { -1 };
static const float k31_0[] = { 33, 0.45f, -1 };
static const float k31_1[] = { 33, 0.5f, 38, 0.7f, -1 };
static const float k31_2[] = { 39, -0.3f, 33, 0.5f, -1 };
static const float k31_3[] = { 39, 0.3f, 38, 0.5f, 33, 0.5f, -1 };
static const float k31_4[] = { 38, 0.7f, -1 };
static const float k31_5[] = { 39, 0.5f, 38, 0.5f, -1 };
static const float k31_6[] = { 39, -0.4f, 38, 0.6f, -1 };
static const float k31_7[] = { 38, 0.5f, -1 };
static const float g32[] = { 8, 0.45f, 4, 3, 5, 84, 3, 0.7f, -1 };
static const float m32[] = { 7, 0.3f, -1 };
static const float k32_0[] = { 39, -0.5f, 38, 0.5f, 2, 88, -1 };
static const float k32_1[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k32_2[] = { 39, 0.2f, 38, 0.4f, 40, 0.8f, 41, 3, 42, 4, -1 };
static const float k32_3[] = { 39, -0.2f, 38, 0.6f, -1 };
static const float k32_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k32_5[] = { 39, -0.4f, 38, 0.5f, -1 };
static const float k32_6[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float k32_7[] = { 39, 0, 38, 0.35f, 40, 1, 41, 8, 42, 5, -1 };
static const float g33[] = { 8, 0.55f, 10, 0.7f, 4, 7, 5, 57, -1 };
static const float m33[] = { -1 };
static const float k33_0[] = { 38, 0.6f, -1 };
static const float k33_1[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k33_2[] = { 39, -0.3f, 38, 0.4f, -1 };
static const float k33_3[] = { 38, 0.7f, -1 };
static const float k33_4[] = { 39, 0.3f, 38, 0.5f, -1 };
static const float k33_5[] = { 39, -0.5f, 38, 0.5f, -1 };
static const float k33_6[] = { 38, 0.7f, -1 };
static const float k33_7[] = { 39, 0.1f, 38, 0.5f, -1 };
static const float g34[] = { 8, 0.55f, 10, 0.7f, -1 };
static const float m34[] = { -1 };
static const float k34_0[] = { 39, -0.3f, 38, 0.45f, -1 };
static const float k34_1[] = { 39, 0.3f, 38, 0.4f, 2, 70, -1 };
static const float k34_2[] = { 39, 0.1f, 38, 0.4f, 2, 74, -1 };
static const float k34_3[] = { 38, 0.4f, -1 };
static const float k34_4[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k34_5[] = { 39, -0.1f, 38, 0.6f, -1 };
static const float k34_6[] = { 39, 0.2f, 38, 0.5f, -1 };
static const float k34_7[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float g35[] = { 8, 0.35f, 0, 7, 1, 0.4f, -1 };
static const float m35[] = { -1 };
static const float k35_0[] = { 39, -0.2f, 38, 0.55f, 2, 57, -1 };
static const float k35_1[] = { 39, 0.2f, 38, 0.5f, 2, 64, -1 };
static const float k35_2[] = { 39, 0.35f, 38, 0.45f, 2, 69, -1 };
static const float k35_3[] = { 39, -0.35f, 38, 0.4f, 2, 72, -1 };
static const float k35_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k35_5[] = { 38, 0.7f, -1 };
static const float k35_6[] = { 38, 0.5f, -1 };
static const float k35_7[] = { 39, 0, 38, 0.4f, 2, 76, -1 };
static const float g36[] = { 8, 0.4f, 0, 6, -1 };
static const float m36[] = { -1 };
static const float k36_0[] = { 39, -0.2f, 38, 0.5f, 2, 60, -1 };
static const float k36_1[] = { 39, 0.25f, 38, 0.45f, 2, 67, -1 };
static const float k36_2[] = { 39, 0.1f, 38, 0.45f, 2, 76, -1 };
static const float k36_3[] = { 39, -0.15f, -1 };
static const float k36_4[] = { 39, 0.15f, 38, 0.7f, -1 };
static const float k36_5[] = { 39, -0.5f, 38, 0.4f, -1 };
static const float k36_6[] = { 39, 0.5f, 38, 0.3f, -1 };
static const float k36_7[] = { 39, 0.4f, 38, 0.15f, -1 };
static const float g37[] = { 8, 0.7f, 10, 0.8f, 4, 3, 5, 69, 1, 0.5f, -1 };
static const float m37[] = { -1 };
static const float k37_0[] = { 39, -0.4f, 38, 0.35f, 2, 76, -1 };
static const float k37_1[] = { 39, 0.4f, 38, 0.25f, 2, 88, -1 };
static const float k37_2[] = { 39, 0.1f, 38, 0.35f, 2, 69, -1 };
static const float k37_3[] = { 39, -0.2f, 38, 0.35f, 2, 81, -1 };
static const float k37_4[] = { 39, 0.5f, 38, 0.4f, 12, 76, -1 };
static const float k37_5[] = { 39, 0, 38, 0.4f, -1 };
static const float k37_6[] = { 38, 0.35f, 2, 57, -1 };
static const float k37_7[] = { 39, -0.5f, 38, 0.4f, 2, 64, -1 };
static const float g38[] = { 8, 0.3f, -1 };
static const float m38[] = { -1 };
static const float k38_0[] = { 2, 45, -1 };
static const float k38_1[] = { 2, 48, -1 };
static const float k38_2[] = { 39, 0.2f, 2, 52, 38, 0.7f, -1 };
static const float k38_3[] = { 38, 0.6f, -1 };
static const float k38_4[] = { 39, 0.4f, 38, 0.4f, -1 };
static const float k38_5[] = { 39, -0.35f, 38, 0.5f, -1 };
static const float k38_6[] = { 39, 0.5f, 38, 0.4f, -1 };
static const float k38_7[] = { 38, 0.6f, -1 };
static const float g39[] = { -1 };
static const float m39[] = { -1 };
static const float k39_0[] = { -1 };
static const float k39_1[] = { -1 };
static const float k39_2[] = { -1 };
static const float k39_3[] = { -1 };
static const float k39_4[] = { -1 };
static const float k39_5[] = { -1 };
static const float k39_6[] = { -1 };
static const float k39_7[] = { -1 };
static const Kit kKit[] = {
    { "Courtyard", "Congas, bongos and a shaker, all in one circle", 0, 1.727f, 1, 1e-09f, g0, m0, { { 0, "..............7.", k0_0 }, { 1, "....7.......7.7.", k0_1 }, { 2, "..6.......6..6..", k0_2 }, { 3, "4..4.4..4..4....", k0_3 }, { 4, "6.454.56.454.545", k0_4 }, { 54, "8364836483648365", k0_5 }, { 15, "8..8..8...8.8...", k0_6 }, { 29, "7...7...7...7...", k0_7 } } },
    { "Night market", "Djembes and bells, leaning forward", 0, 1.565f, 1, 0.2f, g1, m1, { { 6, "8.....8...8.....", k1_0 }, { 7, "...7.7...7.7..7.", k1_1 }, { 71, "....7.......7..5", k1_2 }, { 8, "..........7.....", k1_3 }, { 30, "8.5.8.55", k1_4 }, { 31, "..7...7.", k1_5 }, { 55, "64646464", k1_6 }, { 68, "............6.6.", k1_7 } } },
    { "Six by eight", "Rolls round in threes", 0, 0.889f, 2, 1e-09f, g2, m2, { { 6, "8.....5.....", k2_0 }, { 0, "..7..7..7.57", k2_1 }, { 1, "....6.6...6.", k2_2 }, { 2, "...8.....8..", k2_3 }, { 30, "8.8.88.8.8.8", k2_4 }, { 56, "844844844844", k2_5 }, { 14, "......6.....", k2_6 }, { 27, ".5?.5?.5?.5?", k2_7 } } },
    { "Tabla circle", "Fast fingers, two drums", 0, 1.213f, 1, 1e-09f, g3, m3, { { 11, "8.....6.8...6...", k3_0 }, { 10, "..8.8..8..8.8t8.", k3_1 }, { 126, ".4.4.44..4.4..44", k3_2 }, { 9, "8...............", k3_3 }, { 69, "............6...", k3_4 }, { 82, "7...............................", k3_5 }, { 55, "..5...5...5...5.", k3_6 }, { 15, "................", k3_7 } } },
    { "Kitchen table", "Whatever was in reach", 0, 2.268f, 1, 0.3f, g4, m4, { { 14, "8..5..8...5.....", k4_0 }, { 23, "....8.......8...", k4_1 }, { 45, "..6...6..6...6..", k4_2 }, { 28, "535353535353535r", k4_3 }, { 62, "6.4.6.4.6.4.6.4.", k4_4 }, { 47, ".......6.......6", k4_5 }, { 44, "8...............", k4_6 }, { 72, "........8.......", k4_7 } } },
    { "Campfire", "Claps, a box and somebody humming", 0, 1.753f, 1, 0.15f, g5, m5, { { 24, "8.....8...8.....", k5_0 }, { 25, "....8.......8..4", k5_1 }, { 67, "....6.......6...", k5_2 }, { 126, "..4..4...4.4..4.", k5_3 }, { 54, "7474747474747474", k5_4 }, { 69, "..........6.....", k5_5 }, { 83, "6.......5..4....", k5_6 }, { 76, "8.......8.......", k5_7 } } },
    { "Seed and bead", "Nothing but shakers, moving", 1, 1.659f, 1, 1e-09f, g6, m6, { { 54, "8364836483648364", k6_0 }, { 56, "..7...7...7...7.", k6_1 }, { 55, "4.4.4.4.4.4.4.4.", k6_2 }, { 58, "....7.......7...", k6_3 }, { 61, "6..6..6.6..6..6.", k6_4 }, { 92, "888888888888888t", k6_5 }, { 60, ".......6.......6", k6_6 }, { 59, "8...............", k6_7 } } },
    { "Tops for anything", "Ticks and shakes that stay out of the way", 1, 2.464f, 1, 1e-09f, g7, m7, { { 92, "858585858585858r", k7_0 }, { 54, "..7...7...7...7.", k7_1 }, { 91, "8..8..8...8.8...", k7_2 }, { 70, "....8.......8...", k7_3 }, { 90, ".5.5.5.5.5.5.5.5", k7_4 }, { 96, "8...............", k7_5 }, { 63, "............7...", k7_6 }, { 97, "......5.......5.", k7_7 } } },
    { "Five against four", "Every lane is its own length", 1, 1.798f, 1, 1e-09f, g8, m8, { { 55, "8.4.5", k8_0 }, { 54, "74547454", k8_1 }, { 92, "8..", k8_2 }, { 27, "7..5..4", k8_3 }, { 33, "8....5.", k8_4 }, { 15, "8.....8....", k8_5 }, { 125, "7.........7..", k8_6 }, { 92, "8585", k8_7 } } },
    { "Rain on the roof", "Loose, light and everywhere", 1, 3.692f, 1, 1e-09f, g9, m9, { { 57, "8...............................", k9_0 }, { 52, "..5...4....6..", k9_1 }, { 52, "...5....3...6...", k9_2 }, { 96, "6...6...", k9_3 }, { 92, "??5??5??", k9_4 }, { 49, "..........6.....", k9_5 }, { 60, "....5.......5...", k9_6 }, { 51, "7.....6.........", k9_7 } } },
    { "Warehouse one", "Rolling, with metal round the edges", 2, 1.555f, 1, 0.15f, g10, m10, { { 106, "..7..7....7..7..", k10_0 }, { 17, "......7.......7.", k10_1 }, { 66, "....8.......8...", k10_2 }, { 54, "8385838583858385", k10_3 }, { 56, "..8...8...8...8.", k10_4 }, { 36, "...........6....", k10_5 }, { 126, ".4..4..4.4..4..4", k10_6 }, { 103, ".......7........", k10_7 } } },
    { "Two step", "Skips where you expect it to land", 2, 2.539f, 1, 0.55f, g11, m11, { { 69, "....8.......8...", k11_0 }, { 22, "...7..7....7..7.", k11_1 }, { 54, "8.48.48.48.48.4.", k11_2 }, { 92, "..8...8...8..r8.", k11_3 }, { 16, ".......6......6.", k11_4 }, { 45, "..........6.....", k11_5 }, { 126, "4..4.....4..4...", k11_6 }, { 99, "......7.........", k11_7 } } },
    { "Sunday disco", "Cowbell, tambourine, congas", 2, 1.413f, 1, 1e-09f, g12, m12, { { 29, "8.5.8.55.5.58.5.", k12_0 }, { 58, "..8...8...8...8.", k12_1 }, { 1, "7..7..7.7.7..7.7", k12_2 }, { 0, "......7.......77", k12_3 }, { 67, "....8.......8...", k12_4 }, { 54, "8484848484848484", k12_5 }, { 105, "..............7r", k12_6 }, { 32, "8.......5.......", k12_7 } } },
    { "Basement", "Low light, dub echo", 2, 2.499f, 1, 0.25f, g13, m13, { { 66, "....7.......7...", k13_0 }, { 18, "7..7..7...7.7...", k13_1 }, { 55, "..6...6...6...6.", k13_2 }, { 37, "..........7.....", k13_3 }, { 98, ".5...5...5.5...5", k13_4 }, { 92, "7474747474747474", k13_5 }, { 40, "7.....................5.........", k13_6 }, { 26, "............5...", k13_7 } } },
    { "Sliding doors", "Auto pan doing the work", 2, 1.518f, 1, 1e-09f, g14, m14, { { 56, "8585858585858585", k14_0 }, { 16, "8..8..8...8.8...", k14_1 }, { 103, "..6...6...6...6.", k14_2 }, { 107, "8...............", k14_3 }, { 66, "....8.......8...", k14_4 }, { 106, "7....7....7..7..", k14_5 }, { 63, "......7.......7.", k14_6 }, { 104, "..........6...5.", k14_7 } } },
    { "Corner store", "Snaps, blocks and bottle taps", 3, 1.988f, 1, 1e-09f, g15, m15, { { 70, "........8.......", k15_0 }, { 22, "......7....7..r.", k15_1 }, { 17, "7..7..7.....7...", k15_2 }, { 45, "....6.....6...6.", k15_3 }, { 92, "8.8.8.t.8.8.8.8q", k15_4 }, { 98, "...6.........6..", k15_5 }, { 76, "8.........8.....", k15_6 }, { 79, "8...............................", k15_7 } } },
    { "Ice cold", "Glass percussion at half time", 3, 1.838f, 1, 1e-09f, g16, m16, { { 49, "8.5.8..58.5.8.r.", k16_0 }, { 44, "8.......5.......", k16_1 }, { 66, "........8.......", k16_2 }, { 50, "......7......7..", k16_3 }, { 51, "7..7..7...7.....", k16_4 }, { 91, "88888t8888888q88", k16_5 }, { 48, "............6...", k16_6 }, { 52, "..........6.....", k16_7 } } },
    { "Block party", "Buckets, claps and a cowbell in triplets", 3, 1.608f, 1, 1e-09f, g17, m17, { { 124, "8..8..8.8...8.t.", k17_0 }, { 67, "....8.......8...", k17_1 }, { 29, "8..5..8..5..8.5.", k17_2 }, { 37, "...6.....6.....6", k17_3 }, { 3, "5.55.55.5.55.5t5", k17_4 }, { 64, "..7...7...7...7.", k17_5 }, { 73, ".......7........", k17_6 }, { 105, "............7.77", k17_7 } } },
    { "Halftime ghosts", "Mostly space", 3, 1.964f, 1, 1e-09f, g18, m18, { { 23, "8.....5.........", k18_0 }, { 75, "........8.......", k18_1 }, { 126, "...4.4.....4.4r.", k18_2 }, { 97, "8.8.8.8t8.8.8.8q", k18_3 }, { 122, "....6.......6...", k18_4 }, { 88, "7.........5.....", k18_5 }, { 99, "..........7.....", k18_6 }, { 43, "..............7.", k18_7 } } },
    { "Amen in the attic", "A break made of boxes and boards", 4, 1.410f, 1, 0.1f, g19, m19, { { 24, "8.8.......88....", k19_0 }, { 25, "....8..5.5..8..5", k19_1 }, { 92, "8.8.8.8.8.8.8.8.", k19_2 }, { 126, ".5.5.5..5.5..5.5", k19_3 }, { 72, "...........8....", k19_4 }, { 42, "..............7.", k19_5 }, { 16, "..6.....6.......", k19_6 }, { 26, "8...............................", k19_7 } } },
    { "Jungle floor", "Congas chopped at speed", 4, 0.888f, 1, 1e-09f, g20, m20, { { 0, "8..7..7.8..7.7.7", k20_0 }, { 1, "..7.7..7..7.7r7.", k20_1 }, { 2, "....8.......8..r", k20_2 }, { 6, "8.........8.....", k20_3 }, { 55, "8484848484848484", k20_4 }, { 12, "..............7t", k20_5 }, { 31, "7..7..7.........", k20_6 }, { 27, ".5?.5?..5?.5?..5", k20_7 } } },
    { "Battle feet", "Footwork: toms and claps tumbling in threes", 4, 0.985f, 1, 1e-09f, g21, m21, { { 105, "8..8..8..8..8.8.", k21_0 }, { 106, "..7..7..7..7..77", k21_1 }, { 66, "........8.......", k21_2 }, { 97, "8888888888888888", k21_3 }, { 101, "......6.......6.", k21_4 }, { 103, "...6..6..6......", k21_5 }, { 3, "8.88.88.8.88.88.", k21_6 }, { 70, "....6.......6..6", k21_7 } } },
    { "Broken stairs", "Falls down them, lands on its feet", 4, 1.656f, 1, 0.35f, g22, m22, { { 14, "8...8.......8...", k22_0 }, { 71, "....8.......8...", k22_1 }, { 53, "8.............7.", k22_2 }, { 125, "..7..7....7..7..", k22_3 }, { 92, "8r8.8.8r8.8.8r8.", k22_4 }, { 26, "......6.........", k22_5 }, { 121, "..............7.", k22_6 }, { 76, "..........8.....", k22_7 } } },
    { "Footprints", "Brushes, boots and breath, very fast", 4, 1.464f, 1, 1e-09f, g23, m23, { { 76, "8.....8...8.....", k23_0 }, { 65, "....8.......8...", k23_1 }, { 60, "..6...6...6...6.", k23_2 }, { 92, "8585858585858585", k23_3 }, { 122, "8.......8.......", k23_4 }, { 74, "..........7..7..", k23_5 }, { 126, ".4.4..4..4.4..44", k23_6 }, { 64, "..............6.", k23_7 } } },
    { "Night shift", "A factory keeping time", 5, 1.196f, 1, 1e-09f, g24, m24, { { 114, "8.........8.....", k24_0 }, { 35, "....7.......7...", k24_1 }, { 95, "........7.......", k24_2 }, { 97, "8585858585858585", k24_3 }, { 34, "..............7.", k24_4 }, { 119, "..6..6....6..6..", k24_5 }, { 36, ".......6........", k24_6 }, { 115, "8...............", k24_7 } } },
    { "Scrapyard", "Everything is a drum if you hit it", 5, 1.139f, 1, 1e-09f, g25, m25, { { 39, "8...............", k25_0 }, { 37, "..7..7....7.7...", k25_1 }, { 38, "....8.......8...", k25_2 }, { 42, "..............7.", k25_3 }, { 43, "8.......8.......", k25_4 }, { 35, "7..7......7..7..", k25_5 }, { 93, ".5.55.5..5.55.5r", k25_6 }, { 124, "8.....8.8.......", k25_7 } } },
    { "Server room", "Relays, data and a hum", 5, 1.271f, 1, 1e-09f, g26, m26, { { 97, "8.88.8.88.88.8q.", k26_0 }, { 109, "......7.....7...", k26_1 }, { 91, "8888888888888t8q", k26_2 }, { 108, "8..7..7...8.....", k26_3 }, { 75, "....8.......8...", k26_4 }, { 112, "..........6.....", k26_5 }, { 115, "8.......8.......", k26_6 }, { 100, "....6...........", k26_7 } } },
    { "Clockmaker", "A hundred clocks, one of them right", 5, 3.635f, 1, 1e-09f, g27, m27, { { 90, "8.5.8.5.8.5.8.5.", k27_0 }, { 90, "7..5..7..5..", k27_1 }, { 33, "8....", k27_2 }, { 95, "............7...", k27_3 }, { 84, "6..5..4...5.....", k27_4 }, { 28, ".4.4.4.4", k27_5 }, { 116, "8...............................", k27_6 }, { 23, "8.......6.......", k27_7 } } },
    { "Steam", "Breath and pressure, slow pistons", 5, 1.236f, 1, 1e-09f, g28, m28, { { 115, "8.......8.......", k28_0 }, { 122, "....8.......8...", k28_1 }, { 63, "..6...6...6...6.", k28_2 }, { 34, "............8...", k28_3 }, { 99, "..........7..7..", k28_4 }, { 119, "7..7..7.........", k28_5 }, { 123, "........8.......", k28_6 }, { 97, "8.8.8.8.8.8.8.8r", k28_7 } } },
    { "Cave", "Drops and bowls in a very large hole", 6, 0.650f, 1, 1e-09f, g29, m29, { { 52, "8.....5...4.....", k29_0 }, { 118, "8...............................", k29_1 }, { 82, "........6.......", k29_2 }, { 125, "....6.....5.....", k29_3 }, { 41, "................8...............", k29_4 }, { 122, "..........5.....", k29_5 }, { 6, "8......6........", k29_6 }, { 48, "..............5.", k29_7 } } },
    { "Slow weather", "Long shapes that drift across", 6, 2.060f, 1, 1e-09f, g30, m30, { { 57, "8...............................", k30_0 }, { 9, "8.........5.....", k30_1 }, { 85, "8...................6...........", k30_2 }, { 46, "........7.......", k30_3 }, { 81, "8...............", k30_4 }, { 65, "....5.......5...", k30_5 }, { 120, "..............5.", k30_6 }, { 126, "..5..5....5..5..", k30_7 } } },
    { "Through the wall", "Next door is having a better time", 6, 1.226f, 1, 1e-09f, g31, m31, { { 76, "8...8...8...8...", k31_0 }, { 66, "....8.......8...", k31_1 }, { 0, "..7..7....7.7...", k31_2 }, { 114, "..........7.....", k31_3 }, { 96, "8...............", k31_4 }, { 26, "......5.........", k31_5 }, { 23, "............5.5.", k31_6 }, { 115, "8.......8.......", k31_7 } } },
    { "Insect choir", "Small, dry and everywhere at once", 6, 1.986f, 1, 1e-09f, g32, m32, { { 95, "8....5..", k32_0 }, { 100, "6.....", k32_1 }, { 63, "..7....", k32_2 }, { 98, "7..5.", k32_3 }, { 97, "8.5.5.5", k32_4 }, { 99, ".....6...", k32_5 }, { 104, "6..........", k32_6 }, { 92, "555", k32_7 } } },
    { "Inside the piano", "Strings, bolts and the lid", 6, 1.737f, 1, 1e-09f, g33, m33, { { 88, "8.....6...5.....", k33_0 }, { 87, "..5..7....5.....", k33_1 }, { 116, "........7.......", k33_2 }, { 72, "....7.......7...", k33_3 }, { 117, "..............7.", k33_4 }, { 28, "7.5.7.55.7.5.7.5", k33_5 }, { 126, ".5.5..5..5.5..5.", k33_6 }, { 111, "......6.........", k33_7 } } },
    { "Gamelan hour", "Bars that answer each other", 7, 1.729f, 1, 1e-09f, g34, m34, { { 86, "8...5...8...5...", k34_0 }, { 86, "..7...7...7.7...", k34_1 }, { 86, ".....6.......6..", k34_2 }, { 41, "8...............................", k34_3 }, { 82, "..........5.....", k34_4 }, { 19, "8..6..8...6.....", k34_5 }, { 18, "....7.......7...", k34_6 }, { 55, "..5...5...5...5.", k34_7 } } },
    { "Thumb piano", "A little tune that never quite ends", 7, 2.263f, 1, 1e-09f, g35, m35, { { 83, "8.....6.....", k35_0 }, { 83, "..7.....6...", k35_1 }, { 83, "....7..6..", k35_2 }, { 83, ".....6......7...", k35_3 }, { 54, "84848484", k35_4 }, { 14, "8.....8...8.....", k35_5 }, { 69, "....7.......7...", k35_6 }, { 83, "........................7...5...", k35_7 } } },
    { "Steel sunrise", "Pans and congas by the water", 7, 1.620f, 1, 0.1f, g36, m36, { { 40, "8..6..8...6..6..", k36_0 }, { 40, "..7..7....7.7...", k36_1 }, { 40, "......6.......6.", k36_2 }, { 0, "8.....7...7.....", k36_3 }, { 1, "...6.6.....6.6..", k36_4 }, { 56, "8485848584858485", k36_5 }, { 15, "8..8..8...8.8...", k36_6 }, { 32, "..8...8...8...8.", k36_7 } } },
    { "Glass garden", "Bells, bowls and glass in one key", 7, 3.264f, 1, 1e-09f, g37, m37, { { 44, "8.......6.......", k37_0 }, { 78, "..6..5....6.....", k37_1 }, { 82, "....7.......5...", k37_2 }, { 84, "......5..4.5....", k37_3 }, { 52, "..........6.....", k37_4 }, { 92, "75757575", k37_5 }, { 81, "8...............................", k37_6 }, { 45, "....5.......5..5", k37_7 } } },
    { "Log line", "Log drums with a walking bass", 7, 1.274f, 1, 0.2f, g38, m38, { { 19, "8..7..8.........", k38_0 }, { 19, "..........8..7..", k38_1 }, { 19, "......7.......7.", k38_2 }, { 22, "....8.......8...", k38_3 }, { 55, "8484848484848484", k38_4 }, { 18, "..6..6....6.....", k38_5 }, { 27, ".......6.......6", k38_6 }, { 126, ".4..4..4.4..4..4", k38_7 } } },
    { "Blank table", "Eight plain sounds and no loop, to start from", 0, 1.000f, 1, 1e-09f, g39, m39, { { 0, "........", k39_0 }, { 4, "........", k39_1 }, { 16, "........", k39_2 }, { 29, "........", k39_3 }, { 54, "........", k39_4 }, { 66, "........", k39_5 }, { 32, "........", k39_6 }, { 101, "........", k39_7 } } },
}; constexpr int NumKits = 40;

inline void setName (char* to, const char* n) { int i = 0; for (; n[i] && i < 23; ++i) to[i] = n[i]; for (; i < 24; ++i) to[i] = 0; }
inline void useSound (State& s, int pad, int i) { const Sound& q = kSound[clampi (i, 0, NumSounds - 1)]; const float lv = s.v[pad][Level], pn = s.v[pad][Pan]; for (int k = 0; k < NP; ++k) s.v[pad][k] = kPar[k].def; s.v[pad][Level] = lv; s.v[pad][Pan] = pn; for (const float* f = q.set; f[0] >= 0; f += 2) s.v[pad][(int) f[0]] = f[1]; s.trim[pad] = q.trim; setName (s.name[pad], q.name); }
inline Step stepOf (char c) { Step q; if (c >= '1' && c <= '9') q.vel = (unsigned char) ((c - '0') * 14); else if (c == 'r' || c == 't' || c == 'q') { q.vel = 96; q.roll = c == 'r' ? 2 : c == 't' ? 3 : 4; } else if (c == '?') { q.vel = 62; q.chance = 50; } return q; }
inline void useKit (State& s, int i) { const Kit& q = kKit[clampi (i, 0, NumKits - 1)]; s = State(); for (int p = 0; p < Pads; ++p) { const Lane& l = q.l[p]; useSound (s, p, l.sound); for (const float* f = l.set; f[0] >= 0; f += 2) s.v[p][(int) f[0]] = f[1]; int n = 0; for (; l.steps[n] && n < Steps; ++n) s.p.s[p][n] = stepOf (l.steps[n]); s.p.len[p] = (unsigned char) (n ? n : 16); } for (const float* f = q.glo; f[0] >= 0; f += 2) s.g[(int) f[0]] = f[1]; for (const float* f = q.mac; f[0] >= 0; f += 2) s.m[(int) f[0]] = f[1]; for (int p = 0; p < Pads; ++p) s.trim[p] *= q.trim; s.p.rate = q.rate; s.p.swing = q.swing; s.p.seed = (unsigned) i + 1; }
} // namespace cl
