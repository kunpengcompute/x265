/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "common.h"
#include "x265.h"
#include "sve-utils.h"
#include <arm_sve.h>
 
// only support 256bit
namespace X265_NS {
void transpose8x8_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride)
{
    svuint8_t a0, a1, a2, a3, a4, a5, a6, a7;
    svuint8_t b0, b1, b2, b3, b4, b5, b6, b7;
    svbool_t p_8_lowhalf = svptrue_pat_b8(SV_VL8);
 
    a0 = svld1_u8(p_8_lowhalf, src);
    a1 = svld1_u8(p_8_lowhalf, src + 1 * sstride);
    a2 = svld1_u8(p_8_lowhalf, src + 2 * sstride);
    a3 = svld1_u8(p_8_lowhalf, src + 3 * sstride);
    a4 = svld1_u8(p_8_lowhalf, src + 4 * sstride);
    a5 = svld1_u8(p_8_lowhalf, src + 5 * sstride);
    a6 = svld1_u8(p_8_lowhalf, src + 6 * sstride);
    a7 = svld1_u8(p_8_lowhalf, src + 7 * sstride);
 
    b0 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(a0), svreinterpret_u32_u8(a4)));
    b1 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(a1), svreinterpret_u32_u8(a5)));
    b2 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(a2), svreinterpret_u32_u8(a6)));
    b3 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(a3), svreinterpret_u32_u8(a7)));
    b4 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(a0), svreinterpret_u32_u8(a4)));
    b5 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(a1), svreinterpret_u32_u8(a5)));
    b6 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(a2), svreinterpret_u32_u8(a6)));
    b7 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(a3), svreinterpret_u32_u8(a7)));
 
    a0 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(b0), svreinterpret_u16_u8(b2)));
    a1 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(b1), svreinterpret_u16_u8(b3)));
    a2 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(b0), svreinterpret_u16_u8(b2)));
    a3 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(b1), svreinterpret_u16_u8(b3)));
    a4 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(b4), svreinterpret_u16_u8(b6)));
    a5 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(b5), svreinterpret_u16_u8(b7)));
    a6 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(b4), svreinterpret_u16_u8(b6)));
    a7 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(b5), svreinterpret_u16_u8(b7)));
 
    b0 = svtrn1_u8(a0, a1);
    b1 = svtrn2_u8(a0, a1);
    b2 = svtrn1_u8(a2, a3);
    b3 = svtrn2_u8(a2, a3);
    b4 = svtrn1_u8(a4, a5);
    b5 = svtrn2_u8(a4, a5);
    b6 = svtrn1_u8(a6, a7);
    b7 = svtrn2_u8(a6, a7);
 
    svst1_u8(p_8_lowhalf, dst, b0);
    svst1_u8(p_8_lowhalf, dst + 1 * dstride, b1);
    svst1_u8(p_8_lowhalf, dst + 2 * dstride, b2);
    svst1_u8(p_8_lowhalf, dst + 3 * dstride, b3);
    svst1_u8(p_8_lowhalf, dst + 4 * dstride, b4);
    svst1_u8(p_8_lowhalf, dst + 5 * dstride, b5);
    svst1_u8(p_8_lowhalf, dst + 6 * dstride, b6);
    svst1_u8(p_8_lowhalf, dst + 7 * dstride, b7);
}
 
