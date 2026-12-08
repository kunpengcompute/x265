/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-sao-prim.h"
#include "sao.h"
 
#if !(HIGH_BIT_DEPTH)
namespace {
inline svint8_t signOf_sve(svbool_t pg, svuint8_t a, svuint8_t b)
{
    svint8_t res = svdup_s8_z(svcmplt(pg, a, b), -1);
 
    res = svadd_n_s8_m(svcmpgt(pg, a, b), res, 1);
    return res;
}
 
inline int8_t signOf(int x)
{
    const int shift = 31;
 
    return (x >> shift) | ((int)(((uint32_t)-x) >> shift));
}
 
inline void accumulateTmpStats(int32_t *tmpCount, int32_t *tmpStats, const int16_t *diff, const svbool_t pg,
                               svint8_t edgeType)
{
    svint16_t diffLow = svld1(svunpklo(pg), diff);
    svint16_t diffHigh = svld1_vnum(svunpkhi(pg), diff, 1);
 
    for (int8_t i = 0; i < X265_NS::SAO::NUM_EDGETYPE; i++)
    {
        svbool_t mask = svcmpeq(pg, edgeType, i);
        tmpCount[i] += svcntp_b8(pg, mask);
        tmpStats[i] += (svaddv(svunpkhi(mask), diffHigh) + svaddv(svunpklo(mask), diffLow));
    }
}
 
inline void accumulateStats(int32_t *stats, int32_t *count, int32_t *tmpStats, int32_t *tmpCount)
{
    for (int x = 0; x < X265_NS::SAO::NUM_EDGETYPE; x++)
    {
        stats[X265_NS::SAO::s_eoTable[x]] += tmpStats[x];
        count[X265_NS::SAO::s_eoTable[x]] += tmpCount[x];
    }
}
 
void saoCuStatsE0_sve(const int16_t *diff, const pixel *rec, intptr_t stride, int endX, int endY, int32_t *stats,
                      int32_t *count)
{
    int32_t tmpStats[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
    int32_t tmpCount[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
 
    int8_t signBase = 2;
    const int step = svcntb() / sizeof(pixel);
 
    for (int y = 0; y < endY; y++)
    {
        for (int x = 0; x < endX; x += step)
        {
            svbool_t pg = svwhilelt_b8(x, endX);
            svuint8_t pixLeft = svld1(pg, rec + x - 1);
            svuint8_t pix = svld1(pg, rec + x);
            svuint8_t pixRight = svld1(pg, rec + x + 1);
            svint8_t edgeType =
                svadd_x(pg, svadd_x(pg, signOf_sve(pg, pix, pixLeft), signOf_sve(pg, pix, pixRight)), signBase);
            accumulateTmpStats(tmpCount, tmpStats, diff + x, pg, edgeType);
        }
 
        diff += MAX_CU_SIZE;
        rec += stride;
    }
 
    accumulateStats(stats, count, tmpStats, tmpCount);
}
 
void saoCuStatsE1_sve(const int16_t *diff, const pixel *rec, intptr_t stride, int8_t *upBuff1, int endX, int endY,
                      int32_t *stats, int32_t *count)
{
    int32_t tmpStats[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
    int32_t tmpCount[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
 
    int8_t signBase = 2;
    const int step = svcntb() / sizeof(pixel);
 
    for (int y = 0; y < endY; y++)
    {
        for (int x = 0; x < endX; x += step)
        {
            svbool_t pg = svwhilelt_b8(x, endX);
            svuint8_t pix = svld1(pg, rec + x);
            svuint8_t pixDown = svld1(pg, rec + x + stride);
            svint8_t signDown = signOf_sve(pg, pix, pixDown);
            svint8_t signUp = svld1(pg, upBuff1 + x);
            svint8_t edgeType = svadd_x(pg, svadd_x(pg, signDown, signUp), signBase);
            accumulateTmpStats(tmpCount, tmpStats, diff + x, pg, edgeType);
 
            svst1(pg, upBuff1 + x, svneg_x(pg, signDown));
        }
 
        diff += MAX_CU_SIZE;
        rec += stride;
    }
 
    accumulateStats(stats, count, tmpStats, tmpCount);
}
 
void saoCuStatsE2_sve(const int16_t *diff, const pixel *rec, intptr_t stride, int8_t *upBuff1, int8_t *upBufft,
                      int endX, int endY, int32_t *stats, int32_t *count)
{
    int32_t tmpStats[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
    int32_t tmpCount[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
 
    int8_t signBase = 2;
    const int step = svcntb() / sizeof(pixel);
 
    for (int y = 0; y < endY; y++)
    {
        upBufft[0] = signOf(rec[stride] - rec[-1]);
 
        for (int x = 0; x < endX; x += step)
        {
            svbool_t pg = svwhilelt_b8(x, endX);
            svuint8_t pix = svld1(pg, rec + x);
            svuint8_t pixDown = svld1(pg, rec + x + stride + 1);
            svint8_t signDown = signOf_sve(pg, pix, pixDown);
            svint8_t signUp = svld1(pg, upBuff1 + x);
            svint8_t edgeType = svadd_x(pg, svadd_x(pg, signDown, signUp), signBase);
            accumulateTmpStats(tmpCount, tmpStats, diff + x, pg, edgeType);
 
            svst1(pg, upBufft + 1 + x, svneg_x(pg, signDown));
        }
 
        std::swap(upBuff1, upBufft);
        diff += MAX_CU_SIZE;
        rec += stride;
    }
 
    accumulateStats(stats, count, tmpStats, tmpCount);
}
 
void saoCuStatsE3_sve(const int16_t *diff, const pixel *rec, intptr_t stride, int8_t *upBuff1, int endX, int endY,
                      int32_t *stats, int32_t *count)
{
    int32_t tmpStats[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
    int32_t tmpCount[X265_NS::SAO::NUM_EDGETYPE] = { 0 };
 
    int8_t signBase = 2;
    const int step = svcntb() / sizeof(pixel);
 
    for (int y = 0; y < endY; y++)
    {
        for (int x = 0; x < endX; x += step)
        {
            svbool_t pg = svwhilelt_b8(x, endX);
            svuint8_t pix = svld1(pg, rec + x);
            svuint8_t pixDown = svld1(pg, rec + x + stride - 1);
            svint8_t signDown = signOf_sve(pg, pix, pixDown);
            svint8_t signUp = svld1(pg, upBuff1 + x);
            svint8_t edgeType = svadd_x(pg, svadd_x(pg, signDown, signUp), signBase);
            accumulateTmpStats(tmpCount, tmpStats, diff + x, pg, edgeType);
 
            svst1(pg, upBuff1 - 1 + x, svneg_x(pg, signDown));
        }
 
        upBuff1[endX - 1] = signOf(rec[endX - 1 + stride] - rec[endX]);
        diff += MAX_CU_SIZE;
        rec += stride;
    }
 
    accumulateStats(stats, count, tmpStats, tmpCount);
}
}
#endif // if !(HIGH_BIT_DEPTH)
 
namespace X265_NS {
void setupSaoPrimitives_sve(EncoderPrimitives &p)
{
#if !(HIGH_BIT_DEPTH)
    p.saoCuStatsE0 = saoCuStatsE0_sve;
    p.saoCuStatsE1 = saoCuStatsE1_sve;
    p.saoCuStatsE2 = saoCuStatsE2_sve;
    p.saoCuStatsE3 = saoCuStatsE3_sve;
#endif // if !(HIGH_BIT_DEPTH)
}
}