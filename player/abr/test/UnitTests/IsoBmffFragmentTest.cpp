/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "IsoBmffFragmentTest.h"

namespace iso14496_12 {
    
    void IsobmffFragmentTest::setIDRs(IsoBmffFragment& f, porting::vector<IDRFrameEntry>& idrs) {
        f.m_IDRDetails = idrs;
    }

    void setupIdrs(porting::vector<IDRFrameEntry>& idrs, int howMany, DurationMs overHowLong) {
        uint64_t mdatOffset = 1;
        const uint32_t sizeOfIDRSample = 100;
        DurationMs duration = overHowLong / howMany;
        for (int i = 0; i < howMany; ++i) {
            IDRFrameEntry idr;
            memset(&idr, 0, sizeof(IDRFrameEntry));
            idr.m_mdatOffset = mdatOffset;
            idr.m_sizeOfIDRSample = sizeOfIDRSample;
            mdatOffset += sizeOfIDRSample;
            idr.m_duration = duration;
            idr.m_idx = i*20;
            idr.m_offsetFromStartOfSegment = i*1000; 
            idrs.push_back(idr);
        }
    }


TEST_F(IsobmffFragmentTest, GetNextFrameNumberForwardSlow) {
    IsoBmffFragment frag;
    
    porting::vector<IDRFrameEntry> idrs;
    // Set up the idrs for a 10 second segment with 10 IDRs; 1 per second
    setupIdrs(idrs, 10, 10000);
    setIDRs(frag, idrs);

    uint64_t newMdatOffset = 0;
    uint32_t sampleOffset = 0;
    // This should obviously return the first frame
    DurationMs duration = 0;
    int frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset); // this shouldnt have changed
    EXPECT_EQ(0, duration);
    //setupIdrs ensures that sample offset is set as (20 * i)
    //for each IDR. for first index picture in segment i = 0.
    EXPECT_EQ(0U, sampleOffset);

    // request the frame number and new Mdat offset for 1 second further through the content (i.e. the next one)
    frameNumber = frag.getNextIframeNo(newMdatOffset, 1000, true, duration, sampleOffset);
    EXPECT_EQ(1, frameNumber);
    EXPECT_EQ(101ULL, newMdatOffset);
    EXPECT_EQ(1000, duration);
    EXPECT_EQ(1000U, sampleOffset);

    // request the frame two seconds further through the content
    frameNumber = frag.getNextIframeNo(newMdatOffset, 2000, true, duration, sampleOffset);
    EXPECT_EQ(3, frameNumber);
    EXPECT_EQ(301ULL, newMdatOffset);
    EXPECT_EQ(3000, duration);
    EXPECT_EQ(3000U, sampleOffset);

    // request a frame way beyond what this segment contains... it should be last entry +1 to illustrate we need to look further
    frameNumber = frag.getNextIframeNo(newMdatOffset, 99999999, true, duration, sampleOffset);
    EXPECT_EQ(10, frameNumber);
    EXPECT_EQ(901ULL, newMdatOffset);
    EXPECT_EQ(10000, duration);
    EXPECT_EQ(0U, sampleOffset);
}

TEST_F(IsobmffFragmentTest, GetNextFrameNumberReverseSlow) {
    IsoBmffFragment frag;
    
    porting::vector<IDRFrameEntry> idrs;
    // Set up the idrs for a 10 second segment with 10 IDRs; 1 per second
    setupIdrs(idrs, 10, 10000);
    setIDRs(frag, idrs);

    uint64_t newMdatOffset = 0;
    uint32_t sampleOffset = 0;
    // This should obviously return the last frame
    DurationMs duration = 0;
    int frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset);
    EXPECT_EQ(9, frameNumber);
    EXPECT_EQ(901ULL, newMdatOffset); // this shouldnt have changed
    EXPECT_EQ(9000, duration);
    EXPECT_EQ(9000U, sampleOffset);

    // request the frame number and new Mdat offset for 1 second further through the content (i.e. the second to last one)
    frameNumber = frag.getNextIframeNo(newMdatOffset, 1000, false, duration, sampleOffset);
    EXPECT_EQ(8, frameNumber);
    EXPECT_EQ(801ULL, newMdatOffset);
    EXPECT_EQ(8000, duration);
    EXPECT_EQ(8000U, sampleOffset);

    // request the frame two seconds further through the content
    frameNumber = frag.getNextIframeNo(newMdatOffset, 2000, false, duration, sampleOffset);
    EXPECT_EQ(6, frameNumber);
    EXPECT_EQ(601ULL, newMdatOffset);
    EXPECT_EQ(6000, duration);
    EXPECT_EQ(6000U, sampleOffset);

    // request a frame way beyond what this segment contains. It should return -1 to show we need to look further back
    frameNumber = frag.getNextIframeNo(newMdatOffset, 99999999, false, duration, sampleOffset);
    EXPECT_EQ(-1, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset);
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);
}


