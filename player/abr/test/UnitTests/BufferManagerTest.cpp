/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferManager.h"

#include "gtest/gtest.h"

#include "MockCallbacks.h"

namespace abr {

    class BufferManagerTest : public ::testing::Test {
    protected:
        MockAbrCallbacks m_mockCallbacks;
        ABR_SESSION_CONFIG::FlushCapability m_capability;

        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastDisplayPts;
        porting::vector<ABR_CHUNK_TOKEN> m_lastFlushedTokens;
        Primitive<bool> m_lastFlushAllTokens;
    public:
        BufferManagerTest()
            : m_capability(ABR_SESSION_CONFIG::FlushPartialMedia)
        {
            using namespace ::testing;
            ON_CALL(m_mockCallbacks, handleFlushChunkTokens(_, _))
                .WillByDefault(Invoke(this, &BufferManagerTest::handleFlushChunkTokens));
        }
        ~BufferManagerTest() {}

        void handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
            m_lastFlushedTokens.clear();
            if (tokens == NULL || tokenCount == 0) {
                m_lastFlushAllTokens = true;
            }
            else {
                m_lastFlushAllTokens = false;
                for (int count = 0; count < tokenCount; ++count) {
                    m_lastFlushedTokens.push_back(tokens[count].value);
                    tokens[count].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
                }
            }
        }

        void testAdjustRange(bool getLastDisplayedPtsAvailable);

        void testBufferLevelHandleMissingData(bool getLastDisplayedPtsAvailable);

        void testBufferLevel(bool getLastDisplayedPtsAvailable);

        void checkFlushDurationWithOverlappingRanges(bool getLastDisplayedPtsAvailable);

        void checkFlushDurationWithNonOverlappingRanges(bool getLastDisplayedPtsAvailable);

        void testHandleSingleChunk(bool getLastDisplayedPtsAvailable);

        void testHandleMultiplePendingChunks(bool getLastDisplayedPtsAvailable);

        void testHandleDeliveringData(bool getLastDisplayedPtsAvailable);

        void testHandleTokenExpiryNotification(bool getLastDisplayedPtsAvailable);

        void testHandleMissingData(bool getLastDisplayedPtsAvailable);

        void testHandleDeliveringDataNoPtsValues(bool getLastDisplayedPtsAvailable);

        void testPTSUpdate();
        void testPTSUpdateBrokenValues();
        void testPTSUpdateBrokenValues2();
        void testPTSUpdateBrokenValues3();
        void testPTSUpdateBrokenValuesWithMissingData();
        void testPTSUpdateSideloadingNotWorking();

    };

void BufferManagerTest::testAdjustRange(bool getLastDisplayedPtsAvailable) {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    const iso13818_1::PCR startingPts = iso13818_1::PCR().fromMilliseconds(0);
    const DurationMs startingDuration = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts = startingPts + iso13818_1::PCR().fromMilliseconds(startingDuration);

    porting::shared_ptr<BufferRangeBase> range;
    if (getLastDisplayedPtsAvailable) {
        range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
    }
    else {
        range.reset(new BufferRangeDuration(startingDuration, token, streamId, segmentId, label));
    }

    EXPECT_EQ(startingDuration, range->duration());

    if (getLastDisplayedPtsAvailable) {
        EXPECT_EQ(startingPts, range->startOfRange());
        EXPECT_EQ(endingPts, range->endOfRange());
        EXPECT_TRUE(range->contains(startingPts));
        EXPECT_FALSE(range->contains(endingPts));
    }
    else {
        EXPECT_TRUE(range->contains(0));
        EXPECT_TRUE(range->contains(startingDuration));
    }

    EXPECT_EQ(token, range->token());
    EXPECT_EQ(streamId, range->streamId());
    EXPECT_EQ(segmentId, range->segmentId());

    const iso13818_1::PCR nextPts = iso13818_1::PCR().fromMilliseconds(2 * MILLISECONDS_IN_SECOND);
    if (getLastDisplayedPtsAvailable) {
        EXPECT_TRUE(range->contains(nextPts));
    }
    else {
        EXPECT_TRUE(range->contains(2 * MILLISECONDS_IN_SECOND));
    }

    DurationMs leftover = 0;
    if (getLastDisplayedPtsAvailable) {
        EXPECT_FALSE(range->adjust(nextPts, 2 * MILLISECONDS_IN_SECOND, leftover));
    }
    else {
        EXPECT_FALSE(range->adjust(2 * MILLISECONDS_IN_SECOND, leftover));
    }
    EXPECT_EQ(0, leftover);
    if (getLastDisplayedPtsAvailable) {
        EXPECT_FALSE(range->contains(startingPts));
        EXPECT_TRUE(range->contains(nextPts));
    }
    else {
        EXPECT_TRUE(range->contains(0));
        EXPECT_TRUE(range->contains(2 * MILLISECONDS_IN_SECOND));
    }
    EXPECT_EQ(8 * MILLISECONDS_IN_SECOND, range->duration());

    range->addDuration(4 * MILLISECONDS_IN_SECOND);
    EXPECT_EQ((8 + 4) * MILLISECONDS_IN_SECOND, range->duration());
    if (getLastDisplayedPtsAvailable) {
        EXPECT_TRUE(range->contains(endingPts));
    }
    else {
        EXPECT_TRUE(range->contains(startingDuration));
    }

    const iso13818_1::PCR finalPts = iso13818_1::PCR().fromMilliseconds(17 * MILLISECONDS_IN_SECOND);
    if (getLastDisplayedPtsAvailable) {
        EXPECT_FALSE(range->contains(finalPts));
        EXPECT_TRUE(range->adjust(finalPts, 13 * MILLISECONDS_IN_SECOND, leftover));
    }
    else {
        EXPECT_FALSE(range->contains(17 * MILLISECONDS_IN_SECOND));
        EXPECT_TRUE(range->adjust(13 * MILLISECONDS_IN_SECOND, leftover));
    }
    EXPECT_EQ(1 * MILLISECONDS_IN_SECOND, leftover);
}

TEST_F(BufferManagerTest, adjustRangeWithLastDisplayPtsAvailable) {
    testAdjustRange(true);
}

TEST_F(BufferManagerTest, adjustRangeWithoutLastDisplayPtsAvailable) {
    testAdjustRange(false);
}

