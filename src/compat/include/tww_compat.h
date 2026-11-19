/* Force-included after SwitchWaker's cos_pc_config.h in every game unit: the SDK names that
 * SwitchWaker's game tree takes from Aurora's SDK headers, over the decompilation's own. */
#ifndef TWW_COMPAT_H
#define TWW_COMPAT_H
#ifdef __cplusplus
extern "C" {
#endif
/* A vertex array the game fills with native numbers: Starlet's GX reads it as host order until the
 * next game frame (src/graphics/gx_arrays.cpp). */
void tww_gx_host_array(const void* base, unsigned long bytes);
void tww_gx_arrays_frame_begin(void);
void tww_gx_set_array(int attr, const void* base, unsigned long bytes, unsigned char stride, int host_order);
/* Prints the first call of an empty body that was not empty in the original game. */
void tww_empty_function_reached(const char* label);
#ifdef __cplusplus
}
#endif
/* Placed in those bodies by tools/mark_empty_functions.py: one load and branch per later call. */
#define TWW_EMPTY_FUNCTION(label) \
    do { \
        static int tww_reached_; \
        if (__builtin_expect(!tww_reached_, 0)) { \
            tww_reached_ = 1; \
            tww_empty_function_reached(label); \
        } \
    } while (0)
/* Aurora's GXSetArray with the array's size and byte order. */
#define GXSETARRAY(attr, base, bytes, stride, host_order) \
    tww_gx_set_array((attr), (base), (bytes), (stride), (host_order))
/* Aurora's GDSetArray with the array's size and byte order; J3DShape passes file data only. */
#define GDSetArraySized(attr, base, bytes, stride, host_order) GDSetArray((attr), (base), (stride))
/* The texture address of the static material lists: the physical address >> 5, as BP SETIMAGE3
 * holds it. */
#undef IMAGE_ADDR
#define IMAGE_ADDR(addr) (u32)((uintptr_t)(addr) - 0x80000000u) >> 5
/* Aurora's OSContext is opaque; the decompilation's has the register fields. */
#define OSContextPPCOf(context) (context)
/* The decompilation's OSCalendarTime has the field names the game uses. */
#define PcCalendarTime OSCalendarTime
#endif
