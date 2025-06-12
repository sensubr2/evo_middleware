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
#include "DeliveryPointAcquirerTest.h"

#include "TrickModeConfiguration.h"

#include <fstream>
#include <iostream>
#include <stdlib.h>

namespace abr {

namespace deliverer {

DeliveryPointAcquirerTest::DeliveryPointAcquirerTest() : m_isDeliverable (false) {
}

void DeliveryPointAcquirerTest::checkInitialState(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa) {
    // Check nothing is returning values before we present some segments.
    EXPECT_FALSE(dpa.readyForDelivery());
    EXPECT_FALSE(dpa.getDeliveryClockInitializationPoint().isValid());
    EXPECT_EQ(DISCARDING_SEEK, dpa.m_initializationState);
}

void DeliveryPointAcquirerTest::checkInitializationState(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa, enum InitializationState state) {
    EXPECT_EQ(state, dpa.m_initializationState);
}

iso13818_1::PCR DeliveryPointAcquirerTest::getFirstSeenPcr(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa) {
    return dpa.m_firstSeenPcr;
}

bool DeliveryPointAcquirerTest::isValidTransitionPoint(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa) {
    return dpa.m_flowController.getFlowTransitionPoint().isValid();
}



size_t getSize(const GroupedSegmentList<paced::TsSegment> &segmentList) {
    size_t size = 0;

    for (GroupedSegmentList<paced::TsSegment>::const_iterator i = segmentList.begin(); i != segmentList.end(); ++i) {
        ++size;
    }

    return size;
}
/**  - The first pcr in the stream will be noted, state will be initialized to DISCARDING_SEEK. */
TEST_F(DeliveryPointAcquirerTest, testFirstPcrNoted) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0), 0);

    SCOPED_TRACE("testFirstPcrNoted");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable);

    EXPECT_EQ(iso13818_1::PCR(0x42B8C), getFirstSeenPcr(dpa));// Value extracted from overviewer.

}

/** - The sub-chunk seek section will be discarded, state will move to ACQUIRING_PCR_PTS_GAP. */
TEST_F(DeliveryPointAcquirerTest, testSeekDiscarded) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0x41E583B - 0x42B8C), 0);

    SCOPED_TRACE("testSeekDiscarded");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK


    while (segmentList.front().pcr != iso13818_1::PCR(0x41E583B)) {
        EXPECT_EQ(PROVIDE_NEXT_SEGMENT, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));
        {
            SCOPED_TRACE(testing::Message() << "pcr = " << segmentList.front().pcr.toMilliseconds());
            checkInitializationState(dpa, DISCARDING_SEEK);
        }
        segmentList.pop_front();
    }

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(NEED_MORE_SEGMENTS, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));

    checkInitializationState(dpa, ACQUIRING_PCR_PTS_GAP);
}

TEST_F(DeliveryPointAcquirerTest, testNoSeekToDiscard) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0), 0);
    
    SCOPED_TRACE("testNoSeekToDiscard");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(READY_FOR_DELIVERY, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));

    // We can satisfy the pcr-pts gap and first burst of 0 in the first iframe segment and the 
    // last segment in the first chunk, so we should move to delivering.
    checkInitializationState(dpa, DELIVERING);
}

/** - If a missing chunk arrived whilst discarding seek then we continue to discard anyway. */
TEST_F(DeliveryPointAcquirerTest, testSeekIsDiscarded) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0x41E583B - 0x42B8C), 0);
    
    SCOPED_TRACE("testSeekIsDiscarded");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    EXPECT_EQ(PROVIDE_NEXT_SEGMENT, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));
    checkInitializationState(dpa, DISCARDING_SEEK);
    dpa.handleMissingChunk();
    checkInitializationState(dpa, DISCARDING_SEEK);

    while (segmentList.front().pcr != iso13818_1::PCR(0x41E583B)) {
        EXPECT_EQ(PROVIDE_NEXT_SEGMENT, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));
        {
            SCOPED_TRACE(testing::Message() << "pcr = " << segmentList.front().pcr.toMilliseconds());
            checkInitializationState(dpa, DISCARDING_SEEK);
        }
        segmentList.pop_front();
    }

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(NEED_MORE_SEGMENTS, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));

    checkInitializationState(dpa, ACQUIRING_PCR_PTS_GAP);
}

/** - The PCR-PTS gap will be acquired and the configured burst will be added, state will move to ACQUIRING_BURST.
 *     - The delivery clock initialisation point will be noted. */
TEST_F(DeliveryPointAcquirerTest, testPcrPtsGapAcquired) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0), 10000);
    
    SCOPED_TRACE("testPcrPtsGapAcquired");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(NEED_MORE_SEGMENTS, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 10000, m_isDeliverable)));
    checkInitializationState(dpa, ACQUIRING_BURST);
}

/**    - If a missing chunk arrives before the burst is acquired, then the flow 
 *       controller is reset and we move back to state ACQUIRING_PCR_PTS_GAP. */
