/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "slicetype.h" // LOWRES_COST_MASK
#include "sve-pixel-prim.h"
#include "sve-common.h"
#include "sve-utils.h"

namespace {
template <int lx, int ly>
void pixelavg_pp_sve(pixel *dst, intptr_t dstride, const pixel *src0, intptr_t sstride0, const pixel *src1,
    intptr_t sstride1, int)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, lx);

#if HIGH_BIT_DEPTH
            svuint16_t p1 = svld1_u16(pg, &src0[x]);
            svuint16_t p2 = svld1_u16(pg, &src1[x]);
#else // if HIGH_BIT_DEPTH
            svuint16_t p1 = svld1ub_u16(pg, &src0[x]);
            svuint16_t p2 = svld1ub_u16(pg, &src1[x]);
#endif // if HIGH_BIT_DEPTH

            svuint16_t sum = svadd_u16_x(pg, p1, p2);
            sum = svadd_n_u16_x(pg, sum, 1);
            sum = svlsr_n_u16_x(pg, sum, 1);

#if HIGH_BIT_DEPTH
            svst1_u16(pg, &dst[x], sum);
#else // if HIGH_BIT_DEPTH
            svst1b_u16(pg, &dst[x], sum);
#endif // if HIGH_BIT_DEPTH
        }

        src0 += sstride0;
        src1 += sstride1;
        dst += dstride;
    }
}

template <int lx, int ly>
void addAvg_sve(const int16_t *src0, const int16_t *src1, pixel *dst, intptr_t src0Stride, intptr_t src1Stride,
    intptr_t dstStride)
{
    int16_t shiftNum = IF_INTERNAL_PREC + 1 - X265_DEPTH;
    int16_t offset = (1 << (shiftNum - 1)) + 2 * IF_INTERNAL_OFFS;
    int16_t clipMax = (1 << X265_DEPTH) - 1;
    int16_t clipMin = 0;
    int stepX = svcntb() / sizeof(int32_t);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
            svbool_t pg = svwhilelt_b32(x, lx);

            svint32_t p1 = svld1sh_s32(pg, &src0[x]);
            svint32_t p2 = svld1sh_s32(pg, &src1[x]);
            svint32_t sum = svadd_s32_x(pg, p1, p2);

            sum = svadd_n_s32_x(pg, sum, offset);
            sum = svasr_n_s32_x(pg, sum, shiftNum);
            sum = svmin_n_s32_x(pg, sum, clipMax);
            sum = svmax_n_s32_x(pg, sum, clipMin);

#if HIGH_BIT_DEPTH
            svst1h_u32(pg, &dst[x], svreinterpret_u32_s32(sum));
#else // if HIGH_BIT_DEPTH
            svst1b_u32(pg, &dst[x], svreinterpret_u32_s32(sum));
#endif // if HIGH_BIT_DEPTH
        }

        src0 += src0Stride;
        src1 += src1Stride;
        dst += dstStride;
    }
}

template <int lx, int ly> void blockcopy_pp_sve(pixel *a, intptr_t stridea, const pixel *b, intptr_t strideb)
{
    int stepX = svcntb() / sizeof(pixel);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
#if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b16(x, lx);
            svuint16_t temp = svld1_u16(pg, &b[x]);
            svst1_u16(pg, &a[x], temp);
#else // if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b8(x, lx);
            svuint8_t temp = svld1_u8(pg, &b[x]);
            svst1_u8(pg, &a[x], temp);
#endif // if HIGH_BIT_DEPTH
        }

        a += stridea;
        b += strideb;
    }
}

template <int lx, int ly> void blockcopy_ss_sve(int16_t *a, intptr_t stridea, const int16_t *b, intptr_t strideb)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, lx);
            svint16_t temp = svld1_s16(pg, &b[x]);
            svst1_s16(pg, &a[x], temp);
        }

        a += stridea;
        b += strideb;
    }
}

template <int lx, int ly> void blockcopy_sp_sve(pixel *a, intptr_t stridea, const int16_t *b, intptr_t strideb)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, lx);
            svuint16_t temp = svreinterpret_u16_s16(svld1_s16(pg, &b[x]));
#if HIGH_BIT_DEPTH
            svst1_u16(pg, &a[x], temp);
#else // if HIGH_BIT_DEPTH
            svst1b_u16(pg, &a[x], temp);
#endif // if HIGH_BIT_DEPTH
        }

        a += stridea;
        b += strideb;
    }
}

template <int lx, int ly> void blockcopy_ps_sve(int16_t *a, intptr_t stridea, const pixel *b, intptr_t strideb)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < ly; y++) {
        for (int x = 0; x < lx; x += stepX) {
#if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b16(x, lx);
            svint16_t temp = svreinterpret_s16_u16(svld1_u16(pg, &b[x]));
            svst1_s16(pg, a + x, temp);
#else // if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b16(x, lx);
            svint16_t temp = svld1ub_s16(pg, &b[x]);
            svst1_s16(pg, a + x, temp);
#endif // if HIGH_BIT_DEPTH
        }

        a += stridea;
        b += strideb;
    }
}

template <int size> void cpy2Dto1D_shl_sve(int16_t *dst, const int16_t *src, intptr_t srcStride, int shift)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, size);
            svint16_t srcVec = svld1_s16(pg, &src[x]);
            svst1_s16(pg, &dst[x], svlsl_n_s16_x(pg, srcVec, shift));
        }

        src += srcStride;
        dst += size;
    }
}

