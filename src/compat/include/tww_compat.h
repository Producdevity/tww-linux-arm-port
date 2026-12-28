/* Force-included after SwitchWaker's cos_pc_config.h: the names its game tree takes from Aurora's SDK
 * headers. */
#ifndef TWW_COMPAT_H
#define TWW_COMPAT_H
#ifdef __cplusplus
extern "C" {
#endif
/* Marks an array of native numbers until the next game frame (src/graphics/gx_arrays.cpp). */
void tww_gx_host_array(const void* base, unsigned long bytes);
void tww_gx_arrays_frame_begin(void);
void tww_gx_set_array(int attr, const void* base, unsigned long bytes, unsigned char stride, int host_order);
void tww_empty_function_reached(const char* label);
#ifdef __cplusplus
}
#endif
/* Inserted by tools/mark_empty_functions.py. */
#define TWW_EMPTY_FUNCTION(label)                                                                                      \
    do {                                                                                                               \
        static int tww_reached_;                                                                                       \
        if (__builtin_expect(!tww_reached_, 0)) {                                                                      \
            tww_reached_ = 1;                                                                                          \
            tww_empty_function_reached(label);                                                                         \
        }                                                                                                              \
    } while (0)
#define GXSETARRAY(attr, base, bytes, stride, host_order)                                                              \
    tww_gx_set_array((attr), (base), (bytes), (stride), (host_order))
/* J3DShape passes file data only, which is big-endian. */
#define GDSetArraySized(attr, base, bytes, stride, host_order) GDSetArray((attr), (base), (stride))
/* The physical address >> 5, as BP SETIMAGE3 holds it. */
#undef IMAGE_ADDR
#define IMAGE_ADDR(addr) (u32)((uintptr_t)(addr) - 0x80000000u) >> 5
/* Aurora's OSContext is opaque. */
#define OSContextPPCOf(context) (context)
#define PcCalendarTime OSCalendarTime
#endif
