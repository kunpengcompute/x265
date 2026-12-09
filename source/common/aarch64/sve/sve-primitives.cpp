/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 */
#include "sve-primitives.h"
#include "sve-sao-prim.h"
#include "sve-seaintegral.h"
#include "sve-pixel-prim.h"
#include "sve-loopfilter-prim.h"
#include "sve-dct-prim.h"
#include "sve-intrapred-prim.h"
 
namespace X265_NS {
void setupIntrinsicPrimitives_sve(EncoderPrimitives &p)
{
    setupSaoPrimitives_sve(p);
    setupSeaIntegralPrimitives_sve(p);
    setupPixelPrimitives_sve(p);
    setupLoopFilterPrimitives_sve(p);
    setupDCTPrimitives_sve(p);
    setupIntraPrimitives_sve(p);
}
}