template <int size> void cpy2Dto1D_shr_sve(int16_t *dst, const int16_t *src, intptr_t srcStride, int shift)
{
    int16_t round = 1 << (shift - 1);
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, size);
            svint16_t srcVec = svld1_s16(pg, &src[x]);
            srcVec = svadd_n_s16_x(pg, srcVec, round);
            svst1_s16(pg, &dst[x], svasr_n_s16_x(pg, srcVec, shift));
        }

        src += srcStride;
        dst += size;
    }
}

template <int size> void cpy1Dto2D_shl_sve(int16_t *dst, const int16_t *src, intptr_t dstStride, int shift)
{
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, size);
            svint16_t srcVec = svld1_s16(pg, &src[x]);
            svst1_s16(pg, &dst[x], svlsl_n_s16_x(pg, srcVec, shift));
        }

        src += size;
        dst += dstStride;
    }
}

template <int size> void cpy1Dto2D_shr_sve(int16_t *dst, const int16_t *src, intptr_t dstStride, int shift)
{
    int16_t round = 1 << (shift - 1);
    int stepX = svcntb() / sizeof(int16_t);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x += stepX) {
            svbool_t pg = svwhilelt_b16(x, size);
            svint16_t srcVec = svld1_s16(pg, &src[x]);
            srcVec = svadd_n_s16_x(pg, srcVec, round);
            svst1_s16(pg, &dst[x], svasr_n_s16_x(pg, srcVec, shift));
        }

        src += size;
        dst += dstStride;
    }
}

template <int blockSize> void getResidual_sve(const pixel *fenc, const pixel *pre, int16_t *residual, intptr_t stride)
{
    int step = svcntb() / sizeof(int16_t);

    for (int y = 0; y < blockSize; y++) {
        for (int x = 0; x < blockSize; x += step) {
            svbool_t pg = svwhilelt_b16(x, blockSize);
#if HIGH_BIT_DEPTH
            svint16_t vecFenc = svld1_s16(pg, (int16_t *)(fenc + x));
            svint16_t vecPre = svld1_s16(pg, (int16_t *)(pre + x));
#else // if HIGH_BIT_DEPTH
            svint16_t vecFenc = svld1ub_s16(pg, fenc + x);
            svint16_t vecPre = svld1ub_s16(pg, pre + x);
#endif // if HIGH_BIT_DEPTH
            svint16_t vecResidual = svsub_s16_x(pg, vecFenc, vecPre);
            svst1_s16(pg, residual + x, vecResidual);
        }

        fenc += stride;
        residual += stride;
        pre += stride;
    }
}

template <int size> void blockfill_s_sve(int16_t *dst, intptr_t dstride, int16_t val)
{
    int step = svcntb() / sizeof(int16_t);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x += step) {
            svbool_t pg = svwhilelt_b16(x, size);
            svint16_t vecVal = svdup_n_s16(val);
            svst1_s16(pg, dst + x, vecVal);
        }

        dst += dstride;
    }
}

void estimateCUPropagateCost_sve(int *dst, const uint16_t *propagateIn, const int32_t *intraCosts,
    const uint16_t *interCosts, const int32_t *invQscales, const double *fpsFactor, int len)
{
    const double rangeFactor = 256.0;
    double fps = *fpsFactor / rangeFactor;
    double factor = 0.5;
    int step = svcntb() / sizeof(int64_t);

    for (int i = 0; i < len; i += step) {
        svbool_t pg = svwhilelt_b64(i, len);
        svint64_t vecIntraCost = svld1sw_s64(pg, intraCosts);
        svint64_t vecInterCost = svld1uh_s64(pg, interCosts);
        vecInterCost = svmin_s64_x(pg, vecIntraCost, svand_n_s64_x(pg, vecInterCost, LOWRES_COST_MASK));

        svfloat64_t vecPropagateIntra = svcvt_f64_s64_x(pg, svmul_s64_x(pg, vecIntraCost, svld1sw_s64(pg, invQscales)));
        svfloat64_t vecPropagateIn = svcvt_f64_u64_x(pg, svld1uh_u64(pg, propagateIn));
        svfloat64_t vecPropagateAmount = svmla_n_f64_x(pg, vecPropagateIn, vecPropagateIntra, fps);
        svfloat64_t vecPropagateNum = svcvt_f64_s64_x(pg, svsub_s64_x(pg, vecIntraCost, vecInterCost));
        svfloat64_t propagateDenom = svcvt_f64_s64_x(pg, vecIntraCost);

        svfloat64_t vecDst = svdiv_f64_x(pg, vecPropagateNum, propagateDenom);
        vecDst = svmad_n_f64_x(pg, vecPropagateAmount, vecDst, factor);
        svst1w_s64(pg, dst, svcvt_s64_f64_x(pg, vecDst));

        dst += step;
        propagateIn += step;
        intraCosts += step;
        interCosts += step;
        invQscales += step;
    }
}

/* Conversion between double and Q8.8 fixed point (big-endian) for storage */
void cuTreeFix8Pack_sve(uint16_t *dst, double *src, int count)
{
    int step = svcntb() / sizeof(double);
    double factor = 256.0;

    for (int x = 0; x < count; x += step) {
        svbool_t pg = svwhilelt_b64(x, count);
        svfloat64_t vecSrc = svld1_f64(pg, src + x);
        vecSrc = svmul_n_f64_x(pg, vecSrc, factor);
        svint64_t cvt = svcvt_s64_f64_x(pg, vecSrc);
        svst1h_u64(pg, dst + x, svreinterpret_u64_s64(cvt));
    }
}

