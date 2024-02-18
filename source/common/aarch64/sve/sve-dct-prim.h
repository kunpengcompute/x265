
/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#ifndef DCT_PRIM_SVE_H
#define DCT_PRIM_SVE_H
 
#include "common.h"
#include "primitives.h"
#include "constants.h"
 
namespace X265_NS {
void setupDCTPrimitives_sve(EncoderPrimitives &p);
}
 
#endif