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
 * $Id: HlsVodPositioningTests.cpp 9995 2014-07-23 09:48:57Z casadoma $
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "HlsVodPositioningTests.h"

namespace abr {
namespace network_tests {

static const char masterPlaylist[] = 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";

static const char masterPlaylistName[] = "http://unittest/master.m3u8";

static const char mediaPlaylist[] = 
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
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXT-X-ENDLIST\n";

static const char mediaPlaylistName[] = "http://unittest/variant.m3u8";

static const char *segmentNames[] = {
    "http://unittest/1.ts",
    "http://unittest/2.ts",
    "http://unittest/3.ts",
    "http://unittest/4.ts",
    "http://unittest/5.ts",
    "http://unittest/6.ts"
};

static const int segmentNameCount = sizeof(segmentNames) / sizeof(segmentNames[0]);
static const BitsPerSecond contentRate = 1000000;
static const BitsPerSecond transferRate = contentRate;
static const DurationMs segmentDuration = 10000;
static const DurationMs assetDuration = segmentNameCount * segmentDuration;

void HlsVodPositioningTests::SetUp() {
    //First setup the base.
    BufferReceiverNetworkInteractionTest::SetUp();
    using namespace abr::mocks;
    //Record expectations ... VOD always pulls the master then the variant ... the test itself will determine which segments are pulled.
    *m_testDownloaderType << 
        DownloadRate(transferRate) <<
        ExpectationDetail(masterPlaylistName, Playlist) << masterPlaylist << 
        ExpectationDetail(mediaPlaylistName, Playlist) << mediaPlaylist;
}

void HlsVodPositioningTests::executeTest(const int startSegmentIndex, const int seekPosition) {
    using namespace abr::mocks;
    //Finish recording expectations ... this will play the entire asset
    for(int x=startSegmentIndex;x<segmentNameCount;++x) {
        *m_testDownloaderType << 
            ExpectationDetail(segmentNames[x], Segment);
        static const int pieceCount = 4;
        for(int y=0;y<pieceCount;++y) {
            *m_testDownloaderType << RepresentativeSegmentData(contentRate, segmentDuration / pieceCount);
        }
        //2 segments after starting, delivery will start
        if(startSegmentIndex < segmentNameCount - 2) {
            if(x == startSegmentIndex + 1) {
                *m_testDownloaderType << DelivererBurstPoint(1000);
            }
        } else {
            //the start is close to the end
            *m_testDownloaderType << DelivererBurstPoint(1000);
        }
    }
    *m_testDownloaderType <<
        DownloadFromExpectations::End();

    if(HasFatalFailure()) return; // abort test if there is a fatal error setting up expectations

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string(masterPlaylistName), seekPosition, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    //The attained seek position will still be valid even after consumption has stopped so check it is as expected.
    EXPECT_EQ(startSegmentIndex * segmentDuration, m_bufferReceiver->getAttainedSeekPosition(clipping));
    if(seekPosition < 0) {
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);
    } else if(seekPosition >= assetDuration) {
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
    } else {
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    }
    