void cuTreeFix8Unpack_sve(double *dst, uint16_t *src, int count)
{
    int step = svcntb() / sizeof(double);
    double factor = 256.0;

    for (int x = 0; x < count; x += step) {
        svbool_t pg = svwhilelt_b64(x, count);
        svint64_t vecSrc = svld1sh_s64(pg, (int16_t *)src + x);
        svfloat64_t vecDst = svcvt_f64_s64_x(pg, vecSrc);
        vecDst = svdiv_n_f64_x(pg, vecDst, (float64_t)(factor));
        svst1_f64(pg, dst + x, vecDst);
    }
}

void planecopy_cp_sve(const uint8_t *src, intptr_t srcStride, pixel *dst, intptr_t dstStride, int width, int height,
    int shift)
{
    int step = svcntb() / sizeof(pixel);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
#if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t srcVec = svld1ub_u16(pg, &src[x]);
            srcVec = svlsl_n_u16_x(pg, srcVec, shift);
            svst1_u16(pg, &dst[x], srcVec);
#else // if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b8(x, width);
            svuint8_t srcVec = svld1_u8(pg, &src[x]);
            srcVec = svlsl_n_u8_x(pg, srcVec, shift);
            svst1_u8(pg, &dst[x], srcVec);
#endif // if HIGH_BIT_DEPTH
        }

        dst += dstStride;
        src += srcStride;
    }
}

void planecopy_sp_sve(const uint16_t *src, intptr_t srcStride, pixel *dst, intptr_t dstStride, int width, int height,
    int shift, uint16_t mask)
{
    int step = svcntb() / sizeof(uint16_t);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t srcVec = svld1_u16(pg, &src[x]);
            srcVec = svlsr_n_u16_x(pg, srcVec, shift);
            srcVec = svand_n_u16_x(pg, srcVec, mask);
#if HIGH_BIT_DEPTH
            svst1_u16(pg, &dst[x], srcVec);
#else // if HIGH_BIT_DEPTH
            svst1b_u16(pg, &dst[x], srcVec);
#endif // if HIGH_BIT_DEPTH
        }

        dst += dstStride;
        src += srcStride;
    }
}

void planecopy_pp_shr_sve(const pixel *src, intptr_t srcStride, pixel *dst, intptr_t dstStride, int width, int height,
    int shift)
{
    int step = svcntb() / sizeof(pixel);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
#if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t srcVec = svld1_u16(pg, &src[x]);
            srcVec = svlsr_n_u16_x(pg, srcVec, shift);
            svst1_u16(pg, &dst[x], srcVec);
#else // if HIGH_BIT_DEPTH
            svbool_t pg = svwhilelt_b8(x, width);
            svuint8_t srcVec = svld1_u8(pg, &src[x]);
            srcVec = svlsr_n_u8_x(pg, srcVec, shift);
            svst1_u8(pg, &dst[x], srcVec);
#endif // if HIGH_BIT_DEPTH
        }

        dst += dstStride;
        src += srcStride;
    }
}

void planecopy_sp_shl_sve(const uint16_t *src, intptr_t srcStride, pixel *dst, intptr_t dstStride, int width,
    int height, int shift, uint16_t mask)
{
    int step = svcntb() / sizeof(uint16_t);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t srcVec = svld1_u16(pg, &src[x]);
            srcVec = svlsl_n_u16_x(pg, srcVec, shift);
            srcVec = svand_n_u16_x(pg, srcVec, mask);
#if HIGH_BIT_DEPTH
            svst1_u16(pg, &dst[x], srcVec);
#else // if HIGH_BIT_DEPTH
            svst1b_u16(pg, &dst[x], srcVec);
#endif // if HIGH_BIT_DEPTH
        }

        dst += dstStride;
        src += srcStride;
    }
}

