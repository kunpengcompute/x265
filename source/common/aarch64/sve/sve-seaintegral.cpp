/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-seaintegral.h"
#include "sve-common.h"
 
namespace {
template<int N>
static void integral_initv_sve(uint32_t *sum, intptr_t stride)
{
    const int step = svcntw();
 
    for (int x = 0; x < stride; x += step)
    {
        svbool_t pg = svwhilelt_b32_s32(x, stride);
        svuint32_t vsum = svsub_x(pg, svld1(pg, &sum[x + N * stride]), svld1(pg, &sum[x]));
        svst1(pg, &sum[x], vsum);
    }
}
 
template<int N>
static void inline integral_inith16_sve(uint32_t *sum, pixel *pix, intptr_t stride)
{
    const int end = stride - N;
    const int step = svcnth();
    const int stepHalf = step / 2;
 
    for (int x = 0; x < end; x += step)
    {
        svuint16_t vsum = svdup_n_u16(0);
        svbool_t pg = svwhilelt_b16(x, end);
        for (int j = 0; j < N; j++)
        {
#if HIGH_BIT_DEPTH
            svuint16_t pixels = svld1(pg, &pix[x + j]);
#else
            svuint16_t pixels = svld1ub_u16(pg, &pix[x + j]);
#endif
            vsum = svadd_x(pg, vsum, pixels);
        }
 
        svbool_t pgLo = svunpklo(pg);
        svbool_t pgHi = svunpkhi(pg);
        svuint32_t vsumLo = svld1(pgLo, &sum[x - stride]);
        svuint32_t vsumHi = svld1(pgHi, &sum[x - stride + stepHalf]);
        vsumLo = svadd_x(pgLo, vsumLo, svunpklo(vsum));
        vsumHi = svadd_x(pgHi, vsumHi, svunpkhi(vsum));
        svst1(pgLo, &sum[x], vsumLo);
        svst1(pgHi, &sum[x + stepHalf], vsumHi);
    }
}
 
#if X265_DEPTH == 12
template<int N>
static void inline integral_inith32_sve(uint32_t *sum, pixel *pix, intptr_t stride)
{
    const int end = stride - N;
    const int step = svcntw();
 
    for (int16_t x = 0; x < end; x += step)
    {
        svbool_t pg = svwhilelt_b32(x, end);
        svuint32_t vsum = svld1(pg, &sum[x - stride]);
        for (int j = 0; j < N; j++)
        {
            svuint32_t pixels = svld1uh_u32(pg, &pix[x + j]);
            vsum = svadd_x(pg, vsum, pixels);
        }
 
        svst1(pg, &sum[x], vsum);
    }
}
 
#endif // if X265_DEPTH == 12
 
template<int N>
static void integral_inith_sve(uint32_t *sum, pixel *pix, intptr_t stride)
{
#if X265_DEPTH == 12
    const int limit = 16;
    if (N <= limit)
    {
        integral_inith16_sve<N>(sum, pix, stride);
    }
    else
    {
        // use integral_inith32_sve to avoid overflow when N > 16
        integral_inith32_sve<N>(sum, pix, stride);
    }
#else
    integral_inith16_sve<N>(sum, pix, stride);
#endif // if X265_DEPTH == 12
}
}
 
namespace X265_NS {
void setupSeaIntegralPrimitives_sve(EncoderPrimitives &p)
{
    p.integral_initv[INTEGRAL_4] = integral_initv_sve<g_sideLen4>;
    p.integral_initv[INTEGRAL_8] = integral_initv_sve<g_sideLen8>;
    p.integral_initv[INTEGRAL_12] = integral_initv_sve<g_sideLen12>;
    p.integral_initv[INTEGRAL_16] = integral_initv_sve<g_sideLen16>;
    p.integral_initv[INTEGRAL_24] = integral_initv_sve<g_sideLen24>;
    p.integral_initv[INTEGRAL_32] = integral_initv_sve<g_sideLen32>;
    p.integral_inith[INTEGRAL_4] = integral_inith_sve<g_sideLen4>;
    p.integral_inith[INTEGRAL_8] = integral_inith_sve<g_sideLen8>;
    p.integral_inith[INTEGRAL_12] = integral_inith_sve<g_sideLen12>;
    p.integral_inith[INTEGRAL_16] = integral_inith_sve<g_sideLen16>;
    p.integral_inith[INTEGRAL_24] = integral_inith_sve<g_sideLen24>;
    p.integral_inith[INTEGRAL_32] = integral_inith_sve<g_sideLen32>;
}
}