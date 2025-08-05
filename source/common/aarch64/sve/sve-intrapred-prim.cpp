/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-intrapred-prim.h"
#include "sve-utils.h"
#include "sve-common.h"
#include "../arm64-utils.h"
 
namespace {
template <int log2Size>
void planar_pred16_sve(pixel *dst, intptr_t dstStride, const pixel *srcPix, int /* dirMode */, int /* bFilter */)
{
    const int blkSize = 1 << log2Size;
    const int sideLen = 2 * blkSize;
    const pixel *above = srcPix + 1;
    const pixel *left = srcPix + (sideLen + 1);
 
    pixel topRightPix = above[blkSize];
    pixel bottomLeftPix = left[blkSize];
 
    const int step = svcnth();
 
    for (int y = 0; y < blkSize; y++) {
        pixel leftPix = left[y];
        uint16_t aboveWeight = blkSize - 1 - y;
        uint16_t yCommonVal = (y + 1) * bottomLeftPix + blkSize;
        for (int x = 0; x < blkSize; x += step) {
            svbool_t pg = svwhilelt_b16(x, blkSize);
 
            svuint16_t leftWeight = svreinterpret_u16(svindex_s16(blkSize - 1 - x, -1));
            svuint16_t dstPix = svmul_n_u16_x(pg, leftWeight, leftPix);
#if HIGH_BIT_DEPTH
            svuint16_t abovePix = svld1(pg, &above[x]);
#else
            svuint16_t abovePix = svld1ub_u16(pg, &above[x]);
#endif
            dstPix = svmla_n_u16_x(pg, dstPix, abovePix, aboveWeight);
 
            svuint16_t topRightWeight = svindex_u16(x + 1, 1);
            dstPix = svmla_n_u16_x(pg, dstPix, topRightWeight, topRightPix);
 
            dstPix = svadd_n_u16_x(pg, dstPix, yCommonVal);
            dstPix = svlsr_n_u16_x(pg, dstPix, log2Size + 1);
#if HIGH_BIT_DEPTH
            svst1(pg, &dst[y * dstStride + x], dstPix);
#else
            svst1b_u16(pg, &dst[y * dstStride + x], dstPix);
#endif
        }
    }
}
 
#if HIGH_BIT_DEPTH
template <int log2Size>
void planar_pred32_sve(pixel *dst, intptr_t dstStride, const pixel *srcPix, int /* dirMode */, int /* bFilter */)
{
    const int blkSize = 1 << log2Size;
    const int sideLen = 2 * blkSize;
    const pixel *above = srcPix + 1;
    const pixel *left = srcPix + (sideLen + 1);
 
    pixel topRightPix = above[blkSize];
    pixel bottomLeftPix = left[blkSize];
 
    const int step = svcntw();
 
    for (int y = 0; y < blkSize; y++) {
        pixel leftPix = left[y];
        uint32_t aboveWeight = blkSize - 1 - y;
        uint32_t yCommonVal = (y + 1) * bottomLeftPix + blkSize;
        for (int x = 0; x < blkSize; x += step) {
            svbool_t pg = svwhilelt_b32(x, blkSize);
 
            svuint32_t leftWeight = svreinterpret_u32(svindex_s32(blkSize - 1 - x, -1));
            svuint32_t dstPix = svmul_n_u32_x(pg, leftWeight, leftPix);
 
            svuint32_t abovePix = svld1uh_u32(pg, &above[x]);
            dstPix = svmla_n_u32_x(pg, dstPix, abovePix, aboveWeight);
 
            svuint32_t topRightWeight = svindex_u32(x + 1, 1);
            dstPix = svmla_n_u32_x(pg, dstPix, topRightWeight, topRightPix);
 
            dstPix = svadd_n_u32_x(pg, dstPix, yCommonVal);
            dstPix = svlsr_n_u32_x(pg, dstPix, log2Size + 1);
 
            svst1h_u32(pg, &dst[y * dstStride + x], dstPix);
        }
    }
}
 
template <int width>
void intra_pred_dc_sve(pixel *dst, intptr_t dstStride, const pixel *srcPix, int /* dirMode */, int bFilter)
{
    const pixel *above = srcPix + 1;
    const pixel *left = srcPix + 1 + 2 * width;
    int dcVal = width;
 
    svuint16_t sumAbove = svdup_n_u16(0);
    svuint16_t sumLeft = svdup_n_u16(0);
    const int step16 = svcnth();
    const int step32 = svcntw();
 
    for (int i = 0; i < width; i += step16) {
        svbool_t pg = svwhilelt_b16(i, width);
        svuint16_t pixAbove = svld1_u16(pg, &above[i]);
        svuint16_t pixLeft = svld1_u16(pg, &left[i]);
        sumAbove = svadd_m(pg, sumAbove, pixAbove);
        sumLeft = svadd_m(pg, sumLeft, pixLeft);
    }
 
    dcVal += svaddv_u16(svptrue_b16(), svadd_x(svptrue_b16(), sumAbove, sumLeft));
    dcVal = dcVal / (width + width);
 
    svuint16_t dstPixel = svdup_n_u16(dcVal);
    for (int k = 0; k < width; k++) {
        for (int l = 0; l < width; l += step16) {
            svbool_t pg = svwhilelt_b16(l, width);
            svst1(pg, &dst[k * dstStride + l], dstPixel);
        }
    }
 
    if (bFilter) {
        // boun2dary pixels processing
        const int weight2 = 2;
        const int round = 2;
        const int shift = 2;
        dst[0] = static_cast<pixel>((above[0] + left[0] + weight2 * dcVal + round) >> shift);
        const uint16_t filterVal = 3 * dcVal + 2;
        svint32_t dstIndex = svindex_s32(0, dstStride);
        for (int x = 1; x < width; x += step16) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t dstPix = svld1(pg, &above[x]);
            dstPix = svadd_n_u16_x(pg, dstPix, filterVal);
            dstPix = svlsr_n_u16_x(pg, dstPix, shift);
            svst1(pg, &dst[x], dstPix);
        }
 
        for (int y = 1; y < width; y += step32) {
            svbool_t pg = svwhilelt_b32(y, width);
            svuint32_t dstPix = svld1uh_u32(pg, &left[y]);
            dstPix = svadd_n_u32_x(pg, dstPix, filterVal);
            dstPix = svlsr_n_u32_x(pg, dstPix, shift);
            svst1h_scatter_s32index_u32(pg, &dst[y * dstStride], dstIndex, dstPix);
        }
    }
}
 