#if HIGH_BIT_DEPTH
void weight_pp_sve(const pixel *src, pixel *dst, intptr_t stride, int width, int height, int w0, int round, int shift,
    int offset)
{
    int step = svcntb() / sizeof(int16_t);

    svint32_t vecDst0;
    svint32_t vecDst1;
    svint32_t vecW0 = svdup_n_s32(w0);
    const int correction = (IF_INTERNAL_PREC - X265_DEPTH);
    int highOffset = svcntw();
    int max = (1 << X265_DEPTH) - 1;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t vecSrc = svld1_u16(pg, src + x);
            vecSrc = svlsl_n_u16_x(pg, vecSrc, correction);
            svint16_t vecDst = svreinterpret_s16_u16(vecSrc);
            vecDst0 = svunpklo_s32(vecDst);
            vecDst1 = svunpkhi_s32(vecDst);
            svbool_t pg0 = svunpklo_b(pg);
            svbool_t pg1 = svunpkhi_b(pg);

            vecDst0 = svmad_n_s32_x(pg0, vecDst0, vecW0, round);
            vecDst1 = svmad_n_s32_x(pg1, vecDst1, vecW0, round);
            vecDst0 = svasr_n_s32_x(pg0, vecDst0, shift);
            vecDst1 = svasr_n_s32_x(pg1, vecDst1, shift);
            vecDst0 = svadd_n_s32_x(pg0, vecDst0, offset);
            vecDst1 = svadd_n_s32_x(pg1, vecDst1, offset);
            vecDst0 = svmin_n_s32_x(pg0, svmax_n_s32_x(pg0, vecDst0, 0), max);
            vecDst1 = svmin_n_s32_x(pg1, svmax_n_s32_x(pg1, vecDst1, 0), max);

            svst1h_u32(pg0, dst + x, svreinterpret_u32_s32(vecDst0));
            svst1h_u32(pg1, dst + x + highOffset, svreinterpret_u32_s32(vecDst1));
        }

        src += stride;
        dst += stride;
    }
}
#else
void weight_pp_sve(const pixel *src, pixel *dst, intptr_t stride, int width, int height, int w0, int round, int shift,
    int offset)
{
    int step = svcntw();

    const int correction = (IF_INTERNAL_PREC - X265_DEPTH);
    int max = (1 << X265_DEPTH) - 1;

    int coeff = w0 << correction;

    if ((coeff & ((1 << shift) - 1)) == 0) {
        int coeff_w = coeff >> shift;
        int tail = (round >> shift) + offset;
        if (((PIXEL_MAX * coeff_w + tail) >> 16) == 0) {
            for (int y = 0; y < height; y++) {
                svint16_t v_w0 = svdup_s16(coeff_w);
                svint16_t v_tail = svdup_s16(tail);
                int x = 0;
                for (x = 0; x < width; x += svcnth()) {
                    svbool_t pg0 = svwhilelt_b16(x, width);
                    svint16_t vecDst0 = svld1ub_s16(pg0, src + x);
                    vecDst0 = svmad_s16_x(pg0, vecDst0, v_w0, v_tail);
                    vecDst0 = svmin_n_s16_x(pg0, svmax_n_s16_x(pg0, vecDst0, 0), max);
                    svst1b_u16(pg0, dst + x, svreinterpret_u16_s16(vecDst0));
                }

                src += stride;
                dst += stride;
            }
        } else {
            svint32_t v_w0 = svdup_s32(coeff_w);
            svint32_t v_tail = svdup_s32(tail);
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x += step) {
                    svbool_t pg0 = svwhilelt_b32(x, width);

                    svint32_t vecDst0 = svld1ub_s32(pg0, src + x);

                    vecDst0 = svmad_s32_x(pg0, vecDst0, v_w0, v_tail);
                    vecDst0 = svmin_n_s32_x(pg0, svmax_n_s32_x(pg0, vecDst0, 0), max);
                    svst1b_u32(pg0, dst + x, svreinterpret_u32_s32(vecDst0));
                }

                src += stride;
                dst += stride;
            }
        }
    } else {
        svint32_t vc = svdup_s32(coeff);
        for (int y = 0; y < height; y++) {
            int x = 0;
            for (x = 0; x < width; x += step) {
                svbool_t pg0 = svwhilelt_b32(x, width);

                svint32_t vecDst0 = svld1ub_s32(pg0, src + x);

                vecDst0 = svmad_n_s32_x(pg0, vecDst0, vc, round);
                vecDst0 = svasr_n_s32_x(pg0, vecDst0, shift);
                vecDst0 = svadd_n_s32_x(pg0, vecDst0, offset);
                vecDst0 = svmin_n_s32_x(pg0, svmax_n_s32_x(pg0, vecDst0, 0), max);
                svst1b_u32(pg0, dst + x, svreinterpret_u32_s32(vecDst0));
            }

            src += stride;
            dst += stride;
        }
    }
}
#endif
void weight_sp_sve(const int16_t *src, pixel *dst, intptr_t srcStride, intptr_t dstStride, int width, int height,
    int w0, int round, int shift, int offset)
{
    int step = svcntw();

    svint32_t vecW0 = svdup_n_s32(w0);
    int max = (1 << X265_DEPTH) - 1;

    for (int y = 0; y < height; y++) {
        int x = 0;
        for (x = 0; x < width; x += step) {
            svbool_t pg0 = svwhilelt_b32(x, width);
            svint32_t vecDst0 = svld1sh_s32(pg0, src + x);

            vecDst0 = svadd_n_s32_x(pg0, vecDst0, IF_INTERNAL_OFFS);
            vecDst0 = svmad_n_s32_x(pg0, vecDst0, vecW0, round);
            vecDst0 = svasr_n_s32_x(pg0, vecDst0, shift);
            vecDst0 = svadd_n_s32_x(pg0, vecDst0, offset);
            vecDst0 = svmin_n_s32_x(pg0, svmax_n_s32_x(pg0, vecDst0, 0), max);

#if HIGH_BIT_DEPTH
            svst1h_u32(pg0, dst + x, svreinterpret_u32_s32(vecDst0));

#else // if HIGH_BIT_DEPTH
            svst1b_u32(pg0, dst + x, svreinterpret_u32_s32(vecDst0));

#endif // if HIGH_BIT_DEPTH
        }

        src += srcStride;
        dst += dstStride;
    }
}

#if HIGH_BIT_DEPTH
pixel planeClipAndMax_sve(pixel *src, intptr_t stride, int width, int height, uint64_t *outsum, const pixel minPix,
    const pixel maxPix)
{
    int step = svcntb() / sizeof(pixel);
    uint64_t sumLuma = 0;
    svuint16_t vecMaxLumaLevel = svdup_n_u16(0);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += step) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t vecSrc = svld1_u16(pg, src + x);
            vecSrc = svmax_n_u16_x(pg, vecSrc, minPix);
            vecSrc = svmin_n_u16_x(pg, vecSrc, maxPix);
            svst1_u16(pg, src + x, vecSrc);
            vecMaxLumaLevel = svmax_u16_m(pg, vecMaxLumaLevel, vecSrc);
            sumLuma += svaddv_u16(pg, vecSrc);
        }

        src += stride;
    }

    *outsum = sumLuma;
    return svmaxv_u16(svptrue_b16(), vecMaxLumaLevel);
}
#endif // if HIGH_BIT_DEPTH

