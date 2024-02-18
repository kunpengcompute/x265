/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-loopfilter-prim.h"
 
namespace {
#if !(HIGH_BIT_DEPTH)
inline svint8_t signOf_sve(svbool_t pg, svuint8_t a, svuint8_t b)
{
    svint8_t res = svdup_s8_z(svcmplt(pg, a, b), -1);
 
    res = svadd_n_s8_m(svcmpgt(pg, a, b), res, 1);
    return res;
}
 
void calSign_sve(int8_t *dst, const pixel *src1, const pixel *src2, const int endX)
{
    const int STEP = svcntb() / sizeof(pixel);
 
    for (int x = 0; x < endX; x += STEP)
    {
        svbool_t pg = svwhilelt_b8(x, endX);
        svst1(pg, dst + x, signOf_sve(pg, svld1(pg, src1 + x), svld1(pg, src2 + x)));
    }
}
 
#endif // if !(HIGH_BIT_DEPTH)
 
inline svint32_t pelFilterLoad_V(svbool_t pg, pixel *src, svint32_t index)
{
#if HIGH_BIT_DEPTH
    return svld1uh_gather_s32index_s32(pg, src, index);
#else
    return svld1ub_gather_s32offset_s32(pg, src, index);
#endif
}
 
inline svint32_t pelFilterLoad_H(svbool_t pg, pixel *src)
{
#if HIGH_BIT_DEPTH
    return svld1uh_s32(pg, src);
#else
    return svld1ub_s32(pg, src);
#endif
}
 
inline void pelFilterStr_V(svbool_t pg, pixel *src, svint32_t index, svuint32_t data)
{
#if HIGH_BIT_DEPTH
    svst1h_scatter_s32index_u32(pg, src, index, data);
#else
    svst1b_scatter_s32offset_u32(pg, src, index, data);
#endif
}
 
inline void pelFilterStr_H(svbool_t pg, pixel *src, svuint32_t data)
{
#if HIGH_BIT_DEPTH
    svst1h_u32(pg, src, data);
#else
    svst1b_u32(pg, src, data);
#endif
}
 
inline svuint32_t pelFilterLumaStrongClip3(svbool_t pg, int32_t min, int32_t max, svint32_t a, svint32_t b)
{
    svint32_t tmp = svsub_x(pg, a, b);
 
    tmp = svmax_n_s32_x(pg, tmp, min);
    tmp = svmin_n_s32_x(pg, tmp, max);
    tmp = svadd_x(pg, tmp, b);
    return svreinterpret_u32(tmp);
}
 
void pelFilterLumaStrong_V_sve(pixel *src, intptr_t srcStep, intptr_t /* offset */, int32_t tcP, int32_t tcQ)
{
    // offset is always equal to 1
    svint32_t index = svindex_s32(0, srcStep);
    svbool_t pgB32 = svptrue_pat_b32(SV_VL4);
    svint32_t m0 = pelFilterLoad_V(pgB32, &src[-4], index);
    svint32_t m1 = pelFilterLoad_V(pgB32, &src[-3], index);
    svint32_t m2 = pelFilterLoad_V(pgB32, &src[-2], index);
    svint32_t m3 = pelFilterLoad_V(pgB32, &src[-1], index);
    svint32_t m4 = pelFilterLoad_V(pgB32, &src[0], index);
    svint32_t m5 = pelFilterLoad_V(pgB32, &src[1], index);
    svint32_t m6 = pelFilterLoad_V(pgB32, &src[2], index);
    svint32_t m7 = pelFilterLoad_V(pgB32, &src[3], index);
 
    svint32_t addM3M4 = svadd_x(pgB32, m3, m4);
    svint32_t addM2M3M4 = svadd_x(pgB32, m2, addM3M4);
    svint32_t addM3M4M5 = svadd_x(pgB32, m5, addM3M4);
 
    // tmpM1 = (2 * m0 + 3 * m1 + m2 + m3 + m4 + 4) >> 3
    svint32_t tmpM1 = svadd_n_s32_x(pgB32, svmla_n_s32_x(pgB32, svmul_n_s32_x(pgB32, m0, 2), m1, 3), 4);
 
    tmpM1 = svasr_x(pgB32, svadd_x(pgB32, tmpM1, addM2M3M4), 3);
 
    // tmpM2 = (m1 + m2 + m3 + m4 + 2) >> 2
    svint32_t tmpM2 = svasr_x(pgB32, svadd_x(pgB32, svadd_n_s32_x(pgB32, m1, 2), addM2M3M4), 2);
 
    // tmpM3 = (m1 + 2 * m2 + 2 * m3 + 2 * m4 + m5 + 4) >> 3
    svint32_t tmpM3 = svadd_x(pgB32, svmla_x(pgB32, m1, addM2M3M4, 2), svadd_n_s32_x(pgB32, m5, 4));
    tmpM3 = svasr_x(pgB32, tmpM3, 3);
 
    // tmpM4 = (m2 + 2 * m3 + 2 * m4 + 2 * m5 + m6 + 4) >> 3
    svint32_t tmpM4 = svadd_x(pgB32, svmla_x(pgB32, m2, addM3M4M5, 2), svadd_n_s32_x(pgB32, m6, 4));
    tmpM4 = svasr_x(pgB32, tmpM4, 3);
 
    // tmpM5 = (m3 + m4 + m5 + m6 + 2) >> 2
    svint32_t tmpM5 = svasr_x(pgB32, svadd_x(pgB32, svadd_n_s32_x(pgB32, m6, 2), addM3M4M5), 2);
 
    // tmpM6 = (m3 + m4 + m5 + 3 * m6 + 2 * m7 + 4) >> 3
    svint32_t tmpM6 = svadd_x(pgB32, svmla_x(pgB32, addM3M4M5, m6, 3), svadd_n_s32_x(pgB32, svmul_x(pgB32, m7, 2), 4));
    tmpM6 = svasr_x(pgB32, tmpM6, 3);
 
    svuint32_t resM1 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM1, m1);
    svuint32_t resM2 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM2, m2);
    svuint32_t resM3 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM3, m3);
    svuint32_t resM4 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM4, m4);
    svuint32_t resM5 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM5, m5);
    svuint32_t resM6 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM6, m6);
 
    pelFilterStr_V(pgB32, &src[-3], index, resM1);
    pelFilterStr_V(pgB32, &src[-2], index, resM2);
    pelFilterStr_V(pgB32, &src[-1], index, resM3);
    pelFilterStr_V(pgB32, &src[0], index, resM4);
    pelFilterStr_V(pgB32, &src[1], index, resM5);
    pelFilterStr_V(pgB32, &src[2], index, resM6);
}
 