void transpose16x16_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride)
{
    svuint8_t a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15;
    svuint8_t b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11, b12, b13, b14, b15;
 
    svbool_t p_8_lowhalf = svptrue_pat_b8(SV_VL16);
 
    a0 = svld1_u8(p_8_lowhalf, src);
    a1 = svld1_u8(p_8_lowhalf, src + 1 * sstride);
    a2 = svld1_u8(p_8_lowhalf, src + 2 * sstride);
    a3 = svld1_u8(p_8_lowhalf, src + 3 * sstride);
    a4 = svld1_u8(p_8_lowhalf, src + 4 * sstride);
    a5 = svld1_u8(p_8_lowhalf, src + 5 * sstride);
    a6 = svld1_u8(p_8_lowhalf, src + 6 * sstride);
    a7 = svld1_u8(p_8_lowhalf, src + 7 * sstride);
    a8 = svld1_u8(p_8_lowhalf, src + 8 * sstride);
    a9 = svld1_u8(p_8_lowhalf, src + 9 * sstride);
    a10 = svld1_u8(p_8_lowhalf, src + 10 * sstride);
    a11 = svld1_u8(p_8_lowhalf, src + 11 * sstride);
    a12 = svld1_u8(p_8_lowhalf, src + 12 * sstride);
    a13 = svld1_u8(p_8_lowhalf, src + 13 * sstride);
    a14 = svld1_u8(p_8_lowhalf, src + 14 * sstride);
    a15 = svld1_u8(p_8_lowhalf, src + 15 * sstride);
 
    b0 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a0), svreinterpret_u64_u8(a8)));
    b1 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a1), svreinterpret_u64_u8(a9)));
    b2 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a2), svreinterpret_u64_u8(a10)));
    b3 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a3), svreinterpret_u64_u8(a11)));
    b4 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a4), svreinterpret_u64_u8(a12)));
    b5 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a5), svreinterpret_u64_u8(a13)));
    b6 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a6), svreinterpret_u64_u8(a14)));
    b7 = svreinterpret_u8_u64(svtrn1_u64(svreinterpret_u64_u8(a7), svreinterpret_u64_u8(a15)));
    b8 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a0), svreinterpret_u64_u8(a8)));
    b9 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a1), svreinterpret_u64_u8(a9)));
    b10 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a2), svreinterpret_u64_u8(a10)));
    b11 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a3), svreinterpret_u64_u8(a11)));
    b12 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a4), svreinterpret_u64_u8(a12)));
    b13 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a5), svreinterpret_u64_u8(a13)));
    b14 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a6), svreinterpret_u64_u8(a14)));
    b15 = svreinterpret_u8_u64(svtrn2_u64(svreinterpret_u64_u8(a7), svreinterpret_u64_u8(a15)));
 
    a0 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b0), svreinterpret_u32_u8(b4)));
    a1 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b1), svreinterpret_u32_u8(b5)));
    a2 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b2), svreinterpret_u32_u8(b6)));
    a3 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b3), svreinterpret_u32_u8(b7)));
    a4 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b0), svreinterpret_u32_u8(b4)));
    a5 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b1), svreinterpret_u32_u8(b5)));
    a6 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b2), svreinterpret_u32_u8(b6)));
    a7 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b3), svreinterpret_u32_u8(b7)));
    a8 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b8), svreinterpret_u32_u8(b12)));
    a9 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b9), svreinterpret_u32_u8(b13)));
    a10 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b10), svreinterpret_u32_u8(b14)));
    a11 = svreinterpret_u8_u32(svtrn1_u32(svreinterpret_u32_u8(b11), svreinterpret_u32_u8(b15)));
    a12 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b8), svreinterpret_u32_u8(b12)));
    a13 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b9), svreinterpret_u32_u8(b13)));
    a14 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b10), svreinterpret_u32_u8(b14)));
    a15 = svreinterpret_u8_u32(svtrn2_u32(svreinterpret_u32_u8(b11), svreinterpret_u32_u8(b15)));
 
    b0 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a0), svreinterpret_u16_u8(a2)));
    b1 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a1), svreinterpret_u16_u8(a3)));
    b2 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a0), svreinterpret_u16_u8(a2)));
    b3 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a1), svreinterpret_u16_u8(a3)));
    b4 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a4), svreinterpret_u16_u8(a6)));
    b5 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a5), svreinterpret_u16_u8(a7)));
    b6 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a4), svreinterpret_u16_u8(a6)));
    b7 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a5), svreinterpret_u16_u8(a7)));
    b8 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a8), svreinterpret_u16_u8(a10)));
    b9 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a9), svreinterpret_u16_u8(a11)));
    b10 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a8), svreinterpret_u16_u8(a10)));
    b11 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a9), svreinterpret_u16_u8(a11)));
    b12 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a12), svreinterpret_u16_u8(a14)));
    b13 = svreinterpret_u8_u16(svtrn1_u16(svreinterpret_u16_u8(a13), svreinterpret_u16_u8(a15)));
    b14 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a12), svreinterpret_u16_u8(a14)));
    b15 = svreinterpret_u8_u16(svtrn2_u16(svreinterpret_u16_u8(a13), svreinterpret_u16_u8(a15)));
 
    a0 = svtrn1_u8(b0, b1);
    a1 = svtrn2_u8(b0, b1);
    a2 = svtrn1_u8(b2, b3);
    a3 = svtrn2_u8(b2, b3);
    a4 = svtrn1_u8(b4, b5);
    a5 = svtrn2_u8(b4, b5);
    a6 = svtrn1_u8(b6, b7);
    a7 = svtrn2_u8(b6, b7);
    a8 = svtrn1_u8(b8, b9);
    a9 = svtrn2_u8(b8, b9);
    a10 = svtrn1_u8(b10, b11);
    a11 = svtrn2_u8(b10, b11);
    a12 = svtrn1_u8(b12, b13);
    a13 = svtrn2_u8(b12, b13);
    a14 = svtrn1_u8(b14, b15);
    a15 = svtrn2_u8(b14, b15);
 
    svst1_u8(p_8_lowhalf, dst, a0);
    svst1_u8(p_8_lowhalf, dst + 1 * dstride, a1);
    svst1_u8(p_8_lowhalf, dst + 2 * dstride, a2);
    svst1_u8(p_8_lowhalf, dst + 3 * dstride, a3);
    svst1_u8(p_8_lowhalf, dst + 4 * dstride, a4);
    svst1_u8(p_8_lowhalf, dst + 5 * dstride, a5);
    svst1_u8(p_8_lowhalf, dst + 6 * dstride, a6);
    svst1_u8(p_8_lowhalf, dst + 7 * dstride, a7);
    svst1_u8(p_8_lowhalf, dst + 8 * dstride, a8);
    svst1_u8(p_8_lowhalf, dst + 9 * dstride, a9);
    svst1_u8(p_8_lowhalf, dst + 10 * dstride, a10);
    svst1_u8(p_8_lowhalf, dst + 11 * dstride, a11);
    svst1_u8(p_8_lowhalf, dst + 12 * dstride, a12);
    svst1_u8(p_8_lowhalf, dst + 13 * dstride, a13);
    svst1_u8(p_8_lowhalf, dst + 14 * dstride, a14);
    svst1_u8(p_8_lowhalf, dst + 15 * dstride, a15);
}
 