// transpose_sve
template <int blockSize> void transpose_sve_256(pixel *dst, const pixel *src, intptr_t stride)
{
    for (int k = 0; k < blockSize; k++) {
        for (int l = 0; l < blockSize; l++) {
            dst[k * blockSize + l] = src[l * stride + k];
        }
    }
}

template <> void transpose_sve_256<8>(pixel *dst, const pixel *src, intptr_t stride)
{
    X265_NS::transpose8x8_sve_256(dst, src, 8, stride);
}

template <> void transpose_sve_256<16>(pixel *dst, const pixel *src, intptr_t stride)
{
    X265_NS::transpose16x16_sve_256(dst, src, 16, stride);
}

template <> void transpose_sve_256<32>(pixel *dst, const pixel *src, intptr_t stride)
{
    X265_NS::transpose32x32_sve_256(dst, src, 32, stride);
}

template <> void transpose_sve_256<64>(pixel *dst, const pixel *src, intptr_t stride)
{
    X265_NS::transpose32x32_sve_256(dst, src, 64, stride);
    X265_NS::transpose32x32_sve_256(dst + 32 * 64 + 32, src + 32 * stride + 32, 64, stride);
    X265_NS::transpose32x32_sve_256(dst + 32 * 64, src + 32, 64, stride);
    X265_NS::transpose32x32_sve_256(dst + 32, src + 32 * stride, 64, stride);
}