TEST_F(IsobmffFragmentTest, dontSkipPrematurely) {
    IsoBmffFragment frag;
    
    porting::vector<IDRFrameEntry> idrs;
    // Set up the idrs for a 10 second segment with 10 IDRs; 1 per second
    setupIdrs(idrs, 10, 10000);
    setIDRs(frag, idrs);

    uint64_t newMdatOffset = 0;
    uint32_t sampleOffset = 0;
    // This should obviously return the last frame
    DurationMs duration = 0;
    int frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset); // this shouldnt have changed
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);

    // request the frame number and new Mdat offset for 1 second further through the content (i.e. the second to last one)
    frameNumber = frag.getNextIframeNo(newMdatOffset, 500, true, duration, sampleOffset);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset);
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);
}

TEST_F(IsobmffFragmentTest, doneWithSegment) {
    IsoBmffFragment frag;
    
    porting::vector<IDRFrameEntry> idrs;
    // Set up the idrs for a 10 second segment with 10 IDRs; 1 per second
    setupIdrs(idrs, 10, 10000);
    setIDRs(frag, idrs);

    uint64_t newMdatOffset = 0;
    uint32_t sampleOffset = 0;
    // This should obviously return the last frame
    DurationMs duration = 0;
    int frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset); // this shouldnt have changed
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);

    // request the frame number and new Mdat offset for 1 second further through the content (i.e. the second to last one)
    frameNumber = frag.getNextIframeNo(newMdatOffset, 500, true, duration, sampleOffset);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset);
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);

        // request the frame number and new Mdat offset for 1 second further through the content (i.e. the second to last one)
    frameNumber = frag.getNextIframeNo(newMdatOffset, 10001, true, duration, sampleOffset);
    EXPECT_EQ(10, frameNumber);
    EXPECT_EQ(901ULL, newMdatOffset);
    EXPECT_EQ(10000, duration);
    EXPECT_EQ(0U, sampleOffset);
}

TEST_F(IsobmffFragmentTest, testCompensateFlag) {

    IsoBmffFragment frag;

    porting::vector<IDRFrameEntry> idrs;
    // Set up the idrs for a 10 second segment with 10 IDRs; 1 per second
    setupIdrs(idrs, 10, 10000);
    setIDRs(frag, idrs);

    uint64_t newMdatOffset = 0;
    uint32_t sampleOffset = 0;
    DurationMs duration = 0;

    int frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset, true);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset);
    EXPECT_EQ(0, duration);
    EXPECT_EQ(0U, sampleOffset);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset, true);
    EXPECT_EQ(1, frameNumber);
    EXPECT_EQ(101ULL, newMdatOffset);
    EXPECT_EQ(1000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, true, duration, sampleOffset, true);
    EXPECT_EQ(2, frameNumber);
    EXPECT_EQ(201ULL, newMdatOffset);
    EXPECT_EQ(2000, duration);

    //Now let's rewind
    newMdatOffset = 0;
    sampleOffset = 0;
    duration = 0;

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(9, frameNumber);
    EXPECT_EQ(901ULL, newMdatOffset);
    EXPECT_EQ(9000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(8, frameNumber);
    EXPECT_EQ(801ULL, newMdatOffset);
    EXPECT_EQ(8000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(7, frameNumber);
    EXPECT_EQ(701ULL, newMdatOffset);
    EXPECT_EQ(7000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(6, frameNumber);
    EXPECT_EQ(601ULL, newMdatOffset);
    EXPECT_EQ(6000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(5, frameNumber);
    EXPECT_EQ(501ULL, newMdatOffset);
    EXPECT_EQ(5000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(4, frameNumber);
    EXPECT_EQ(401ULL, newMdatOffset);
    EXPECT_EQ(4000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(3, frameNumber);
    EXPECT_EQ(301ULL, newMdatOffset);
    EXPECT_EQ(3000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(2, frameNumber);
    EXPECT_EQ(201ULL, newMdatOffset);
    EXPECT_EQ(2000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(1, frameNumber);
    EXPECT_EQ(101ULL, newMdatOffset);
    EXPECT_EQ(1000, duration);

    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset);
    EXPECT_EQ(0, duration);
    //Once we reach here that is first index picture, any number of time we try, it will return same value.
    frameNumber = frag.getNextIframeNo(newMdatOffset, 0, false, duration, sampleOffset, true);
    EXPECT_EQ(0, frameNumber);
    EXPECT_EQ(1ULL, newMdatOffset); // this shouldnt have changed
    EXPECT_EQ(0, duration);

}

}


