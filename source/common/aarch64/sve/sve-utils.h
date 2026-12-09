/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#ifndef SVE_UTILS_H
#define SVE_UTILS_H
#include <stdint.h>
namespace X265_NS {
void transpose8x8_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride);
void transpose16x16_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride);
void transpose32x32_sve_256(uint8_t *dst, const uint8_t *src, intptr_t dstride, intptr_t sstride);
 
void transpose8x8_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride);
void transpose16x16_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride);
void transpose32x32_sve_256(uint16_t *dst, const uint16_t *src, intptr_t dstride, intptr_t sstride);
}
#endif