void ssim_4x4x2_core_sve_256(const pixel *pix1, intptr_t stride1, const pixel *pix2, intptr_t stride2, int sums[2][4])
{
    svbool_t p_32_all = svptrue_pat_b32(SV_VL8);
    svbool_t p_32_lowhalf = svptrue_pat_b32(SV_VL4);

#if HIGH_BIT_DEPTH
    svbool_t p_16_lowhalf = svptrue_pat_b16(SV_VL8);
    svuint16_t v_pix1_0 = svld1_u16(p_16_lowhalf, pix1);
    svuint16_t v_pix1_1 = svld1_u16(p_16_lowhalf, pix1 + stride1 * 1);
    svuint16_t v_pix1_2 = svld1_u16(p_16_lowhalf, pix1 + stride1 * 2);
    svuint16_t v_pix1_3 = svld1_u16(p_16_lowhalf, pix1 + stride1 * 3);
    svuint16_t v_pix2_0 = svld1_u16(p_16_lowhalf, pix2);
    svuint16_t v_pix2_1 = svld1_u16(p_16_lowhalf, pix2 + stride2 * 1);
    svuint16_t v_pix2_2 = svld1_u16(p_16_lowhalf, pix2 + stride2 * 2);
    svuint16_t v_pix2_3 = svld1_u16(p_16_lowhalf, pix2 + stride2 * 3);

    // use svunpklo_s32 widen, avoid odd and even process
    svuint32_t v_pix1_0_widen = svunpklo_u32(v_pix1_0);
    svuint32_t v_pix1_1_widen = svunpklo_u32(v_pix1_1);
    svuint32_t v_pix1_2_widen = svunpklo_u32(v_pix1_2);
    svuint32_t v_pix1_3_widen = svunpklo_u32(v_pix1_3);
    svuint32_t v_pix2_0_widen = svunpklo_u32(v_pix2_0);
    svuint32_t v_pix2_1_widen = svunpklo_u32(v_pix2_1);
    svuint32_t v_pix2_2_widen = svunpklo_u32(v_pix2_2);
    svuint32_t v_pix2_3_widen = svunpklo_u32(v_pix2_3);

    svuint64_t v_zero = svdup_n_u64(0);
    // ss = ss + a*a + b*b
    svuint64_t v_ss = svdot_u64(v_zero, v_pix1_0, v_pix1_0);
    v_ss = svdot_u64(v_ss, v_pix1_1, v_pix1_1);
    v_ss = svdot_u64(v_ss, v_pix1_2, v_pix1_2);
    v_ss = svdot_u64(v_ss, v_pix1_3, v_pix1_3);
    v_ss = svdot_u64(v_ss, v_pix2_0, v_pix2_0);
    v_ss = svdot_u64(v_ss, v_pix2_1, v_pix2_1);
    v_ss = svdot_u64(v_ss, v_pix2_2, v_pix2_2);
    v_ss = svdot_u64(v_ss, v_pix2_3, v_pix2_3);

    // s12 = s12 + a*b
    svuint64_t v_s12 = svdot_u64(v_zero, v_pix1_0, v_pix2_0);
    v_s12 = svdot_u64(v_s12, v_pix1_1, v_pix2_1);
    v_s12 = svdot_u64(v_s12, v_pix1_2, v_pix2_2);
    v_s12 = svdot_u64(v_s12, v_pix1_3, v_pix2_3);
    sums[0][2] = static_cast<int>(svlastb_u64(svwhilele_b64(0, 0), v_ss));
    sums[1][2] = static_cast<int>(svlastb_u64(svwhilele_b64(0, 1), v_ss));
    sums[0][3] = static_cast<int>(svlastb_u64(svwhilele_b64(0, 0), v_s12));
    sums[1][3] = static_cast<int>(svlastb_u64(svwhilele_b64(0, 1), v_s12));

#else // if HIGH_BIT_DEPTH
    svbool_t p_8_0_7 = svptrue_pat_b8(SV_VL8);
    svuint8_t v_pix1_0 = svld1_u8(p_8_0_7, pix1);
    svuint8_t v_pix1_1 = svld1_u8(p_8_0_7, pix1 + stride1 * 1);
    svuint8_t v_pix1_2 = svld1_u8(p_8_0_7, pix1 + stride1 * 2);
    svuint8_t v_pix1_3 = svld1_u8(p_8_0_7, pix1 + stride1 * 3);
    svuint8_t v_pix2_0 = svld1_u8(p_8_0_7, pix2);
    svuint8_t v_pix2_1 = svld1_u8(p_8_0_7, pix2 + stride2 * 1);
    svuint8_t v_pix2_2 = svld1_u8(p_8_0_7, pix2 + stride2 * 2);
    svuint8_t v_pix2_3 = svld1_u8(p_8_0_7, pix2 + stride2 * 3);

    // use svunpklo_s32 widen, avoid odd and even process
    svuint32_t v_pix1_0_widen = svunpklo_u32(svunpklo_u16(v_pix1_0));
    svuint32_t v_pix1_1_widen = svunpklo_u32(svunpklo_u16(v_pix1_1));
    svuint32_t v_pix1_2_widen = svunpklo_u32(svunpklo_u16(v_pix1_2));
    svuint32_t v_pix1_3_widen = svunpklo_u32(svunpklo_u16(v_pix1_3));
    svuint32_t v_pix2_0_widen = svunpklo_u32(svunpklo_u16(v_pix2_0));
    svuint32_t v_pix2_1_widen = svunpklo_u32(svunpklo_u16(v_pix2_1));
    svuint32_t v_pix2_2_widen = svunpklo_u32(svunpklo_u16(v_pix2_2));
    svuint32_t v_pix2_3_widen = svunpklo_u32(svunpklo_u16(v_pix2_3));

    svuint32_t v_zero = svdup_n_u32(0);
    svuint32_t v_ss = svdot_u32(v_zero, v_pix1_0, v_pix1_0);
    v_ss = svdot_u32(v_ss, v_pix1_1, v_pix1_1);
    v_ss = svdot_u32(v_ss, v_pix1_2, v_pix1_2);
    v_ss = svdot_u32(v_ss, v_pix1_3, v_pix1_3);
    v_ss = svdot_u32(v_ss, v_pix2_0, v_pix2_0);
    v_ss = svdot_u32(v_ss, v_pix2_1, v_pix2_1);
    v_ss = svdot_u32(v_ss, v_pix2_2, v_pix2_2);
    v_ss = svdot_u32(v_ss, v_pix2_3, v_pix2_3);

    // s12 = s12 + a*b
    svuint32_t v_s12 = svdot_u32(v_zero, v_pix1_0, v_pix2_0);
    v_s12 = svdot_u32(v_s12, v_pix1_1, v_pix2_1);
    v_s12 = svdot_u32(v_s12, v_pix1_2, v_pix2_2);
    v_s12 = svdot_u32(v_s12, v_pix1_3, v_pix2_3);
    sums[0][2] = static_cast<int>(svlastb_u32(svwhilele_b32(0, 0), v_ss));
    sums[1][2] = static_cast<int>(svlastb_u32(svwhilele_b32(0, 1), v_ss));
    sums[0][3] = static_cast<int>(svlastb_u32(svwhilele_b32(0, 0), v_s12));
    sums[1][3] = static_cast<int>(svlastb_u32(svwhilele_b32(0, 1), v_s12));

#endif // if HIGH_BIT_DEPTH
    // s1 = s1 + a/b
    svuint32_t v_s1_tmp0 = svadd_u32_m(p_32_all, v_pix1_0_widen, v_pix1_1_widen);
    svuint32_t v_s1_tmp1 = svadd_u32_m(p_32_all, v_pix1_2_widen, v_pix1_3_widen);
    svuint32_t v_s2_tmp0 = svadd_u32_m(p_32_all, v_pix2_0_widen, v_pix2_1_widen);
    svuint32_t v_s2_tmp1 = svadd_u32_m(p_32_all, v_pix2_2_widen, v_pix2_3_widen);

    svuint32_t v_s1 = svadd_u32_m(p_32_all, v_s1_tmp0, v_s1_tmp1);
    svuint32_t v_s2 = svadd_u32_m(p_32_all, v_s2_tmp0, v_s2_tmp1);

    sums[0][0] = static_cast<int>(svaddv_u32(p_32_lowhalf, v_s1));
    sums[1][0] = static_cast<int>(svaddv_u32(p_32_all, v_s1)) - sums[0][0];
    sums[0][1] = static_cast<int>(svaddv_u32(p_32_lowhalf, v_s2));
    sums[1][1] = static_cast<int>(svaddv_u32(p_32_all, v_s2)) - sums[0][1];
}
} // namespace