    m_bufferReceiver->shutdown();
    
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}

TEST_F(HlsVodPositioningTests, seekStart) {
    executeTest(0, 0);
}

TEST_F(HlsVodPositioningTests, seekBeforeStart) {
    executeTest(0, segmentDuration * -2);
}

TEST_F(HlsVodPositioningTests, seekHalfWay) {
    executeTest(3, assetDuration / 2);
}

TEST_F(HlsVodPositioningTests, seekNotOnSegmentBoundary) {
    executeTest(3, assetDuration / 2 + segmentDuration / 2);
}

TEST_F(HlsVodPositioningTests, seekToEnd) {
    executeTest(5, assetDuration);
}

TEST_F(HlsVodPositioningTests, seekBeyondEnd) {
    executeTest(5, assetDuration + segmentDuration);
}

TEST_F(HlsVodReloadRequiredTests, DoNotReloadVODWithEndListTag) {

    using namespace abr::mocks;
    struct EndOfAssetObserver: IEndOfAssetObserver{
        void handleEndOfAssetDownload() {
            LOG_MESSAGE("Received en of Asset.");
            m_endOfAssetReceived = true;
        }
        Primitive<bool,false> m_endOfAssetReceived;
    };

    m_observableCallbacksHandler.m_EnOfAssetObserver.reset(static_cast<IEndOfAssetObserver*>(new EndOfAssetObserver()));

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
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXT-X-ENDLIST\n"<<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    
    m_bufferReceiver->shutdown();
    
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_TRUE(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_endOfAssetReceived);

}


TEST_F(HlsVodReloadRequiredTests, ReviewBufferDoesNotExpireWithVODAsset ) {

    using namespace abr::mocks;


    struct ReviewBufferExpiringObserver: IReviewBufferExpiringObserver{
        void handleReviewBufferExpiring(const unsigned long expiringInMs) {
            LOG_MESSAGE("Received ReviewBufferExpiring .");
            m_reviewBufferExpiringReceived = true;
        }
        Primitive<bool,false> m_reviewBufferExpiringReceived;
    };
    m_observableCallbacksHandler.m_ReviewBufferObserver.reset(static_cast<IReviewBufferExpiringObserver*>(new ReviewBufferExpiringObserver()));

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
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n" <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(10000) <<
        SetDeliveryMode(ABR_DELIVERY_MODE_PAUSED) <<
        TimeFromNow(30000) <<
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
            "6.ts\n" <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
                            TimeFromNow(9000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
                            TimeFromNow(2*60*1000) <<
        SetDeliveryMode(ABR_DELIVERY_MODE_DELIVERING) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    
    m_bufferReceiver->shutdown();
    
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(static_cast<ReviewBufferExpiringObserver*>(m_observableCallbacksHandler.m_ReviewBufferObserver.get())->m_reviewBufferExpiringReceived);

}

TEST_F(HlsVodReloadRequiredTests, DoNotReloadWithEndListTagAtTheEnd ) {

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
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        TimeFromNow(10000) <<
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
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(100000, 10000) <<
        DownloadFromExpectations::End();

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    
    m_bufferReceiver->shutdown();
    
    EXPECT_TRUE(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_endOfAssetReceived);
    EXPECT_EQ(static_cast<EndOfAssetObserver*>(m_observableCallbacksHandler.m_EnOfAssetObserver.get())->m_times,1U);

}


TEST_F(HlsVodReloadRequiredTests,  PlayManifestNotFoundInLowestBandWidth) {
    using namespace abr::mocks;

    struct SleeperObserver: public ISleeperObserver {
        SleeperObserver(ObservableSleeper& observable,BufferReceiverNetworkInteractionTest& test):
            ISleeperObserver(observable), self(test) {
        }
        bool sleep(const unsigned long timeoutMs) {
            return self.sleep(timeoutMs);
        }
        BufferReceiverNetworkInteractionTest& self;
    };

    porting::auto_ptr<ISleeperObserver> observer(static_cast<ISleeperObserver*>(new SleeperObserver(m_sleeper,*this)));


    struct ContentRetrievalErrorObserver : public IContentRetrievalErrorObserver {
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) {
            return ABR_RETRY;
        }
    };

    m_observableCallbacksHandler.m_ContentRetrievalErrorObserver.reset(static_cast<IContentRetrievalErrorObserver*>(new ContentRetrievalErrorObserver()));

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=500000,RESOLUTION=1280x720\n"
            "500.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
            "1000.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "2000.m3u8\n" <<
        ExpectationDetail("http://unittest/500.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "500/1.ts\n"
            "#EXTINF:10,\n"
            "500/2.ts\n"
            "#EXTINF:10,\n"
            "500/3.ts\n"
            "#EXTINF:10,\n"
            "500/4.ts\n"
            "#EXTINF:10,\n"
            "500/5.ts\n"
            "#EXTINF:10,\n"
            "500/6.ts\n"
            "#EXTINF:10,\n"
            "500/7.ts\n"
            "#EXTINF:10,\n"
            "500/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/500/1.ts", Segment) <<
            RepresentativeSegmentData(500000, 2500) << RepresentativeSegmentData(500000, 2500) <<
            RepresentativeSegmentData(500000, 2500) << RepresentativeSegmentData(500000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/2000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "2000/1.ts\n"
            "#EXTINF:10,\n"
            "2000/2.ts\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n"
            "#EXTINF:10,\n"
            "2000/5.ts\n"
            "#EXTINF:10,\n"
            "2000/6.ts\n"
            "#EXTINF:10,\n"
            "2000/7.ts\n"
            "#EXTINF:10,\n"
            "2000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/2000/2.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/2000/3.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DownloadRate(1700000) <<
        ExpectationDetail("http://unittest/2000/4.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<

        Repeat(5) <<
            ExpectationDetail("http://unittest/1000.m3u8", DownloadError) << ErrorCode(ABR_DOWNLOAD_TIMEOUT) <<
        RepeatEnd() <<
            ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-PLAYLIST-TYPE:VOD\n"
                "#EXT-X-MEDIA-SEQUENCE:1\n"
                "#EXTINF:10,\n"
                "1000/1.ts\n"
                "#EXTINF:10,\n"
                "1000/2.ts\n"
                "#EXTINF:10,\n"
                "1000/3.ts\n"
                "#EXTINF:10,\n"
                "1000/4.ts\n"
                "#EXTINF:10,\n"
                "1000/5.ts\n"
                "#EXTINF:10,\n"
                "1000/6.ts\n"
                "#EXTINF:10,\n"
                "1000/7.ts\n"
                "#EXTINF:10,\n"
                "1000/8.ts\n"
                "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/1000/5.ts", Segment) <<
            RepresentativeSegmentData(1000000, 2500) << RepresentativeSegmentData(1000000, 2500) <<
            RepresentativeSegmentData(1000000, 2500) << RepresentativeSegmentData(1000000, 2500) <<
        DownloadFromExpectations::End()
        );


    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(0, m_chunkPreprocessor->missingChunks());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}






} //namespace network_tests
} //namespace abr

#endif