#else // if HIGH_BIT_DEPTH
template <int width>
void intra_pred_dc_sve(pixel *dst, intptr_t dstStride, const pixel *srcPix, int /* dirMode */, int bFilter)
{
    const pixel *above = srcPix + 1;
    const pixel *left = srcPix + 1 + 2 * width;
    int dcVal = width;
 
    svuint16_t sumAbove = svdup_n_u16(0);
    svuint16_t sumLeft = svdup_n_u16(0);
    const int step8 = svcntb();
    const int step16 = svcnth();
 
    for (int i = 0; i < width; i += step16) {
        svbool_t pg = svwhilelt_b16(i, width);
        svuint16_t pixAbove = svld1ub_u16(pg, &above[i]);
        svuint16_t pixLeft = svld1ub_u16(pg, &left[i]);
        sumAbove = svadd_m(pg, sumAbove, pixAbove);
        sumLeft = svadd_m(pg, sumLeft, pixLeft);
    }
 
    dcVal += svaddv_u16(svptrue_b16(), svadd_x(svptrue_b16(), sumAbove, sumLeft));
    dcVal = dcVal / (width + width);
    svuint8_t dstPixel = svdup_n_u8(dcVal);
    for (int k = 0; k < width; k++) {
        for (int l = 0; l < width; l += step8) {
            svbool_t pg = svwhilelt_b8(l, width);
            svst1(pg, &dst[k * dstStride + l], dstPixel);
        }
    }
 
    if (bFilter) {
        // boun2dary pixels processing
        const int weight2 = 2;
        const int round = 2;
        const int shift = 2;
        dst[0] = static_cast<pixel>((above[0] + left[0] + weight2 * dcVal + round) >> shift);
        const uint16_t filterVal = 3 * dcVal + 2;
        const int step32 = svcntw();
        svint32_t dstIndex = svindex_s32(0, dstStride);
 
        for (int x = 1; x < width; x += step16) {
            svbool_t pg = svwhilelt_b16(x, width);
            svuint16_t dstPix = svld1ub_u16(pg, &above[x]);
            dstPix = svadd_n_u16_x(pg, dstPix, filterVal);
            dstPix = svlsr_n_u16_x(pg, dstPix, shift);
            svst1b_u16(pg, &dst[x], dstPix);
        }
 
        for (int y = 1; y < width; y += step32) {
            svbool_t pg = svwhilelt_b32(y, width);
            svuint32_t dstPix = svld1ub_u32(pg, &left[y]);
            dstPix = svadd_n_u32_x(pg, dstPix, filterVal);
            dstPix = svlsr_n_u32_x(pg, dstPix, shift);
            svst1b_scatter_s32offset_u32(pg, &dst[y * dstStride], dstIndex, dstPix);
        }
    }
}
 
