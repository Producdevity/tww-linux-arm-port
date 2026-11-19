// The part of the SDK's GX that src/graphics/gx_arrays.cpp uses, for host tests.
#pragma once
typedef unsigned char u8;
typedef int GXAttr;
enum { GX_VA_POS = 9, GX_VA_NRM = 10, GX_VA_TEX0 = 13, GX_POS_MTX_ARRAY = 21 };
extern "C" void GXSetArray(GXAttr attr, void* base, u8 stride);
