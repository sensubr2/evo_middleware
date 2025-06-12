#include "SegmentRangeTest.h"

#include "SegmentRange.h"
#include "UsefulAssert.h"

namespace abr {

TEST_F(SegmentRangeTest, testVod) {
	SegmentRange cr(4, 1000, false, false, 100, 110, 1000, 11);
	EXPECT_TRUE(100UL == cr.getCurrentStartSegment(1000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(1000).m_offsetMs);
    EXPECT_TRUE(110UL == cr.getCurrentEndSegment(1000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(1000).m_offsetMs);
    EXPECT_TRUE(100UL == cr.getCurrentStartSegment(10000).m_segmentId);
	EXPECT_TRUE(0 == cr.getCurrentStartSegment(1000).m_offsetMs);
    EXPECT_TRUE(110UL == cr.getCurrentEndSegment(10000).m_segmentId);
	EXPECT_TRUE(0 == cr.getCurrentEndSegment(1000).m_offsetMs);
}

TEST_F(SegmentRangeTest, testLive) {
	SegmentRange cr(4, 1000, true, false, 100, 110, 1000, 11);
    EXPECT_TRUE(100UL == cr.getCurrentStartSegment(1000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(1000).m_offsetMs);
	EXPECT_TRUE(110UL == cr.getCurrentEndSegment(1000).m_segmentId);
	EXPECT_TRUE(0 == cr.getCurrentEndSegment(1000).m_offsetMs);
	EXPECT_TRUE(100UL == cr.getCurrentStartSegment(1999).m_segmentId);
    EXPECT_TRUE(999 == cr.getCurrentStartSegment(1999).m_offsetMs);
    EXPECT_TRUE(110UL == cr.getCurrentEndSegment(1999).m_segmentId);
    EXPECT_TRUE(999 == cr.getCurrentEndSegment(1999).m_offsetMs);
    EXPECT_TRUE(101UL == cr.getCurrentStartSegment(2000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(2000).m_offsetMs);
    EXPECT_TRUE(111UL == cr.getCurrentEndSegment(2000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(2000).m_offsetMs);
    EXPECT_TRUE(109UL == cr.getCurrentStartSegment(10000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(10000).m_offsetMs);
    EXPECT_TRUE(119UL == cr.getCurrentEndSegment(10000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(10000).m_offsetMs);
}

//This relates to a live asset that has started streaming but is in a state where there is not yet a whole review-buffers worth of available chunks.
TEST_F(SegmentRangeTest, testLiveForLessSegmentsThanReviewBuffer) {
	SegmentRange cr(4, 1000, true, false, 5, 8, 1000, 11);
	EXPECT_TRUE(5UL == cr.getCurrentStartSegment(1000).m_segmentId);
	EXPECT_TRUE(0 == cr.getCurrentStartSegment(1000).m_offsetMs);
	EXPECT_TRUE(5UL == cr.getCurrentStartSegment(1999).m_segmentId);
	EXPECT_TRUE(999 == cr.getCurrentStartSegment(1999).m_offsetMs);
	EXPECT_TRUE(6UL == cr.getCurrentStartSegment(2000).m_segmentId);
	EXPECT_TRUE(0 == cr.getCurrentStartSegment(2000).m_offsetMs);
	EXPECT_TRUE(8UL == cr.getCurrentStartSegment(4500).m_segmentId);
	EXPECT_TRUE(500 == cr.getCurrentStartSegment(4500).m_offsetMs);
}

TEST_F(SegmentRangeTest, testLiveEarly) {
	SegmentRange cr(4, 1000, true, false, 100, 110, 1000, 11);
	EXPECT_TRUE(100UL == cr.getCurrentStartSegment(1499).m_segmentId);
//    EXPECT_TRUE(499 == cr.getCurrentStartSegment(1499).m_offsetMs);
    EXPECT_TRUE(110UL == cr.getCurrentEndSegment(1499).m_segmentId);
//    EXPECT_TRUE(499 == cr.getCurrentEndSegment(1499).m_offsetMs);

    // 500ms passed, 2 chunks have advanced
	cr.handleSegmentArrived(1500, 112, false);
    EXPECT_TRUE(102UL == cr.getCurrentStartSegment(1501).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentStartSegment(1501).m_offsetMs);
    EXPECT_TRUE(112UL == cr.getCurrentEndSegment(1501).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentEndSegment(1501).m_offsetMs);

    // Additional 4650ms have passed, 10 chunks have advanced.
	cr.handleSegmentArrived(6150, 120, false);
    EXPECT_TRUE(110UL == cr.getCurrentStartSegment(6151).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentStartSegment(6151).m_offsetMs);
    EXPECT_TRUE(120UL == cr.getCurrentEndSegment(6151).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentEndSegment(6151).m_offsetMs);

    // Additional 6350ms have passed, 72 chunks have advanced.
	cr.handleSegmentArrived(12500, 172, false);
    EXPECT_TRUE(162UL == cr.getCurrentStartSegment(12501).m_segmentId);
//    EXPECT_TRUE(501 == cr.getCurrentStartSegment(12501).m_offsetMs);
    EXPECT_TRUE(172UL == cr.getCurrentEndSegment(12501).m_segmentId);
//    EXPECT_TRUE(501 == cr.getCurrentEndSegment(12501).m_offsetMs);

}

TEST_F(SegmentRangeTest, testLiveLate) {

	SegmentRange cr(4, 1000, true, false, 100, 110, 1000, 11);

	cr.handleSegmentArrived(3200, 111, true);
	EXPECT_TRUE(101UL == cr.getCurrentStartSegment(3201).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentStartSegment(3201).m_offsetMs);
    EXPECT_TRUE(111UL == cr.getCurrentEndSegment(3201).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentEndSegment(3201).m_offsetMs);

	cr.handleSegmentArrived(14200, 114, true);
    EXPECT_TRUE(104UL == cr.getCurrentStartSegment(14201).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentStartSegment(14201).m_offsetMs);
    EXPECT_TRUE(114UL == cr.getCurrentEndSegment(14201).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentEndSegment(14201).m_offsetMs);

	cr.handleSegmentArrived(20800, 119, true);
    EXPECT_TRUE(109UL == cr.getCurrentStartSegment(20801).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentStartSegment(20801).m_offsetMs);
    EXPECT_TRUE(119UL == cr.getCurrentEndSegment(20801).m_segmentId);
//    EXPECT_TRUE(1 == cr.getCurrentEndSegment(20801).m_offsetMs);
}

TEST_F(SegmentRangeTest, testReviewBufferDepth) {
    // Test with a range less than the review buffer depth
    SegmentRange cr(4, 1000, true, false, 100, 105, 1000, 11);
    EXPECT_TRUE(100UL == cr.getCurrentStartSegment(1000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(1000).m_offsetMs);
    EXPECT_TRUE(105UL == cr.getCurrentEndSegment(1000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(1000).m_offsetMs);
    EXPECT_TRUE(101UL == cr.getCurrentStartSegment(2000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(2000).m_offsetMs);
    EXPECT_TRUE(106UL == cr.getCurrentEndSegment(2000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(2000).m_offsetMs);
    EXPECT_TRUE(105UL == cr.getCurrentStartSegment(6000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(6000).m_offsetMs);
    EXPECT_TRUE(110UL == cr.getCurrentEndSegment(6000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(6000).m_offsetMs);
    EXPECT_TRUE(106UL == cr.getCurrentStartSegment(7000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentStartSegment(7000).m_offsetMs);
    EXPECT_TRUE(111UL == cr.getCurrentEndSegment(7000).m_segmentId);
    EXPECT_TRUE(0 == cr.getCurrentEndSegment(7000).m_offsetMs);

    // Test with a range greater than the review buffer depth
    SegmentRange cr2(4, 1000, true, false, 90, 105, 1000, 11);
    EXPECT_TRUE(95UL == cr2.getCurrentStartSegment(1000).m_segmentId);
    EXPECT_TRUE(105UL == cr2.getCurrentEndSegment(1000).m_segmentId);
    EXPECT_TRUE(96UL == cr2.getCurrentStartSegment(2000).m_segmentId);
    EXPECT_TRUE(106UL == cr2.getCurrentEndSegment(2000).m_segmentId);
    EXPECT_TRUE(100UL == cr2.getCurrentStartSegment(6000).m_segmentId);
    EXPECT_TRUE(110UL == cr2.getCurrentEndSegment(6000).m_segmentId);
    EXPECT_TRUE(103UL == cr2.getCurrentStartSegment(9000).m_segmentId);
    EXPECT_TRUE(113UL == cr2.getCurrentEndSegment(9000).m_segmentId);

}

TEST_F(SegmentRangeTest, testIsInLivePointWindow) {
    // 108, 109, 110 live point window.
    SegmentRange crLive(4, 1000, true, false, 100, 110, 1000, 10);
    EXPECT_FALSE(crLive.isInLivePointWindow(1000, 106));
    EXPECT_TRUE(crLive.isInLivePointWindow(1000, 107));
    EXPECT_TRUE(crLive.isInLivePointWindow(1000, 108));
    EXPECT_TRUE(crLive.isInLivePointWindow(1000, 109));
    EXPECT_TRUE(crLive.isInLivePointWindow(1000, 110));

    SegmentRange crVod(4, 1000, false, false, 100, 110, 1000, 10);
    EXPECT_FALSE(crVod.isInLivePointWindow(1000, 107));
    EXPECT_FALSE(crVod.isInLivePointWindow(1000, 108));
    EXPECT_FALSE(crVod.isInLivePointWindow(1000, 109));
    EXPECT_FALSE(crVod.isInLivePointWindow(1000, 110));
}

TEST_F(SegmentRangeTest, testSegmentWrapInRange) {
    SegmentRange cr1(4, 0, true, false, -2, 2, 1000, 6);

    //Yes, on the face of it, EXPECT_EQ is the right answer to do this check but MIPS compiler is disgruntled by that approach.
    EXPECT_TRUE(porting::numeric_limits<unsigned long>::max() == cr1.getCurrentStartSegment(1100).m_segmentId);
    EXPECT_TRUE(cr1.isInLivePointWindow(0, 1));

    SegmentRange cr2(4, 0, true, false, -2, 4, 1000, 6);

    EXPECT_TRUE(0UL == cr2.getCurrentStartSegment(1100).m_segmentId);

    SegmentRange cr3(4, 0, true, false, -10, -2, 1000, 6);
    cr3.handleSegmentArrived(1000, 2, false);
    //MIPS compiler grumbles about EXPECT_EQ. Please don't change me because MSC and GCC will fool you.
    EXPECT_TRUE((porting::numeric_limits<unsigned long>::max() - 4) == cr3.getCurrentStartSegment(0).m_segmentId);
    EXPECT_TRUE(0UL == cr3.getCurrentEndSegment(0).m_segmentId);

}

} // namespace abr