#endif // if HIGH_BIT_DEPTH
 
 
template <int width> inline void transpose_blk(pixel *blk, intptr_t stride)
{
    if (width == 8) {
        X265_NS::transpose8x8(blk, blk, stride, stride);
    } else if (width == 16) {
        X265_NS::transpose16x16(blk, blk, stride, stride);
    } else if (width == 32) {
        X265_NS::transpose32x32(blk, blk, stride, stride);
    } else {
        for (int y = 0; y < width - 1; y++) {
            for (int x = y + 1; x < width; x++) {
                pixel tmp = blk[y * stride + x];
                blk[y * stride + x] = blk[x * stride + y];
                blk[x * stride + y] = tmp;
            }
        }
    }
}
 
template <int width> inline void intra_pred_ang_interp(pixel *dst, intptr_t dstStride, const pixel *ref, int angle)
{
    int angleSum = 0;
 
    // Pass every row.
    for (int y = 0; y < width; y++) {
        angleSum += angle;
        int offset = angleSum >> 5;
        int fraction = angleSum & 31;
 
        if (fraction) { // Interpolate
            const int totalWeight = 32;
            const int round = 16;
            const int shift = 5;
 
#if HIGH_BIT_DEPTH
#if X265_DEPTH == 12
            const int step = svcntw();
            for (int x = 0; x < width; x += step) {
                svbool_t pg = svwhilelt_b32(x, width);
                svuint32_t vref1 = svld1uh_u32(pg, &ref[offset + x]);
                svuint32_t vref2 = svld1uh_u32(pg, &ref[offset + x + 1]);
                svuint32_t vdst = svdup_n_u32(round);
                vdst = svmla_n_u32_x(pg, vdst, vref1, totalWeight - fraction);
                vdst = svmla_n_u32_x(pg, vdst, vref2, fraction);
                vdst = svlsr_n_u32_x(pg, vdst, shift);
                svst1h_u32(pg, &dst[y * dstStride + x], vdst);
            }
 
#else // if X265_DEPTH == 12
            const int step = svcnth();
            for (int x = 0; x < width; x += step) {
                svbool_t pg = svwhilelt_b16(x, width);
                svuint16_t vref1 = svld1_u16(pg, &ref[offset + x]);
                svuint16_t vref2 = svld1_u16(pg, &ref[offset + x + 1]);
                svuint16_t vdst = svdup_n_u16(round);
                vdst = svmla_n_u16_x(pg, vdst, vref1, totalWeight - fraction);
                vdst = svmla_n_u16_x(pg, vdst, vref2, fraction);
                vdst = svlsr_n_u16_x(pg, vdst, shift);
                svst1_u16(pg, &dst[y * dstStride + x], vdst);
            }
 
#endif // if X265_DEPTH == 12
#else // if HIGH_BIT_DEPTH
            const int step = svcnth();
            for (int x = 0; x < width; x += step) {
                svbool_t pg = svwhilelt_b16(x, width);
                svuint16_t vref1 = svld1ub_u16(pg, &ref[offset + x]);
                svuint16_t vref2 = svld1ub_u16(pg, &ref[offset + x + 1]);
                svuint16_t vdst = svdup_n_u16(round);
                vdst = svmla_n_u16_x(pg, vdst, vref1, totalWeight - fraction);
                vdst = svmla_n_u16_x(pg, vdst, vref2, fraction);
                vdst = svlsr_n_u16_x(pg, vdst, shift);
                svst1b_u16(pg, &dst[y * dstStride + x], vdst);
            }
 
#endif // if HIGH_BIT_DEPTH
        } else { // Copy.
            memcpy(&dst[y * dstStride], &ref[offset], width * sizeof(pixel));
        }
    }
}
 
