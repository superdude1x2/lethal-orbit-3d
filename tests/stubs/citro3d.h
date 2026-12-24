#pragma once
#include "3ds.h"

constexpr size_t C3D_DEFAULT_CMDBUF_SIZE = 0x40000;
constexpr u8 C3D_FRAME_SYNCDRAW = 1;

struct C3D_RenderTarget { int dummy; };

inline bool C3D_Init(size_t) { return true; }
inline void C3D_Fini() {}
inline bool C3D_FrameBegin(u8) { return true; }
inline void C3D_FrameEnd(u8) {}
