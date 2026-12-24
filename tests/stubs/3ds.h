#pragma once
#include <cstdint>
#include <cstdlib>

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using s16 = int16_t;
using s32 = int32_t;
using Result = int32_t;

inline bool R_FAILED(Result r) { return r < 0; }

struct circlePosition { s16 dx; s16 dy; };
struct touchPosition { u16 px; u16 py; };

constexpr u32 KEY_A      = 1u << 0;
constexpr u32 KEY_B      = 1u << 1;
constexpr u32 KEY_SELECT = 1u << 2;
constexpr u32 KEY_START  = 1u << 3;
constexpr u32 KEY_DRIGHT = 1u << 4;
constexpr u32 KEY_DLEFT  = 1u << 5;
constexpr u32 KEY_DUP    = 1u << 6;
constexpr u32 KEY_DDOWN  = 1u << 7;
constexpr u32 KEY_R      = 1u << 8;
constexpr u32 KEY_L      = 1u << 9;
constexpr u32 KEY_X      = 1u << 10;
constexpr u32 KEY_Y      = 1u << 11;
constexpr u32 KEY_ZL     = 1u << 14;
constexpr u32 KEY_ZR     = 1u << 15;
constexpr u32 KEY_TOUCH  = 1u << 20;

enum gfxScreen_t { GFX_TOP = 0, GFX_BOTTOM = 1 };
enum gfx3dSide_t { GFX_LEFT = 0, GFX_RIGHT = 1 };

inline void osSetSpeedupEnable(bool) {}
inline void gfxInitDefault() {}
inline void gfxExit() {}
inline Result romfsInit() { return 0; }
inline void romfsExit() {}
inline bool aptMainLoop() { return false; }
inline void hidScanInput() {}
inline u32 hidKeysDown() { return 0; }
inline u32 hidKeysHeld() { return 0; }
inline void hidCircleRead(circlePosition* p) { p->dx = 0; p->dy = 0; }
inline void hidCstickRead(circlePosition* p) { p->dx = 0; p->dy = 0; }
inline void hidTouchRead(touchPosition* p) { p->px = 0; p->py = 0; }

// ndsp stubs
constexpr int NDSP_OUTPUT_MONO = 0;
constexpr int NDSP_INTERP_LINEAR = 0;
constexpr int NDSP_FORMAT_MONO_PCM16 = 0;
struct ndspWaveBuf { const void* data_vaddr; u32 nsamples; bool looping; };
inline Result ndspInit() { return 0; }
inline void ndspExit() {}
inline void ndspSetOutputMode(int) {}
inline void ndspChnSetInterp(int, int) {}
inline void ndspChnSetRate(int, float) {}
inline void ndspChnSetFormat(int, int) {}
inline void ndspChnSetMix(int, float*) {}
inline void ndspChnWaveBufClear(int) {}
inline void ndspChnWaveBufAdd(int, ndspWaveBuf*) {}
inline void* linearAlloc(size_t n) { return std::malloc(n); }
inline void linearFree(void* p) { std::free(p); }
inline void DSP_FlushDataCache(const void*, u32) {}
