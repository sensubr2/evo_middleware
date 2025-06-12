/*
 * Copyright (c) 2013: NDS Limited 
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
 * $Id:  $
 */

#include "BufferReceiverTest.h"

namespace abr {
namespace network_tests {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT


//
// These tests are no taking into account the delivery, if we add DelivererBurstPoint
// they will stop working.
//

TEST_F(BufferReceiverPandaNetworkInteractionTest, masterPlaylistOkForVod) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" 
            "#EXT-X-ENDLIST\n" << 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << "segment data is not required because this is magic mock stuff" <<
      //    TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << "it's still magic so carry on" <<
      //    TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << "Look! More magic!" <<
          TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << "And here's the end of the asset" <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverPandaNetworkInteractionTest, masterPlaylistOkForLive) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 
        DownloadRate(9000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
     //   TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
     //   TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        TimeFromNow(10000) << 
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}


TEST_F(BufferReceiverPandaNetworkInteractionTest, doNotFlushWhenMadeToWaitForManifestChange) {
    using namespace abr::mocks;

    //Tune to live channel, on the next reload of the manifest nothing will change.
    //On the final reload the manifest will change, and the segment that we should have been on will now be gone. We will not re-tune,
    //we will simply reposition ourselves at the end of the review buffer (as close as possible to where we would like to be.
     *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 

        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 

        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<

        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<

        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<

        TimeFromNow(10000) <<

        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 

       TimeFromNow(15000) <<


        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:5\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n" << 

       TimeFromNow(10000) <<

        // We finally get an up to date playlist, but our current segment has fallen off the back of the buffer.
        // Continue from as close as possible.
        
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End();


    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_chunkPreprocessor->wasBufferFlushedDuringPlayback());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());


}