TEST_F(DeliveryPointAcquirerTest, testMissingChunkDuringPcrPtsGapAcquisition) {
    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0) /* no seek discard */, 10000 /* big additional first burst ms */);
    
    SCOPED_TRACE("testMissingChunkDuringPcrPtsGapAcquisition");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, 0, segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(NEED_MORE_SEGMENTS, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.front(), 2000, m_isDeliverable)));
    EXPECT_TRUE(isValidTransitionPoint(dpa));
    dpa.handleMissingChunk();
    EXPECT_FALSE(isValidTransitionPoint(dpa));
    segmentList.pop_front();
    checkInitializationState(dpa, ACQUIRING_PCR_PTS_GAP);
}

/** - A segment on or later than the delivery clock initialisation point will be found, state will move to DELIVERING. */
TEST_P(DeliveryPointAcquirerVariedTsTest, testDeliveryClockInitialization) {

    abr::porting::uint64_t * args = GetParam();

    DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> dpa(iso13818_1::PCR(0) /* no seek discard */, 0);
    
    SCOPED_TRACE("testDeliveryClockInitialization");
    checkInitialState(dpa);

    CircularBufferTestCleanup cbCleaner;
    GroupedSegmentList<paced::TsSegment> segmentList;
    loadSegments(cbCleaner, args[0], segmentList, true);

    EXPECT_GT(getSize(segmentList), static_cast<size_t>(3)); // STREAM_RETUNE, START_OF_CHUNK, END_OF_CHUNK

    segmentList.pop_front(); // STREAM_RETUNE
    segmentList.pop_front(); // START_OF_CHUNK

    // Front segment should now contain PCR which transitions to ACQUIRING_PCR_PTS_GAP.
    EXPECT_EQ(READY_FOR_DELIVERY, static_cast<HandleSegmentResult>(dpa.handleSegment(segmentList.front(), segmentList.back(), 2000, m_isDeliverable)));
    checkInitializationState(dpa, DELIVERING);
    EXPECT_EQ(iso13818_1::PCR(args[1]), dpa.getDeliveryClockInitializationPoint());
}

// Array containing .ts file number and corresponding delivery clock point
abr::porting::uint64_t ptrAndClockPoint[2][2] =
    {{0, 0x337F980LL},
     {0x9a3a1, 0xA4DA9692C0LL}};
INSTANTIATE_TEST_CASE_P(VaryingTsFiles, DeliveryPointAcquirerVariedTsTest, ::testing::Values(ptrAndClockPoint[0], ptrAndClockPoint[1]));

#ifdef WIN32
#pragma warning ( disable: 4996 )
#endif

void DeliveryPointAcquirerTest::loadSegments(DeliveryPointAcquirerTest::CircularBufferTestCleanup &cbCleaner, const int segmentId, GroupedSegmentList<paced::TsSegment> &segmentList, const bool isFirst) {
    porting::string segmentStr = formatSegmentNumber<porting::string>(segmentId);

    while (segmentStr.size() < 8) {
        segmentStr = abr::porting::string("0") + segmentStr;
    }
    porting::string pathName = abr::porting::string("TestData/1000/") + segmentStr + ".ts";

    std::ifstream inFile;

    inFile.open(pathName.c_str(), std::ios::binary);

    ASSERT_TRUE(inFile.good());

    if (inFile.good()) {
        inFile.seekg(0, std::ios::end);
        int length = inFile.tellg();
        inFile.seekg(0, std::ios::beg);
        porting::vector<char> data;
        data.resize(length);
        inFile.read(&data[0], length);

        iso13818_1::PCR invalidPcr;
        abr::deliverer::paced::Segmenter segmenter(invalidPcr);

        porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 0, 100));
        ABR_CIRCULAR_BUFFER_ENTRY &buf = cbCleaner;
        buf.buff_aux_length = 0;
        buf.buff_length = length;
        buf.p_buff = reinterpret_cast<char*>(malloc(length));
        buf.p_buff_aux = 0;
        std::copy(&data[0], &data[0] + length, buf.p_buff);

        SystemCounter systemCounter(0);
        porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(segmenter));
        ByteRangeUri uriDetails(make_pair(Uri(pathName),Uri("")));
        porting::shared_ptr<DownloadableSegment> downloadableSegment(
                                                    new DownloadableSegment(
                                                        0,
                                                        segmentCount,
                                                        uriDetails,
                                                        "",
                                                        segmentId,
                                                        "1000",
                                                        1000000,
                                                        segmentParser,
                                                        porting::shared_ptr<crypt::DecryptionKey>()));

        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, buf, 0, 1000000));
        if (isFirst) {
            downloadableSegment->setIsFirst();
        }

        downloadableSegment->setSegmentDurationMs(2000, DownloadableSegment::EstimatedDuration);
        downloadableSegment->parse();

        chunk->split();
        segmenter.ingestSegments(chunk, chunk, segmentList);
    }
}

} // namespace deliverer

} // namespace abr

