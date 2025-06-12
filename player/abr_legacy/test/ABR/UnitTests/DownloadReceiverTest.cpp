/*
* Copyright (c) 2014: Cisco Systems Limited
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

#include "DownloadReceiverTest.h"
#include "TestUrlBuilder.h"

namespace abr {

namespace network_tests {


#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT



//
// Abuse of Checker interface to trigger a change of UrlBuilder base url in Expectation
//
// Needs to became an expectation at some point.
//
class ChangeUrlBuilderState : public abr::mocks::Checker
{
    TestUrlBuilder *m_urlBuilder;
    porting::string m_base;
    porting::string m_token;
    bool m_notify;
public:
    ChangeUrlBuilderState(TestUrlBuilder *urlBuilder, const porting::string &base, const porting::string &token, bool notify)
        : m_urlBuilder(urlBuilder)
        , m_base(base)
        , m_token(token)
        , m_notify(notify)
    {}

    virtual void check() {
        m_urlBuilder->changeBaseAndToken(m_base, m_token, m_notify);
    }

    virtual Checker* clone() const {
        return new ChangeUrlBuilderState(m_urlBuilder, m_base, m_token, m_notify);
    }
};



TEST_F(DownloadReceiverTest, downloadAssetFreshSession) {
    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/6.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/7.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/8.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}



TEST_F(DownloadReceiverTest, downloadAssetFreshSessionWithRedirection) {
    using namespace abr::mocks;

    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("http://unittest/movies/", "");


    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ChangeUrlBuilderState(helper.builder, "http://redirected.unittest2/movies/", "?tokenB", false) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/master.m3u8?tokenB", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/variant.m3u8?tokenB", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/5.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/6.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/7.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/8.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(DownloadReceiverTest, downloadAssetResumeSession) {
    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("/media/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("/media/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n" <<

        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/6.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/7.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/8.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("/media/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}



TEST_F(DownloadReceiverTest, downloadAssetResumeSessionWithRedirection) {
    using namespace abr::mocks;
    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("file://media/movies/", "");

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("file://media/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("file://media/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n" <<
        ChangeUrlBuilderState(helper.builder, "http://redirected.unittest2/movies/", "?tokenB", false) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/master.m3u8?tokenB", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/variant.m3u8?tokenB", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-PLAYLIST-TYPE:VOD\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-MEDIA-SEQUENCE:1\n"
                "#EXTINF:10,\n"
                "3000/1.ts\n"
                "#EXTINF:10,\n"
                "3000/2.ts\n"
                "#EXTINF:10,\n"
                "3000/3.ts\n"
                "#EXTINF:10,\n"
                "3000/4.ts\n"
                "#EXTINF:10,\n"
                "3000/5.ts\n"
                "#EXTINF:10,\n"
                "3000/6.ts\n"
                "#EXTINF:10,\n"
                "3000/7.ts\n"
                "#EXTINF:10,\n"
                "3000/8.ts\n"
                "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/5.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/6.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/7.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/8.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}



TEST_F(DownloadReceiverTest, downloadAssetFreshSessionMultipleAudio) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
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
         DownloadRate(6000000) <<
         ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
         // TS download triggers refreshStreams, subtitles enabled

        ExpectationDetail("http://unittest/fra/a.m3u8", Playlist) <<
             "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXT-X-ENDLIST\n" <<
        // Download subtitles for previous TS and for the next one
        ExpectationDetail("http://unittest/fra/audio1.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/fra/audio2.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // Downlaod subtitles and then video
        ExpectationDetail("http://unittest/fra/audio3.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // Download last subtitles and last video segment
        ExpectationDetail("http://unittest/fra/audio4.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
       ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("French");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}



TEST_F(DownloadReceiverTest, downloadAssetResumeSessionMultipleAudio) {
    using namespace abr::mocks;

    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"2.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"4.ts\"\n" <<
         DownloadRate(6000000) <<
         ExpectationDetail("http://unittest/movies/XXX/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
         // TS download triggers refreshStreams, subtitles enabled

        ExpectationDetail("http://unittest/movies/XXX/fra/a.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10.00,\n"
            "audio1.aac\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio2.aac\"\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio3.aac\"\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio4.aac\"\n" <<
        // Download audio for previous TS and for the next one
        ExpectationDetail("http://unittest/movies/XXX/fra/audio2.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/fra/audio3.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/movies/XXX/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/fra/audio4.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("French");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}



#ifdef ABR_BYTE_RANGE_SUPPORTED

TEST_F(DownloadReceiverTest, downloadAssetWithByteRangeFreshSession) {
    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000)   << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,0)         << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000)   << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}





TEST_F(DownloadReceiverTest, downloadAssetWithByteRangeFreshSessionWithRedirection) {
    using namespace abr::mocks;

    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("http://unittest/movies/", "");


    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) <<  HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) <<  HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) <<  HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) <<  HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        ChangeUrlBuilderState(helper.builder, "http://redirected.unittest2/movies/", "?tokenB", false) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/master.m3u8?tokenB", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/variant.m3u8?tokenB", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/movie_part2.ts?tokenB", Segment) <<  HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/movie_part2.ts?tokenB", Segment) <<  HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/movie_part2.ts?tokenB", Segment) <<  HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/movie_part2.ts?tokenB", Segment) <<  HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}




TEST_F(DownloadReceiverTest, downloadAssetWithByteRangeResumeSession) {
    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("/media/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("/media/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@0\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@3750000\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@7500000\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@11250000\n" <<

        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("/media/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}




#endif






#endif


}//network_tests

}// abr
