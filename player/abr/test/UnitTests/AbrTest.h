/*
 * Copyright (c) Synamedia. All rights reserved
 */


#ifndef M3U8EXTSTREAMINFREPRESENTATIONTEST_H
#define M3U8EXTSTREAMINFREPRESENTATIONTEST_H

#include "ABRBridgeBase.h"
#include "AsyncBridgeBase.h"

#include "gtest/gtest.h"

namespace abr {

class AbrTest : public ::testing::Test {
public:
    DurationMs getTuneTime(AbrBridgeBase*);
};

} // abr

#endif
