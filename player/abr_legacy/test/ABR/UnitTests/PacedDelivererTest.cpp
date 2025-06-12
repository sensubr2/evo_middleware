/*
 * Copyright (c) 2014: NDS Limited 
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
 */

#include "PacedDelivererTest.h"
#include "DownloadableSegment.h"

namespace abr {

namespace deliverer {

namespace paced {

bool markSegmentDiscontinuity(UnrealSegment &s) {
    return false;
}

void PacedDelivererTest::SetUp() {
    ABR_SESSION_CONFIG config;
    ::memset(&config, 0, sizeof(config));
    m_deliveryClock.reset(new NotAllocatableWrapper<DeliveryClock>(m_systemCounter));
    bool isDemux = false;
    m_bandwidthPolicy.reset(new NotAllocatableWrapper<BandwidthPolicy>(m_systemCounter, *m_deliveryClock, config, isDemux));
    m_deliverer.reset(new Fixture(*this));

    m_counter.reset(new SegmentCount(0, 5, 0));
    ByteRangeUri uriDetails(make_pair(Uri("unreal"),Uri("")));
    m_segment.reset(new DownloadableSegment(0, m_counter, uriDetails, "", 0,
                                "1000", 1000000, porting::shared_ptr<SegmentParserBase>(), porting::shared_ptr<crypt::DecryptionKey>(), 1));
    m_segment->setSegmentDurationMs(m_duration, DownloadableSegment::EstimatedDuration);
    m_chunk.reset(new Chunk(m_segment, Chunk::SEGMENT_VIDEO_START, Chunk::REQUIRES_PACING));

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    ::memset(&entry, 0, sizeof(entry));
    m_segment->updateDownloadStatus(Chunk::SEGMENT_VIDEO_END, entry);

    m_deliveryQueue.setEstimatedSegmentDuration(m_duration);

    EXPECT_EQ(DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED, m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false));
    //force it to perform a single loop of work to accept the delivery mode change
    work();
}

void PacedDelivererTest::TearDown() {
    //Reverse order of destruction (this is different from default destructor)
    m_chunk.reset();
    m_segment.reset();
    m_counter.reset();
    m_deliverer.reset();
    m_bandwidthPolicy.reset();
    m_deliveryClock.reset();
}

TEST_F(PacedDelivererTest, checkShortPauseZeroBurst) {
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    //When handling the first chunk, the pause duration should not be set so no adjustment on the clock will occur
    injectChunk();
    //start of chunk callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    //first data callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration);
    //remaining data callbacks
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_TRUE(deliverFirstSegment());
    ElapsedSystemTime *lastTimer = getElapsedTimerSincePause();
    ASSERT_NE(reinterpret_cast<ElapsedSystemTime *>(NULL), lastTimer);
    //Call deliver again and ensure that the old timer is not replaced with a new one
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(lastTimer, getElapsedTimerSincePause());
    //There will have been one call to handle start of chunk
    ASSERT_EQ(1U, m_callbacks.m_startOfChunkCalls.size());
    //Increase the system counter and then check that the increment is introduced into the delivery clock
    const iso13818_1::PCR start = (*(*m_deliveryClock)).getDeliveryTime();
    EXPECT_TRUE(start.isValid());
    const DurationMs clockDelta = 400;
    advanceClock(clockDelta);
    //After the burst duration elapsed, the timer should have been reset
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    injectChunk();
    //There shall be exactly one extra call to handleStartOfChunk and the struct pointer shall be NULL
    ASSERT_EQ(2U, m_callbacks.m_startOfChunkCalls.size());
    EXPECT_EQ(NULL, m_callbacks.m_startOfChunkCalls.back());
    const iso13818_1::PCR end = (*(*m_deliveryClock)).getDeliveryTime();
    EXPECT_FALSE(end.isValid());
}

struct PacedDelivererBurstTest : PacedDelivererTest {
    virtual DurationMs getBurstSize() const {
        return m_duration / 2;
    }
};

TEST_F(PacedDelivererBurstTest, underflowSmallerThanBurst) {
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    //When handling the first chunk, the pause duration should not be set so no adjustment on the clock will occur
    injectChunk();
    //start of chunk callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    //first data callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    ElapsedSystemTime *lastTimer = getElapsedTimerSincePause();
    ASSERT_NE(reinterpret_cast<ElapsedSystemTime *>(NULL), lastTimer);
    //Call deliver again and ensure that the old timer is not replaced with a new one
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(lastTimer, getElapsedTimerSincePause());
    //There will have been one call to handle start of chunk
    ASSERT_EQ(1U, m_callbacks.m_startOfChunkCalls.size());
    //Increase the system counter and then check that the increment is introduced into the delivery clock
    const iso13818_1::PCR start = (*(*m_deliveryClock)).getDeliveryTime();
    //A delta that is less than the burst size but not zero
    const DurationMs clockDelta = getBurstSize() / 2;
    ASSERT_NE(0, clockDelta);
    advanceClock(clockDelta);
    // didin't invalidate the timer because clock advanced less than the burst
    EXPECT_EQ(lastTimer, getElapsedTimerSincePause());
    EXPECT_EQ(clockDelta, lastTimer->mark());
    injectChunk();
    //This was handled as a small pause by bursting again so there will have been no call to start of chunk to indicate data is missing
    ASSERT_EQ(1U, m_callbacks.m_startOfChunkCalls.size());
    const iso13818_1::PCR end = (*(*m_deliveryClock)).getDeliveryTime();
    EXPECT_TRUE(start.isValid());
    EXPECT_TRUE(end.isValid());
    EXPECT_EQ(clockDelta, (end-start).toMilliseconds());
    //After the burst duration elapsed, the timer should have been reset
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
}

TEST_F(PacedDelivererBurstTest, underflowLargerThanBurst) {
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    //When handling the first chunk, the pause duration should not be set so no adjustment on the clock will occur
    injectChunk();
    //start of chunk callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    //first data callback
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    advanceClock(m_duration / 4);
    EXPECT_TRUE(deliverFirstSegment());
    ElapsedSystemTime *lastTimer = getElapsedTimerSincePause();
    ASSERT_NE(reinterpret_cast<ElapsedSystemTime *>(NULL), lastTimer);
    EXPECT_TRUE(deliverFirstSegment());
    //There will have been one call to handle start of chunk
    ASSERT_EQ(1U, m_callbacks.m_startOfChunkCalls.size());
    //Call deliver again and ensure that the old timer is not replaced with a new one
    EXPECT_EQ(lastTimer, getElapsedTimerSincePause());
    //Increase the system counter and then check that the increment is introduced into the delivery clock
    const iso13818_1::PCR start = (*(*m_deliveryClock)).getDeliveryTime();
    //A delta that is less than the burst
    const DurationMs clockDelta = getBurstSize() - 1;
    ASSERT_LT(clockDelta, getBurstSize());
    advanceClock(clockDelta);
    // nothing should have happened, since this was less than the burst
    EXPECT_EQ(lastTimer, getElapsedTimerSincePause());
    // now move just past the burst point
    ASSERT_GT(clockDelta + 2, getBurstSize());
    advanceClock(2);
    //After the burst duration elapsed, the timer should have been reset
    EXPECT_EQ(NULL, getElapsedTimerSincePause());
    injectChunk();
    //There shall be exactly one extra call to handleStartOfChunk and the struct pointer shall be NULL
    ASSERT_EQ(2U, m_callbacks.m_startOfChunkCalls.size());
    EXPECT_EQ(NULL, m_callbacks.m_startOfChunkCalls.back());
    const iso13818_1::PCR end = (*(*m_deliveryClock)).getDeliveryTime();
    EXPECT_FALSE(end.isValid());
}

}
} //namespace test
} //namespace abr