void transpose32x32_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride)
{
    transpose16x16_sve_256(dst, src, dstride, sstride);
    transpose16x16_sve_256(dst + 16 * dstride + 16, src + 16 * sstride + 16, dstride, sstride);
    if (dst == src) {
        uint8_t tmp[16 * 16] __attribute__((aligned(64)));
 
        transpose16x16_sve_256(tmp, src + 16, 16, sstride);
        transpose16x16_sve_256(dst + 16, src + 16 * sstride, dstride, sstride);
        svbool_t pg = svptrue_pat_b8(SV_VL16);
        for (int i = 0; i < 16; i++) {
            svst1(pg, dst + (16 + i) * dstride, svld1(pg, tmp + 16 * i));
        }
    } else {
        transpose16x16_sve_256(dst + 16 * dstride, src + 16, dstride, sstride);
        transpose16x16_sve_256(dst + 16, src + 16 * sstride, dstride, sstride);
    }
}
 
void transpose8x8_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride)
{
    svuint16_t a0, a1, a2, a3, a4, a5, a6, a7;
    svuint16_t b0, b1, b2, b3, b4, b5, b6, b7;
    svbool_t p_16_lowhalf = svptrue_pat_b16(SV_VL8);
 
    a0 = svld1_u16(p_16_lowhalf, src);
    a1 = svld1_u16(p_16_lowhalf, src + 1 * sstride);
    a2 = svld1_u16(p_16_lowhalf, src + 2 * sstride);
    a3 = svld1_u16(p_16_lowhalf, src + 3 * sstride);
    a4 = svld1_u16(p_16_lowhalf, src + 4 * sstride);
    a5 = svld1_u16(p_16_lowhalf, src + 5 * sstride);
    a6 = svld1_u16(p_16_lowhalf, src + 6 * sstride);
    a7 = svld1_u16(p_16_lowhalf, src + 7 * sstride);
 
    b0 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a0), svreinterpret_u64_u16(a4)));
    b1 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a1), svreinterpret_u64_u16(a5)));
    b2 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a2), svreinterpret_u64_u16(a6)));
    b3 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a3), svreinterpret_u64_u16(a7)));
    b4 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a0), svreinterpret_u64_u16(a4)));
    b5 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a1), svreinterpret_u64_u16(a5)));
    b6 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a2), svreinterpret_u64_u16(a6)));
    b7 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a3), svreinterpret_u64_u16(a7)));
 
    a0 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b0), svreinterpret_u32_u16(b2)));
    a1 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b1), svreinterpret_u32_u16(b3)));
    a2 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b0), svreinterpret_u32_u16(b2)));
    a3 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b1), svreinterpret_u32_u16(b3)));
    a4 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b4), svreinterpret_u32_u16(b6)));
    a5 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b5), svreinterpret_u32_u16(b7)));
    a6 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b4), svreinterpret_u32_u16(b6)));
    a7 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b5), svreinterpret_u32_u16(b7)));
 
    b0 = svtrn1_u16(a0, a1);
    b1 = svtrn2_u16(a0, a1);
    b2 = svtrn1_u16(a2, a3);
    b3 = svtrn2_u16(a2, a3);
    b4 = svtrn1_u16(a4, a5);
    b5 = svtrn2_u16(a4, a5);
    b6 = svtrn1_u16(a6, a7);
    b7 = svtrn2_u16(a6, a7);
 
    svst1_u16(p_16_lowhalf, dst, b0);
    svst1_u16(p_16_lowhalf, dst + 1 * dstride, b1);
    svst1_u16(p_16_lowhalf, dst + 2 * dstride, b2);
    svst1_u16(p_16_lowhalf, dst + 3 * dstride, b3);
    svst1_u16(p_16_lowhalf, dst + 4 * dstride, b4);
    svst1_u16(p_16_lowhalf, dst + 5 * dstride, b5);
    svst1_u16(p_16_lowhalf, dst + 6 * dstride, b6);
    svst1_u16(p_16_lowhalf, dst + 7 * dstride, b7);
}
 
