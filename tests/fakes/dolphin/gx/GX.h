// The part of the SDK's GX that the port's own code uses (src/graphics/gx_arrays.cpp,
// src/game/button_prompts.cpp), for host tests.
#pragma once
#include "dolphin/gx/GXStruct.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef float f32;
typedef u8 GXBool;
typedef int GXAttr;
enum { GX_VA_POS = 9, GX_VA_NRM = 10, GX_VA_TEX0 = 13, GX_POS_MTX_ARRAY = 21 };
enum { GX_FALSE = 0, GX_TRUE = 1 };
enum GXTexFmt { GX_TF_RGBA8 = 6, GX_TF_C8 = 9 };
enum GXTexWrapMode { GX_CLAMP = 0 };
enum GXTexFilter { GX_LINEAR = 1, GX_LIN_MIP_LIN = 5 };
enum GXAnisotropy { GX_ANISO_1 = 0 };
extern "C" void GXSetArray(GXAttr attr, void* base, u8 stride);
extern "C" void GXInitTexObj(GXTexObj* obj, void* image, u16 width, u16 height, GXTexFmt fmt, GXTexWrapMode wrap_s,
                             GXTexWrapMode wrap_t, GXBool mipmap);
extern "C" void GXInitTexObjLOD(GXTexObj* obj, GXTexFilter min_filter, GXTexFilter mag_filter, f32 min_lod, f32 max_lod,
                                f32 lod_bias, GXBool bias_clamp, GXBool edge_lod, GXAnisotropy aniso);