TEST_F(BufferReceiverPandaNetworkInteractionTest, livePlaylistAcquisitionInConstrainedEnvironment) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //The data rate of the segments is also 3Mb/s so this is essentially downloading and playing at the same rate.
    //Check position behind live (3) and then refresh of playlist on each segment acquisition.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) << 
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverPandaNetworkInteractionTest, DISABLED_varyBandwidthForLive) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 2 variants containing 4 x 10s segments, network conditions varying.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    //Rate selection will increase at refresh and remain there until end.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "variant1.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant2.m3u8\n" << 
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        Repeat(8) <<
            TimeFromNow(500) << 
        RepeatEnd() <<
        ExpectationDetail("http://unittest/4.ts", Segment) << 
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(2500000) <<
        
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n" <<
        TimeFromNow(2000) << 
        ExpectationDetail("http://unittest/5.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        Repeat(4) <<
            TimeFromNow(500) << 
        RepeatEnd() <<
        ExpectationDetail("http://unittest/6.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        Repeat(7) <<
            TimeFromNow(500) << 
        RepeatEnd() <<
        ExpectationDetail("http://unittest/7.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

//
//sleep issue
//
TEST_F(BufferReceiverPandaNetworkInteractionTest, DISABLED_dontMoveOnTooSoon) {
    using namespace abr::mocks;
    
    // First test the scenario that will allow us to timeout multiple times, before finally successfully downloading the segment
    // Secondly, test the scenario where we must move on after too many retries.

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "variant1.m3u8\n" << 
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 
        ExpectationDetail("http://unittest/2.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<

        Repeat(8) <<
            ExpectationDetail("http://unittest/4.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(500) << 
        RepeatEnd() <<

        ExpectationDetail("http://unittest/4.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            TimeFromNow(15000) <<

        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

// Disabled for same reason as BufferReceiverNetworkInteractionTest.moveOnEventually
// Should be re-enabled when that test is working - PANDA should not alter this scenario
//
// Sleep issue
TEST_F(BufferReceiverPandaNetworkInteractionTest, DISABLED_moveOnEventually) {
    using namespace abr::mocks;
    
    // First test the scenario that will allow us to timeout multiple times, before finally successfully downloading the segment
    // Secondly, test the scenario where we must move on after too many retries.

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "variant1.m3u8\n" << 
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" << 
        ExpectationDetail("http://unittest/2.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            TimeFromNow(10000) <<

        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"<<
            
        Repeat(10) <<
            ExpectationDetail("http://unittest/5.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(500) <<
        RepeatEnd() <<

        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"<<

        ExpectationDetail("http://unittest/6.ts", Segment) << 
            MissingSegmentData() <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverPandaNetworkInteractionTest, bandwidthBelowLowestSC) {
    using namespace abr::mocks;

    // Test the scenario where the available bandwidth is below the lowest signalled subchannel.
    // We expect that a missing chunk will be published when the library is not able to complete
    // the download in the available time.
    // 5 segments downloaded at the lowest rate, then 1 below the lowest, which should result in a
    // missing chunk, and then we should recover.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-103 5000\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" << 
        DownloadRate(100001) <<
        ExpectationDetail("http://unittest/100/00000100.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        DelivererBurstPoint(0) << 
        ExpectationDetail("http://unittest/100/00000101.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        ExpectationDetail("http://unittest/100/00000102.ts", Segment) <<
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
       DownloadRate(75000) <<
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        ExpectationDetail("http://unittest/100/00000105.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            MissingSegmentData() <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_END_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 1);
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

// Actions occur as expected but BufferReceiver wants to move on to the next download before the test can end
// Test fails because we no longer get a missing chunk generated by ContentDownloader
TEST_F(BufferReceiverPandaNetworkInteractionTest, DISABLED_bandwidthDropsBelowLowestSC) {
    using namespace abr::mocks;
    
    // Test the scenario where the available bandwidth starts high but drops below the lowest signalled subchannel.
    // We expect that a missing chunk will be published when the library is not able to complete
    // the download in the available time.
    // 3 segments downloaded at the lowest rate, then 1 below the lowest, which should result in a
    // missing chunk, and then we should recover.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-103 5000\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" << 
        DownloadRate(10000000) <<
        ExpectationDetail("http://unittest/100/00000100.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        DelivererBurstPoint(0) << 
        ExpectationDetail("http://unittest/100/00000101.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        ExpectationDetail("http://unittest/100/00000102.ts", Segment) <<
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        TimeFromNow(4400) << 
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) <<
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        TimeFromNow(4400) << 
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) << 
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        TimeFromNow(4400) << 
        DownloadRate(75000) <<
        ExpectationDetail("http://unittest/100/00000105.ts", Segment) <<
            RepresentativeSegmentData(100000, 2500) <<
            RepresentativeSegmentData(100000, 2500) <<
        TimeFromNow(8400) << 
        ExpectationDetail("http://unittest/100/00000106.ts", Segment) <<
            MissingSegmentData() <<
        ExpectationDetail("http://unittest/100/00000107.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/00000108.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_END_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 1);
    // not enough bandwidth to fill buffer to point of activating PANDA
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}
#endif

TEST_F(BufferReceiverPandaNetworkInteractionTest, ptrFileNormal) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 4 x 5s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-103 5000\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" << 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/100/00000100.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        DelivererBurstPoint(1000) << 
        ExpectationDetail("http://unittest/100/00000101.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/00000102.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        // PANDA activation, buffer level reached
        TimeFromNow(4000) << 
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4000) << 
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/00000105.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/00000106.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/00000107.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/00000108.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/00000109.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/0000010A.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/0000010B.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4500) << 
        ExpectationDetail("http://unittest/100/0000010C.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        // PANDA delaying downloads more as buffer is above target
        TimeFromNow(4800) << 
        ExpectationDetail("http://unittest/100/0000010D.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(4800) << 
        ExpectationDetail("http://unittest/100/0000010E.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_END_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_TRUE(m_bandwidthPolicy->usedPandaAlgorithm());
}

}
}