namespace X265_NS {
static void setupLumaPUPrimitives_sve(EncoderPrimitives &p)
{
#define LUMA_PU_SVE(W, H)                                                     \
    do {                                                                      \
        p.pu[LUMA_##W##x##H].pixelavg_pp[NONALIGNED] = pixelavg_pp_sve<W, H>; \
        p.pu[LUMA_##W##x##H].pixelavg_pp[ALIGNED] = pixelavg_pp_sve<W, H>;    \
        p.pu[LUMA_##W##x##H].addAvg[NONALIGNED] = addAvg_sve<W, H>;           \
        p.pu[LUMA_##W##x##H].addAvg[ALIGNED] = addAvg_sve<W, H>;              \
        p.pu[LUMA_##W##x##H].copy_pp = blockcopy_pp_sve<W, H>;                \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    LUMA_PU_SVE(4, 4);
    LUMA_PU_SVE(4, 8);
    LUMA_PU_SVE(4, 16);
    LUMA_PU_SVE(8, 4);
    LUMA_PU_SVE(8, 8);
    LUMA_PU_SVE(8, 16);
    LUMA_PU_SVE(8, 32);
    LUMA_PU_SVE(12, 16);
    LUMA_PU_SVE(16, 4);
    LUMA_PU_SVE(16, 8);
    LUMA_PU_SVE(16, 12);
    LUMA_PU_SVE(16, 16);
    LUMA_PU_SVE(16, 32);
    LUMA_PU_SVE(16, 64);
    LUMA_PU_SVE(24, 32);
    LUMA_PU_SVE(32, 8);
    LUMA_PU_SVE(32, 16);
    LUMA_PU_SVE(32, 24);
    LUMA_PU_SVE(32, 64);
    LUMA_PU_SVE(48, 64);
    LUMA_PU_SVE(64, 16);
    LUMA_PU_SVE(64, 32);
    LUMA_PU_SVE(64, 48);
    LUMA_PU_SVE(32, 32);
    LUMA_PU_SVE(64, 64);
#endif
#undef LUMA_PU_SVE
}

static void setupLumaCUPrimitives_sve(EncoderPrimitives &p)
{
#define LUMA_CU_SVE(W, H)                                                       \
    do {                                                                        \
        p.cu[BLOCK_##W##x##H].calcresidual[NONALIGNED] = getResidual_sve<W>;    \
        p.cu[BLOCK_##W##x##H].calcresidual[ALIGNED] = getResidual_sve<W>;       \
        p.cu[BLOCK_##W##x##H].blockfill_s[NONALIGNED] = blockfill_s_sve<W>;     \
        p.cu[BLOCK_##W##x##H].blockfill_s[ALIGNED] = blockfill_s_sve<W>;        \
        p.cu[BLOCK_##W##x##H].cpy2Dto1D_shl = cpy2Dto1D_shl_sve<W>;             \
        p.cu[BLOCK_##W##x##H].cpy2Dto1D_shr = cpy2Dto1D_shr_sve<W>;             \
        p.cu[BLOCK_##W##x##H].cpy1Dto2D_shl[NONALIGNED] = cpy1Dto2D_shl_sve<W>; \
        p.cu[BLOCK_##W##x##H].cpy1Dto2D_shl[ALIGNED] = cpy1Dto2D_shl_sve<W>;    \
        p.cu[BLOCK_##W##x##H].cpy1Dto2D_shr = cpy1Dto2D_shr_sve<W>;             \
        p.cu[BLOCK_##W##x##H].copy_sp = blockcopy_sp_sve<W, H>;                 \
        p.cu[BLOCK_##W##x##H].copy_ps = blockcopy_ps_sve<W, H>;                 \
        p.cu[BLOCK_##W##x##H].copy_ss = blockcopy_ss_sve<W, H>;                 \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    LUMA_CU_SVE(4, 4);
    LUMA_CU_SVE(8, 8);
    LUMA_CU_SVE(16, 16);
    LUMA_CU_SVE(32, 32);
    LUMA_CU_SVE(64, 64);
#endif
#undef LUMA_CU_SVE
}

static void setupLumaCUPrimitives_sve_256(EncoderPrimitives &p)
{
#define LUMA_CU_sve(W, H)                                       \
    do {                                                        \
        p.cu[BLOCK_##W##x##H].transpose = transpose_sve_256<W>; \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    LUMA_CU_sve(4, 4);
    LUMA_CU_sve(8, 8);
    LUMA_CU_sve(16, 16);
    LUMA_CU_sve(32, 32);
    LUMA_CU_sve(64, 64);
#endif
#undef LUMA_CU_sve
}

static void setupChromaPU420Primitives_sve(EncoderPrimitives &p)
{
#define CHROMA_PU_420_SVE(W, H)                                                                 \
    do {                                                                                        \
        p.chroma[X265_CSP_I420].pu[CHROMA_420_##W##x##H].addAvg[NONALIGNED] = addAvg_sve<W, H>; \
        p.chroma[X265_CSP_I420].pu[CHROMA_420_##W##x##H].addAvg[ALIGNED] = addAvg_sve<W, H>;    \
        p.chroma[X265_CSP_I420].pu[CHROMA_420_##W##x##H].copy_pp = blockcopy_pp_sve<W, H>;      \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    CHROMA_PU_420_SVE(2, 2);
    CHROMA_PU_420_SVE(2, 4);
    CHROMA_PU_420_SVE(2, 8);
    CHROMA_PU_420_SVE(4, 2);
    CHROMA_PU_420_SVE(4, 4);
    CHROMA_PU_420_SVE(4, 8);
    CHROMA_PU_420_SVE(4, 16);
    CHROMA_PU_420_SVE(6, 8);
    CHROMA_PU_420_SVE(8, 2);
    CHROMA_PU_420_SVE(8, 4);
    CHROMA_PU_420_SVE(8, 6);
    CHROMA_PU_420_SVE(8, 8);
    CHROMA_PU_420_SVE(8, 16);
    CHROMA_PU_420_SVE(8, 32);
    CHROMA_PU_420_SVE(12, 16);
    CHROMA_PU_420_SVE(16, 4);
    CHROMA_PU_420_SVE(16, 8);
    CHROMA_PU_420_SVE(16, 12);
    CHROMA_PU_420_SVE(16, 16);
    CHROMA_PU_420_SVE(16, 32);
    CHROMA_PU_420_SVE(24, 32);
    CHROMA_PU_420_SVE(32, 8);
    CHROMA_PU_420_SVE(32, 16);
    CHROMA_PU_420_SVE(32, 24);
    CHROMA_PU_420_SVE(32, 32);
#endif

#undef CHROMA_PU_420_SVE
}

static void setupChromaPU422Primitives_sve(EncoderPrimitives &p)
{
#define CHROMA_PU_422_SVE(W, H)                                                                 \
    do {                                                                                        \
        p.chroma[X265_CSP_I422].pu[CHROMA_422_##W##x##H].addAvg[NONALIGNED] = addAvg_sve<W, H>; \
        p.chroma[X265_CSP_I422].pu[CHROMA_422_##W##x##H].addAvg[ALIGNED] = addAvg_sve<W, H>;    \
        p.chroma[X265_CSP_I422].pu[CHROMA_422_##W##x##H].copy_pp = blockcopy_pp_sve<W, H>;      \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    CHROMA_PU_422_SVE(2, 4);
    CHROMA_PU_422_SVE(2, 8);
    CHROMA_PU_422_SVE(2, 16);
    CHROMA_PU_422_SVE(4, 4);
    CHROMA_PU_422_SVE(4, 8);
    CHROMA_PU_422_SVE(4, 16);
    CHROMA_PU_422_SVE(4, 32);
    CHROMA_PU_422_SVE(6, 16);
    CHROMA_PU_422_SVE(8, 4);
    CHROMA_PU_422_SVE(8, 8);
    CHROMA_PU_422_SVE(8, 12);
    CHROMA_PU_422_SVE(8, 16);
    CHROMA_PU_422_SVE(8, 32);
    CHROMA_PU_422_SVE(8, 64);
    CHROMA_PU_422_SVE(12, 32);
    CHROMA_PU_422_SVE(16, 8);
    CHROMA_PU_422_SVE(16, 16);
    CHROMA_PU_422_SVE(16, 24);
    CHROMA_PU_422_SVE(16, 32);
    CHROMA_PU_422_SVE(16, 64);
    CHROMA_PU_422_SVE(24, 64);
    CHROMA_PU_422_SVE(32, 32);
    CHROMA_PU_422_SVE(32, 16);
    CHROMA_PU_422_SVE(32, 48);
    CHROMA_PU_422_SVE(32, 64);
#endif

#undef CHROMA_PU_422_SVE
}

static void setupChromaCU420Primitives_sve(EncoderPrimitives &p)
{
#define CHROMA_CU_420_SVE(W, H)                                                           \
    do {                                                                                  \
        p.chroma[X265_CSP_I420].cu[BLOCK_420_##W##x##H].copy_sp = blockcopy_sp_sve<W, H>; \
        p.chroma[X265_CSP_I420].cu[BLOCK_420_##W##x##H].copy_ps = blockcopy_ps_sve<W, H>; \
        p.chroma[X265_CSP_I420].cu[BLOCK_420_##W##x##H].copy_ss = blockcopy_ss_sve<W, H>; \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    CHROMA_CU_420_SVE(2, 2);
    CHROMA_CU_420_SVE(4, 4);
    CHROMA_CU_420_SVE(8, 8);
    CHROMA_CU_420_SVE(16, 16);
    CHROMA_CU_420_SVE(32, 32);
#endif
#undef CHROMA_CU_420_SVE
}

static void setupChromaCU422Primitives_sve(EncoderPrimitives &p)
{
#define CHROMA_CU_422_SVE(W, H)                                                           \
    do {                                                                                  \
        p.chroma[X265_CSP_I422].cu[BLOCK_422_##W##x##H].copy_sp = blockcopy_sp_sve<W, H>; \
        p.chroma[X265_CSP_I422].cu[BLOCK_422_##W##x##H].copy_ps = blockcopy_ps_sve<W, H>; \
        p.chroma[X265_CSP_I422].cu[BLOCK_422_##W##x##H].copy_ss = blockcopy_ss_sve<W, H>; \
    } while (0)
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    CHROMA_CU_422_SVE(2, 4);
    CHROMA_CU_422_SVE(4, 8);
    CHROMA_CU_422_SVE(8, 16);
    CHROMA_CU_422_SVE(16, 32);
    CHROMA_CU_422_SVE(32, 64);
#endif
#undef CHROMA_CU_422_SVE
}

void setupPixelPrimitives_sve(EncoderPrimitives &p)
{
#if !defined(USE_OPTIMAL_OPTIMIZE)
    setupLumaPUPrimitives_sve(p);
    setupLumaCUPrimitives_sve(p);
    setupChromaPU420Primitives_sve(p);
    setupChromaPU422Primitives_sve(p);
    setupChromaCU420Primitives_sve(p);
    setupChromaCU422Primitives_sve(p);

    if (svcntb() == g_sveLen32) {
        setupLumaCUPrimitives_sve_256(p);
#if !defined(OPTIONAL_SVE_OPTIMIZE)
        p.ssim_4x4x2_core = ssim_4x4x2_core_sve_256;
#endif
    }
#endif
    p.propagateCost = estimateCUPropagateCost_sve;
    p.fix8Pack = cuTreeFix8Pack_sve;
    p.planecopy_cp = planecopy_cp_sve;
    p.planecopy_sp = planecopy_sp_sve;
    p.planecopy_sp_shl = planecopy_sp_shl_sve;
    p.planecopy_pp_shr = planecopy_pp_shr_sve;
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.weight_pp = weight_pp_sve;
    p.fix8Unpack = cuTreeFix8Unpack_sve;
#endif
    p.weight_sp = weight_sp_sve;
#if HIGH_BIT_DEPTH
    p.planeClipAndMax = planeClipAndMax_sve;
#endif
}
} // namespace X265_NS