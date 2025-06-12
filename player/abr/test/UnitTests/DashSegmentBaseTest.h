/*
 * Copyright (c) 2015: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef DASHSEGMENTTBASETEST_H
#define DASHSEGMENTTBASETEST_H

#include "DashSegmentBase.h"
#include "UsefulAssert.h"
#include "gtest/gtest.h"

namespace abr {
namespace dash {

class DashSegmentBaseTest : public ::testing::Test {
public:
    DashSegmentBaseTest();
};

}   // namespace dash
}   // namespace abr

#endif

