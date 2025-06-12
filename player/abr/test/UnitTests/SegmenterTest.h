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

#ifndef SEGMENTER_TEST
#define SEGMENTER_TEST

#include "Segmenter.h"
#include "SoftwarePCR.h"

#include "gtest/gtest.h"

namespace abr { namespace deliverer { namespace unpaced {

class SegmenterTest : public ::testing::Test{
public:
    virtual void SetUp();
    virtual void TearDown();
    CUTTER_TYPE inspectCutterType();
protected:
    void createNewSegmentInstances(bool isIframe = false);
    void LoadContent(const char* fileName);
    porting::shared_ptr<Segmenter> m_segmenter;

    porting::shared_ptr<SegmentCount> m_segmentCounter;
    porting::shared_ptr<SegmentParserBase> m_parser;
    ABR_CIRCULAR_BUFFER_ENTRY m_cb;
    porting::shared_ptr<DownloadableSegment> m_downloadableSegment;
    porting::shared_ptr<Chunk> m_chunk;
};

}// paced
}// deliverer
}// abr



#endif // SEGMENTER_TEST
