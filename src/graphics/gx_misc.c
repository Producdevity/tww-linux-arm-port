/* The GX calls Starlet's gx_fifo leaves to the port: those that write through the decompilation's
 * own GX state, as GXMisc.c has them, and the performance counters, which Starlet's GPU does not
 * model. */
#include <dolphin/gx/GX.h>
#include <dolphin/os/OS.h>

/* starlet::gx_fifo's GpuSetup::flush_dirty_state: GXFlush's work on the game's own GX state. */
void tww_gx_flush_dirty_state(void) {
    if (gx->dirtyState) {
        __GXSetDirtyState();
    }
}

void GXSetMisc(GXMiscToken token, u32 val) {
    switch (token) {
    case GX_MT_NULL:
        break;
    case GX_MT_XF_FLUSH:
        gx->vNum = val;
        gx->vNumNot = !gx->vNum;
        gx->bpSentNot = GX_TRUE;
        if (gx->vNum) {
            gx->dirtyState |= GX_DIRTY_VCD;
        }
        break;
    case GX_MT_DL_SAVE_CONTEXT:
        gx->dlSaveContext = (val != 0);
        break;
    }
}

void GXSetDrawSync(u16 token) {
    BOOL restore;
    u32 reg;

    restore = OSDisableInterrupts();
    reg = token | 0x48000000;
    GX_WRITE_RAS_REG(reg);
    GX_SET_REG(reg, token, 16, 31);
    GX_SET_REG(reg, 0x47, 0, 7);
    GX_WRITE_RAS_REG(reg);
    GXFlush();
    OSRestoreInterrupts(restore);
    gx->bpSentNot = GX_FALSE;
}

void GXPixModeSync(void) {
    GX_WRITE_RAS_REG(gx->peCtrl);
    gx->bpSentNot = 0;
}

void GXTexModeSync(void) {
    GX_WRITE_RAS_REG(0x63000000);
    gx->bpSentNot = 0;
}
