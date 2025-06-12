/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef GROUPEDSEGMENTLISTTEST_H
#define GROUPEDSEGMENTLISTTEST_H

#include "Chunk.h"
#include "GroupedSegmentList.h"
#include "TsSegment.h"

#include "gtest/gtest.h"

namespace abr {

class GroupedSegmentListTest : public ::testing::Test {
public:

    GroupedSegmentListTest();
protected:
    bool checkGopListSizeEquals(size_t size);

    GroupedSegmentList<abr::deliverer::unpaced::Segment> m_gsl;
};

} // namespace abr

#endif

