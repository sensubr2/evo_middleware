/*
 * Copyright (c) 2013: Cisco Systems Ltd
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef CHUNKTSDEMUXTEST_H
#define CHUNKTSDEMUXTEST_H

#include "ChunkTsDemux.h"

#include "gtest/gtest.h"

namespace abr { 

class TSSegmentParser;

namespace deliverer {

namespace demux {

class ChunkTsDemuxTest : public ::testing::Test {
public:
    ChunkTsDemuxTest();
    void FillCircularBuffer(int buf_len);
    // function to take the place of the callback , as this is no longer done in this class.
    void selectStreams(abr::TSSegmentParser *parser);
    ABR_CIRCULAR_BUFFER_ENTRY m_circularBuf;
};

}
}
}

#endif
