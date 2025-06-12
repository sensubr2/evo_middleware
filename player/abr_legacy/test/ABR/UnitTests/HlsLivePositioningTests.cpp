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
 * $Id: HlsVodPositioningTests.cpp 7567 2013-10-11 07:01:49Z casadoma $
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "HlsLivePositioningTests.h"

namespace abr {
namespace network_tests {



TEST_F(HlsLivePositioningTests, DoNotReloadWithEndListTagAtTheEnd ) {

    using namespace abr::mocks;

    struct EndOfAssetObserver: IEndOfAssetObserver{
        void handleEndOfAssetDownload() {
            LOG_MESSAGE("Received en of Asset.");
            m_endOfAssetReceived = true;
            m_times++;
        }
        Primitive<bool,false> m_endOfAssetReceived;
        Primitive<unsigned int,0> m_times;
    };

    m_observableCallbacksHandler.m_EnOfAssetObserver.reset(static_cast<IEndOfAssetObserver*>(new EndOfAssetObserver()));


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
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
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
            "5.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_endOfAssetReceived);
    EXPECT_EQ(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_times,1U);


}



TEST_F(HlsLivePositioningTests, EventTypeWithoutEndListTagShouldBeReloaded) {

    using namespace abr::mocks;


    *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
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
             "7.ts\n"
             "#EXTINF:10,\n"
             "8.ts\n"
             "#EXTINF:10,\n"
             "9.ts\n"
             "#EXTINF:10,\n"
             "10.ts\n"  <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(30000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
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
             "7.ts\n"
             "#EXTINF:10,\n"
             "8.ts\n"
             "#EXTINF:10,\n"
             "9.ts\n"
             "#EXTINF:10,\n"
             "10.ts\n"
             "#EXTINF:10,\n"
             "11.ts\n"  <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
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
             "7.ts\n"
             "#EXTINF:10,\n"
             "8.ts\n"
             "#EXTINF:10,\n"
             "9.ts\n"
             "#EXTINF:10,\n"
             "10.ts\n"
             "#EXTINF:10,\n"
             "11.ts\n"
             "#EXTINF:10,\n"
             "12.ts\n"  <<
        ExpectationDetail("http://unittest/12.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}





TEST_F(HlsLivePositioningTests, GrowingVODShouldBeReloadedIfNextSegmentIsNotFound) {

    using namespace abr::mocks;


    *m_testDownloaderType <<
        DownloadRate(1500000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(500) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        TimeFromNow(500) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:1\n"
             "#EXTINF:10,\n"
             "1.ts\n"
             "#EXTINF:10,\n"
             "2.ts\n"
             "#EXTINF:10,\n"
             "3.ts\n"
             "#EXTINF:10,\n"
             "4.ts\n" <<
        TimeFromNow(500) <<
         ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
              "#EXTM3U\n"
              "#EXT-X-TARGETDURATION:10\n"
              "#EXT-X-PLAYLIST-TYPE:EVENT\n"
              "#EXT-X-MEDIA-SEQUENCE:1\n"
              "#EXTINF:10,\n"
              "1.ts\n"
              "#EXTINF:10,\n"
              "2.ts\n"
              "#EXTINF:10,\n"
              "3.ts\n"
              "#EXTINF:10,\n"
              "4.ts\n" <<
         TimeFromNow(500) <<
         ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
              "#EXTM3U\n"
              "#EXT-X-TARGETDURATION:10\n"
              "#EXT-X-PLAYLIST-TYPE:EVENT\n"
              "#EXT-X-MEDIA-SEQUENCE:1\n"
              "#EXTINF:10,\n"
              "1.ts\n"
              "#EXTINF:10,\n"
              "2.ts\n"
              "#EXTINF:10,\n"
              "3.ts\n"
              "#EXTINF:10,\n"
              "4.ts\n" <<
         TimeFromNow(500) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:1\n"
             "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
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
             "6.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00\n"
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
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(HlsLivePositioningTests, GrowingVODShouldBeReloadedAgainIfTheManifestDoesNotChange) {
    using namespace abr::mocks;



    *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n" <<
        ExpectationDetail("http://unittest/0.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n" <<
         TimeFromNow(10000) <<
         ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:0\n"
             "#EXTINF:10,\n"
             "0.ts\n"
             "#EXTINF:10,\n"
             "1.ts\n"
             "#EXTINF:10,\n"
             "2.ts\n" <<
         ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:0\n"
             "#EXTINF:10,\n"
             "0.ts\n"
             "#EXTINF:10,\n"
             "1.ts\n"
             "#EXTINF:10,\n"
             "2.ts\n"
             "#EXTINF:10,\n"
             "3.ts\n"<<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(HlsLivePositioningTests, GrowingVODShouldBeReloadedAgainIfTheManifestDoesNotChange_StaringWithOneSegment) {

    using namespace abr::mocks;



    *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n"
            "#EXTINF:10,\n"
            "1.ts\n"<<
        TimeFromNow(500)<<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n" <<
        ExpectationDetail("http://unittest/0.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(500) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "0.ts\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n" <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:0\n"
             "#EXTINF:10,\n"
             "0.ts\n"
             "#EXTINF:10,\n"
             "1.ts\n"
             "#EXTINF:10,\n"
             "2.ts\n" <<
        TimeFromNow(500)<<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
             "#EXTM3U\n"
             "#EXT-X-TARGETDURATION:10\n"
             "#EXT-X-PLAYLIST-TYPE:EVENT\n"
             "#EXT-X-MEDIA-SEQUENCE:0\n"
             "#EXTINF:10,\n"
             "0.ts\n"
             "#EXTINF:10,\n"
             "1.ts\n"
             "#EXTINF:10,\n"
             "2.ts\n"
             "#EXTINF:10,\n"
             "3.ts\n"<<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());

}


TEST_F(HlsLivePositioningTests, DoNotReloadHlsLiveWithEndListTagAtTheBeginning) {

    using namespace abr::mocks;

    struct EndOfAssetObserver: IEndOfAssetObserver{
        void handleEndOfAssetDownload() {
            LOG_MESSAGE("Received en of Asset.");
            m_endOfAssetReceived = true;
            m_times++;
        }
        Primitive<bool,false> m_endOfAssetReceived;
        Primitive<unsigned int,0> m_times;
    };

    m_observableCallbacksHandler.m_EnOfAssetObserver.reset(static_cast<IEndOfAssetObserver*>(new EndOfAssetObserver()));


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
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-ENDLIST\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_endOfAssetReceived);
    EXPECT_EQ(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_times,1U);

}


TEST_F(HlsLivePositioningTests, NotifyHlsLiveIfReviewBufferExpires ) {

    using namespace abr::mocks;


    struct ReviewBufferExpiringObserver: IReviewBufferExpiringObserver{
        void handleReviewBufferExpiring(const unsigned long expiringInMs) {
            LOG_MESSAGE("Received ReviewBufferExpiring .");
            m_reviewBufferExpiringReceived = true;
        }
        Primitive<bool,false> m_reviewBufferExpiringReceived;
    };
    m_observableCallbacksHandler.m_ReviewBufferObserver.reset(static_cast<IReviewBufferExpiringObserver*>(new ReviewBufferExpiringObserver()));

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
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        SetDeliveryMode(ABR_DELIVERY_MODE_PAUSED) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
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
            "5.ts\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(60*1000) <<
        SetDeliveryMode(ABR_DELIVERY_MODE_DELIVERING) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"<<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(10000) <<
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
            "8.ts\n"<<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(static_cast<ReviewBufferExpiringObserver*>(m_observableCallbacksHandler.m_ReviewBufferObserver.get())->m_reviewBufferExpiringReceived);

}


TEST_F(HlsLivePositioningTests, GrowingVODShouldReportAccurateDurationAfterEachReload) {

    using namespace abr::mocks;

    struct StartOfAssetDownloadObserver: IStartOfAssetDownloadObserver{
        void handleStartOfAssetDownload(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
            EXPECT_FALSE(m_StartOfAssetDownloadReceived);
            LOG_MESSAGE("Received StartOfAssetDownload .");
            EXPECT_EQ(ABR_ASSET_TYPE_GROWING_VOD,assetType);
            EXPECT_EQ(90000U,assetDurationMs);
            m_StartOfAssetDownloadReceived = true;
        }
        Primitive<bool,false> m_StartOfAssetDownloadReceived;
    };


    struct AssetDetailChangeObserver: IAssetDetailChangeObserver{
        struct ExpectedValues {
            const ABR_ASSET_TYPE assetType;
            const unsigned int assetDurationMs;
        };
        AssetDetailChangeObserver(ExpectedValues (&expectedValues)[3]) :
            m_expectedValues(expectedValues)
        {
        }
        void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
            LOG_MESSAGE("Received AssetDetailChange .");
            ASSERT_TRUE(m_currentValues < 3);
            EXPECT_EQ(m_expectedValues[m_currentValues].assetType,assetType);
            EXPECT_EQ(m_expectedValues[m_currentValues].assetDurationMs,assetDurationMs);
            ++m_currentValues;
        }

        ExpectedValues (&m_expectedValues)[3];
        Primitive<int,0> m_currentValues;
    };

    AssetDetailChangeObserver::ExpectedValues expectedValues[] = {
        {ABR_ASSET_TYPE_GROWING_VOD,90000U},
        {ABR_ASSET_TYPE_GROWING_VOD,190000U},
        {ABR_ASSET_TYPE_VOD,290000U}
    };

    m_observableCallbacksHandler.m_StartOfAssetDownloadObserver.reset(static_cast<IStartOfAssetDownloadObserver*>(new StartOfAssetDownloadObserver()));
    m_observableCallbacksHandler.m_AssetDetailChangeObserver.reset(static_cast<IAssetDetailChangeObserver*>(new AssetDetailChangeObserver(expectedValues)));



    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
             <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
             <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/12.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/13.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/14.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/15.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/16.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/17.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/18.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/19.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/20.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
            "#EXTINF:10,\n" "21.ts\n"
            "#EXTINF:10,\n" "22.ts\n"
            "#EXTINF:10,\n" "23.ts\n"
            "#EXTINF:10,\n" "24.ts\n"
            "#EXTINF:10,\n" "25.ts\n"
            "#EXTINF:10,\n" "26.ts\n"
            "#EXTINF:10,\n" "27.ts\n"
            "#EXTINF:10,\n" "28.ts\n"
            "#EXTINF:10,\n" "29.ts\n"
            "#EXTINF:10,\n" "30.ts\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/21.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/22.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/23.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/24.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/25.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/26.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/27.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/28.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/29.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/30.ts", Segment) << RepresentativeSegmentData(1000000, 10000) << TimeFromNow(10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


struct GetCurrentPositionChecker: abr::mocks::Checker {
    GetCurrentPositionChecker(abr::BufferReceiver &bufferReceiver ,const ABR_POSITION_TYPE positionMode, const BufferReceiver::getPositionBehaviour behaviour, int expectedPosition):
        m_bufferReceiver(bufferReceiver),m_positionMode(positionMode),m_behaviour(behaviour),m_expectedPosition(expectedPosition) {
    }

    void check() {
        int pos = m_bufferReceiver.getCurrentPosition(m_positionMode,m_behaviour);
        EXPECT_EQ(m_expectedPosition,pos);
    }
    Checker* clone() const {
        return new GetCurrentPositionChecker(m_bufferReceiver,m_positionMode,m_behaviour,m_expectedPosition);
    }

    abr::BufferReceiver &m_bufferReceiver;
    ABR_POSITION_TYPE m_positionMode;
    BufferReceiver::getPositionBehaviour m_behaviour;
    int m_expectedPosition;
};


TEST_F(HlsLivePositioningTests, SeekingInGrowingVOD_ABR_POSITION_START_POINT) {

    using namespace abr::mocks;

    trick_mode::TrickModeConfiguration trickMode;

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
             <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_START_POINT,BufferReceiver::SKIP_IF_SEEKING,10000) << // treated as a VOD ASSET
        Seek(200000U,ABR_POSITION_START_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,70000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_START_POINT,BufferReceiver::SKIP_IF_SEEKING,80000) << // treated as a VOD ASSET
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
             <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(0U,ABR_POSITION_START_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(300000U,ABR_POSITION_START_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,170000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/18.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/19.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/20.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
            "#EXTINF:10,\n" "21.ts\n"
            "#EXTINF:10,\n" "22.ts\n"
            "#EXTINF:10,\n" "23.ts\n"
            "#EXTINF:10,\n" "24.ts\n"
            "#EXTINF:10,\n" "25.ts\n"
            "#EXTINF:10,\n" "26.ts\n"
            "#EXTINF:10,\n" "27.ts\n"
            "#EXTINF:10,\n" "28.ts\n"
            "#EXTINF:10,\n" "29.ts\n"
            "#EXTINF:10,\n" "30.ts\n"
            "#EXT-X-ENDLIST\n"<<

      ExpectationDetail("http://unittest/21.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(0U,ABR_POSITION_START_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
      ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(400000U,ABR_POSITION_START_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,290000,ABR_SEEK_CLIPPED_END) <<
      ExpectationDetail("http://unittest/30.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(HlsLivePositioningTests, SeekingInGrowingVOD_ABR_POSITION_END_POINT) {

    using namespace abr::mocks;

    trick_mode::TrickModeConfiguration trickMode;

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
             <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_END_POINT,BufferReceiver::SKIP_IF_SEEKING,-60000) << // treated as a LIVE ASSET
        Seek(0U,ABR_POSITION_END_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_END_POINT,BufferReceiver::SKIP_IF_SEEKING,0) << // treated as a LIVE ASSET
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
             <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(-300000,ABR_POSITION_END_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,-170000,ABR_SEEK_CLIPPED_START) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(0,ABR_POSITION_END_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/18.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/19.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/20.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
            "#EXTINF:10,\n" "21.ts\n"
            "#EXTINF:10,\n" "22.ts\n"
            "#EXTINF:10,\n" "23.ts\n"
            "#EXTINF:10,\n" "24.ts\n"
            "#EXTINF:10,\n" "25.ts\n"
            "#EXTINF:10,\n" "26.ts\n"
            "#EXTINF:10,\n" "27.ts\n"
            "#EXTINF:10,\n" "28.ts\n"
            "#EXTINF:10,\n" "29.ts\n"
            "#EXTINF:10,\n" "30.ts\n"
            "#EXT-X-ENDLIST\n"<<

      ExpectationDetail("http://unittest/21.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(-400000,ABR_POSITION_END_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,-290000,ABR_SEEK_CLIPPED_START) <<
      ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(0,ABR_POSITION_END_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
      ExpectationDetail("http://unittest/30.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(HlsLivePositioningTests, SeekingInGrowingVOD_ABR_POSITION_RELATIVE) {

    using namespace abr::mocks;

    trick_mode::TrickModeConfiguration trickMode;

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
             <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_RELATIVE,BufferReceiver::SKIP_IF_SEEKING,100) <<
        Seek(200000U,ABR_POSITION_RELATIVE,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,60100,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_RELATIVE,BufferReceiver::SKIP_IF_SEEKING,100) <<
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
             <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(-90000,ABR_POSITION_RELATIVE,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,-99900,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(300000U,ABR_POSITION_RELATIVE,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,160100,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/18.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/19.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/20.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
            "#EXTINF:10,\n" "21.ts\n"
            "#EXTINF:10,\n" "22.ts\n"
            "#EXTINF:10,\n" "23.ts\n"
            "#EXTINF:10,\n" "24.ts\n"
            "#EXTINF:10,\n" "25.ts\n"
            "#EXTINF:10,\n" "26.ts\n"
            "#EXTINF:10,\n" "27.ts\n"
            "#EXTINF:10,\n" "28.ts\n"
            "#EXTINF:10,\n" "29.ts\n"
            "#EXTINF:10,\n" "30.ts\n"
            "#EXT-X-ENDLIST\n"<<

      ExpectationDetail("http://unittest/21.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(-190000,ABR_POSITION_RELATIVE,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,-199900,ABR_SEEK_NOT_CLIPPED) <<
      ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(400000U,ABR_POSITION_RELATIVE,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,280100,ABR_SEEK_CLIPPED_END) <<
      ExpectationDetail("http://unittest/30.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(HlsLivePositioningTests, SeekingInGrowingVOD_ABR_POSITION_REVIEW_BUFFER_START) {

    using namespace abr::mocks;

    trick_mode::TrickModeConfiguration trickMode;

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
             <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(100) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_REVIEW_BUFFER_START,BufferReceiver::SKIP_IF_SEEKING,10000) << // treated as a VOD ASSET
        Seek(200000U,ABR_POSITION_REVIEW_BUFFER_START,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,70000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        GetCurrentPositionChecker(*m_bufferReceiver,ABR_POSITION_REVIEW_BUFFER_START,BufferReceiver::SKIP_IF_SEEKING,80000) << // treated as a VOD ASSET
        ExpectationDetail("http://unittest/10.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
             <<
        ExpectationDetail("http://unittest/11.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(0U,ABR_POSITION_START_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        Seek(300000U,ABR_POSITION_START_POINT,true,trickMode) <<
        GetAttainedPositionChecker(*m_bufferReceiver,170000,ABR_SEEK_CLIPPED_END) <<
        ExpectationDetail("http://unittest/18.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/19.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/20.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n" "1.ts\n"
            "#EXTINF:10,\n" "2.ts\n"
            "#EXTINF:10,\n" "3.ts\n"
            "#EXTINF:10,\n" "4.ts\n"
            "#EXTINF:10,\n" "5.ts\n"
            "#EXTINF:10,\n" "6.ts\n"
            "#EXTINF:10,\n" "7.ts\n"
            "#EXTINF:10,\n" "8.ts\n"
            "#EXTINF:10,\n" "9.ts\n"
            "#EXTINF:10,\n" "10.ts\n"
            "#EXTINF:10,\n" "11.ts\n"
            "#EXTINF:10,\n" "12.ts\n"
            "#EXTINF:10,\n" "13.ts\n"
            "#EXTINF:10,\n" "14.ts\n"
            "#EXTINF:10,\n" "15.ts\n"
            "#EXTINF:10,\n" "16.ts\n"
            "#EXTINF:10,\n" "17.ts\n"
            "#EXTINF:10,\n" "18.ts\n"
            "#EXTINF:10,\n" "19.ts\n"
            "#EXTINF:10,\n" "20.ts\n"
            "#EXTINF:10,\n" "21.ts\n"
            "#EXTINF:10,\n" "22.ts\n"
            "#EXTINF:10,\n" "23.ts\n"
            "#EXTINF:10,\n" "24.ts\n"
            "#EXTINF:10,\n" "25.ts\n"
            "#EXTINF:10,\n" "26.ts\n"
            "#EXTINF:10,\n" "27.ts\n"
            "#EXTINF:10,\n" "28.ts\n"
            "#EXTINF:10,\n" "29.ts\n"
            "#EXTINF:10,\n" "30.ts\n"
            "#EXT-X-ENDLIST\n"<<

      ExpectationDetail("http://unittest/21.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(0U,ABR_POSITION_START_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
      ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      Seek(400000U,ABR_POSITION_START_POINT,true,trickMode) <<
      GetAttainedPositionChecker(*m_bufferReceiver,290000,ABR_SEEK_CLIPPED_END) <<
      ExpectationDetail("http://unittest/30.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
      DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}

}
}

#endif