void pelFilterLumaStrong_H_sve(pixel *src, intptr_t /* srcStep */, intptr_t offset, int32_t tcP, int32_t tcQ)
{
    // srcStep is always equal to 1
    svbool_t pgB32 = svptrue_pat_b32(SV_VL4);
    svint32_t m0 = pelFilterLoad_H(pgB32, &src[-offset * 4]);
    svint32_t m1 = pelFilterLoad_H(pgB32, &src[-offset * 3]);
    svint32_t m2 = pelFilterLoad_H(pgB32, &src[-offset * 2]);
    svint32_t m3 = pelFilterLoad_H(pgB32, &src[-offset]);
    svint32_t m4 = pelFilterLoad_H(pgB32, &src[0]);
    svint32_t m5 = pelFilterLoad_H(pgB32, &src[offset]);
    svint32_t m6 = pelFilterLoad_H(pgB32, &src[offset * 2]);
    svint32_t m7 = pelFilterLoad_H(pgB32, &src[offset * 3]);
 
    svint32_t addM3M4 = svadd_x(pgB32, m3, m4);
    svint32_t addM2M3M4 = svadd_x(pgB32, m2, addM3M4);
    svint32_t addM3M4M5 = svadd_x(pgB32, m5, addM3M4);
 
    // tmpM1 = (2 * m0 + 3 * m1 + m2 + m3 + m4 + 4) >> 3
    svint32_t tmpM1 = svadd_n_s32_x(pgB32, svmla_n_s32_x(pgB32, svmul_n_s32_x(pgB32, m0, 2), m1, 3), 4);
 
    tmpM1 = svasr_x(pgB32, svadd_x(pgB32, tmpM1, addM2M3M4), 3);
 
    // tmpM2 = (m1 + m2 + m3 + m4 + 2) >> 2
    svint32_t tmpM2 = svasr_x(pgB32, svadd_x(pgB32, svadd_n_s32_x(pgB32, m1, 2), addM2M3M4), 2);
 
    // tmpM3 = (m1 + 2 * m2 + 2 * m3 + 2 * m4 + m5 + 4) >> 3
    svint32_t tmpM3 = svadd_x(pgB32, svmla_x(pgB32, m1, addM2M3M4, 2), svadd_n_s32_x(pgB32, m5, 4));
    tmpM3 = svasr_x(pgB32, tmpM3, 3);
 
    // tmpM4 = (m2 + 2 * m3 + 2 * m4 + 2 * m5 + m6 + 4) >> 3
    svint32_t tmpM4 = svadd_x(pgB32, svmla_x(pgB32, m2, addM3M4M5, 2), svadd_n_s32_x(pgB32, m6, 4));
    tmpM4 = svasr_x(pgB32, tmpM4, 3);
 
    // tmpM5 = (m3 + m4 + m5 + m6 + 2) >> 2
    svint32_t tmpM5 = svasr_x(pgB32, svadd_x(pgB32, svadd_n_s32_x(pgB32, m6, 2), addM3M4M5), 2);
 
    // tmpM6 = (m3 + m4 + m5 + 3 * m6 + 2 * m7 + 4) >> 3
    svint32_t tmpM6 = svadd_x(pgB32, svmla_x(pgB32, addM3M4M5, m6, 3), svadd_n_s32_x(pgB32, svmul_x(pgB32, m7, 2), 4));
    tmpM6 = svasr_x(pgB32, tmpM6, 3);
 
    svuint32_t resM1 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM1, m1);
    svuint32_t resM2 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM2, m2);
    svuint32_t resM3 = pelFilterLumaStrongClip3(pgB32, -tcP, tcP, tmpM3, m3);
    svuint32_t resM4 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM4, m4);
    svuint32_t resM5 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM5, m5);
    svuint32_t resM6 = pelFilterLumaStrongClip3(pgB32, -tcQ, tcQ, tmpM6, m6);
 
    pelFilterStr_H(pgB32, &src[-offset * 3], resM1);
    pelFilterStr_H(pgB32, &src[-offset * 2], resM2);
    pelFilterStr_H(pgB32, &src[-offset], resM3);
    pelFilterStr_H(pgB32, &src[0], resM4);
    pelFilterStr_H(pgB32, &src[offset], resM5);
    pelFilterStr_H(pgB32, &src[offset * 2], resM6);
}
}
 
namespace X265_NS {
void setupLoopFilterPrimitives_sve(EncoderPrimitives &p)
{
#if !HIGH_BIT_DEPTH
    p.sign = calSign_sve;
 
#endif // if !HIGH_BIT_DEPTH
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.pelFilterLumaStrong[0] = pelFilterLumaStrong_V_sve;
#endif
    p.pelFilterLumaStrong[1] = pelFilterLumaStrong_H_sve;
}
}