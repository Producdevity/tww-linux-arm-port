/* The SDK's paired-single matrix, vector and quaternion functions. Their console bodies are Gekko
 * assembly; natively they compute what the SDK's C reference versions compute. */
#include <dolphin/mtx/mtx.h>
#include <dolphin/mtx/mtxvec.h>
#include <dolphin/mtx/quat.h>
#include <dolphin/mtx/vec.h>

void PSMTXIdentity(Mtx m) { C_MTXIdentity(m); }
void PSMTXCopy(const Mtx src, Mtx dst) { C_MTXCopy(src, dst); }
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab) { C_MTXConcat(a, b, ab); }
u32 PSMTXInverse(const Mtx src, Mtx inv) { return C_MTXInverse(src, inv); }
void PSMTXRotRad(Mtx m, u8 axis, f32 rad) { C_MTXRotRad(m, axis, rad); }
void PSMTXRotTrig(Mtx m, u8 axis, f32 sin, f32 cos) { C_MTXRotTrig(m, axis, sin, cos); }
void PSMTXRotAxisRad(Mtx m, const Vec* axis, f32 rad) { C_MTXRotAxisRad(m, axis, rad); }
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z) { C_MTXTrans(m, x, y, z); }
void PSMTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { C_MTXTransApply(src, dst, x, y, z); }
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z) { C_MTXScale(m, x, y, z); }
void PSMTXScaleApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { C_MTXScaleApply(src, dst, x, y, z); }
void PSMTXQuat(Mtx m, const Quaternion* q) { C_MTXQuat(m, q); }

void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst) { C_MTXMultVec(m, src, dst); }
void PSMTXMultVecArray(const Mtx m, const Vec* src, Vec* dst, u32 count) { C_MTXMultVecArray(m, src, dst, count); }
void PSMTXMultVecSR(const Mtx m, const Vec* src, Vec* dst) { C_MTXMultVecSR(m, src, dst); }
void PSMTXMultVecArraySR(const Mtx m, const Vec* src, Vec* dst, u32 count) { C_MTXMultVecArraySR(m, src, dst, count); }

void PSQUATMultiply(const Quaternion* a, const Quaternion* b, Quaternion* ab) { C_QUATMultiply(a, b, ab); }
void PSQUATNormalize(const Quaternion* src, Quaternion* unit) { C_QUATNormalize(src, unit); }

void PSVECAdd(const Vec* a, const Vec* b, Vec* ab) { C_VECAdd(a, b, ab); }
void PSVECSubtract(const Vec* a, const Vec* b, Vec* a_b) { C_VECSubtract(a, b, a_b); }
void PSVECScale(const Vec* src, Vec* dst, f32 scale) { C_VECScale(src, dst, scale); }
void PSVECNormalize(const Vec* src, Vec* unit) { C_VECNormalize(src, unit); }
f32 PSVECSquareMag(const Vec* v) { return C_VECSquareMag(v); }
f32 PSVECMag(const Vec* v) { return C_VECMag(v); }
f32 PSVECDotProduct(const Vec* a, const Vec* b) { return C_VECDotProduct(a, b); }
void PSVECCrossProduct(const Vec* a, const Vec* b, Vec* axb) { C_VECCrossProduct(a, b, axb); }
f32 PSVECSquareDistance(const Vec* a, const Vec* b) { return C_VECSquareDistance(a, b); }
f32 PSVECDistance(const Vec* a, const Vec* b) { return C_VECDistance(a, b); }