template <int width, int horMode, int isCoeffNeZero, int isCoeffLtZero, int flip>
void intra_pred_ang_sve_256(pixel *dst, intptr_t dstStride, const pixel *srcPix0, int dirMode, int bFilter)
{
    int width2 = width << 1;
    // Flip the neighbours in the horizontal case.
    pixel neighbourBuf[129];
    const pixel *srcPix = srcPix0;
 
    if (horMode) {
        neighbourBuf[0] = srcPix[0];
        memcpy(&neighbourBuf[1], &srcPix[width2 + 1], width2 * sizeof(pixel));
        memcpy(&neighbourBuf[width2 + 1], &srcPix[1], width2 * sizeof(pixel));
        srcPix = neighbourBuf;
    }
 
    // Intra prediction angle and inverse angle tables.
    const int8_t angleTable[17] = { -32, -26, -21, -17, -13, -9, -5, -2, 0, 2, 5, 9, 13, 17, 21, 26, 32 };
    const int16_t invAngleTable[8] = { 4096, 1638, 910, 630, 482, 390, 315, 256 };
 
    // Get the prediction angle.
    int angleOffset = horMode ? 10 - dirMode : dirMode - 26;
    int angle = angleTable[8 + angleOffset];
 
    // Vertical Prediction.
    if (isCoeffNeZero) { // if dirmode != 10 and dirmode !=26
        pixel refBuf[64];
        const pixel *ref;
 
        // Use the projected left neighbours and the top neighbours.
        if (isCoeffLtZero) { // 10 <= dirmode <= 25
            // Number of neighbours projected.
            int nbProjected = -((width * angle) >> 5) - 1;
            pixel *refPix = refBuf + nbProjected + 1;
 
            // Project the neighbours.
            int invAngle = invAngleTable[-angleOffset - 1];
            int invAngleSum = 128;
            for (int i = 0; i < nbProjected; i++) {
                invAngleSum += invAngle;
                refPix[-2 - i] = srcPix[width2 + (invAngleSum >> 8)];
            }
 
            memcpy(&refPix[-1], srcPix, (width + 1) * sizeof(pixel));
            ref = refPix;
        } else { // Use the top and top-right neighbours.
            ref = srcPix + 1;
        }
 
        intra_pred_ang_interp<width>(dst, dstStride, ref, angle);
    } else { // Angular svbool_tiction.
        // Get the reference pixels. The reference base is the first pixel to the top (neighbourBuf[1]).
        for (int y = 0; y < width; y++) {
            memcpy(&dst[y * dstStride], srcPix + 1, width * sizeof(pixel));
        }
 
        if (bFilter) {
            int topLeft = srcPix[0];
            int top = srcPix[1];
            for (int y = 0; y < width; y++) {
                dst[y * dstStride] = x265_clip((int16_t)(top + ((srcPix[width2 + 1 + y] - topLeft) >> 1)));
            }
        }
    }
 
    // Flip for horizontal.
    if (horMode & flip) {
        transpose_blk<width>(dst, dstStride);
    }
}
 
template <int log2Size> void all_angs_pred_sve_256(pixel *dest, pixel *refPix, pixel *filtPix, int bLuma)
{
    const int size = 1 << log2Size;
    const int minMode = 2;
    const int maxMode = 34;
    const int midMode = 18;
 
    for (int mode = minMode; mode <= maxMode; mode++) {
        pixel *srcPix = (X265_NS::g_intraFilterFlags[mode] & size ? filtPix : refPix);
        pixel *out = dest + ((mode - 2) << (log2Size * 2));
 
        if (mode < 10) {
            intra_pred_ang_sve_256<size, 1, 1, 0, 0>(out, size, srcPix, mode, bLuma);
        } else if (mode == 10) {
            intra_pred_ang_sve_256<size, 1, 0, 0, 0>(out, size, srcPix, mode, bLuma);
        } else if (mode < 18) {
            intra_pred_ang_sve_256<size, 1, 1, 1, 0>(out, size, srcPix, mode, bLuma);
        } else if (mode < 26) {
            intra_pred_ang_sve_256<size, 0, 1, 1, 0>(out, size, srcPix, mode, bLuma);
        } else if (mode == 26) {
            intra_pred_ang_sve_256<size, 0, 0, 0, 0>(out, size, srcPix, mode, bLuma);
        } else {
            intra_pred_ang_sve_256<size, 0, 1, 0, 0>(out, size, srcPix, mode, bLuma);
        }
    }
}
}
 
