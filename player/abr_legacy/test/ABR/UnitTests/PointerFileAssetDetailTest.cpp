#include "PointerFileAssetDetailTest.h"

#include "ABR.h"
#include "SegmentRange.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "PositionResolutionData.h"
#include "SeekRequest.h"
#include "StreamReferencePoint.h"

namespace abr {

enum { LIVE_MAX_CHUNK_USAGE = 4 };

bool PointerFileAssetDetailTest::isAtVirtualLivePoint(PointerFileAssetDetail pfAssetDetail) {
    return pfAssetDetail.m_isAtVirtualLivePoint;
}

TEST_F(PointerFileAssetDetailTest, testGetAssetDurationMs) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, false, 15000, 0, dm, subChanCollection);


    EXPECT_EQ(11 * 5000, pfAssetDetail.getAssetDurationMs());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveStartPoint) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** First test seek at live point, no previous chunk number. */
    SeekRequest::TimeLineMsSeekPosition tlsp(ABR_SEEK_LIVE);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_START_POINT, segmentRange, SeekRequest::m_firstTunedSegmentNumberNotSet, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20 - 2 /* guard chunks */ - LIVE_MAX_CHUNK_USAGE /* buffer chunks */ + 1 /* include live point chunk */), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek at live point, with previous chunk number. */
    SeekRequest seekRequest2(tlsp, ABR_POSITION_START_POINT, segmentRange, 15, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20 - 2 /* guard chunks */ - LIVE_MAX_CHUNK_USAGE /* buffer chunks */ + 1 /* include live point chunk */), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek to tune point, with initial non-live chunk number. */
    SeekRequest seekRequest3(tlsp, ABR_POSITION_START_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond the live point, with previous live chunk number. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_START_POINT, segmentRange, 15, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek beyond the end of the review buffer, with previous live chunk number. */
    tlsp.m_seekPosition = -7 * 5000;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_START_POINT, segmentRange, 15, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(-5 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek partial chunk forward, with previous live chunk number. */
    tlsp.m_seekPosition = 7500;
    SeekRequest seekRequest6(tlsp, ABR_POSITION_START_POINT, segmentRange, 13, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest6);
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek partial chunk backwards, with previous live chunk number. */
     tlsp.m_seekPosition = -7500;
    SeekRequest seekRequest7(tlsp, ABR_POSITION_START_POINT, segmentRange, 13, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest7);
    EXPECT_EQ(-10000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(11), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek partial chunk forward beyond live point, with previous live chunk number. */
    tlsp.m_seekPosition = 2500;
    SeekRequest seekRequest8(tlsp, ABR_POSITION_START_POINT, segmentRange, 15, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest8);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek partial chunk backwards beyond review buffer, with previous live chunk number. */
    tlsp.m_seekPosition = -2500;
    SeekRequest seekRequest9(tlsp, ABR_POSITION_START_POINT, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest9);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek at live point when the chunk number range has moved on. */
    tlsp.m_seekPosition = 0;
    SeekRequest seekRequest10(tlsp, ABR_POSITION_START_POINT, segmentRange, SeekRequest::m_firstTunedSegmentNumberNotSet, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000 /* 2 chunks! */, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest10);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(17), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek at tune point when the chunk number range has moved on and we are behind live. */
    tlsp.m_seekPosition = 0;
    SeekRequest seekRequest11(tlsp, ABR_POSITION_START_POINT, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000 /* 2 chunks! */, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest11);
    EXPECT_EQ(10000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(12), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveEndPoint) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at live point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(ABR_SEEK_LIVE);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before live point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(-5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond live point. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start. */
    tlsp.m_seekPosition = -7 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(-5 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek at live point after live point has progressed. */
    tlsp.m_seekPosition = ABR_SEEK_LIVE;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(17), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveRelative) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at current point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before current point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(-5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(13), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond live point. */
    tlsp.m_seekPosition = 15000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_RELATIVE, segmentRange, 15, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start. */
    tlsp.m_seekPosition = -5 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(-4 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start because it has advanced. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 10, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(10000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(12), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveToStart) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 0, 4, 5000, true, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 0, 4, 5000, 5);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at current point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(ABR_SEEK_LIVE);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_START_POINT, segmentRange, SeekRequest::m_firstTunedSegmentNumberNotSet, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    // ptsBurst of 15000 with a duration of 5000 and live point of segment 4 would mean we would be trying to go for segment -1, but
    // that is not available so we clip to segment 0 and thus have a seek position of 5000, or 1 segment (which is the difference between -1 and 0)
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(0), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());


}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveVirtualLiveRelative) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, true, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at current point. */#
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before current point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(-5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(13), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond live point. */
    tlsp.m_seekPosition = 15000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_RELATIVE, segmentRange, 15, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());
    EXPECT_TRUE(isAtVirtualLivePoint(pfAssetDetail));

    /** Pause delivery mode. */
    dm.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, true);

    /** Seek back beyond live point - expect m_isAtVirtualEndPoint to be false. */
    tlsp.m_seekPosition = 15000;
    SeekRequest seekRequest3_2(tlsp, ABR_POSITION_RELATIVE, segmentRange, 15, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3_2);
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());
    EXPECT_FALSE(isAtVirtualLivePoint(pfAssetDetail));

    /** Unpause delivery mode. */
    dm.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);

    /** Test seek behind review buffer start. */
    tlsp.m_seekPosition = -5 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(-4 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start because it has advanced. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 10, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(10000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(12), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveReviewBufferStart) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(true, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, true, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at review buffer start point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_REVIEW_BUFFER_START, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before review buffer start point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_REVIEW_BUFFER_START, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek beyond review buffer start point. */
    tlsp.m_seekPosition = 15000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_REVIEW_BUFFER_START, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(15000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(13), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond live point. */
    tlsp.m_seekPosition = 11 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_REVIEW_BUFFER_START, segmentRange, 15, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(5 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(15), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek at review buffer start point after it has advanced. */
    tlsp.m_seekPosition = 0;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_REVIEW_BUFFER_START, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(12), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionLiveRestart) {
    // I'll do this later. :(
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionVodStartPointReviewBufferStartRestart) {
    // Start point, review buffer start and restart are synonymous for VOD.
    DeliveryMode dm;

    for (int count = 0; count < 3; ++count) {
        ABR_POSITION_TYPE currMode;

        switch (count) {
            case 0:
                currMode = ABR_POSITION_START_POINT;
                break;
            case 1:
                currMode = ABR_POSITION_REVIEW_BUFFER_START;
                break;
            default:
                currMode = ABR_POSITION_RESTART;
                break;
        }

        porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;

        PointerFileAssetDetail pfAssetDetail(false, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

        StreamReferencePoint srp;

        SystemCounter systemCounter(0);
        deliverer::DeliveryClock deliveryClock(systemCounter);

        SegmentRange segmentRange(4, 0, false, false, 10, 20, 5000, 11);

        /** First test seek at live point, no previous chunk number. */
        SeekRequest::TimeLineMsSeekPosition tlsp(0);
        SeekRequest seekRequest1(tlsp, currMode, segmentRange, SeekRequest::m_firstTunedSegmentNumberNotSet, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
        EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

        /** Test seek at live point, with previous chunk number. */
        SeekRequest seekRequest2(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
        EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

        /** Test seek to tune point, with initial non-live chunk number. */
        SeekRequest seekRequest3(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
        EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

        /** Test seek beyond the live point, with previous live chunk number. */
        tlsp.m_seekPosition = 55000;
        SeekRequest seekRequest4(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
        EXPECT_EQ(50000, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

        /** Test seek partial chunk forward, with previous live chunk number. */
        tlsp.m_seekPosition = 7500;
        SeekRequest seekRequest6(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest6);
        EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(11), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

        /** Test seek partial chunk backwards beyond review buffer, with previous live chunk number. */
        tlsp.m_seekPosition = -2500;
        SeekRequest seekRequest9(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest9);
        EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

        /** Test seek at start point after some time. */
        tlsp.m_seekPosition = 0;
        SeekRequest seekRequest10(tlsp, currMode, segmentRange, SeekRequest::m_firstTunedSegmentNumberNotSet, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000 /* 2 chunks! */, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest10);
        EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

        /** Test seek at tune point after some time. */
        tlsp.m_seekPosition = 55000;
        SeekRequest seekRequest11(tlsp, currMode, segmentRange, 10, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000 /* 2 chunks! */, ABR_SESSION_TYPE_PLAYBACK);
        seekResponse = pfAssetDetail.getSeekPosition(seekRequest11);
        EXPECT_EQ(50000, seekResponse.getAttainedSeekPosition());
        EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());
    }
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionVodEndPoint) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(false, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, false, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at end point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before end point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(-5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(19), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond live point. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start. */
    tlsp.m_seekPosition = -11 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(-10 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());

    /** Test seek at live point after live point has progressed. */
    tlsp.m_seekPosition = 0;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_END_POINT, segmentRange, 14, srp, deliveryClock, 0, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetSeekPositionVodRelative) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(false, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, false, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    /** Test seek at current point. */
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest seekRequest1(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse seekResponse = pfAssetDetail.getSeekPosition(seekRequest1);
    EXPECT_EQ(0, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(14), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek before current point. */
    tlsp.m_seekPosition = -5000;
    SeekRequest seekRequest2(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest2);
    EXPECT_EQ(-5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(13), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());

    /** Test seek beyond end point. */
    tlsp.m_seekPosition = 15000;
    SeekRequest seekRequest3(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 18, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest3);
    EXPECT_EQ(10000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(20), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekResponse.getBoundaryClipping());

    /** Test seek behind review buffer start. */
    tlsp.m_seekPosition = -5 * 5000;
    SeekRequest seekRequest4(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 14, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest4);
    EXPECT_EQ(-4 * 5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(10), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekResponse.getBoundaryClipping());


    /** Test seek behind review buffer start after some time. */
    tlsp.m_seekPosition = 5000;
    SeekRequest seekRequest5(tlsp, ABR_POSITION_RELATIVE, segmentRange, 16, srp, deliveryClock, 10, iso13818_1::PCR(0), 10000, ABR_SESSION_TYPE_PLAYBACK);
    seekResponse = pfAssetDetail.getSeekPosition(seekRequest5);
    EXPECT_EQ(5000, seekResponse.getAttainedSeekPosition());
    EXPECT_EQ(static_cast<unsigned long>(11), seekResponse.getSegmentId());
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekResponse.getBoundaryClipping());
}

TEST_F(PointerFileAssetDetailTest, testGetCurrentPosition) {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    DeliveryMode dm;

    PointerFileAssetDetail pfAssetDetail(false, 10, 20, 5000, false, 10000, 0, dm, subChanCollection);

    SegmentRange segmentRange(4, 0, false, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;

    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);

    PositionResolutionData prData(ABR_POSITION_START_POINT, segmentRange, 10, srp, deliveryClock, 15, iso13818_1::PCR(0), 0);

    int position = pfAssetDetail.getCurrentPosition(prData);

    EXPECT_EQ(5 * 5000, position);

    PositionResolutionData prData2(ABR_POSITION_START_POINT, segmentRange, 10, srp, deliveryClock, 5, iso13818_1::PCR(0), 0);
    position = pfAssetDetail.getCurrentPosition(prData2);
    EXPECT_EQ(-5 * 5000, position);

    // at the end of the asset
    PositionResolutionData prData3(ABR_POSITION_START_POINT, segmentRange, 10, srp, deliveryClock, 20, iso13818_1::PCR(0), 0);
    position = pfAssetDetail.getCurrentPosition(prData3);
    EXPECT_EQ(10 * 5000, position);
}

} // namespace abr