void BufferManagerTest::checkFlushDurationWithNonOverlappingRanges(bool getLastDisplayedPtsAvailable) {
    const ABR_CHUNK_TOKEN initialToken = 66021;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label1 = "1";
    const porting::string label2 = "2";

    const iso13818_1::PCR startingPts1 = iso13818_1::PCR().fromMilliseconds(59960);
    const DurationMs startingDuration1 = 40;
    const iso13818_1::PCR endingPts1 = startingPts1 + iso13818_1::PCR().fromMilliseconds(startingDuration1);

    const iso13818_1::PCR startingPts2 = iso13818_1::PCR().fromMilliseconds(132000);
    const DurationMs startingDuration2 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts2 = startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts3 = endingPts2;
    const iso13818_1::PCR endingPts3 = startingPts3 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts4 = endingPts3;
    const iso13818_1::PCR endingPts4 = startingPts4 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts5 = endingPts4;
    const iso13818_1::PCR endingPts5 = startingPts5 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts6 = endingPts5;
    const iso13818_1::PCR endingPts6 = startingPts6 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts7 = endingPts6;
    const iso13818_1::PCR endingPts7 = startingPts7 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts8 = endingPts7;
    const iso13818_1::PCR endingPts8 = startingPts8 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts9 = endingPts8;
    const iso13818_1::PCR endingPts9 = startingPts9 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    MockAbrCallbacks m_mockCallbacks;

    porting::shared_ptr<BufferLevelBase> buffer;
    porting::shared_ptr<BufferRangeBase> range1, range2, range3, range4, range5, range6, range7, range8, range9;

    buffer.reset(new BufferLevelPts(ABR_STREAM_VIDEO, m_mockCallbacks));
    range1.reset(new BufferRangePts(startingPts1, startingDuration1, (token+=2), streamId, segmentId++, label1));
    range2.reset(new BufferRangePts(startingPts2, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range3.reset(new BufferRangePts(startingPts3, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range4.reset(new BufferRangePts(startingPts4, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range5.reset(new BufferRangePts(startingPts5, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range6.reset(new BufferRangePts(startingPts6, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range7.reset(new BufferRangePts(startingPts7, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range8.reset(new BufferRangePts(startingPts8, startingDuration2, (token+=2), streamId, segmentId++, label2));
    range9.reset(new BufferRangePts(startingPts9, startingDuration2, (token+=2), streamId, segmentId++, label2));

    EXPECT_EQ(0, buffer->getTimeSinceFlush());

    buffer->insert(range1, false);
    buffer->insert(range2, false);
    buffer->insert(range3, false);
    buffer->insert(range4, false);
    buffer->insert(range5, false);
    buffer->insert(range6, false);
    buffer->insert(range7, false);
    buffer->insert(range8, false);
    buffer->insert(range9, false);

    EXPECT_EQ(0, buffer->getTimeSinceFlush());
    buffer->update(1 * MILLISECONDS_IN_SECOND, iso13818_1::PCR().fromMilliseconds(60000).getBase());
    EXPECT_EQ(40, buffer->getTimeSinceFlush());
    buffer->update(1 * MILLISECONDS_IN_SECOND, iso13818_1::PCR().fromMilliseconds(132099).getBase());
    EXPECT_EQ(139, buffer->getTimeSinceFlush());
}

void BufferManagerTest::checkFlushDurationWithOverlappingRanges(bool getLastDisplayedPtsAvailable) {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label1 = "1";
    const porting::string label2 = "2";

    const iso13818_1::PCR startingPts1 = iso13818_1::PCR().fromMilliseconds(59880);
    const DurationMs startingDuration1 = 120;
    const iso13818_1::PCR endingPts1 = startingPts1 + iso13818_1::PCR().fromMilliseconds(startingDuration1);

    const iso13818_1::PCR startingPts2 = iso13818_1::PCR().fromMilliseconds(40000);
    const DurationMs startingDuration2 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts2 = startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts3 = endingPts2;
    const iso13818_1::PCR endingPts3 = startingPts3 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    const iso13818_1::PCR startingPts4 = endingPts3;
    const iso13818_1::PCR endingPts4 = startingPts4 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    MockAbrCallbacks m_mockCallbacks;

    porting::shared_ptr<BufferLevelBase> buffer;
    porting::shared_ptr<BufferRangeBase> range1, range2, range3, range4, range5;

    buffer.reset(new BufferLevelPts(ABR_STREAM_VIDEO, m_mockCallbacks));
    range1.reset(new BufferRangePts(startingPts1, startingDuration1, token++, streamId, segmentId++, label1));
    range2.reset(new BufferRangePts(startingPts2, startingDuration2, token++, streamId, segmentId++, label2));
    range3.reset(new BufferRangePts(startingPts3, startingDuration2, token++, streamId, segmentId++, label2));
    range4.reset(new BufferRangePts(startingPts4, startingDuration2, token++, streamId, segmentId++, label2));

    EXPECT_EQ(0, buffer->getDuration());

    buffer->insert(range1, false);
    buffer->insert(range2, false);
    buffer->insert(range3, false);
    buffer->insert(range4, false);

    EXPECT_EQ(0, buffer->getTimeSinceFlush());
    buffer->update(1 * MILLISECONDS_IN_SECOND, endingPts1.getBase());

    EXPECT_EQ(120, buffer->getTimeSinceFlush());
}

void BufferManagerTest::testBufferLevel(bool getLastDisplayedPtsAvailable) {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label1 = "1";
    const porting::string label2 = "2";

    const iso13818_1::PCR startingPts1 = iso13818_1::PCR().fromMilliseconds(0);
    const DurationMs startingDuration1 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts1 = startingPts1 + iso13818_1::PCR().fromMilliseconds(startingDuration1);

    const iso13818_1::PCR startingPts2 = iso13818_1::PCR().fromMilliseconds(100 * MILLISECONDS_IN_SECOND);
    const DurationMs startingDuration2 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts2 = startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    MockAbrCallbacks m_mockCallbacks;

    porting::shared_ptr<BufferLevelBase> buffer;
    porting::shared_ptr<BufferRangeBase> range1, range1a, range2;
    if (getLastDisplayedPtsAvailable) {
        buffer.reset(new BufferLevelPts(ABR_STREAM_VIDEO, m_mockCallbacks));
        range1.reset(new BufferRangePts(startingPts1, startingDuration1, token++, streamId, segmentId++, label1));
        range1a.reset(new BufferRangePts(endingPts1, startingDuration1, token++, streamId, segmentId++, label1));
        range2.reset(new BufferRangePts(startingPts2, startingDuration2, token++, streamId, segmentId++, label2));
    }
    else {
        buffer.reset(new BufferLevelDuration(ABR_STREAM_VIDEO, m_mockCallbacks));
        range1.reset(new BufferRangeDuration(startingDuration1, token++, streamId, segmentId++, label1));
        range1a.reset(new BufferRangeDuration(startingDuration1, token++, streamId, segmentId++, label1));
        range2.reset(new BufferRangeDuration(startingDuration2, token++, streamId, segmentId++, label2));
    }

    EXPECT_EQ(0, buffer->getDuration());

    buffer->insert(range1, false);
    EXPECT_EQ(startingDuration1, buffer->getDuration());

    buffer->insert(range1a, false);
    EXPECT_EQ(2 * startingDuration1, buffer->getDuration());

    buffer->insert(range2, false);
    EXPECT_EQ(2 * startingDuration1 + startingDuration2, buffer->getDuration());

    porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> > tokens;
    buffer->getTokens(tokens);
    EXPECT_EQ(3u, tokens.size());
    porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> > expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
        (porting::make_pair(initialToken, streamId))(porting::make_pair(initialToken + 1, streamId))(porting::make_pair(initialToken + 2, streamId));
    EXPECT_EQ(expectedTokens, tokens);
    EXPECT_EQ(0, buffer->getTimeSinceFlush());

    buffer->update(0, startingPts1.getBase());

    EXPECT_EQ(2 * startingDuration1 + startingDuration2, buffer->getDuration());
    EXPECT_EQ(0, buffer->getTimeSinceFlush());

    if (getLastDisplayedPtsAvailable) {
        buffer->update(1 * MILLISECONDS_IN_SECOND, (startingPts1 + iso13818_1::PCR().fromMilliseconds(1 * MILLISECONDS_IN_SECOND)).getBase());
    }
    else {
        buffer->update(1 * MILLISECONDS_IN_SECOND, 1 * MILLISECONDS_IN_SECOND);
    }
    EXPECT_EQ(2 * startingDuration1 + startingDuration2 - 1 * MILLISECONDS_IN_SECOND, buffer->getDuration());
    EXPECT_EQ(1 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());

    if (getLastDisplayedPtsAvailable) {
        buffer->update(5 * MILLISECONDS_IN_SECOND, (startingPts1 + iso13818_1::PCR().fromMilliseconds(5 * MILLISECONDS_IN_SECOND)).getBase());
    }
    else {
        buffer->update(5 * MILLISECONDS_IN_SECOND, 4 * MILLISECONDS_IN_SECOND);
    }
    EXPECT_EQ(2 * startingDuration1 + startingDuration2 - 5 * MILLISECONDS_IN_SECOND, buffer->getDuration());
    EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
    EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

    if (getLastDisplayedPtsAvailable) {
        buffer->update(15 * MILLISECONDS_IN_SECOND, (startingPts1 + iso13818_1::PCR().fromMilliseconds(15 * MILLISECONDS_IN_SECOND)).getBase());
        EXPECT_EQ(2 * startingDuration1 + startingDuration2 - 15 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        EXPECT_EQ(15 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(2u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 1, streamId))(porting::make_pair(initialToken + 2, streamId));
    }
    else {
        buffer->update(15 * MILLISECONDS_IN_SECOND, 15 * MILLISECONDS_IN_SECOND);
        EXPECT_EQ(2 * startingDuration1 + startingDuration2 - 20 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        EXPECT_EQ(20 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(1u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 2, streamId));
    }
    EXPECT_EQ(expectedTokens, tokens);

    buffer->update(20 * MILLISECONDS_IN_SECOND, startingPts2.getBase());
    if (getLastDisplayedPtsAvailable) {
        EXPECT_EQ(startingDuration2, buffer->getDuration());
        EXPECT_EQ(20 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(1u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 2, streamId));
        EXPECT_EQ(expectedTokens, tokens);
    }
    else {
        EXPECT_EQ(0, buffer->getDuration());
        EXPECT_EQ(30 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(0u, tokens.size());
    }

    if (getLastDisplayedPtsAvailable) {
        buffer->update(21 * MILLISECONDS_IN_SECOND, (startingPts2 + iso13818_1::PCR().fromMilliseconds(1 * MILLISECONDS_IN_SECOND)).getBase());

        EXPECT_EQ(startingDuration2 - 1 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        EXPECT_EQ(21 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(1 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

        buffer->update(30 * MILLISECONDS_IN_SECOND, (startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2 - 1)).getBase());

        EXPECT_EQ(1, buffer->getDuration());
        EXPECT_EQ(30 * MILLISECONDS_IN_SECOND - 1, buffer->getTimeSinceFlush());
        EXPECT_EQ(startingDuration2 - 1, buffer->getTimeSinceStartOfChunk());

        buffer->enteringUnderflow(30 * MILLISECONDS_IN_SECOND, (startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2 - 1)).getBase());
        EXPECT_EQ(0, buffer->getDuration());
        EXPECT_EQ(30 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0, buffer->getTimeSinceStartOfChunk());

        buffer->getTokens(tokens);
        EXPECT_EQ(0u, tokens.size());
    }
}

void BufferManagerTest::testBufferLevelHandleMissingData(bool getLastDisplayedPtsAvailable) {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    const iso13818_1::PCR startingPts1 = iso13818_1::PCR().fromMilliseconds(0);
    const DurationMs startingDuration1 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts1 = startingPts1 + iso13818_1::PCR().fromMilliseconds(startingDuration1);

    const iso13818_1::PCR startingPts2 = iso13818_1::PCR().fromMilliseconds(100 * MILLISECONDS_IN_SECOND);
    const DurationMs startingDuration2 = 10 * MILLISECONDS_IN_SECOND;
    const iso13818_1::PCR endingPts2 = startingPts2 + iso13818_1::PCR().fromMilliseconds(startingDuration2);

    MockAbrCallbacks m_mockCallbacks;
    porting::shared_ptr<BufferLevelBase> buffer;
    porting::shared_ptr<BufferRangeBase> range1, range1a, rangeMissing, range2;
    if (getLastDisplayedPtsAvailable) {
        buffer.reset(new BufferLevelPts(ABR_STREAM_VIDEO, m_mockCallbacks));
        range1.reset(new BufferRangePts(startingPts1, startingDuration1, token++, streamId, segmentId++, label));
        range1a.reset(new BufferRangePts(endingPts1, startingDuration1, token++, streamId, segmentId++, label));
        rangeMissing.reset(new BufferRangePts(startingDuration2, streamId));
        ++token;
    }
    else {
        buffer.reset(new BufferLevelDuration(ABR_STREAM_VIDEO, m_mockCallbacks));
        range1.reset(new BufferRangeDuration(startingDuration1, token++, streamId, segmentId++, label));
        range1a.reset(new BufferRangeDuration(startingDuration1, token++, streamId, segmentId++, label));
        rangeMissing.reset(new BufferRangeDuration(startingDuration2, token++, streamId));
    }

    ++segmentId;

    if (getLastDisplayedPtsAvailable) {
        range2.reset(new BufferRangePts(startingPts2, startingDuration2, token++, streamId, segmentId++, label));
    }
    else {
        range2.reset(new BufferRangeDuration(startingDuration2, token++, streamId, segmentId++, label));
    }

    EXPECT_EQ(0, buffer->getDuration());

    buffer->insert(range1, false);
    EXPECT_EQ(startingDuration1, buffer->getDuration());

    buffer->insert(range1a, false);
    EXPECT_EQ(2 * startingDuration1, buffer->getDuration());

    buffer->insert(rangeMissing, false);
    EXPECT_EQ(2 * startingDuration1 + startingDuration2, buffer->getDuration());

    buffer->insert(range2, false);
    EXPECT_EQ(2 * startingDuration1 + 2 * startingDuration2, buffer->getDuration());

    porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> > tokens;
    buffer->getTokens(tokens);
    EXPECT_EQ(3u, tokens.size());
    token = 65366;
    porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> > expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
        (porting::make_pair(initialToken, streamId))(porting::make_pair(initialToken + 1, streamId))(porting::make_pair(initialToken + 3, streamId));
    EXPECT_EQ(expectedTokens, tokens);
    EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
    EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

    if (getLastDisplayedPtsAvailable) {
        buffer->update(5 * MILLISECONDS_IN_SECOND, (startingPts1 + iso13818_1::PCR().fromMilliseconds(5 * MILLISECONDS_IN_SECOND)).getBase());
    }
    else {
        buffer->update(5 * MILLISECONDS_IN_SECOND, 5 * MILLISECONDS_IN_SECOND);
    }
    EXPECT_EQ(2 * startingDuration1 + 2 * startingDuration2 - 5 * MILLISECONDS_IN_SECOND, buffer->getDuration());
    EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
    EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

    if (getLastDisplayedPtsAvailable) {
        buffer->update(15 * MILLISECONDS_IN_SECOND, (startingPts1 + iso13818_1::PCR().fromMilliseconds(15 * MILLISECONDS_IN_SECOND)).getBase());
        EXPECT_EQ(15 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
        EXPECT_EQ(2 * startingDuration1 + 2 * startingDuration2 - 15 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        buffer->getTokens(tokens);
        EXPECT_EQ(2u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 1, streamId))(porting::make_pair(initialToken + 3, streamId));
    }
    else {
        buffer->update(15 * MILLISECONDS_IN_SECOND, 15 * MILLISECONDS_IN_SECOND);
        EXPECT_EQ(20 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0, buffer->getTimeSinceStartOfChunk());
        EXPECT_EQ(2 * startingDuration1 + 2 * startingDuration2 - 20 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        buffer->getTokens(tokens);
        EXPECT_EQ(1u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 3, streamId));
    }
    EXPECT_EQ(expectedTokens, tokens);

    if (getLastDisplayedPtsAvailable) {
        buffer->update(20 * MILLISECONDS_IN_SECOND, startingPts2.getBase());
        EXPECT_EQ(2 * startingDuration2, buffer->getDuration());
        EXPECT_EQ(20 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(1u, tokens.size());
        expectedTokens = porting::list_of<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >
            (porting::make_pair(initialToken + 3, streamId));
        EXPECT_EQ(expectedTokens, tokens);
    }
    else {
        buffer->update(20 * MILLISECONDS_IN_SECOND, 100 * MILLISECONDS_IN_SECOND);
        EXPECT_EQ(0, buffer->getDuration());
        EXPECT_EQ(30 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0, buffer->getTimeSinceStartOfChunk());
        buffer->getTokens(tokens);
        EXPECT_EQ(0u, tokens.size());
    }

    if (getLastDisplayedPtsAvailable) {
        // expect to get underflow signal so that we know to start using updateUnderflow calls
        EXPECT_TRUE(buffer->updateUnderflow(25 * MILLISECONDS_IN_SECOND));
        EXPECT_EQ(2 * startingDuration2 - 5 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        EXPECT_EQ(25 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(5 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

        EXPECT_FALSE(buffer->updateUnderflow(30 * MILLISECONDS_IN_SECOND));
        EXPECT_EQ(startingDuration2, buffer->getDuration());
        EXPECT_EQ(30 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(0 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());

        // should have real data now

        if (getLastDisplayedPtsAvailable) {
            buffer->update(32 * MILLISECONDS_IN_SECOND, (startingPts2 + iso13818_1::PCR().fromMilliseconds(2 * MILLISECONDS_IN_SECOND)).getBase());
        }
        else {
            buffer->update(32 * MILLISECONDS_IN_SECOND, 100 * MILLISECONDS_IN_SECOND + 2 * MILLISECONDS_IN_SECOND);
        }
        EXPECT_EQ(startingDuration2 - 2 * MILLISECONDS_IN_SECOND, buffer->getDuration());
        EXPECT_EQ(32 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceFlush());
        EXPECT_EQ(2 * MILLISECONDS_IN_SECOND, buffer->getTimeSinceStartOfChunk());
    }
}

void BufferManagerTest::testHandleSingleChunk(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(getLastDisplayedPtsAvailable, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    tokens.push_back(bufferManager.getNewToken());
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());
    bufferManager.deliveredSegment(tokens.front(), ABR_STREAM_VIDEO, 0, 1, "1", 90000, 10000, false);
    EXPECT_EQ(10000, bufferManager.getBufferDuration());

    EXPECT_CALL(m_mockCallbacks, handleFlushChunkTokens(_, _));
    unsigned int id = 0;
    // should flush video stream via tokens
    EXPECT_FALSE(bufferManager.flushStream(ABR_STREAM_VIDEO, id));
    EXPECT_EQ(0, bufferManager.getBufferDuration());
    EXPECT_FALSE(m_lastFlushAllTokens);
    EXPECT_FALSE(m_lastFlushedTokens.empty());
    EXPECT_EQ(tokens.front(), m_lastFlushedTokens.front());
    // try flushing again, buffer is empty so no flush should occur
    // If a second flush call is triggered then the mock framework will error out
    EXPECT_FALSE(bufferManager.flushStream(ABR_STREAM_VIDEO, id));
}

void BufferManagerTest::testHandleMultiplePendingChunks(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(getLastDisplayedPtsAvailable, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    const ABR_PTS_90_KHZ PtsOneSecond = 90000;

    const DurationMs segmentsDuration[] = { 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND };
    const ABR_PTS_90_KHZ segmentsPts[] = { 0 * (10 * PtsOneSecond), 1 * (10 * PtsOneSecond), 2 * (10 * PtsOneSecond) };
    const unsigned int segmentsId[] = { 1, 2, 3 };

    for (int i = 0; i < 3; ++i) {
        tokens.push_back(bufferManager.getNewToken());
    }
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());

    for (int i = 0; i < 3; ++i) {
        bufferManager.deliveredSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsId[i], "1", segmentsPts[i], segmentsDuration[i], false);
        DurationMs expected = 0;
        for (int j = 0; j <= i; ++j) {
            expected += segmentsDuration[j];
        }
        EXPECT_EQ(expected, bufferManager.getBufferDuration());
    }

    EXPECT_CALL(m_mockCallbacks, handleFlushChunkTokens(_, _));
    unsigned int id = 0;
    EXPECT_FALSE(bufferManager.flushStream(ABR_STREAM_VIDEO, id));
    EXPECT_EQ(0, bufferManager.getBufferDuration());
    EXPECT_FALSE(m_lastFlushAllTokens);
    EXPECT_FALSE(m_lastFlushedTokens.empty());
    EXPECT_EQ(tokens.front(), m_lastFlushedTokens.front());
}

void BufferManagerTest::testHandleDeliveringData(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(true, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    const ABR_PTS_90_KHZ PtsOneSecond = 90000;

    const DurationMs segmentsDuration[] = { 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND };
    const ABR_PTS_90_KHZ segmentsPts[] = { 0 * (10 * PtsOneSecond), 1 * (10 * PtsOneSecond), 2 * (10 * PtsOneSecond) };
    const unsigned int segmentsId[] = { 1, 2, 3 };

    for (int i = 0; i < 3; ++i) {
        tokens.push_back(bufferManager.getNewToken());
    }
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());

    for (int i = 0; i < 3; ++i) {
        bufferManager.deliveredSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsId[i], "1", segmentsPts[i], segmentsDuration[i], false);
        DurationMs expected = 0;
        for (int j = 0; j <= i; ++j) {
            expected += segmentsDuration[j];
        }
        EXPECT_EQ(expected, bufferManager.getBufferDuration());
    }

    // check buffer duration drops as expected with pts updates
    AbsoluteTimeValue currentTime;
    ABR_PTS_90_KHZ pts;
    DurationMs totalDuration;
    for (int t = 0; t < 20; ++t) {
        currentTime = t * MILLISECONDS_IN_SECOND;
        pts = t * PtsOneSecond;
        totalDuration = (30 - t) * MILLISECONDS_IN_SECOND;
        bufferManager.updateBufferLevelFromPts(currentTime, pts);
        EXPECT_EQ(totalDuration, bufferManager.getBufferDuration());
    }
}

void BufferManagerTest::testHandleTokenExpiryNotification(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(true, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    const ABR_PTS_90_KHZ PtsOneSecond = 90000;

    const DurationMs segmentsDuration[] = { 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND };
    const ABR_PTS_90_KHZ segmentsPts[] = { 0 * (10 * PtsOneSecond), 1 * (10 * PtsOneSecond), 2 * (10 * PtsOneSecond) };
    const unsigned int segmentsId[] = { 1, 2, 3 };

    for (int i = 0; i < 3; ++i) {
        tokens.push_back(bufferManager.getNewToken());
    }
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());

    for (int i = 0; i < 3; ++i) {
        bufferManager.deliveredSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsId[i], "1", segmentsPts[i], segmentsDuration[i], false);
        DurationMs expected = 0;
        for (int j = 0; j <= i; ++j) {
            expected += segmentsDuration[j];
        }
        EXPECT_EQ(expected, bufferManager.getBufferDuration());
    }

    // check buffer duration drops as expected with pts updates
    AbsoluteTimeValue currentTime;
    ABR_PTS_90_KHZ pts;
    DurationMs totalDuration;
    for (int t = 0; t < 5; ++t) {
        currentTime = t * MILLISECONDS_IN_SECOND;
        pts = t * PtsOneSecond;
        totalDuration = (30 - t) * MILLISECONDS_IN_SECOND;
        bufferManager.updateBufferLevelFromPts(currentTime, pts);
        EXPECT_EQ(totalDuration, bufferManager.getBufferDuration());
        DeliveryPosition pos = bufferManager.getCurrentPosition();
        EXPECT_EQ(segmentsId[0], pos.sequenceId);
        EXPECT_EQ(t * MILLISECONDS_IN_SECOND, pos.timeSinceStartOfChunk);
    }
    // notified by host that token is finished with
    ABR_CHUNK_TOKEN_ENTRY discarded[1];
    discarded[0].value = tokens[0];
    discarded[0].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
    bufferManager.discardTokens(discarded, 1);
    // expect cleanup of buffer information
    EXPECT_EQ(20 * MILLISECONDS_IN_SECOND, bufferManager.getBufferDuration());
    DeliveryPosition pos = bufferManager.getCurrentPosition();
    EXPECT_EQ(segmentsId[1], pos.sequenceId);
    EXPECT_EQ(0, pos.timeSinceStartOfChunk);
}

void BufferManagerTest::testHandleMissingData(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(getLastDisplayedPtsAvailable, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    const ABR_PTS_90_KHZ PtsOneSecond = 90000;

    const DurationMs segmentsDuration[] = { 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND };
    const ABR_PTS_90_KHZ segmentsPts[] = { 0 * (10 * PtsOneSecond), ABR_PTS_90_KHZ_UNDEFINED, 2 * (10 * PtsOneSecond) };
    const unsigned int segmentsId[] = { 1, 2, 3 };

    for (int i = 0; i < 3; ++i) {
        tokens.push_back(bufferManager.getNewToken());
    }
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());

    for (int i = 0; i < 3; ++i) {
        if (i == 1) {
            bufferManager.deliveredMissingSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsDuration[i]);
        }
        else {
            bufferManager.deliveredSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsId[i], "1", segmentsPts[i], segmentsDuration[i], false);
        }
        DurationMs expected = 0;
        for (int j = 0; j <= i; ++j) {
            expected += segmentsDuration[j];
        }
        EXPECT_EQ(expected, bufferManager.getBufferDuration());
    }

    // check buffer duration drops as expected with pts updates
    AbsoluteTimeValue currentTime;
    ABR_PTS_90_KHZ pts;
    DurationMs totalDuration;
    for (int t = 0; t < 10; ++t) {
        currentTime = t * MILLISECONDS_IN_SECOND;
        pts = t * PtsOneSecond;
        totalDuration = (30 - t) * MILLISECONDS_IN_SECOND;
        bufferManager.updateBufferLevelFromPts(currentTime, pts);
        EXPECT_EQ(totalDuration, bufferManager.getBufferDuration());
        EXPECT_EQ(0, bufferManager.remainingMissingData());
    }
    // next block is missing
    currentTime = 10 * MILLISECONDS_IN_SECOND;
    pts = 10 * PtsOneSecond - 1; // pts remains just before the end of the current block
    bufferManager.updateBufferLevelFromPts(currentTime, pts);
    EXPECT_EQ(0, bufferManager.remainingMissingData());
    // the pts will stick, we expect to get an underflow notification
    EXPECT_TRUE(bufferManager.underflowed(currentTime, pts));
    EXPECT_EQ(10 * MILLISECONDS_IN_SECOND, bufferManager.remainingMissingData());

    for (int t = 10; t < 20; ++t) {
        currentTime = t * MILLISECONDS_IN_SECOND;
        totalDuration = (30 - t) * MILLISECONDS_IN_SECOND;
        DurationMs remainingMissingData = (20 - t) * MILLISECONDS_IN_SECOND;
        EXPECT_TRUE(bufferManager.updateMissingData(currentTime));
        EXPECT_EQ(totalDuration, bufferManager.getBufferDuration());
        EXPECT_EQ(remainingMissingData, bufferManager.remainingMissingData());
    }
    currentTime = 20 * MILLISECONDS_IN_SECOND;
    EXPECT_FALSE(bufferManager.updateMissingData(currentTime));
    // all the missing data has gone
    // expect PTS from now on
    for (int t = 20; t < 30; ++t) {
        currentTime = t * MILLISECONDS_IN_SECOND;
        pts = t * PtsOneSecond;
        totalDuration = (30 - t) * MILLISECONDS_IN_SECOND;
        bufferManager.updateBufferLevelFromPts(currentTime, pts);
        EXPECT_EQ(totalDuration, bufferManager.getBufferDuration());
        EXPECT_EQ(0, bufferManager.remainingMissingData());
    }
}

void BufferManagerTest::testHandleDeliveringDataNoPtsValues(bool getLastDisplayedPtsAvailable) {
    using namespace ::testing;

    BufferManager bufferManager(getLastDisplayedPtsAvailable, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);

    porting::vector<ABR_CHUNK_TOKEN> tokens;

    const DurationMs segmentsDuration[] = { 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND, 10 * MILLISECONDS_IN_SECOND };
    const ABR_PTS_90_KHZ segmentsPts[] = { ABR_PTS_90_KHZ_UNDEFINED, ABR_PTS_90_KHZ_UNDEFINED, ABR_PTS_90_KHZ_UNDEFINED };
    const unsigned int segmentsId[] = { 1, 2, 3 };

    for (int i = 0; i < 3; ++i) {
        tokens.push_back(bufferManager.getNewToken());
    }
    // segment is just pending
    EXPECT_EQ(0, bufferManager.getBufferDuration());

    for (int i = 0; i < 3; ++i) {
        bufferManager.deliveredSegment(tokens[i], ABR_STREAM_VIDEO, 0, segmentsId[i], "1", segmentsPts[i], segmentsDuration[i], false);
        EXPECT_EQ(0, bufferManager.getBufferDuration());
    }

}

void BufferManagerTest::testPTSUpdate() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    iso13818_1::PCR startingPts = iso13818_1::PCR().fromMilliseconds(0);
    const DurationMs startingDuration = 10 * MILLISECONDS_IN_SECOND;

    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    for (int i = 0; i < 3; ++i) {
       range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
       bufferLevel.insert(range, false);
       startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
       ++segmentId;
       ++token;
    }
    EXPECT_EQ(startingDuration * 3, bufferLevel.getDuration());

    iso13818_1::PCR adjustedPts = startingPts;
    adjustedPts += iso13818_1::PCR().fromMilliseconds(101 * startingDuration);
    bufferLevel.update(0, adjustedPts.getBase());

    /** range is the 3rd entry in the buffer, check it's PTS has been moved on to the correct value
     *  It was originally the 20-30s entry
     *  updating with a displayed PTS of 4040s means 4040s should become the start of the entire buffer
     *  meaning the 3rd entry will now be 4060 - 4070s
     */
    // because we subtract an extra 10ms each time we adjust the buffer ranges for out of range values,
    // we only have 29.99 seconds of content instead of 30 seconds
    EXPECT_EQ(1059990, range->startOfRange().toMilliseconds());
    EXPECT_EQ(startingDuration * 3 - 10, bufferLevel.getDuration());

    for (int i = 0; i < 4; ++i) {
        adjustedPts += iso13818_1::PCR().fromMilliseconds((startingDuration / 2) - 1);
        bufferLevel.update(100 * i, adjustedPts.getBase());
        DurationMs remainingDuration = bufferLevel.getDuration();
        EXPECT_EQ(startingDuration * 3 - 10 - (i + 1) * ((startingDuration / 2) - 1), remainingDuration);
    }

    // underflow will trigger removal of current ranges
    adjustedPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
    bufferLevel.enteringUnderflow(500, adjustedPts.getBase());
    EXPECT_EQ(0, bufferLevel.getDuration());

    // newly inserted ranges should be adjusted in same way as before underflow
    range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
    ++segmentId;
    ++token;

    EXPECT_EQ(1069990, range->startOfRange().toMilliseconds());

    range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
    ++segmentId;
    ++token;

    EXPECT_EQ(1079990, range->startOfRange().toMilliseconds());
}


void BufferManagerTest::testPTSUpdateBrokenValues() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    iso13818_1::PCR startingPts = iso13818_1::PCR().fromMilliseconds(0);
    iso13818_1::PCR startingPtsReal = iso13818_1::PCR().fromMilliseconds(600000);
    const DurationMs startingDuration = 10 * MILLISECONDS_IN_SECOND;

    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    for (int i = 0; i < 1; ++i) {
        range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
        bufferLevel.insert(range, false);
        if (i == 0) {
            startingPts = startingPtsReal;
        }
        startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
        ++segmentId;
        ++token;
    }
    EXPECT_EQ(startingDuration * 1, bufferLevel.getDuration());

    /*
    Buffer has one 10 second segment, with PTS starting at 0
    Will report display PTS as 10 minutes away, leading to offset being added to adjust values
    Then add new segments with PTS around 10 minutes
    Will continue to report display PTS around 10 minutes, want adjustment to be reversed when second segment starts
    */

    iso13818_1::PCR adjustedPts = startingPtsReal;
    adjustedPts += iso13818_1::PCR().fromMilliseconds(40);
    bufferLevel.update(0, adjustedPts.getBase());
    EXPECT_EQ(adjustedPts.toMilliseconds(), range->startOfRange().toMilliseconds());

    for (int i = 1; i < 3; ++i) {
        range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
        bufferLevel.insert(range, false);
        startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
        ++segmentId;
        ++token;
    }

    // because we subtract an extra 10ms each time we adjust the buffer ranges for out of range values,
    // we only have 29.99 seconds of content instead of 30 seconds
    EXPECT_EQ(startingDuration * 3 - 10, bufferLevel.getDuration());

    for (int i = 0; i < 20; ++i) {
        SCOPED_TRACE(testing::Message() << "i = " << i);
        adjustedPts += iso13818_1::PCR().fromMilliseconds((startingDuration / 20) - 1);
        bufferLevel.update(100 * i, adjustedPts.getBase());
        DurationMs remainingDuration = bufferLevel.getDuration();
        EXPECT_EQ(startingDuration * 3 - 10 - (i + 1) * ((startingDuration / 20) - 1), remainingDuration);
    }
    // due to initial 40ms offset of original adjustment, when we switch back to the original PTS values the duration drops by 40ms
    for (int i = 20; i < 40; ++i) {
        SCOPED_TRACE(testing::Message() << "i = " << i);
        adjustedPts += iso13818_1::PCR().fromMilliseconds((startingDuration / 20) - 1);
        bufferLevel.update(100 * i, adjustedPts.getBase());
        DurationMs remainingDuration = bufferLevel.getDuration();
        EXPECT_EQ(startingDuration * 3 - 40 - (i + 1) * ((startingDuration / 20) - 1), remainingDuration);
    }
}

void BufferManagerTest::testPTSUpdateBrokenValues2() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    iso13818_1::PCR startingPts = iso13818_1::PCR().fromMilliseconds(0);
    iso13818_1::PCR startingPtsReal = iso13818_1::PCR().fromMilliseconds(600000);
    const DurationMs startingDuration = 10 * MILLISECONDS_IN_SECOND;

    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    porting::shared_ptr<BufferRangeBase> firstEntry;
    for (int i = 0; i < 2; ++i) {
        range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
        bufferLevel.insert(range, false);
        if (i == 0) {
            firstEntry = range;
            startingPts = startingPtsReal;
        }
        startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
        ++segmentId;
        ++token;
    }
    EXPECT_EQ(startingDuration * 2, bufferLevel.getDuration());

    /*
    Buffer has one 10 second segment, with PTS starting at 0
    Then add new segments with PTS around 10 minutes

    unlike testPTSUpdateBrokenValues, the second range is added before the display PTS adjustment happens
    because of this, the adjustment is skipped (mid-segment discontinuity instead of not in range adjustment)
    this means the buffer level does not drop until the second range is displayed
    */

    iso13818_1::PCR adjustedPts = startingPtsReal;
    adjustedPts += iso13818_1::PCR().fromMilliseconds(40);
    bufferLevel.update(0, adjustedPts.getBase());
    EXPECT_EQ(0, firstEntry->startOfRange().toMilliseconds());

    for (int i = 2; i < 3; ++i) {
        range.reset(new BufferRangePts(startingPts, startingDuration, token, streamId, segmentId, label));
        bufferLevel.insert(range, false);
        startingPts += iso13818_1::PCR().fromMilliseconds(startingDuration);
        ++segmentId;
        ++token;
    }

    EXPECT_EQ(startingDuration * 3, bufferLevel.getDuration());

    for (int i = 0; i < 19; ++i) {
        SCOPED_TRACE(testing::Message() << "i = " << i);
        adjustedPts += iso13818_1::PCR().fromMilliseconds((startingDuration / 20) - 1);
        bufferLevel.update(100 * i, adjustedPts.getBase());
        DurationMs remainingDuration = bufferLevel.getDuration();
        EXPECT_EQ(startingDuration * 3, remainingDuration);
    }
    // because we never adjust the first range PTS, the duration does not drop until we start delivering the second segment
    for (int i = 19; i < 40; ++i) {
        SCOPED_TRACE(testing::Message() << "i = " << i);
        adjustedPts += iso13818_1::PCR().fromMilliseconds((startingDuration / 20) - 1);
        bufferLevel.update(100 * i, adjustedPts.getBase());
        DurationMs remainingDuration = bufferLevel.getDuration();
        EXPECT_EQ(startingDuration * 3 - 40 - (i + 1) * ((startingDuration / 20) - 1), remainingDuration);
    }
}


void BufferManagerTest::testPTSUpdateBrokenValues3() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000001557D7E2600ull), 80, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    // PTS jumps here, adjustments need to be made
    // Updated (IPDTH-24301): This range is 10ms longer to keep the later expectations intact - viz, the tiny remainder
    // check, crazy PTS check. Also the adjustment is now separated from 'dealing with' the previous range.
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000052D9A3EB80ull), 10010, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    // gap added here to test handling of small remainders in the first buffer
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000053E9BBCB00ull), 10000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000053F9D3AA80ull), 10000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    // value is exactly at end of first range - taken as signal to remove entire range
    EXPECT_EQ(30090, bufferLevel.getDuration());
    EXPECT_FALSE(bufferLevel.update(0, iso13818_1::PCR(0x000001557D9F1B80ull).getBase()));
    EXPECT_EQ(30010, bufferLevel.getDuration());

    // Update for IPDTH-24301: Cheating here, sending the same PTS in again. This is to carry out
    // the adjustment since the end-of-first-range-match and its removal is not followed immediately by
    // an adjustment anymore.
    EXPECT_FALSE(bufferLevel.update(100, iso13818_1::PCR(0x000001557D9F1B80ull).getBase()));

    EXPECT_FALSE(bufferLevel.update(200, iso13818_1::PCR(0x000001557DD08BC0ull).getBase()));
    EXPECT_FALSE(bufferLevel.update(300, iso13818_1::PCR(0x000001557DF18140ull).getBase()));
    EXPECT_EQ(30000, bufferLevel.getDuration());
    // leave less than 10ms in the first buffer range
    EXPECT_FALSE(bufferLevel.update(9900, iso13818_1::PCR(0x000001558DB345C8ull).getBase()));
    EXPECT_EQ(20209, bufferLevel.getDuration());
    // crazy PTS is not in any range, expect to drop first buffer range
    EXPECT_FALSE(bufferLevel.update(10000, iso13818_1::PCR(0x0000005309BBCB00ull).getBase()));
    EXPECT_EQ(20199, bufferLevel.getDuration());
}


void BufferManagerTest::testPTSUpdateBrokenValuesWithMissingData() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";

    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000001557D7E2600ull), 80, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;

    range.reset(new BufferRangePts(10000, streamId));
    bufferLevel.insert(range, true);

    // PTS jumps here, adjustments need to be made
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000052D9A3EB80ull), 10000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    // gap added here to test handling of small remainders in the first buffer
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000053E9BBCB00ull), 10000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000053F9D3AA80ull), 10000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;

    EXPECT_EQ(40080, bufferLevel.getDuration());
    // value is exactly at end of first range - taken as signal to remove entire range
    EXPECT_TRUE(bufferLevel.update(100, iso13818_1::PCR(0x000001557D9F1B80ull).getBase()));
    EXPECT_EQ(40000, bufferLevel.getDuration());
    // have a missing chunk
    EXPECT_TRUE(bufferLevel.enteringUnderflow(100, iso13818_1::PCR(0x000001557D9F1B80ull).getBase()));
    EXPECT_EQ(40000, bufferLevel.getDuration());
    EXPECT_TRUE(bufferLevel.updateUnderflow(1100));
    EXPECT_EQ(39000, bufferLevel.getDuration());
    EXPECT_TRUE(bufferLevel.updateUnderflow(9100));
    EXPECT_EQ(31000, bufferLevel.getDuration());
    EXPECT_FALSE(bufferLevel.updateUnderflow(10100));
    // mising data finished, can get back to normal
    EXPECT_EQ(30000, bufferLevel.getDuration());
    EXPECT_FALSE(bufferLevel.update(10200, iso13818_1::PCR(0x000001557DD08BC0ull).getBase()));
    EXPECT_FALSE(bufferLevel.update(10300, iso13818_1::PCR(0x000001557E1ED2D0ull).getBase()));
    EXPECT_EQ(29800, bufferLevel.getDuration());
    // leave less than 10ms in the first buffer range
    EXPECT_FALSE(bufferLevel.update(19900, iso13818_1::PCR(0x000001558DE09758ull).getBase()));
    EXPECT_EQ(20009, bufferLevel.getDuration());
    // crazy PTS is not in any range, expect to drop first buffer range
    EXPECT_FALSE(bufferLevel.update(20000, iso13818_1::PCR(0x0000005309BBCB00ull).getBase()));
    EXPECT_EQ(20000, bufferLevel.getDuration());
}


void BufferManagerTest::testPTSUpdateSideloadingNotWorking() {
    const ABR_CHUNK_TOKEN initialToken = 65366;
    ABR_CHUNK_TOKEN token = initialToken;
    ABR_CHUNK_TOKEN activeToken = initialToken;
    const abr_uint16_t streamId = 256;
    unsigned long segmentId = 1;
    const porting::string label = "1";
    AbsoluteTimeValue now = 0;

    LOG_MILESTONE("TEST START");
    BufferLevelPts bufferLevel(ABR_STREAM_VIDEO, m_mockCallbacks);
    porting::shared_ptr<BufferRangeBase> range;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x0000000000000000ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000000019BFCC0ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000000000337F980ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x0000000004D3F640ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000000066FF300ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x00000000080BEFC0ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;

    LOG_MILESTONE("TEST Init");
    EXPECT_EQ(6000, bufferLevel.getDuration());

    EXPECT_EQ(0ull, bufferLevel.m_ptsOffset.getValue());

    now += 100;
    EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D989BC48Cull).getBase()));
    EXPECT_EQ(5990, bufferLevel.getDuration());

    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());

    range.reset(new BufferRangePts(iso13818_1::PCR(0x0000000009A7EC80ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000000000CDFE600ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000000000E7BE2C0ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;

    for (int i = 0; i < 15; ++i) {
        now += 100;
        EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D989BC48Cull).getBase()));
        EXPECT_EQ(8990, bufferLevel.getDuration());
    }
    for (int i = 0; i < 2; ++i) {
        now += 100;
        EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D98AC3F4Cull).getBase()));
        EXPECT_EQ(8950, bufferLevel.getDuration());
    }
    LOG_MILESTONE("Before first token removed");
    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    LOG_MILESTONE("After first token removed");
    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());
    bufferLevel.logBufferRange();
    LOG_MILESTONE("Moving on");
    EXPECT_EQ(8000, bufferLevel.getDuration());
    // these updates will be ignored, as they refer to PTS values in the token range we just removed
    for (int i = 0; i < 3; ++i) {
        now += 100;
        EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D98AC3F4Cull).getBase()));
        EXPECT_EQ(8000, bufferLevel.getDuration());
    }
    for (int i = 0; i < 4; ++i) {
        now += 100;
        EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D98BCBA0Cull).getBase()));
        EXPECT_EQ(8000, bufferLevel.getDuration());
    }
    LOG_MILESTONE("Adding new range");
    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());
    range.reset(new BufferRangePts(iso13818_1::PCR(0x000000001017DF80ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    LOG_MILESTONE("After Adding new range");
    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());
    bufferLevel.logBufferRange();

    LOG_MILESTONE("Before token");
    bufferLevel.logBufferRange();

    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(8000, bufferLevel.getDuration());

    now += 100;
    EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D9BAF9F5Cull).getBase()));
    EXPECT_EQ(8000, bufferLevel.getDuration());

    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;

    now += 100;
    EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D9BBF9F5Cull).getBase()));
    EXPECT_EQ(7000, bufferLevel.getDuration());

    LOG_MILESTONE("After removing token");
    EXPECT_EQ(0x0000022D9897A5DCull, bufferLevel.m_ptsOffset.getValue());
    bufferLevel.logBufferRange();

    LOG_MILESTONE("Removing two tokens while inserting");
    EXPECT_EQ(7000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken + 1);
    ++activeToken;
    range.reset(new BufferRangePts(iso13818_1::PCR(0x0000000011B3DC40ull), 1000, token, streamId, segmentId, label));
    bufferLevel.insert(range, false);
    ++segmentId;
    ++token;
    bufferLevel.removeToken(activeToken - 1);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(6000, bufferLevel.getDuration());

    LOG_MILESTONE("After removing two tokens while inserting");
    bufferLevel.logBufferRange();

    EXPECT_FALSE(bufferLevel.update(now, iso13818_1::PCR(0x0000022D98BCBA0Cull).getBase()));

    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(5000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(4000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(3000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(2000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(1000, bufferLevel.getDuration());
    bufferLevel.removeToken(activeToken);
    bufferLevel.cleanupAfterRemovingTokens();
    ++activeToken;
    EXPECT_EQ(0, bufferLevel.getDuration());
}

TEST_F(BufferManagerTest, getBufferLevelWithLastDisplayPtsCallback) {
    testBufferLevel(true);
}

TEST_F(BufferManagerTest, checkFlushDurationWithOverlappingRanges) {
    checkFlushDurationWithOverlappingRanges(true);
}

TEST_F(BufferManagerTest, checkFlushDurationWithNonOverlappingRanges) {
    checkFlushDurationWithNonOverlappingRanges(true);
}

TEST_F(BufferManagerTest, getBufferLevelWithoutLastDisplayPtsCallback) {
    testBufferLevel(false);
}

TEST_F(BufferManagerTest, handleBufferLevelMissingDataWithLastDisplayPtsCallback) {
    testBufferLevelHandleMissingData(true);
}

TEST_F(BufferManagerTest, handleBufferLevelMissingDataWithoutLastDisplayPtsCallback) {
    testBufferLevelHandleMissingData(false);
}

/*TEST_F(BufferManagerTest, noCallbacks) {

    m_capability = ABR_SESSION_CONFIG::FlushAllMedia;

    // BufferManager asserts without getLastDisplayPts callback!
    BufferManager bufferManager(false, false, m_capability, m_mockCallbacks);
    EXPECT_FALSE(bufferManager.canFlushEverything());
    EXPECT_FALSE(bufferManager.canFlushStream());
    EXPECT_FALSE(bufferManager.canUseRealTokens());
}*/

TEST_F(BufferManagerTest, noFlushCallbackWithLastDisplayPtsCallback) {

    m_capability = ABR_SESSION_CONFIG::FlushAllMedia;

    // BufferManager asserts without getLastDisplayPts callback!
    BufferManager bufferManager(true, false, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_FALSE(bufferManager.canFlushEverything());
    EXPECT_FALSE(bufferManager.canFlushStream());
    EXPECT_FALSE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, noFlushCallbackWithoutLastDisplayPtsCallback) {

    m_capability = ABR_SESSION_CONFIG::FlushAllMedia;

    // BufferManager asserts without getLastDisplayPts callback!
    BufferManager bufferManager(false, false, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_FALSE(bufferManager.canFlushEverything());
    EXPECT_FALSE(bufferManager.canFlushStream());
    EXPECT_FALSE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, perStreamCapabilityWithLastDisplayPtsCallback) {

    m_capability = ABR_SESSION_CONFIG::FlushPerMedia;

    BufferManager bufferManager(true, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_TRUE(bufferManager.canFlushEverything());
    EXPECT_TRUE(bufferManager.canFlushStream());
    EXPECT_FALSE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, perStreamCapabilityWithoutLastDisplayPtsCallback) {

    m_capability = ABR_SESSION_CONFIG::FlushPerMedia;

    BufferManager bufferManager(false, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_TRUE(bufferManager.canFlushEverything());
    EXPECT_TRUE(bufferManager.canFlushStream());
    EXPECT_FALSE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, fullCapabilityWithLastDisplayPtsCallback) {

    BufferManager bufferManager(true, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_TRUE(bufferManager.canFlushEverything());
    EXPECT_TRUE(bufferManager.canFlushStream());
    EXPECT_TRUE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, fullCapabilityWithoutLastDisplayPtsCallback) {

    BufferManager bufferManager(false, true, m_capability, m_mockCallbacks, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_TRUE(bufferManager.canFlushEverything());
    EXPECT_TRUE(bufferManager.canFlushStream());
    EXPECT_TRUE(bufferManager.canUseRealTokens());
}

TEST_F(BufferManagerTest, handleSingleChunkWithLastDisplayPtsCallback) {
    testHandleSingleChunk(true);
}

TEST_F(BufferManagerTest, handleSingleChunkWithoutLastDisplayPtsCallback) {
    testHandleSingleChunk(false);
}

TEST_F(BufferManagerTest, handleMultiplePendingChunksWithLastDisplayPtsCallback) {
    testHandleMultiplePendingChunks(true);
}

TEST_F(BufferManagerTest, handleMultiplePendingChunksWithoutLastDisplayPtsCallback) {
    testHandleMultiplePendingChunks(false);
}

TEST_F(BufferManagerTest, handleDeliveringDataWithLastDisplayPtsCallback) {
    testHandleDeliveringData(true);
}

TEST_F(BufferManagerTest, handleDeliveringDataWithoutLastDisplayPtsCallback) {
    testHandleDeliveringData(false);
}

TEST_F(BufferManagerTest, testHandleTokenExpiryNotificationWithLastDisplayPtsCallback) {
    testHandleTokenExpiryNotification(true);
}

TEST_F(BufferManagerTest, testHandleTokenExpiryNotificationWithoutLastDisplayPtsCallback) {
    testHandleTokenExpiryNotification(false);
}

TEST_F(BufferManagerTest, handleMissingDataWithLastDisplayPtsCallback) {
    testHandleMissingData(true);
}

TEST_F(BufferManagerTest, handleDeliveringDataNoPtsValuesWithLastDisplayPtsCallback) {
    testHandleDeliveringDataNoPtsValues(true);
}

TEST_F(BufferManagerTest, handleDeliveringDataNoPtsValuesWithoutLastDisplayPtsCallback) {
    testHandleDeliveringDataNoPtsValues(false);
}

TEST_F(BufferManagerTest, handlePtsOutOfRangeOnPTSBuffer) {
    testPTSUpdate();
}

TEST_F(BufferManagerTest, handlePtsOutOfRangeOnPTSBufferWithBadPts) {
    testPTSUpdateBrokenValues();
}
TEST_F(BufferManagerTest, handlePtsOutOfRangeOnPTSBufferWithBadPts2) {
    testPTSUpdateBrokenValues2();
}
TEST_F(BufferManagerTest, handlePtsOutOfRangeOnPTSBufferWithBadPts3) {
    testPTSUpdateBrokenValues3();
}
TEST_F(BufferManagerTest, handlePTSUpdateBrokenValuesWithMissingData) {
    testPTSUpdateBrokenValuesWithMissingData();
}

TEST_F(BufferManagerTest, handlePTSUpdateSideloadingNotWorking) {
    testPTSUpdateSideloadingNotWorking();
}

} //namespace abr
