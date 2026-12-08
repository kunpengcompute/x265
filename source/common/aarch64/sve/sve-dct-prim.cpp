/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-dct-prim.h"
#include "sve-common.h"
#include "sve-utils.h"

namespace {
using namespace X265_NS;

static svint16_t rev16_sve_256(svint16_t a)
{
    svint16_t v_tbl = svindex_s16(15, -1);
    return svtbl_s16(a, svreinterpret_u16_s16(v_tbl));
}

static void partialButterfly4(const int16_t *src, int16_t *dst, int shift, const int16_t *sdot_coef)
{
    int add = 1 << (shift - 1);
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_64_all = svptrue_pat_b64(SV_VL4);

    svint16_t v_src = svld1_s16(p_16_all, src);
    svint16_t coef0 = svld1_s16(p_16_all, sdot_coef);
    svint16_t coef1 = svld1_s16(p_16_all, sdot_coef + 16);
    svint16_t coef2 = svld1_s16(p_16_all, sdot_coef + 32);
    svint16_t coef3 = svld1_s16(p_16_all, sdot_coef + 48);

    svint64_t v_add = svdup_n_s64(add);
    svint64_t tmp0 = svdot_s64(v_add, v_src, coef0);
    svint64_t tmp8 = svdot_s64(v_add, v_src, coef2);
    svint64_t tmp4 = svdot_s64(v_add, v_src, coef1);
    svint64_t tmp12 = svdot_s64(v_add, v_src, coef3);

    svuint64_t v_shift = svdup_n_u64(shift);
    svint64_t res0 = svasr_s64_x(p_64_all, tmp0, v_shift);
    svint64_t res4 = svasr_s64_x(p_64_all, tmp4, v_shift);
    svint64_t res8 = svasr_s64_x(p_64_all, tmp8, v_shift);
    svint64_t res12 = svasr_s64_x(p_64_all, tmp12, v_shift);

    svst1h_vnum_s64(p_64_all, dst, 0, res0);
    svst1h_vnum_s64(p_64_all, dst, 1, res4);
    svst1h_vnum_s64(p_64_all, dst, 2, res8);
    svst1h_vnum_s64(p_64_all, dst, 3, res12);
}

static void partialButterfly16(const int16_t *src, int16_t *dst, int shift, int line)
{
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_64_all = svptrue_pat_b64(SV_VL4);
    // O coef
    int16_t t_coef1[16] = { 90, 87, 80, 70, 57, 43, 25, 9, 9, 25, 43, 57, 70, 80, 87, 90 };
    int16_t t_coef3[16] = { 87, 57, 9, -43, -80, -90, -70, -25, -25, -70, -90, -80, -43, 9, 57, 87 };
    int16_t t_coef5[16] = { 80, 9, -70, -87, -25, 57, 90, 43, 43, 90, 57, -25, -87, -70, 9, 80 };
    int16_t t_coef7[16] = { 70, -43, -87, 9, 90, 25, -80, -57, -57, -80, 25, 90, 9, -87, -43, 70 };
    int16_t t_coef9[16] = { 57, -80, -25, 90, -9, -87, 43, 70, 70, 43, -87, -9, 90, -25, -80, 57 };
    int16_t t_coef11[16] = { 43, -90, 57, 25, -87, 70, 9, -80, -80, 9, 70, -87, 25, 57, -90, 43 };
    int16_t t_coef13[16] = { 25, -70, 90, -80, 43, 9, -57, 87, 87, -57, 9, 43, -80, 90, -70, 25 };
    int16_t t_coef15[16] = { 9, -25, 43, -57, 70, -80, 87, -90, -90, 87, -80, 70, -57, 43, -25, 9 };
    // EO coef
    int16_t t_coef2[16] = { 89, 75, 50, 18, 18, 50, 75, 89, 89, 75, 50, 18, 18, 50, 75, 89 };
    int16_t t_coef6[16] = { 75, -18, -89, -50, -50, -89, -18, 75, 75, -18, -89, -50, -50, -89, -18, 75 };
    int16_t t_coef10[16] = { 50, -89, 18, 75, 75, 18, -89, 50, 50, -89, 18, 75, 75, 18, -89, 50 };
    int16_t t_coef14[16] = { 18, -50, 75, -89, -89, 75, -50, 18, 18, -50, 75, -89, -89, 75, -50, 18 };
    // EEE/src coef
    int16_t t_coef0[16] = { 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64 };
    int16_t t_coef8[16] = { 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64 };
    // EEO coef
    int16_t t_coef4[16] = { 83, 36, 36, 83, 83, 36, 36, 83, 83, 36, 36, 83, 83, 36, 36, 83 };
    int16_t t_coef12[16] = { 36, -83, -83, 36, 36, -83, -83, 36, 36, -83, -83, 36, 36, -83, -83, 36 };

    svint16_t coef0 = svld1_s16(p_16_all, &t_coef0[0]);
    svint16_t coef1 = svld1_s16(p_16_all, &t_coef1[0]);
    svint16_t coef2 = svld1_s16(p_16_all, &t_coef2[0]);
    svint16_t coef3 = svld1_s16(p_16_all, &t_coef3[0]);
    svint16_t coef4 = svld1_s16(p_16_all, &t_coef4[0]);
    svint16_t coef5 = svld1_s16(p_16_all, &t_coef5[0]);
    svint16_t coef6 = svld1_s16(p_16_all, &t_coef6[0]);
    svint16_t coef7 = svld1_s16(p_16_all, &t_coef7[0]);
    svint16_t coef8 = svld1_s16(p_16_all, &t_coef8[0]);
    svint16_t coef9 = svld1_s16(p_16_all, &t_coef9[0]);
    svint16_t coef10 = svld1_s16(p_16_all, &t_coef10[0]);
    svint16_t coef11 = svld1_s16(p_16_all, &t_coef11[0]);
    svint16_t coef12 = svld1_s16(p_16_all, &t_coef12[0]);
    svint16_t coef13 = svld1_s16(p_16_all, &t_coef13[0]);
    svint16_t coef14 = svld1_s16(p_16_all, &t_coef14[0]);
    svint16_t coef15 = svld1_s16(p_16_all, &t_coef15[0]);

    const int add = 1 << (shift - 1);
    svint64_t v_add = svdup_n_s64_z(svptrue_pat_b64(SV_VL1), add);

    int16_t t_neg_O[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 };
    int16_t t_neg_EO[16] = { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };
    int16_t t_neg_EEO[16] = { 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0 };

    svint16_t neg_O = svld1_s16(p_16_all, &t_neg_O[0]);
    svint16_t neg_EO = svld1_s16(p_16_all, &t_neg_EO[0]);
    svint16_t neg_EEO = svld1_s16(p_16_all, &t_neg_EEO[0]);
    int j;
    for (j = 0; j < line; j++) {
        svint16_t v_src = svld1_s16(p_16_all, src);

        svbool_t p_neg_O = svcmpeq_n_s16(p_16_all, neg_O, 1);
        svbool_t p_neg_EO = svcmpeq_n_s16(p_16_all, neg_EO, 1);
        svbool_t p_neg_EEO = svcmpeq_n_s16(p_16_all, neg_EEO, 1);

        svint16_t v_O = svneg_s16_x(p_neg_O, v_src);
        svint16_t v_EO = svneg_s16_x(p_neg_EO, v_src);
        svint16_t v_EEO = svneg_s16_x(p_neg_EEO, v_src);

#define V_MUL_COEF(v, k, v_add, dst, line, shift)                          \
    do {                                                                   \
        svint64_t tmp_##k = svdot_s64(v_add, v, coef##k);                  \
        dst[k * line] = (int16_t)(svaddv_s64(p_64_all, tmp_##k) >> shift); \
    } while (0)

        V_MUL_COEF(v_O, 1, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 3, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 5, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 7, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 9, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 11, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 13, v_add, dst, line, shift);
        V_MUL_COEF(v_O, 15, v_add, dst, line, shift);

        V_MUL_COEF(v_EO, 2, v_add, dst, line, shift);
        V_MUL_COEF(v_EO, 6, v_add, dst, line, shift);
        V_MUL_COEF(v_EO, 10, v_add, dst, line, shift);
        V_MUL_COEF(v_EO, 14, v_add, dst, line, shift);

        V_MUL_COEF(v_src, 0, v_add, dst, line, shift);
        V_MUL_COEF(v_src, 8, v_add, dst, line, shift);
        V_MUL_COEF(v_EEO, 4, v_add, dst, line, shift);
        V_MUL_COEF(v_EEO, 12, v_add, dst, line, shift);

        src += 16;
        dst++;
    }
#undef V_MUL_COEF
}

static void partialButterfly32(const int16_t *src, int16_t *dst, int shift, int line)
{
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_64_all = svptrue_pat_b64(SV_VL4);
    // coef O
    int16_t t_coef1[16] = { 90, 90, 88, 85, 82, 78, 73, 67, 61, 54, 46, 38, 31, 22, 13, 4 };
    int16_t t_coef3[16] = { 90, 82, 67, 46, 22, -4, -31, -54, -73, -85, -90, -88, -78, -61, -38, -13 };
    int16_t t_coef5[16] = { 88, 67, 31, -13, -54, -82, -90, -78, -46, -4, 38, 73, 90, 85, 61, 22 };
    int16_t t_coef7[16] = { 85, 46, -13, -67, -90, -73, -22, 38, 82, 88, 54, -4, -61, -90, -78, -31 };
    int16_t t_coef9[16] = { 82, 22, -54, -90, -61, 13, 78, 85, 31, -46, -90, -67, 4, 73, 88, 38 };
    int16_t t_coef11[16] = { 78, -4, -82, -73, 13, 85, 67, -22, -88, -61, 31, 90, 54, -38, -90, -46 };
    int16_t t_coef13[16] = { 73, -31, -90, -22, 78, 67, -38, -90, -13, 82, 61, -46, -88, -4, 85, 54 };
    int16_t t_coef15[16] = { 67, -54, -78, 38, 85, -22, -90, 4, 90, 13, -88, -31, 82, 46, -73, -61 };
    int16_t t_coef17[16] = { 61, -73, -46, 82, 31, -88, -13, 90, -4, -90, 22, 85, -38, -78, 54, 67 };
    int16_t t_coef19[16] = { 54, -85, -4, 88, -46, -61, 82, 13, -90, 38, 67, -78, -22, 90, -31, -73 };
    int16_t t_coef21[16] = { 46, -90, 38, 54, -90, 31, 61, -88, 22, 67, -85, 13, 73, -82, 4, 78 };
    int16_t t_coef23[16] = { 38, -88, 73, -4, -67, 90, -46, -31, 85, -78, 13, 61, -90, 54, 22, -82 };
    int16_t t_coef25[16] = { 31, -78, 90, -61, 4, 54, -88, 82, -38, -22, 73, -90, 67, -13, -46, 85 };
    int16_t t_coef27[16] = { 22, -61, 85, -90, 73, -38, -4, 46, -78, 90, -82, 54, -13, -31, 67, -88 };
    int16_t t_coef29[16] = { 13, -38, 61, -78, 88, -90, 85, -73, 54, -31, 4, 22, -46, 67, -82, 90 };
    int16_t t_coef31[16] = { 4, -13, 22, -31, 38, -46, 54, -61, 67, -73, 78, -82, 85, -88, 90, -90 };
    // coef EO
    int16_t t_coef2[16] = { 90, 87, 80, 70, 57, 43, 25, 9, 9, 25, 43, 57, 70, 80, 87, 90 };
    int16_t t_coef6[16] = { 87, 57, 9, -43, -80, -90, -70, -25, -25, -70, -90, -80, -43, 9, 57, 87 };
    int16_t t_coef10[16] = { 80, 9, -70, -87, -25, 57, 90, 43, 43, 90, 57, -25, -87, -70, 9, 80 };
    int16_t t_coef14[16] = { 70, -43, -87, 9, 90, 25, -80, -57, -57, -80, 25, 90, 9, -87, -43, 70 };
    int16_t t_coef18[16] = { 57, -80, -25, 90, -9, -87, 43, 70, 70, 43, -87, -9, 90, -25, -80, 57 };
    int16_t t_coef22[16] = { 43, -90, 57, 25, -87, 70, 9, -80, -80, 9, 70, -87, 25, 57, -90, 43 };
    int16_t t_coef26[16] = { 25, -70, 90, -80, 43, 9, -57, 87, 87, -57, 9, 43, -80, 90, -70, 25 };
    int16_t t_coef30[16] = { 9, -25, 43, -57, 70, -80, 87, -90, -90, 87, -80, 70, -57, 43, -25, 9 };
    // coef EEO
    int16_t t_coef4[16] = { 89, 75, 50, 18, 18, 50, 75, 89, 89, 75, 50, 18, 18, 50, 75, 89 };
    int16_t t_coef12[16] = { 75, -18, -89, -50, -50, -89, -18, 75, 75, -18, -89, -50, -50, -89, -18, 75 };
    int16_t t_coef20[16] = { 50, -89, 18, 75, 75, 18, -89, 50, 50, -89, 18, 75, 75, 18, -89, 50 };
    int16_t t_coef28[16] = { 18, -50, 75, -89, -89, 75, -50, 18, 18, -50, 75, -89, -89, 75, -50, 18 };
    // coef EEEE/EEEO
    int16_t t_coef0[16] = { 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64 };
    int16_t t_coef8[16] = { 83, 36, 36, 83, 83, 36, 36, 83, 83, 36, 36, 83, 83, 36, 36, 83 };
    int16_t t_coef16[16] = { 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64 };
    int16_t t_coef24[16] = { 36, -83, -83, 36, 36, -83, -83, 36, 36, -83, -83, 36, 36, -83, -83, 36 };

    svint16_t coef0 = svld1_s16(p_16_all, &t_coef0[0]);
    svint16_t coef1 = svld1_s16(p_16_all, &t_coef1[0]);
    svint16_t coef2 = svld1_s16(p_16_all, &t_coef2[0]);
    svint16_t coef3 = svld1_s16(p_16_all, &t_coef3[0]);
    svint16_t coef4 = svld1_s16(p_16_all, &t_coef4[0]);
    svint16_t coef5 = svld1_s16(p_16_all, &t_coef5[0]);
    svint16_t coef6 = svld1_s16(p_16_all, &t_coef6[0]);
    svint16_t coef7 = svld1_s16(p_16_all, &t_coef7[0]);
    svint16_t coef8 = svld1_s16(p_16_all, &t_coef8[0]);
    svint16_t coef9 = svld1_s16(p_16_all, &t_coef9[0]);
    svint16_t coef10 = svld1_s16(p_16_all, &t_coef10[0]);
    svint16_t coef11 = svld1_s16(p_16_all, &t_coef11[0]);
    svint16_t coef12 = svld1_s16(p_16_all, &t_coef12[0]);
    svint16_t coef13 = svld1_s16(p_16_all, &t_coef13[0]);
    svint16_t coef14 = svld1_s16(p_16_all, &t_coef14[0]);
    svint16_t coef15 = svld1_s16(p_16_all, &t_coef15[0]);
    svint16_t coef16 = svld1_s16(p_16_all, &t_coef16[0]);
    svint16_t coef17 = svld1_s16(p_16_all, &t_coef17[0]);
    svint16_t coef18 = svld1_s16(p_16_all, &t_coef18[0]);
    svint16_t coef19 = svld1_s16(p_16_all, &t_coef19[0]);
    svint16_t coef20 = svld1_s16(p_16_all, &t_coef20[0]);
    svint16_t coef21 = svld1_s16(p_16_all, &t_coef21[0]);
    svint16_t coef22 = svld1_s16(p_16_all, &t_coef22[0]);
    svint16_t coef23 = svld1_s16(p_16_all, &t_coef23[0]);
    svint16_t coef24 = svld1_s16(p_16_all, &t_coef24[0]);
    svint16_t coef25 = svld1_s16(p_16_all, &t_coef25[0]);
    svint16_t coef26 = svld1_s16(p_16_all, &t_coef26[0]);
    svint16_t coef27 = svld1_s16(p_16_all, &t_coef27[0]);
    svint16_t coef28 = svld1_s16(p_16_all, &t_coef28[0]);
    svint16_t coef29 = svld1_s16(p_16_all, &t_coef29[0]);
    svint16_t coef30 = svld1_s16(p_16_all, &t_coef30[0]);
    svint16_t coef31 = svld1_s16(p_16_all, &t_coef31[0]);

    const int add = 1 << (shift - 1);
    svint64_t v_add = svdup_n_s64_z(svptrue_pat_b64(SV_VL1), add);

    int16_t t_neg_EO[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 };
    int16_t t_neg_EEO[16] = { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };
    int16_t t_neg_EEEO[16] = { 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0 };
    svint16_t neg_EO = svld1_s16(p_16_all, &t_neg_EO[0]);
    svint16_t neg_EEO = svld1_s16(p_16_all, &t_neg_EEO[0]);
    svint16_t neg_EEEO = svld1_s16(p_16_all, &t_neg_EEEO[0]);
    svbool_t p_neg_EO = svcmpeq_n_s16(p_16_all, neg_EO, 1);
    svbool_t p_neg_EEO = svcmpeq_n_s16(p_16_all, neg_EEO, 1);
    svbool_t p_neg_EEEO = svcmpeq_n_s16(p_16_all, neg_EEEO, 1);
    int j;
    for (j = 0; j < line; j++) {
        svint16_t v_src0 = svld1_s16(p_16_all, src);
        svint16_t v_src1 = svld1_s16(p_16_all, src + 16);
        svint16_t rev_v_src1 = rev16_sve_256(v_src1);

        svint16_t v_O = svneg_s16_x(p_16_all, rev_v_src1);
        svint16_t v_EO0 = svneg_s16_x(p_neg_EO, v_src0);
        svint16_t v_EO1 = svneg_s16_x(p_neg_EO, rev_v_src1);
        svint16_t v_EEO0 = svneg_s16_x(p_neg_EEO, v_src0);
        svint16_t v_EEO1 = svneg_s16_x(p_neg_EEO, rev_v_src1);
        svint16_t v_EEEO0 = svneg_s16_x(p_neg_EEEO, v_src0);
        svint16_t v_EEEO1 = svneg_s16_x(p_neg_EEEO, rev_v_src1);

#define V_MUL_COEF(v1, v2, k, v_add, line, shift)                           \
    do {                                                                    \
        svint64_t tmp1_##k = svdot_s64(v_add, v1, coef##k);                 \
        svint64_t tmp2_##k = svdot_s64(tmp1_##k, v2, coef##k);              \
        dst[k * line] = (int16_t)(svaddv_s64(p_64_all, tmp2_##k) >> shift); \
    } while (0)

        V_MUL_COEF(v_src0, v_O, 1, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 3, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 5, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 7, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 9, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 11, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 13, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 15, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 17, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 19, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 21, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 23, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 25, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 27, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 29, v_add, line, shift);
        V_MUL_COEF(v_src0, v_O, 31, v_add, line, shift);

        V_MUL_COEF(v_EO0, v_EO1, 2, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 6, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 10, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 14, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 18, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 22, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 26, v_add, line, shift);
        V_MUL_COEF(v_EO0, v_EO1, 30, v_add, line, shift);

        V_MUL_COEF(v_EEO0, v_EEO1, 4, v_add, line, shift);
        V_MUL_COEF(v_EEO0, v_EEO1, 12, v_add, line, shift);
        V_MUL_COEF(v_EEO0, v_EEO1, 20, v_add, line, shift);
        V_MUL_COEF(v_EEO0, v_EEO1, 28, v_add, line, shift);

        V_MUL_COEF(v_src0, rev_v_src1, 0, v_add, line, shift);
        V_MUL_COEF(v_EEEO0, v_EEEO1, 8, v_add, line, shift);
        V_MUL_COEF(v_src0, rev_v_src1, 16, v_add, line, shift);
        V_MUL_COEF(v_EEEO0, v_EEEO1, 24, v_add, line, shift);

        src += 32;
        dst++;
    }
#undef V_MUL_COEF
}

static void dct4_sve_256(const int16_t *src, int16_t *dst, intptr_t srcStride)
{
    const int shift_1st = 1 + X265_DEPTH - 8;
    const int shift_2nd = 8;

    ALIGN_VAR_32(int16_t, coef[4 * 4]);
    ALIGN_VAR_32(int16_t, block[4 * 4]);

    for (int i = 0; i < 4; i++) {
        memcpy(&block[i * 4], &src[i * srcStride], 4 * sizeof(int16_t));
    }

    partialButterfly4(block, coef, shift_1st, g_dct4_coef_x4);
    partialButterfly4(coef, dst, shift_2nd, g_dct4_coef_x4);
}

static void dct16_sve_256(const int16_t *src, int16_t *dst, intptr_t srcStride)
{
    const int shift_1st = 3 + X265_DEPTH - 8;
    const int shift_2nd = 10;

    ALIGN_VAR_32(int16_t, coef[16 * 16]);
    ALIGN_VAR_32(int16_t, block[16 * 16]);

    for (int i = 0; i < 16; i++) {
        memcpy(&block[i * 16], &src[i * srcStride], 16 * sizeof(int16_t));
    }

    partialButterfly16(block, coef, shift_1st, 16);
    partialButterfly16(coef, dst, shift_2nd, 16);
}

static void dct32_sve_256(const int16_t *src, int16_t *dst, intptr_t srcStride)
{
    const int shift_1st = 4 + X265_DEPTH - 8;
    const int shift_2nd = 11;

    ALIGN_VAR_32(int16_t, coef[32 * 32]);
    ALIGN_VAR_32(int16_t, block[32 * 32]);

    for (int i = 0; i < 32; i++) {
        memcpy(&block[i * 32], &src[i * srcStride], 32 * sizeof(int16_t));
    }

    partialButterfly32(block, coef, shift_1st, 32);
    partialButterfly32(coef, dst, shift_2nd, 32);
}

static void partialButterflyInverse16(const int16_t *src, int16_t *dst, int shift, int line)
{
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_64_all = svptrue_pat_b32(SV_VL8);

    ALIGN_VAR_32(int16_t, src_transpose[16 * 16]);
    transpose16x16_sve_256((uint16_t *)src_transpose, (const uint16_t *)src, (intptr_t)16, (intptr_t)16);
    int16_t t_coef0[16] = { 64, 90, 89, 87, 83, 80, 75, 70, 64, 57, 50, 43, 36, 25, 18, 9 };
    int16_t t_coef1[16] = { 64, 87, 75, 57, 36, 9, -18, -43, -64, -80, -89, -90, -83, -70, -50, -25 };
    int16_t t_coef2[16] = { 64, 80, 50, 9, -36, -70, -89, -87, -64, -25, 18, 57, 83, 90, 75, 43 };
    int16_t t_coef3[16] = { 64, 70, 18, -43, -83, -87, -50, 9, 64, 90, 75, 25, -36, -80, -89, -57 };
    int16_t t_coef4[16] = { 64, 57, -18, -80, -83, -25, 50, 90, 64, -9, -75, -87, -36, 43, 89, 70 };
    int16_t t_coef5[16] = { 64, 43, -50, -90, -36, 57, 89, 25, -64, -87, -18, 70, 83, 9, -75, -80 };
    int16_t t_coef6[16] = { 64, 25, -75, -70, 36, 90, 18, -80, -64, 43, 89, 9, -83, -57, 50, 87 };
    int16_t t_coef7[16] = { 64, 9, -89, -25, 83, 43, -75, -57, 64, 70, -50, -80, 36, 87, -18, -90 };
    int16_t t_coef8[16] = { 64, -9, -89, 25, 83, -43, -75, 57, 64, -70, -50, 80, 36, -87, -18, 90 };
    int16_t t_coef9[16] = { 64, -25, -75, 70, 36, -90, 18, 80, -64, -43, 89, -9, -83, 57, 50, -87 };
    int16_t t_coef10[16] = { 64, -43, -50, 90, -36, -57, 89, -25, -64, 87, -18, -70, 83, -9, -75, 80 };
    int16_t t_coef11[16] = { 64, -57, -18, 80, -83, 25, 50, -90, 64, 9, -75, 87, -36, -43, 89, -70 };
    int16_t t_coef12[16] = { 64, -70, 18, 43, -83, 87, -50, -9, 64, -90, 75, -25, -36, 80, -89, 57 };
    int16_t t_coef13[16] = { 64, -80, 50, -9, -36, 70, -89, 87, -64, 25, 18, -57, 83, -90, 75, -43 };
    int16_t t_coef14[16] = { 64, -87, 75, -57, 36, -9, -18, 43, -64, 80, -89, 90, -83, 70, -50, 25 };
    int16_t t_coef15[16] = { 64, -90, 89, -87, 83, -80, 75, -70, 64, -57, 50, -43, 36, -25, 18, -9 };
    svint16_t coef0 = svld1_s16(p_16_all, &t_coef0[0]);
    svint16_t coef1 = svld1_s16(p_16_all, &t_coef1[0]);
    svint16_t coef2 = svld1_s16(p_16_all, &t_coef2[0]);
    svint16_t coef3 = svld1_s16(p_16_all, &t_coef3[0]);
    svint16_t coef4 = svld1_s16(p_16_all, &t_coef4[0]);
    svint16_t coef5 = svld1_s16(p_16_all, &t_coef5[0]);
    svint16_t coef6 = svld1_s16(p_16_all, &t_coef6[0]);
    svint16_t coef7 = svld1_s16(p_16_all, &t_coef7[0]);
    svint16_t coef8 = svld1_s16(p_16_all, &t_coef8[0]);
    svint16_t coef9 = svld1_s16(p_16_all, &t_coef9[0]);
    svint16_t coef10 = svld1_s16(p_16_all, &t_coef10[0]);
    svint16_t coef11 = svld1_s16(p_16_all, &t_coef11[0]);
    svint16_t coef12 = svld1_s16(p_16_all, &t_coef12[0]);
    svint16_t coef13 = svld1_s16(p_16_all, &t_coef13[0]);
    svint16_t coef14 = svld1_s16(p_16_all, &t_coef14[0]);
    svint16_t coef15 = svld1_s16(p_16_all, &t_coef15[0]);

    int add = 1 << (shift - 1);
    svint64_t v_add = svdup_n_s64_z(svptrue_pat_b64(SV_VL1), add);

    int j;
    for (j = 0; j < line; j++) {
        svint16_t v_src_transpose = svld1_s16(p_16_all, (int16_t *)&src_transpose[16 * j]);

#define V_SDOT_COEF(v, k, v_add, dst, shift)                                                 \
    do {                                                                                     \
        svint64_t tmp_##k = svdot_s64(v_add, v, coef##k);                                    \
        dst[k] = x265_clip3<int32_t>(-32768, 32767, svaddv_s64(p_64_all, tmp_##k) >> shift); \
    } while (0)

        V_SDOT_COEF(v_src_transpose, 0, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 1, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 2, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 3, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 4, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 5, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 6, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 7, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 8, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 9, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 10, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 11, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 12, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 13, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 14, v_add, dst, shift);
        V_SDOT_COEF(v_src_transpose, 15, v_add, dst, shift);

        dst += 16;
    }
#undef V_SDOT_COEF
}

static void idct16_sve_256(const int16_t *src, int16_t *dst, intptr_t dstStride)
{
    const int shift_1st = 7;
    const int shift_2nd = 12 - (X265_DEPTH - 8);

    ALIGN_VAR_32(int16_t, coef[16 * 16]);
    ALIGN_VAR_32(int16_t, block[16 * 16]);

    partialButterflyInverse16(src, coef, shift_1st, 16);
    partialButterflyInverse16(coef, block, shift_2nd, 16);

    for (int i = 0; i < 16; i++) {
        memcpy(&dst[i * dstStride], &block[i * 16], 16 * sizeof(int16_t));
    }
}

static void partialButterflyInverse32(const int16_t *src, int16_t *dst, int shift, int line)
{
    const int add = 1 << (shift - 1);
    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_64_all = svptrue_pat_b64(SV_VL4);

    ALIGN_VAR_32(int16_t, src_transpose[32 * 32]);
    transpose32x32_sve_256((uint16_t *)src_transpose, (const uint16_t *)src, 32, 32);
    int16_t t_coef0_0[16] = { 64, 90, 90, 90, 89, 88, 87, 85, 83, 82, 80, 78, 75, 73, 70, 67 };
    int16_t t_coef1_0[16] = { 64, 90, 87, 82, 75, 67, 57, 46, 36, 22, 9, -4, -18, -31, -43, -54 };
    int16_t t_coef2_0[16] = { 64, 88, 80, 67, 50, 31, 9, -13, -36, -54, -70, -82, -89, -90, -87, -78 };
    int16_t t_coef3_0[16] = { 64, 85, 70, 46, 18, -13, -43, -67, -83, -90, -87, -73, -50, -22, 9, 38 };
    int16_t t_coef4_0[16] = { 64, 82, 57, 22, -18, -54, -80, -90, -83, -61, -25, 13, 50, 78, 90, 85 };
    int16_t t_coef5_0[16] = { 64, 78, 43, -4, -50, -82, -90, -73, -36, 13, 57, 85, 89, 67, 25, -22 };
    int16_t t_coef6_0[16] = { 64, 73, 25, -31, -75, -90, -70, -22, 36, 78, 90, 67, 18, -38, -80, -90 };
    int16_t t_coef7_0[16] = { 64, 67, 9, -54, -89, -78, -25, 38, 83, 85, 43, -22, -75, -90, -57, 4 };
    int16_t t_coef8_0[16] = { 64, 61, -9, -73, -89, -46, 25, 82, 83, 31, -43, -88, -75, -13, 57, 90 };
    int16_t t_coef9_0[16] = { 64, 54, -25, -85, -75, -4, 70, 88, 36, -46, -90, -61, 18, 82, 80, 13 };
    int16_t t_coef10_0[16] = { 64, 46, -43, -90, -50, 38, 90, 54, -36, -90, -57, 31, 89, 61, -25, -88 };
    int16_t t_coef11_0[16] = { 64, 38, -57, -88, -18, 73, 80, -4, -83, -67, 25, 90, 50, -46, -90, -31 };
    int16_t t_coef12_0[16] = { 64, 31, -70, -78, 18, 90, 43, -61, -83, 4, 87, 54, -50, -88, -9, 82 };
    int16_t t_coef13_0[16] = { 64, 22, -80, -61, 50, 85, -9, -90, -36, 73, 70, -38, -89, -4, 87, 46 };
    int16_t t_coef14_0[16] = { 64, 13, -87, -38, 75, 61, -57, -78, 36, 88, -9, -90, -18, 85, 43, -73 };
    int16_t t_coef15_0[16] = { 64, 4, -90, -13, 89, 22, -87, -31, 83, 38, -80, -46, 75, 54, -70, -61 };
    int16_t t_coef16_0[16] = { 64, -4, -90, 13, 89, -22, -87, 31, 83, -38, -80, 46, 75, -54, -70, 61 };
    int16_t t_coef17_0[16] = { 64, -13, -87, 38, 75, -61, -57, 78, 36, -88, -9, 90, -18, -85, 43, 73 };
    int16_t t_coef18_0[16] = { 64, -22, -80, 61, 50, -85, -9, 90, -36, -73, 70, 38, -89, 4, 87, -46 };
    int16_t t_coef19_0[16] = { 64, -31, -70, 78, 18, -90, 43, 61, -83, -4, 87, -54, -50, 88, -9, -82 };
    int16_t t_coef20_0[16] = { 64, -38, -57, 88, -18, -73, 80, 4, -83, 67, 25, -90, 50, 46, -90, 31 };
    int16_t t_coef21_0[16] = { 64, -46, -43, 90, -50, -38, 90, -54, -36, 90, -57, -31, 89, -61, -25, 88 };
    int16_t t_coef22_0[16] = { 64, -54, -25, 85, -75, 4, 70, -88, 36, 46, -90, 61, 18, -82, 80, -13 };
    int16_t t_coef23_0[16] = { 64, -61, -9, 73, -89, 46, 25, -82, 83, -31, -43, 88, -75, 13, 57, -90 };
    int16_t t_coef24_0[16] = { 64, -67, 9, 54, -89, 78, -25, -38, 83, -85, 43, 22, -75, 90, -57, -4 };
    int16_t t_coef25_0[16] = { 64, -73, 25, 31, -75, 90, -70, 22, 36, -78, 90, -67, 18, 38, -80, 90 };
    int16_t t_coef26_0[16] = { 64, -78, 43, 4, -50, 82, -90, 73, -36, -13, 57, -85, 89, -67, 25, 22 };
    int16_t t_coef27_0[16] = { 64, -82, 57, -22, -18, 54, -80, 90, -83, 61, -25, -13, 50, -78, 90, -85 };
    int16_t t_coef28_0[16] = { 64, -85, 70, -46, 18, 13, -43, 67, -83, 90, -87, 73, -50, 22, 9, -38 };
    int16_t t_coef29_0[16] = { 64, -88, 80, -67, 50, -31, 9, 13, -36, 54, -70, 82, -89, 90, -87, 78 };
    int16_t t_coef30_0[16] = { 64, -90, 87, -82, 75, -67, 57, -46, 36, -22, 9, 4, -18, 31, -43, 54 };
    int16_t t_coef31_0[16] = { 64, -90, 90, -90, 89, -88, 87, -85, 83, -82, 80, -78, 75, -73, 70, -67 };
    int16_t t_coef0_1[16] = { 64, 61, 57, 54, 50, 46, 43, 38, 36, 31, 25, 22, 18, 13, 9, 4 };
    int16_t t_coef1_1[16] = { -64, -73, -80, -85, -89, -90, -90, -88, -83, -78, -70, -61, -50, -38, -25, -13 };
    int16_t t_coef2_1[16] = { -64, -46, -25, -4, 18, 38, 57, 73, 83, 90, 90, 85, 75, 61, 43, 22 };
    int16_t t_coef3_1[16] = { 64, 82, 90, 88, 75, 54, 25, -4, -36, -61, -80, -90, -89, -78, -57, -31 };
    int16_t t_coef4_1[16] = { 64, 31, -9, -46, -75, -90, -87, -67, -36, 4, 43, 73, 89, 88, 70, 38 };
    int16_t t_coef5_1[16] = { -64, -88, -87, -61, -18, 31, 70, 90, 83, 54, 9, -38, -75, -90, -80, -46 };
    int16_t t_coef6_1[16] = { -64, -13, 43, 82, 89, 61, 9, -46, -83, -88, -57, -4, 50, 85, 87, 54 };
    int16_t t_coef7_1[16] = { 64, 90, 70, 13, -50, -88, -80, -31, 36, 82, 87, 46, -18, -73, -90, -61 };
    int16_t t_coef8_1[16] = { 64, -4, -70, -90, -50, 22, 80, 85, 36, -38, -87, -78, -18, 54, 90, 67 };
    int16_t t_coef9_1[16] = { -64, -90, -43, 38, 89, 67, -9, -78, -83, -22, 57, 90, 50, -31, -87, -73 };
    int16_t t_coef10_1[16] = { -64, 22, 87, 67, -18, -85, -70, 13, 83, 73, -9, -82, -75, 4, 80, 78 };
    int16_t t_coef11_1[16] = { 64, 85, 9, -78, -75, 13, 87, 61, -36, -90, -43, 54, 89, 22, -70, -82 };
    int16_t t_coef12_1[16] = { 64, -38, -90, -22, 75, 73, -25, -90, -36, 67, 80, -13, -89, -46, 57, 85 };
    int16_t t_coef13_1[16] = { -64, -78, 25, 90, 18, -82, -57, 54, 83, -13, -90, -31, 75, 67, -43, -88 };
    int16_t t_coef14_1[16] = { -64, 54, 80, -31, -89, 4, 90, 22, -83, -46, 70, 67, -50, -82, 25, 90 };
    int16_t t_coef15_1[16] = { 64, 67, -57, -73, 50, 78, -43, -82, 36, 85, -25, -88, 18, 90, -9, -90 };
    int16_t t_coef16_1[16] = { 64, -67, -57, 73, 50, -78, -43, 82, 36, -85, -25, 88, 18, -90, -9, 90 };
    int16_t t_coef17_1[16] = { -64, -54, 80, 31, -89, -4, 90, -22, -83, 46, 70, -67, -50, 82, 25, -90 };
    int16_t t_coef18_1[16] = { -64, 78, 25, -90, 18, 82, -57, -54, 83, 13, -90, 31, 75, -67, -43, 88 };
    int16_t t_coef19_1[16] = { 64, 38, -90, 22, 75, -73, -25, 90, -36, -67, 80, 13, -89, 46, 57, -85 };
    int16_t t_coef20_1[16] = { 64, -85, 9, 78, -75, -13, 87, -61, -36, 90, -43, -54, 89, -22, -70, 82 };
    int16_t t_coef21_1[16] = { -64, -22, 87, -67, -18, 85, -70, -13, 83, -73, -9, 82, -75, -4, 80, -78 };
    int16_t t_coef22_1[16] = { -64, 90, -43, -38, 89, -67, -9, 78, -83, 22, 57, -90, 50, 31, -87, 73 };
    int16_t t_coef23_1[16] = { 64, 4, -70, 90, -50, -22, 80, -85, 36, 38, -87, 78, -18, -54, 90, -67 };
    int16_t t_coef24_1[16] = { 64, -90, 70, -13, -50, 88, -80, 31, 36, -82, 87, -46, -18, 73, -90, 61 };
    int16_t t_coef25_1[16] = { -64, 13, 43, -82, 89, -61, 9, 46, -83, 88, -57, 4, 50, -85, 87, -54 };
    int16_t t_coef26_1[16] = { -64, 88, -87, 61, -18, -31, 70, -90, 83, -54, 9, 38, -75, 90, -80, 46 };
    int16_t t_coef27_1[16] = { 64, -31, -9, 46, -75, 90, -87, 67, -36, -4, 43, -73, 89, -88, 70, -38 };
    int16_t t_coef28_1[16] = { 64, -82, 90, -88, 75, -54, 25, 4, -36, 61, -80, 90, -89, 78, -57, 31 };
    int16_t t_coef29_1[16] = { -64, 46, -25, 4, 18, -38, 57, -73, 83, -90, 90, -85, 75, -61, 43, -22 };
    int16_t t_coef30_1[16] = { -64, 73, -80, 85, -89, 90, -90, 88, -83, 78, -70, 61, -50, 38, -25, 13 };
    int16_t t_coef31_1[16] = { 64, -61, 57, -54, 50, -46, 43, -38, 36, -31, 25, -22, 18, -13, 9, -4 };

    svint16_t coef0_0 = svld1_s16(p_16_all, &t_coef0_0[0]);
    svint16_t coef1_0 = svld1_s16(p_16_all, &t_coef1_0[0]);
    svint16_t coef2_0 = svld1_s16(p_16_all, &t_coef2_0[0]);
    svint16_t coef3_0 = svld1_s16(p_16_all, &t_coef3_0[0]);
    svint16_t coef4_0 = svld1_s16(p_16_all, &t_coef4_0[0]);
    svint16_t coef5_0 = svld1_s16(p_16_all, &t_coef5_0[0]);
    svint16_t coef6_0 = svld1_s16(p_16_all, &t_coef6_0[0]);
    svint16_t coef7_0 = svld1_s16(p_16_all, &t_coef7_0[0]);
    svint16_t coef8_0 = svld1_s16(p_16_all, &t_coef8_0[0]);
    svint16_t coef9_0 = svld1_s16(p_16_all, &t_coef9_0[0]);
    svint16_t coef10_0 = svld1_s16(p_16_all, &t_coef10_0[0]);
    svint16_t coef11_0 = svld1_s16(p_16_all, &t_coef11_0[0]);
    svint16_t coef12_0 = svld1_s16(p_16_all, &t_coef12_0[0]);
    svint16_t coef13_0 = svld1_s16(p_16_all, &t_coef13_0[0]);
    svint16_t coef14_0 = svld1_s16(p_16_all, &t_coef14_0[0]);
    svint16_t coef15_0 = svld1_s16(p_16_all, &t_coef15_0[0]);
    svint16_t coef16_0 = svld1_s16(p_16_all, &t_coef16_0[0]);
    svint16_t coef17_0 = svld1_s16(p_16_all, &t_coef17_0[0]);
    svint16_t coef18_0 = svld1_s16(p_16_all, &t_coef18_0[0]);
    svint16_t coef19_0 = svld1_s16(p_16_all, &t_coef19_0[0]);
    svint16_t coef20_0 = svld1_s16(p_16_all, &t_coef20_0[0]);
    svint16_t coef21_0 = svld1_s16(p_16_all, &t_coef21_0[0]);
    svint16_t coef22_0 = svld1_s16(p_16_all, &t_coef22_0[0]);
    svint16_t coef23_0 = svld1_s16(p_16_all, &t_coef23_0[0]);
    svint16_t coef24_0 = svld1_s16(p_16_all, &t_coef24_0[0]);
    svint16_t coef25_0 = svld1_s16(p_16_all, &t_coef25_0[0]);
    svint16_t coef26_0 = svld1_s16(p_16_all, &t_coef26_0[0]);
    svint16_t coef27_0 = svld1_s16(p_16_all, &t_coef27_0[0]);
    svint16_t coef28_0 = svld1_s16(p_16_all, &t_coef28_0[0]);
    svint16_t coef29_0 = svld1_s16(p_16_all, &t_coef29_0[0]);
    svint16_t coef30_0 = svld1_s16(p_16_all, &t_coef30_0[0]);
    svint16_t coef31_0 = svld1_s16(p_16_all, &t_coef31_0[0]);
    svint16_t coef0_1 = svld1_s16(p_16_all, &t_coef0_1[0]);
    svint16_t coef1_1 = svld1_s16(p_16_all, &t_coef1_1[0]);
    svint16_t coef2_1 = svld1_s16(p_16_all, &t_coef2_1[0]);
    svint16_t coef3_1 = svld1_s16(p_16_all, &t_coef3_1[0]);
    svint16_t coef4_1 = svld1_s16(p_16_all, &t_coef4_1[0]);
    svint16_t coef5_1 = svld1_s16(p_16_all, &t_coef5_1[0]);
    svint16_t coef6_1 = svld1_s16(p_16_all, &t_coef6_1[0]);
    svint16_t coef7_1 = svld1_s16(p_16_all, &t_coef7_1[0]);
    svint16_t coef8_1 = svld1_s16(p_16_all, &t_coef8_1[0]);
    svint16_t coef9_1 = svld1_s16(p_16_all, &t_coef9_1[0]);
    svint16_t coef10_1 = svld1_s16(p_16_all, &t_coef10_1[0]);
    svint16_t coef11_1 = svld1_s16(p_16_all, &t_coef11_1[0]);
    svint16_t coef12_1 = svld1_s16(p_16_all, &t_coef12_1[0]);
    svint16_t coef13_1 = svld1_s16(p_16_all, &t_coef13_1[0]);
    svint16_t coef14_1 = svld1_s16(p_16_all, &t_coef14_1[0]);
    svint16_t coef15_1 = svld1_s16(p_16_all, &t_coef15_1[0]);
    svint16_t coef16_1 = svld1_s16(p_16_all, &t_coef16_1[0]);
    svint16_t coef17_1 = svld1_s16(p_16_all, &t_coef17_1[0]);
    svint16_t coef18_1 = svld1_s16(p_16_all, &t_coef18_1[0]);
    svint16_t coef19_1 = svld1_s16(p_16_all, &t_coef19_1[0]);
    svint16_t coef20_1 = svld1_s16(p_16_all, &t_coef20_1[0]);
    svint16_t coef21_1 = svld1_s16(p_16_all, &t_coef21_1[0]);
    svint16_t coef22_1 = svld1_s16(p_16_all, &t_coef22_1[0]);
    svint16_t coef23_1 = svld1_s16(p_16_all, &t_coef23_1[0]);
    svint16_t coef24_1 = svld1_s16(p_16_all, &t_coef24_1[0]);
    svint16_t coef25_1 = svld1_s16(p_16_all, &t_coef25_1[0]);
    svint16_t coef26_1 = svld1_s16(p_16_all, &t_coef26_1[0]);
    svint16_t coef27_1 = svld1_s16(p_16_all, &t_coef27_1[0]);
    svint16_t coef28_1 = svld1_s16(p_16_all, &t_coef28_1[0]);
    svint16_t coef29_1 = svld1_s16(p_16_all, &t_coef29_1[0]);
    svint16_t coef30_1 = svld1_s16(p_16_all, &t_coef30_1[0]);
    svint16_t coef31_1 = svld1_s16(p_16_all, &t_coef31_1[0]);
    svint64_t v_add = svdup_n_s64_z(svptrue_pat_b64(SV_VL1), add);
    int j;
    for (j = 0; j < line; j++) {
        svint16_t v_src0 = svld1_s16(p_16_all, src_transpose + j * 32);
        svint16_t v_src1 = svld1_s16(p_16_all, src_transpose + j * 32 + 16);

#define V_MUL_COEF(v1, v2, k, v_add, dst, shift)                                              \
    do {                                                                                      \
        svint64_t tmp1_##k = svdot_s64(v_add, v1, coef##k##_0);                               \
        svint64_t tmp2_##k = svdot_s64(tmp1_##k, v2, coef##k##_1);                            \
        dst[k] = x265_clip3<int32_t>(-32768, 32767, svaddv_s64(p_64_all, tmp2_##k) >> shift); \
    } while (0)

        V_MUL_COEF(v_src0, v_src1, 0, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 1, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 2, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 3, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 4, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 5, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 6, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 7, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 8, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 9, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 10, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 11, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 12, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 13, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 14, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 15, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 16, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 17, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 18, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 19, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 20, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 21, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 22, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 23, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 24, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 25, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 26, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 27, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 28, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 29, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 30, v_add, dst, shift);
        V_MUL_COEF(v_src0, v_src1, 31, v_add, dst, shift);

        dst += 32;
    }
#undef V_MUL_COEF
}

static void idct32_sve_256(const int16_t *src, int16_t *dst, intptr_t dstStride)
{
    const int shift_1st = 7;
    const int shift_2nd = 12 - (X265_DEPTH - 8);

    ALIGN_VAR_32(int16_t, coef[32 * 32]);
    ALIGN_VAR_32(int16_t, block[32 * 32]);

    partialButterflyInverse32(src, coef, shift_1st, 32);
    partialButterflyInverse32(coef, block, shift_2nd, 32);

    for (int i = 0; i < 32; i++) {
        memcpy(&dst[i * dstStride], &block[i * 32], 32 * sizeof(int16_t));
    }
}

static void dst4_sve_256(const int16_t *src, int16_t *dst, intptr_t srcStride)
{
    const int shift_1st = 1 + X265_DEPTH - 8;
    const int shift_2nd = 8;

    ALIGN_VAR_32(int16_t, coef[4 * 4]);
    ALIGN_VAR_32(int16_t, block[4 * 4]);

    for (int i = 0; i < 4; i++) {
        memcpy(&block[i * 4], &src[i * srcStride], 4 * sizeof(int16_t));
    }

    partialButterfly4(block, coef, shift_1st, g_dst4_coef_x4);
    partialButterfly4(coef, dst, shift_2nd, g_dst4_coef_x4);
}

static int scanPosLast_sve_256(const uint16_t *scan, const coeff_t *coeff, uint16_t *coeffSign, uint16_t *coeffFlag,
    uint8_t *coeffNum, int numSig, const uint16_t *scanCG4x4, const int trSize)
{
    if (numSig <= 0)
        return 0;

    memset(coeffNum, 0, MLS_GRP_NUM * sizeof(*coeffNum));
    memset(coeffFlag, 0, MLS_GRP_NUM * sizeof(*coeffFlag));
    memset(coeffSign, 0, MLS_GRP_NUM * sizeof(*coeffSign));

    svbool_t p_16_all = svptrue_pat_b16(SV_VL16);
    svbool_t p_32_all = svptrue_pat_b32(SV_VL8);
    svuint16_t v_scanCG4x4 = svld1_u16(p_16_all, scanCG4x4);
    svuint16_t v_index = svindex_u16(0, 1); // 0-15

    svuint16_t v_bit_val2 = svlsl_u16_x(p_16_all, svdup_n_u16(1), v_index);
    svuint16_t v_bit_val = svrev_u16(v_bit_val2);
    int i = 0;
    int nums_nonzero;
    svbool_t p_non_zero = svpfalse();
    svint64_t v_offset_coeff = svindex_s64(0, trSize * 2);
    while (numSig > 0) {
        // gather load a cg group size data
        svint64_t v_coeff = svld1_gather_s64offset_s64(p_16_all,
            reinterpret_cast<int64_t *>(const_cast<coeff_t *>((coeff + scan[i * MLS_CG_BLK_SIZE]))), v_offset_coeff);

        svint16_t v_res = svtbl_s16(svreinterpret_s16_s64(v_coeff), v_scanCG4x4);
        p_non_zero = svcmpgt_n_u16(p_16_all, svreinterpret_u16_s16(v_res), 0); // non-zero

        coeffFlag[i] = static_cast<uint16_t>(svaddv_u16(p_non_zero, v_bit_val));
        nums_nonzero = static_cast<int>(svcntp_b16(p_16_all, p_non_zero));
        coeffNum[i] = static_cast<uint8_t>(nums_nonzero);

        if (nums_nonzero > 0) {
            svint32_t res_lo = svunpklo_s32(v_res);
            res_lo = svcompact_s32(svunpklo_b(p_non_zero), res_lo);
            svbool_t lo_non_zero = svcmpne_n_s32(p_32_all, res_lo, 0);
            int lo_nums_non_zero = svcntp_b32(p_32_all, lo_non_zero);
            svbool_t lo_lt_zero = svcmplt_n_s32(p_32_all, res_lo, 0);
            coeffSign[i] += svaddv_u32(lo_lt_zero, svunpklo_u32(v_bit_val2));

            if (nums_nonzero - lo_nums_non_zero > 0) {
                svint32_t res_hi = svunpkhi_s32(v_res);
                res_hi = svcompact_s32(svunpkhi_b(p_non_zero), res_hi);
                svbool_t hi_lt_zero = svcmplt_n_s32(p_32_all, res_hi, 0);
                svuint32_t hi_bit_val = svunpklo_u32(svtbl_u16(v_bit_val2, svindex_u16(lo_nums_non_zero, 1)));
                coeffSign[i] += svaddv_u32(hi_lt_zero, hi_bit_val);
            }
        }

        numSig -= nums_nonzero;
        i++;
    }

    // The last round of processing will be truncated early.
    i--;
    uint16_t index_last = svlastb_u16(p_non_zero, v_index);
    coeffFlag[i] = coeffFlag[i] >> (MLS_CG_BLK_SIZE - index_last - 1);

    return i * MLS_CG_BLK_SIZE + index_last;
}

template <int trSize> int count_nonzero_sve(const int16_t *quantCoeff)
{
    const int numCoeff = trSize * trSize;
    int32_t numSig = 0;

    svbool_t pg = svptrue_b16();
    int step = svcnth();
    int i = 0;
    for (; (i + step) <= numCoeff; i += step) {
        svint16_t in = svld1_s16(pg, quantCoeff + i);
        numSig += svcntp_b16(pg, svcmpne_n_s16(pg, in, 0));
    }

    if (i < numCoeff) {
        svbool_t pg_last = svwhilelt_b16(i, numCoeff);
        svint16_t in = svld1_s16(pg_last, quantCoeff + i);
        numSig += svcntp_b16(pg_last, svcmpne_n_s16(pg_last, in, 0));
    }

    return numSig;
}

template <int trSize> uint32_t copy_count_sve(int16_t *coeff, const int16_t *residual, intptr_t resiStride)
{
    uint32_t numSig = 0;
    for (int k = 0; k < trSize; k++) {
        for (int j = 0; j < trSize; j += svcnth()) {
            svbool_t pg = svwhilelt_b16(j, trSize);
            svint16_t in = svld1_s16(pg, residual + j);
            svst1_s16(pg, coeff + j, in);
            numSig += svcntp_b16(pg, svcmpne_n_s16(pg, in, 0));
        }

        residual += resiStride;
        coeff += trSize;
    }
    return numSig;
}

template <int log2TrSize>
void nonPsyRdoQuant_sve(int16_t *m_resiDctCoeff, int64_t *costUncoded, int64_t *totalUncodedCost, int64_t *totalRdCost,
    uint32_t blkPos)
{
    const int transformShift = MAX_TR_DYNAMIC_RANGE - X265_DEPTH - log2TrSize;
    const int scaleBits = SCALE_BITS - 2 * transformShift;
    const uint32_t trSize = 1 << log2TrSize;

    int64_t sum = 0;

    for (int y = 0; y < MLS_CG_SIZE; y++) {
        for (int x = 0; x < MLS_CG_SIZE; x += svcntd()) {
            svbool_t pg = svwhilelt_b64(x, MLS_CG_SIZE);
            svint64_t in = svld1sh_s64(pg, m_resiDctCoeff + blkPos + x);
            in = svmul_s64_x(pg, in, in);
            in = svlsl_n_s64_x(pg, in, scaleBits);
            svst1_s64(pg, costUncoded + blkPos + x, in);
            sum += svaddv_s64(pg, in);
        }

        blkPos += trSize;
    }

    *totalUncodedCost += sum;
    *totalRdCost += sum;
}

template <int log2TrSize>
void psyRdoQuant_sve(int16_t *m_resiDctCoeff, int16_t *m_fencDctCoeff, int64_t *costUncoded, int64_t *totalUncodedCost,
    int64_t *totalRdCost, int64_t *psyScale, uint32_t blkPos)
{
    const int transformShift = MAX_TR_DYNAMIC_RANGE - X265_DEPTH - log2TrSize;
    const int scaleBits = SCALE_BITS - 2 * transformShift;
    const uint32_t trSize = 1 << log2TrSize;
    const int max = X265_MAX(0, (2 * transformShift + 1));

    int64_t sum = 0;

    for (int y = 0; y < MLS_CG_SIZE; y++) {
        for (int x = 0; x < MLS_CG_SIZE; x += svcntd()) {
            svbool_t pg = svwhilelt_b64(x, MLS_CG_SIZE);
            svint64_t v0 = svld1sh_s64(pg, m_resiDctCoeff + blkPos + x);
            svint64_t v1 = svld1sh_s64(pg, m_fencDctCoeff + blkPos + x);
            v1 = svsub_s64_x(pg, v1, v0);

            v0 = svmul_s64_x(pg, v0, v0);
            v0 = svlsl_n_s64_x(pg, v0, scaleBits);
            v1 = svmul_n_s64_x(pg, v1, *psyScale);
            v1 = svasr_n_s64_x(pg, v1, max);
            v0 = svsub_s64_x(pg, v0, v1);
            svst1_s64(pg, costUncoded + blkPos + x, v0);
            sum += svaddv_s64(pg, v0);
        }

        blkPos += trSize;
    }

    *totalUncodedCost += sum;
    *totalRdCost += sum;
}

template <int log2TrSize>
void psyRdoQuant_2p_sve(int16_t *m_resiDctCoeff, int16_t *m_fencDctCoeff, int64_t *costUncoded,
    int64_t *totalUncodedCost, int64_t *totalRdCost, int64_t *psyScale, uint32_t blkPos)
{
    const int transformShift = MAX_TR_DYNAMIC_RANGE - X265_DEPTH - log2TrSize;
    const uint32_t trSize = 1 << log2TrSize;
    const int max = X265_MAX(0, (2 * transformShift + 1));

    int64_t sum = 0;

    for (int y = 0; y < MLS_CG_SIZE; y++) {
        for (int x = 0; x < MLS_CG_SIZE; x += svcntd()) {
            svbool_t pg = svwhilelt_b64(x, MLS_CG_SIZE);
            svint64_t v0 = svld1sh_s64(pg, m_resiDctCoeff + blkPos + x);
            svint64_t v1 = svld1sh_s64(pg, m_fencDctCoeff + blkPos + x);
            svint64_t v2 = svld1_s64(pg, costUncoded + blkPos + x);
            v1 = svsub_s64_x(pg, v1, v0);
            v1 = svmul_n_s64_x(pg, v1, *psyScale);
            v1 = svasr_n_s64_x(pg, v1, max);
            v2 = svsub_s64_x(pg, v2, v1);
            svst1_s64(pg, costUncoded + blkPos + x, v2);
            sum += svaddv_s64(pg, v2);
        }

        blkPos += trSize;
    }

    *totalUncodedCost += sum;
    *totalRdCost += sum;
}
}

namespace X265_NS {
void setupDCTPrimitives_sve(EncoderPrimitives &p)
{
    if (svcntb() == g_sveLen32) {
#if !defined(USE_OPTIMAL_OPTIMIZE)
        p.cu[BLOCK_4x4].dct = dct4_sve_256;
        p.dst4x4 = dst4_sve_256;
#endif
#if !defined(OPTIONAL_SVE_OPTIMIZE)
        p.cu[BLOCK_16x16].dct = dct16_sve_256;
        p.cu[BLOCK_32x32].dct = dct32_sve_256;
        p.cu[BLOCK_16x16].idct = idct16_sve_256;
        p.cu[BLOCK_32x32].idct = idct32_sve_256;
        p.scanPosLast = scanPosLast_sve_256;
#endif
    }

#if !defined(USE_OPTIMAL_OPTIMIZE)
    p.cu[BLOCK_4x4].count_nonzero = count_nonzero_sve<4>;
#endif
    p.cu[BLOCK_8x8].count_nonzero = count_nonzero_sve<8>;
    p.cu[BLOCK_16x16].count_nonzero = count_nonzero_sve<16>;
    p.cu[BLOCK_32x32].count_nonzero = count_nonzero_sve<32>;
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.cu[BLOCK_4x4].copy_cnt = copy_count_sve<4>;
    p.cu[BLOCK_8x8].copy_cnt = copy_count_sve<8>;
#endif
#if !defined(USE_OPTIMAL_OPTIMIZE)
    p.cu[BLOCK_16x16].copy_cnt = copy_count_sve<16>;
    p.cu[BLOCK_32x32].copy_cnt = copy_count_sve<32>;
#endif
#if !defined(OPTIONAL_SVE_OPTIMIZE)
    p.cu[BLOCK_4x4].psyRdoQuant = psyRdoQuant_sve<2>;
    p.cu[BLOCK_8x8].psyRdoQuant = psyRdoQuant_sve<3>;
    p.cu[BLOCK_16x16].psyRdoQuant = psyRdoQuant_sve<4>;
    p.cu[BLOCK_32x32].psyRdoQuant = psyRdoQuant_sve<5>;

    p.cu[BLOCK_4x4].psyRdoQuant_2p = psyRdoQuant_2p_sve<2>;
    p.cu[BLOCK_8x8].psyRdoQuant_2p = psyRdoQuant_2p_sve<3>;
    p.cu[BLOCK_16x16].psyRdoQuant_2p = psyRdoQuant_2p_sve<4>;
    p.cu[BLOCK_32x32].psyRdoQuant_2p = psyRdoQuant_2p_sve<5>;

    p.cu[BLOCK_4x4].psyRdoQuant_1p = nonPsyRdoQuant_sve<2>;
    p.cu[BLOCK_8x8].psyRdoQuant_1p = nonPsyRdoQuant_sve<3>;
    p.cu[BLOCK_16x16].psyRdoQuant_1p = nonPsyRdoQuant_sve<4>;
    p.cu[BLOCK_32x32].psyRdoQuant_1p = nonPsyRdoQuant_sve<5>;

    p.cu[BLOCK_4x4].nonPsyRdoQuant = nonPsyRdoQuant_sve<2>;
    p.cu[BLOCK_8x8].nonPsyRdoQuant = nonPsyRdoQuant_sve<3>;
    p.cu[BLOCK_16x16].nonPsyRdoQuant = nonPsyRdoQuant_sve<4>;
    p.cu[BLOCK_32x32].nonPsyRdoQuant = nonPsyRdoQuant_sve<5>;
#endif
}
}