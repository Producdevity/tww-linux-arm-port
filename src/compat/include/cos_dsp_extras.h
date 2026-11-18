/* The DSP control register (the console's DSPCR at 0xCC00500A), which JAudio's DSP driver reads and
 * acknowledges; the task list is the decompilation's dolphin/dsp.h. */
#ifndef TWW_COS_DSP_EXTRAS_H
#define TWW_COS_DSP_EXTRAS_H
#include <dolphin/dsp.h>
#ifdef __cplusplus
extern "C" {
#endif
u16 COSDSPReadControlRegister(void);
void COSDSPWriteControlRegister(u16 value);
#ifdef __cplusplus
}
#endif
#endif
