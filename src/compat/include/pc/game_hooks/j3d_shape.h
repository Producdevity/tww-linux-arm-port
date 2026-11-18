/* In place of SwitchWaker's header of the same name: J3DShape's array base loads as on the
 * console. */
#ifndef PC_GAME_HOOKS_J3D_SHAPE_H
#define PC_GAME_HOOKS_J3D_SHAPE_H

static inline void J3DLoadArrayBasePtr(GXAttr attr, void* data, u32 size) {
    (void)size;
    u32 idx = (attr == GX_VA_NBT) ? 1 : (attr - GX_VA_POS);
    J3DLoadCPCmd(0xA0 + idx, OSCachedToPhysical(data));
}

static inline u32 J3DVtxArraySize(const J3DVertexData* vtxData, const void* data, const void* modelArray, u32 num,
                                  u32 stride) {
    if (data == NULL)
        return 0;
    if (data == modelArray)
        return vtxData->getVtxArraySize(data);
    return num * stride;
}

#endif
