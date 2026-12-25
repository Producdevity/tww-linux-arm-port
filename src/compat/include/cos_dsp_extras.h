/* The console's DSPCR (0xCC00500A). */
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
