/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#ifndef SVE_PRIMITIVES_H
#define SVE_PRIMITIVES_H
 
#include <arm_sve.h>
#include "primitives.h"
 
namespace X265_NS {
void setupIntrinsicPrimitives_sve(EncoderPrimitives &p);
} // namespace X265_NS
 
#endif