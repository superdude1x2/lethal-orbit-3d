#pragma once
#include "citro3d.h"

constexpr size_t C2D_DEFAULT_MAX_OBJECTS = 4096;
constexpr u32 C2D_WithColor   = 1u << 0;
constexpr u32 C2D_AlignLeft   = 0u;
constexpr u32 C2D_AlignCenter = 1u << 2;

using C2D_TextBuf = void*;
struct C2D_Text { const char* str; };

inline bool C2D_Init(size_t) { return true; }
inline void C2D_Prepare() {}
inline void C2D_Fini() {}
inline C3D_RenderTarget* C2D_CreateScreenTarget(gfxScreen_t, gfx3dSide_t) {
    static C3D_RenderTarget rt{};
    return &rt;
}
inline void C2D_TargetClear(C3D_RenderTarget*, u32) {}
inline void C2D_SceneBegin(C3D_RenderTarget*) {}
inline C2D_TextBuf C2D_TextBufNew(size_t) { static int b; return &b; }
inline void C2D_TextBufDelete(C2D_TextBuf) {}
inline void C2D_TextBufClear(C2D_TextBuf) {}
inline const char* C2D_TextParse(C2D_Text* t, C2D_TextBuf, const char* s) { t->str = s; return s; }
inline void C2D_TextOptimize(const C2D_Text*) {}
inline void C2D_DrawText(const C2D_Text*, u32, float, float, float, float, float, u32) {}
inline u32 C2D_Color32(u8 r, u8 g, u8 b, u8 a) { return (u32(a) << 24) | (u32(b) << 16) | (u32(g) << 8) | u32(r); }
inline void C2D_DrawRectSolid(float, float, float, float, float, u32) {}
inline void C2D_DrawCircleSolid(float, float, float, float, u32) {}
inline void C2D_DrawTriangle(float, float, u32, float, float, u32, float, float, u32, float) {}
inline void C2D_DrawLine(float, float, u32, float, float, u32, float, float) {}
