/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef BINARYPOINTERFILEPARSERTEST_H
#define BINARYPOINTERFILEPARSERTEST_H

#include "BinaryPointerFileParser.h"
#include "BinaryPointerFileAssetDetail.h"

#include "gtest/gtest.h"

#include <fstream>
#include <iostream>

namespace abr {

class BinaryPointerFileParserTest : public ::testing::Test {
public:
	BinaryPointerFileParserTest();
protected:
    void SetUp();
    abr::porting::shared_ptr<binary_pointer_file::Type> m_bpf;
    /* Accessor functions to get at the privates... */

    DurationMs getSeekPositionForSegmentId(BinaryPointerFileAssetDetail &bpfad, const unsigned int chunkId);

    unsigned long getChunkIdForSeekPositionMs(BinaryPointerFileAssetDetail &bpfad, const DurationMs seekPositionMs);

    DurationMs getAccurateSegmentDurationMs(BinaryPointerFileAssetDetail &bpfad, const MediaSequenceType mediaSequenceNo);
};

} // namespace abr

#endif