void transpose16x16_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride)
{
    svuint16_t a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15;
    svuint16_t b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11, b12, b13, b14, b15;
 
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
 
    a0 = svld1_u16(p_16_all, src + 0 * sstride);
    a1 = svld1_u16(p_16_all, src + 1 * sstride);
    a2 = svld1_u16(p_16_all, src + 2 * sstride);
    a3 = svld1_u16(p_16_all, src + 3 * sstride);
    a4 = svld1_u16(p_16_all, src + 4 * sstride);
    a5 = svld1_u16(p_16_all, src + 5 * sstride);
    a6 = svld1_u16(p_16_all, src + 6 * sstride);
    a7 = svld1_u16(p_16_all, src + 7 * sstride);
    a8 = svld1_u16(p_16_all, src + 8 * sstride);
    a9 = svld1_u16(p_16_all, src + 9 * sstride);
    a10 = svld1_u16(p_16_all, src + 10 * sstride);
    a11 = svld1_u16(p_16_all, src + 11 * sstride);
    a12 = svld1_u16(p_16_all, src + 12 * sstride);
    a13 = svld1_u16(p_16_all, src + 13 * sstride);
    a14 = svld1_u16(p_16_all, src + 14 * sstride);
    a15 = svld1_u16(p_16_all, src + 15 * sstride);
 
    b0 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a0), svreinterpret_u64_u16(a8)));
    b1 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a1), svreinterpret_u64_u16(a9)));
    b2 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a2), svreinterpret_u64_u16(a10)));
    b3 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a3), svreinterpret_u64_u16(a11)));
    b4 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a4), svreinterpret_u64_u16(a12)));
    b5 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a5), svreinterpret_u64_u16(a13)));
    b6 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a6), svreinterpret_u64_u16(a14)));
    b7 = svreinterpret_u16_u64(svtrn1_u64(svreinterpret_u64_u16(a7), svreinterpret_u64_u16(a15)));
    b8 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a0), svreinterpret_u64_u16(a8)));
    b9 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a1), svreinterpret_u64_u16(a9)));
    b10 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a2), svreinterpret_u64_u16(a10)));
    b11 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a3), svreinterpret_u64_u16(a11)));
    b12 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a4), svreinterpret_u64_u16(a12)));
    b13 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a5), svreinterpret_u64_u16(a13)));
    b14 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a6), svreinterpret_u64_u16(a14)));
    b15 = svreinterpret_u16_u64(svtrn2_u64(svreinterpret_u64_u16(a7), svreinterpret_u64_u16(a15)));
 
    a0 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b0), svreinterpret_u32_u16(b4)));
    a1 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b1), svreinterpret_u32_u16(b5)));
    a2 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b2), svreinterpret_u32_u16(b6)));
    a3 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b3), svreinterpret_u32_u16(b7)));
    a4 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b0), svreinterpret_u32_u16(b4)));
    a5 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b1), svreinterpret_u32_u16(b5)));
    a6 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b2), svreinterpret_u32_u16(b6)));
    a7 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b3), svreinterpret_u32_u16(b7)));
    a8 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b8), svreinterpret_u32_u16(b12)));
    a9 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b9), svreinterpret_u32_u16(b13)));
    a10 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b10), svreinterpret_u32_u16(b14)));
    a11 = svreinterpret_u16_u32(svtrn1_u32(svreinterpret_u32_u16(b11), svreinterpret_u32_u16(b15)));
    a12 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b8), svreinterpret_u32_u16(b12)));
    a13 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b9), svreinterpret_u32_u16(b13)));
    a14 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b10), svreinterpret_u32_u16(b14)));
    a15 = svreinterpret_u16_u32(svtrn2_u32(svreinterpret_u32_u16(b11), svreinterpret_u32_u16(b15)));
 
    b0 = svtrn1_u16(a0, a2);
    b1 = svtrn1_u16(a1, a3);
    b2 = svtrn2_u16(a0, a2);
    b3 = svtrn2_u16(a1, a3);
    b4 = svtrn1_u16(a4, a6);
    b5 = svtrn1_u16(a5, a7);
    b6 = svtrn2_u16(a4, a6);
    b7 = svtrn2_u16(a5, a7);
    b8 = svtrn1_u16(a8, a10);
    b9 = svtrn1_u16(a9, a11);
    b10 = svtrn2_u16(a8, a10);
    b11 = svtrn2_u16(a9, a11);
    b12 = svtrn1_u16(a12, a14);
    b13 = svtrn1_u16(a13, a15);
    b14 = svtrn2_u16(a12, a14);
    b15 = svtrn2_u16(a13, a15);
 
    a0 = svzip1_u16(b0, b1);
    a1 = svzip2_u16(b0, b1);
    a2 = svzip1_u16(b2, b3);
    a3 = svzip2_u16(b2, b3);
    a4 = svzip1_u16(b4, b5);
    a5 = svzip2_u16(b4, b5);
    a6 = svzip1_u16(b6, b7);
    a7 = svzip2_u16(b6, b7);
    a8 = svzip1_u16(b8, b9);
    a9 = svzip2_u16(b8, b9);
    a10 = svzip1_u16(b10, b11);
    a11 = svzip2_u16(b10, b11);
    a12 = svzip1_u16(b12, b13);
    a13 = svzip2_u16(b12, b13);
    a14 = svzip1_u16(b14, b15);
    a15 = svzip2_u16(b14, b15);
 
    svst1_u16(p_16_all, dst + 0 * dstride, a0);
    svst1_u16(p_16_all, dst + 1 * dstride, a2);
    svst1_u16(p_16_all, dst + 2 * dstride, a4);
    svst1_u16(p_16_all, dst + 3 * dstride, a6);
    svst1_u16(p_16_all, dst + 4 * dstride, a8);
    svst1_u16(p_16_all, dst + 5 * dstride, a10);
    svst1_u16(p_16_all, dst + 6 * dstride, a12);
    svst1_u16(p_16_all, dst + 7 * dstride, a14);
    svst1_u16(p_16_all, dst + 8 * dstride, a1);
    svst1_u16(p_16_all, dst + 9 * dstride, a3);
    svst1_u16(p_16_all, dst + 10 * dstride, a5);
    svst1_u16(p_16_all, dst + 11 * dstride, a7);
    svst1_u16(p_16_all, dst + 12 * dstride, a9);
    svst1_u16(p_16_all, dst + 13 * dstride, a11);
    svst1_u16(p_16_all, dst + 14 * dstride, a13);
    svst1_u16(p_16_all, dst + 15 * dstride, a15);
}
 
void transpose32x32_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride)
{
    // assumption: there is no partial overlap
    transpose16x16_sve_256(dst, src, dstride, sstride);
    transpose16x16_sve_256(dst + 16 * dstride + 16, src + 16 * sstride + 16, dstride, sstride);
    if (dst == src) {
        uint16_t tmp[16 * 16] __attribute__((aligned(64)));
 
        transpose16x16_sve_256(tmp, src + 16, 16, sstride);
        transpose16x16_sve_256(dst + 16, src + 16 * sstride, dstride, sstride);
        svbool_t pg = svptrue_pat_b16(SV_VL16);
        for (int i = 0; i < 16; i++) {
            svst1(pg, dst + (16 + i) * dstride, svld1(pg, tmp + 16 * i));
        }
    } else {
        transpose16x16_sve_256(dst + 16 * dstride, src + 16, dstride, sstride);
        transpose16x16_sve_256(dst + 16, src + 16 * sstride, dstride, sstride);
    }
}
}