/*
 * Copyright (c) Synamedia. All rights reserved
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
    ~ChunkTsDemuxTest();
    void FillCircularBuffer(int buf_len);
    // function to take the place of the callback , as this is no longer done in this class.
    void selectStreams(abr::TSSegmentParser *parser);
    ABR_CIRCULAR_BUFFER_ENTRY m_circularBuf;
};

}
}
}

#endif