namespace X265_NS {
void setupIntraPrimitives_sve(EncoderPrimitives &p)
{
#if !defined(USE_OPTIMAL_OPTIMIZE)
    p.cu[BLOCK_4x4].intra_pred[PLANAR_IDX] = planar_pred16_sve<2>;
#endif
    p.cu[BLOCK_8x8].intra_pred[PLANAR_IDX] = planar_pred16_sve<3>;
 
#if X265_DEPTH == 12
    // Because the maximum calculation intermediate value is PIXEL_MAX * 2 * blkSize, when X265_DEPTH is 12 and blkSize
    // is 16 or 32, the intermediate calculation uses the vector element length of 32 bits to avoid overflow. In other
    // cases, 16 bits are used.
    p.cu[BLOCK_16x16].intra_pred[PLANAR_IDX] = planar_pred32_sve<4>;
    p.cu[BLOCK_32x32].intra_pred[PLANAR_IDX] = planar_pred32_sve<5>;
 
#else
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.cu[BLOCK_16x16].intra_pred[PLANAR_IDX] = planar_pred16_sve<4>;
    p.cu[BLOCK_32x32].intra_pred[PLANAR_IDX] = planar_pred16_sve<5>;
 
#endif
#endif // if X265_DEPTH == 12
 
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.cu[BLOCK_4x4].intra_pred[DC_IDX] = intra_pred_dc_sve<4>;
    p.cu[BLOCK_8x8].intra_pred[DC_IDX] = intra_pred_dc_sve<8>;
    p.cu[BLOCK_16x16].intra_pred[DC_IDX] = intra_pred_dc_sve<16>;
#endif

#if !defined(USE_OPTIMAL_OPTIMIZE)
    p.cu[BLOCK_32x32].intra_pred[DC_IDX] = intra_pred_dc_sve<32>;
#endif

    if (svcntb() == g_sveLen32) {
        for (int i = 2; i < NUM_INTRA_MODE; i++) {
#if defined(OPTIONAL_SVE_OPTIMIZE)
            if ((i == 2) || (i == 18) || (i == 34)) {
                continue;
            }
#endif

#if !defined(USE_OPTIMAL_OPTIMIZE)
            if (i < 10) {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 1, 1, 0, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 1, 1, 0, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 1, 1, 0, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 1, 1, 0, 1>;
            } else if (i == 10) {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 1, 0, 0, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 1, 0, 0, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 1, 0, 0, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 1, 0, 0, 1>;
            } else if (i < 18) {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 1, 1, 1, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 1, 1, 1, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 1, 1, 1, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 1, 1, 1, 1>;
            } else if (i < 26) {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 0, 1, 1, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 0, 1, 1, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 0, 1, 1, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 0, 1, 1, 1>;
            } else if (i == 26) {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 0, 0, 0, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 0, 0, 0, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 0, 0, 0, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 0, 0, 0, 1>;
            } else {
#if !defined(OPTIONAL_SVE_OPTIMIZE)
                p.cu[BLOCK_4x4].intra_pred[i] = intra_pred_ang_sve_256<4, 0, 1, 0, 1>;
                p.cu[BLOCK_8x8].intra_pred[i] = intra_pred_ang_sve_256<8, 0, 1, 0, 1>;
#endif
                p.cu[BLOCK_16x16].intra_pred[i] = intra_pred_ang_sve_256<16, 0, 1, 0, 1>;
                p.cu[BLOCK_32x32].intra_pred[i] = intra_pred_ang_sve_256<32, 0, 1, 0, 1>;
            }
#endif
        }

        p.cu[BLOCK_4x4].intra_pred_allangs = all_angs_pred_sve_256<2>;
#if !defined(USE_OPTIMAL_OPTIMIZE)
        p.cu[BLOCK_8x8].intra_pred_allangs = all_angs_pred_sve_256<3>;
#endif
        p.cu[BLOCK_16x16].intra_pred_allangs = all_angs_pred_sve_256<4>;
        p.cu[BLOCK_32x32].intra_pred_allangs = all_angs_pred_sve_256<5>;
    }
}
}