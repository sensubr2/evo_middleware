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
 * $Id: BufferReceiverTest.cpp 9995 2014-07-23 09:48:57Z casadoma $
 */

#include "BufferReceiverTest.h"
#include "TestUrlBuilder.h"

namespace abr {
namespace network_tests {


ISleeperObserver::ISleeperObserver(ObservableSleeper& observable): m_observable(observable) {
    m_observable.attachObserver(this);
}

ISleeperObserver::~ISleeperObserver() {
     m_observable.detachCurrentObserver();
}

void noop(const abr::porting::vector<ABR_SUBCHANNEL_DETAIL> &) {
}

template<bool Highest, bool Lowest>
struct Filter : public abr::test::BufferReceiverCallbackHandler {
    virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs) {
        unsigned int lowestBitrate = 0;
        unsigned int highestBitrate = 0;
        int lowestEntry = -1;
        int highestEntry = -1;

        for(int i = 0; i < subchanCollectionSize; ++i) {
            if(subchanCollection[i]._bitrate > highestBitrate || highestEntry < 0) {
                highestBitrate = subchanCollection[i]._bitrate;
                highestEntry = i;
            }
            if(subchanCollection[i]._bitrate < lowestBitrate || lowestEntry < 0) {
                lowestBitrate = subchanCollection[i]._bitrate;
                lowestEntry = i;
            }
        }

        if(Highest && (highestEntry >= 0)) {
            subchanCollection[highestEntry]._canBeSelected = IGNORE_SUBCHANNEL;
            LOG_LOW("Filtering entry " + abr::porting::lexical_cast<abr::porting::string>(highestEntry)
                    + " bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchanCollection[highestEntry]._bitrate));
        }
        if(Lowest && (lowestEntry >= 0)) {
            subchanCollection[lowestEntry]._canBeSelected = IGNORE_SUBCHANNEL;
            LOG_LOW("Filtering entry " + abr::porting::lexical_cast<abr::porting::string>(lowestEntry)
                    + " bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchanCollection[lowestEntry]._bitrate));
        }
    }
};

void addThreeSubchannels(abr::porting::vector<ABR_SUBCHANNEL_DETAIL> &subs) {
    subs.clear();
    for(int x=1;x<=3;++x) {
        ABR_SUBCHANNEL_DETAIL d;
        d._bitrate = x*1000;
        d._canBeSelected = USE_SUBCHANNEL;
        d._verticalRes = d._horizontalRes = 0;
        subs.push_back(d);
    }
}

void addThreeSubchannelsReversed(abr::porting::vector<ABR_SUBCHANNEL_DETAIL> &subs) {
    subs.clear();
    for(int x=3;x>=1;--x) {
        ABR_SUBCHANNEL_DETAIL d;
        d._bitrate = x*1000;
        d._canBeSelected = USE_SUBCHANNEL;
        d._verticalRes = d._horizontalRes = 0;
        subs.push_back(d);
    }
}

void addThreeSubchannelsMixed(abr::porting::vector<ABR_SUBCHANNEL_DETAIL> &subs) {
    subs.clear();
    unsigned int bitrates[] = { 2000, 3000, 1000 };
    for(size_t x=0;x<(sizeof(bitrates)/sizeof(bitrates[0]));++x) {
        ABR_SUBCHANNEL_DETAIL d;
        d._bitrate = bitrates[x];
        d._canBeSelected = USE_SUBCHANNEL;
        d._verticalRes = d._horizontalRes = 0;
        subs.push_back(d);
    }
}

// Used to modify the session configuration
struct ModifiedConfigTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {

    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config) {
        config._afterChangeTuneTimeMs = 600;
        LOG_MESSAGE("Setting config._afterChangeTuneTimeMs to 600");
    }
    struct ObservableCallbacks : public ObservableEndOfAssetCallbackHandler,
                                 public ObservableReviewBufferExpiringCallbackHandler {
    };
    abr::BaseSystemCounter &replaceStubSystemCounter() {
        //Drop the system counter into the callbacks to allow statistic reporting
        m_observableCallbacksHandler.setSystemCounter(*m_testDownloaderType);
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_observableCallbacksHandler;
    }
    protected:
    ObservableCallbacks m_observableCallbacksHandler;
};

TEST_F(BufferReceiverTest, subchannelFilteringCheck) {
    abr::porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels;
    m_sessionConfig._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    abr::test::BufferReceiverCallbackHandler receiverCallback;
    Filter<true, false> filterHighest; // ignores highest bitrate
    Filter<true, true> filterHighestAndLowest; // ignores highest and lowest bitrate
    //nothing filtered, return false
    addThreeSubchannels(subchannels);
    LOG_LOW("Ordered, no Filtering");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, receiverCallback, *m_bandwidthPolicy, 1));
    //top rate filtered, return true
    addThreeSubchannels(subchannels);
    LOG_LOW("Ordered, Filtering highest");
    EXPECT_TRUE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighest, *m_bandwidthPolicy, 1));
    //top and bottom filtered, return false
    addThreeSubchannels(subchannels);
    LOG_LOW("Ordered, Filtering highest and lowest");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighestAndLowest, *m_bandwidthPolicy, 1));

    //Reverse order of subchannels, check filtering is the same
    addThreeSubchannelsReversed(subchannels);
    LOG_LOW("Reversed, no Filtering");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, receiverCallback, *m_bandwidthPolicy, 1));
    //top rate filtered, return true
    addThreeSubchannelsReversed(subchannels);
    LOG_LOW("Reversed, Filtering highest");
    EXPECT_TRUE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighest, *m_bandwidthPolicy, 1));
    //top and bottom filtered, return false
    addThreeSubchannelsReversed(subchannels);
    LOG_LOW("Reversed, Filtering highest and lowest");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighestAndLowest, *m_bandwidthPolicy, 1));

    //Once more with the highest bitrate in the middle, check filtering is the same
    addThreeSubchannelsMixed(subchannels);
    LOG_LOW("Mixed, no Filtering");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, receiverCallback, *m_bandwidthPolicy, 1));
    //top rate filtered, return true
    addThreeSubchannelsMixed(subchannels);
    LOG_LOW("Mixed, Filtering highest");
    EXPECT_TRUE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighest, *m_bandwidthPolicy, 1));
    //top and bottom filtered, return false
    addThreeSubchannelsMixed(subchannels);
    LOG_LOW("Mixed, Filtering highest and lowest");
    EXPECT_FALSE(abr::triggerSubchannelRefreshCallback(10000, subchannels, &noop, filterHighestAndLowest, *m_bandwidthPolicy, 1));
    m_bufferReceiver->shutdown();

}

TEST_F(BufferReceiverTest, basicThreadLifetime) {
    m_bufferReceiver->setChannel(abr::porting::string(""), 0, ABR_POSITION_START_POINT, true);
    m_deliveryQueue.setDeliveryStatus(ABR_STATUS_MALFORMED_URI);
    m_bufferReceiver->start();
    m_callbacks.waitOnStatusNotification(ABR_STATUS_MALFORMED_URI);
    m_bufferReceiver->shutdown();

}

TEST_F(BufferReceiverNetworkErrorTest, ptrFileNormal) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 50 x 5s segments, tune to live point, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "D4-105 5000 50\r\n"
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
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000105.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000106.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000107.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000108.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/00000109.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/0000010A.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/0000010B.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/0000010C.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/0000010D.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkErrorTest, ptrFileReviewBufferStart) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 50 x 5s segments, tune to review buffer start, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "D2-103 5000 50\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" << 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/100/000000D2.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        DelivererBurstPoint(1000) << 
        ExpectationDetail("http://unittest/100/000000D3.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/000000D4.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/000000D5.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D6.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D7.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D8.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D9.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DA.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DB.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DC.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DD.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DE.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DF.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000E0.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_REVIEW_BUFFER_START, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkErrorTest, ptrFileReviewBufferStartErrorOnFirstDownload) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 50 x 5s segments, tune to review buffer start, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        // failure to download pointer file should not change the tune point - seek is retried
        Repeat(5) <<
            ExpectationDetail("http://unittest/latest.ptr", DownloadError) << ErrorCode(ABR_DOWNLOAD_NETWORK_UNAVAILABLE) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "D2-103 5000 50\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" << 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/100/000000D2.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        DelivererBurstPoint(1000) << 
        ExpectationDetail("http://unittest/100/000000D3.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/000000D4.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/000000D5.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D6.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D7.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D8.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000D9.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DA.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DB.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DC.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DD.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DE.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000DF.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/100/000000E0.ts", Segment) << 
            RepresentativeSegmentData(100000, 5000) <<
            // Stop retries before end of test so no missing chunk is published
            SetRetryAction(this, ABR_DONT_RETRY) << 
        DownloadFromExpectations::End()
        );

    // This test needs to retry downloads at the start
    setRetryAction(ABR_RETRY);

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_REVIEW_BUFFER_START, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkErrorTest, ptrFileAheadOfLive) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 4 x 5s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) <<
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-104 5000 5\r\n"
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
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<

        Repeat(21) <<
            ExpectationDetail("http://unittest/100/00000105.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<

        ExpectationDetail("http://unittest/latest.ptr", Playlist) <<
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-105 5000 5\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" <<
        ExpectationDetail("http://unittest/100/00000105.ts", Segment) <<
            MissingSegmentData() <<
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
}


TEST_F(BufferReceiverNetworkErrorTest, ptrFileNoNetwork) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 4 x 5s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        // failure to download pointer file should not change the chunk missing isFirst status
        Repeat(5) <<
            ExpectationDetail("http://unittest/latest.ptr", DownloadError) << ErrorCode(ABR_DOWNLOAD_NETWORK_UNAVAILABLE) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) <<
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "100-104 5000 5\r\n"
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
        ExpectationDetail("http://unittest/100/00000103.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
        ExpectationDetail("http://unittest/100/00000104.ts", Segment) <<
            RepresentativeSegmentData(100000, 5000) <<
            
        // missing chunk is not marked as being the first segment
        Repeat(2) <<
        ExpectationDetail("http://unittest/100/00000105.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_NETWORK_UNAVAILABLE) <<
            MissingSegmentData() <<
            TimeFromNow(1000) <<
        RepeatEnd() <<

        Repeat(5) <<
            ExpectationDetail("http://unittest/latest.ptr", DownloadError) << ErrorCode(ABR_DOWNLOAD_NETWORK_UNAVAILABLE) <<
                TimeFromNow(500) <<
        RepeatEnd() <<
        
        ExpectationDetail("http://unittest/latest.ptr", Playlist) <<
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "107-10B 5000 5\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" <<
        ExpectationDetail("http://unittest/100/00000107.ts", Segment) <<
            MissingSegmentData() <<
            RepresentativeSegmentData(100000, 5000) <<
            // Stop retries before end of test so no missing chunk is published
            SetRetryAction(this, ABR_DONT_RETRY) << 
        DownloadFromExpectations::End()
    );
    
    // This test needs to retry downloads at the start
    setRetryAction(ABR_RETRY);

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_END_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 1);
}

TEST_F(BufferReceiverNetworkInteractionTest, bandwidthBelowLowestSC) {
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}


TEST_F(BufferReceiverQuerySourceUriNoPSITest, ptrFileQuerySourceUriNoChunksDownloaded) {
    using namespace abr::mocks;
    //Record expectations ... ptr playlist containing 50 x 5s segments, query source info, no chunks downloaded
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/latest.ptr", Playlist) << 
            "1.1\r\n"
            "UnitTest/5.9.0.0/1234\r\n"
            "Live\r\n"
            "D4-105 5000 50\r\n"
            "0\r\n"
            "Tes, 12 Mon 3456 78:90:12 GMT 1234 5678\r\n"
            "\r\n"
            "100 100 640 480\r\n" <<
        DownloadFromExpectations::End()
        );


    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/latest.ptr"), 0, ABR_POSITION_END_POINT, true, Chunk::NOT_DELIVER);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

TEST_F(BufferReceiverQuerySourceUriNoPSITest, hlsQuerySourceUriNoChunksDownloaded) {
    using namespace abr::mocks;
    //Record expectations ... master playlist, query source info, no chunks downloaded
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true, Chunk::NOT_DELIVER);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, masterPlaylistOkForVod) {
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
        ExpectationDetail("http://unittest/2.ts", Segment) << "it's still magic so carry on" <<
        ExpectationDetail("http://unittest/3.ts", Segment) << "Look! More magic!" <<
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, masterPlaylistOkForLive) {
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, doNotFlushWhenMadeToWaitForManifestChange) {
    using namespace abr::mocks;

    //Tune to live channel, on the next reload of the manifest nothing will change.
    //On the final reload the manifest will change, and the segment that we should have been on will now be gone. We will not re-tune,
    //we will simply reposition ourselves at the end of the review buffer (as close as possible to where we would like to be.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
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
        DownloadFromExpectations::End()
    );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_chunkPreprocessor->wasBufferFlushedDuringPlayback());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());


}

TEST_F(BufferReceiverNetworkInteractionTest, livePlaylistAcquisitionInConstrainedEnvironment) {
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, varyBandwidthForLive) {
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
            "2000/1.ts\n"
            "#EXTINF:10,\n"
            "2000/2.ts\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/2.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) << 
            "#EXTM3U\n"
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
            "3000/7.ts\n" <<
        ExpectationDetail("http://unittest/3000/3.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/3000/4.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(2000000) <<
        ExpectationDetail("http://unittest/3000/5.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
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
            "2000/8.ts\n" <<
        ExpectationDetail("http://unittest/2000/6.ts", Segment) <<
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, dontMoveOnTooSoon) {
    using namespace abr::mocks;
    
    // First test the scenario that will allow us to timeout multiple times, before finally successfully downloading the segment
    // Secondly, test the scenario where we must move on after too many retries.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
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
        ExpectationDetail("http://unittest/3.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<

        Repeat(8) <<
            ExpectationDetail("http://unittest/4.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<

        ExpectationDetail("http://unittest/4.ts", Segment) << 
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) << TimeFromNow(15000) <<

        DownloadFromExpectations::End()
    );


    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}


TEST_F(BufferReceiverNetworkInteractionTest, moveOnEventually) {
    using namespace abr::mocks;

    // First test the scenario that will allow us to timeout multiple times, before finally successfully downloading the segment
    // Secondly, test the scenario where we must move on after too many retries.

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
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
            DelivererBurstPoint(0) <<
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
            "5.ts\n" <<

        Repeat(19) <<
            ExpectationDetail("http://unittest/5.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
            TimeFromNow(1000) <<
        RepeatEnd() <<

        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODTwoSubtitlesMediaSelected) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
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
         // TS download triggers refreshStreams, subtitles enabled
         ExpectationDetail("http://unittest/eng/a.m3u8", Playlist) << 
             "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "subtitleSegment1.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment2.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment3.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment4.vtt\n"

            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/fra/a.m3u8", Playlist) << 
             "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "subtitleSegment1.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment2.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment3.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment4.vtt\n"

            "#EXT-X-ENDLIST\n" <<
        // Download subtitles for previous TS and for the next one
        ExpectationDetail("http://unittest/eng/subtitleSegment1.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/eng/subtitleSegment2.vtt", TextSegment)  << RepresentativeSegmentData(3000, 10000) <<
        // Download subtitles for previous TS and for the next one
        ExpectationDetail("http://unittest/fra/subtitleSegment1.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment2.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << "it's still magic so carry on" <<
        // Downlaod subtitles and then video
        ExpectationDetail("http://unittest/eng/subtitleSegment3.vtt", TextSegment)  << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment3.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << "Look! More magic!" <<
        // Download last subtitles and last video segment
        ExpectationDetail("http://unittest/eng/subtitleSegment4.vtt", TextSegment)  << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment4.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) << "And here's the end of the asset" <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, MultipleAudio_BasicTest) {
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
         DownloadRate(3000000) <<
         ExpectationDetail("http://unittest/1.ts", Segment) << "segment data is not required because this is magic mock stuff" <<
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
        ExpectationDetail("http://unittest/fra/audio2.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
 
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << "it's still magic so carry on" <<
        // Downlaod subtitles and then video
        ExpectationDetail("http://unittest/fra/audio3.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << "Look! More magic!" <<
        // Download last subtitles and last video segment
        ExpectationDetail("http://unittest/fra/audio4.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
       ExpectationDetail("http://unittest/4.ts", Segment) << "And here's the end of the asset" <<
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

TEST_F(BufferReceiverNetworkInteractionTest, MultipleAudio_SelectAudioWithNoUri) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\"\n"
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
         DownloadRate(3000000) <<
         ExpectationDetail("http://unittest/1.ts", Segment) << "segment data is not required because this is magic mock stuff" <<
       DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << "it's still magic so carry on" <<
        // Downlaod subtitles and then video
        ExpectationDetail("http://unittest/3.ts", Segment) << "Look! More magic!" <<
        // Download last subtitles and last video segment
       ExpectationDetail("http://unittest/4.ts", Segment) << "And here's the end of the asset" <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("English");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_seek) {

    using namespace abr::mocks;
    trick_mode::TrickModeConfiguration trickMode;

    ASSERT_NO_FATAL_FAILURE(*m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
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
            "8.ts\n"
            "#EXT-X-ENDLIST" <<
        ExpectationDetail("http://unittest/1.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/fra/a.m3u8", Playlist) << 
             "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "subtitleSegment1.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment2.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment3.vtt\n"
            "#EXTINF:10,\n"
            "subtitleSegment4.vtt\n"

            "#EXT-X-ENDLIST\n" <<
        ExpectationDetail("http://unittest/fra/subtitleSegment1.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<

        ExpectationDetail("http://unittest/fra/subtitleSegment2.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<

        ExpectationDetail("http://unittest/fra/subtitleSegment3.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        
        ExpectationDetail("http://unittest/fra/subtitleSegment4.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
    //  Seeking back to start point  
        Seek(0,ABR_POSITION_START_POINT,true,trickMode) <<
 
        ExpectationDetail("http://unittest/fra/subtitleSegment1.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/1.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment2.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment3.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment4.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
    // Seeking to 10 seconds in
        Seek(10000,ABR_POSITION_START_POINT,true,trickMode) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment2.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment3.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/fra/subtitleSegment4.vtt", TextSegment) << RepresentativeSegmentData(3000, 10000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) <<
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

    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODHLSShouldDownloadSubtitlesIfExist) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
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
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXT-X-ENDLIST" <<

        DownloadRate(3000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:30\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:30,\n"
            "subs1.webvtt\n"
            "#EXTINF:30,\n"
            "subs2.webvtt\n"
            "#EXTINF:30,\n"
            "subs3.webvtt\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/eng/subs1.webvtt", TextSegment) << RepresentativeSegmentData(9000, 30000)<< "this is a subtitle file"<<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        ExpectationDetail("http://unittest/eng/subs2.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_LiveHLSShouldDownloadSubtitlesIfExist) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "5.ts\n"<<

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n" <<

        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/eng/subs4.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        
        ExpectationDetail("http://unittest/eng/subs5.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
 
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"    <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"  <<

        ExpectationDetail("http://unittest/eng/subs6.webvtt", TextSegment) << "this is a subtitle file"<<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
 
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "7.ts\n"   <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"
            "#EXTINF:10,\n"
            "subs7.webvtt\n"  <<

        ExpectationDetail("http://unittest/eng/subs7.webvtt", TextSegment) << "this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}

TEST_F(BufferReceiverNetworkInteractionTest, MultipleAudio_LiveHLSShouldDownloadAudioIfSelected) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,AUDIO=\"audio\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "5.ts\n"<<

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/a.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n" <<

        ExpectationDetail("http://unittest/eng/audio3.aac", TextSegment) <<"this is an audio file"<<
        ExpectationDetail("http://unittest/eng/audio4.aac", TextSegment) <<"this is an audio file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        
        ExpectationDetail("http://unittest/eng/audio5.aac", TextSegment) <<"this is an audio file"<<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
 
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"    <<

        ExpectationDetail("http://unittest/eng/a.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n" 
            "#EXTINF:10,\n"
            "audio6.aac\n" <<


        ExpectationDetail("http://unittest/eng/audio6.aac", TextSegment) << "this is an audio file"<<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
 
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "7.ts\n"   <<

        ExpectationDetail("http://unittest/eng/a.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n" 
            "#EXTINF:10,\n"
            "audio6.aac\n" 
            "#EXTINF:10,\n"
            "audio7.aac\n" <<


        ExpectationDetail("http://unittest/eng/audio7.aac", TextSegment) << "this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODHLSShouldDownloadSubtitleSelectedByHost) {

    using namespace abr::mocks;

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"Greek\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"gre\",URI=\"gre/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "#EXT-X-ENDLIST" <<

        DownloadRate(3000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:30\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:30,\n"
            "subs1.webvtt\n"
            "#EXTINF:30,\n"
            "subs2.webvtt\n"
            "#EXTINF:30,\n"
            "subs3.webvtt\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/eng/subs1.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs2.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("English");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_LiveHLSShouldDownloadSubtitleSelectedByHost) {

    using namespace abr::mocks;

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"Greek\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"gre\",URI=\"gre/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "5.ts\n"<<

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n" <<

        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/eng/subs4.webvtt", TextSegment) <<"this is a subtitle file"<<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/eng/subs5.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"    <<
            
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"  <<

        ExpectationDetail("http://unittest/eng/subs6.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        TimeFromNow(9000) << 

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"   <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"
            "#EXTINF:10,\n"
            "subs7.webvtt\n"  <<

        ExpectationDetail("http://unittest/eng/subs7.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("English");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}

TEST_F(BufferReceiverNetworkInteractionTest, MultipleAudio_LiveHLSShouldDownloadSubtitleAndAudioSelectedByHost) {

    using namespace abr::mocks;

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English_SUBS\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French_SUBS\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"Greek_SUBS\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"gre\",URI=\"gre/subs.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aac\",NAME=\"English_AUDIO\", DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/audio.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aac\",NAME=\"French_AUDIO\", DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/audio.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aac\",NAME=\"Greek_AUDIO\", DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"gre\",URI=\"gre/audio.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\" AUDIO=\"aac\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "5.ts\n"<<

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n" <<

        ExpectationDetail("http://unittest/gre/audio.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n" <<

        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/eng/subs4.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/gre/audio3.aac", TextSegment) <<"this is an audio file"<<
        ExpectationDetail("http://unittest/gre/audio4.aac", TextSegment) <<"this is an audio file"<<

        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittest/eng/subs5.webvtt", TextSegment) <<"this is a subtitle file"<<
       ExpectationDetail("http://unittest/gre/audio5.aac", TextSegment) <<"this is a subtitle file"<<

        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"    <<
            
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"  <<

                    ExpectationDetail("http://unittest/gre/audio.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n"             
            "#EXTINF:10,\n"
            "audio6.aac\n" <<
        ExpectationDetail("http://unittest/eng/subs6.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/gre/audio6.aac", TextSegment) <<"this is an audio file"<<

        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        TimeFromNow(9000) << 

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"   <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"
            "#EXTINF:10,\n"
            "subs7.webvtt\n"  <<

        ExpectationDetail("http://unittest/gre/audio.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXTINF:10,\n"
            "audio5.aac\n"             
            "#EXTINF:10,\n"
            "audio6.aac\n" 
            "#EXTINF:10,\n"
            "audio7.aac\n" <<

        ExpectationDetail("http://unittest/eng/subs7.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/gre/audio7.aac", TextSegment) <<"this is an audio file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("English_SUBS");
    m_chunkPreprocessor->setSelectedExtMediaName("Greek_AUDIO");

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}



TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODHLSWebVttShouldBeDownloadedIfMissingSegment) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "#EXTINF:10,\n"
            "5.ts\n"  //  missing chunk
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXT-X-ENDLIST" <<

        DownloadRate(3000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:30\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:30,\n"
            "subs1.webvtt\n"
            "#EXTINF:30,\n"
            "subs2.webvtt\n"
            "#EXTINF:30,\n"
            "subs3.webvtt\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/eng/subs1.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs2.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 

        ExpectationDetail("http://unittest/5.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
            TimeFromNow(1000) <<

        ExpectationDetail("http://unittest/6.ts", Segment)
            << MissingSegmentData()
            << RepresentativeSegmentData(1000000, 10000) <<
            
        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(9000) << 
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_LiveHLSWebVttShouldBeDownloadedIfMissingSegment) {

    using namespace abr::mocks;

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
            DownloadRate(100000000) <<
            ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
                "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
                "1000.m3u8\n"<<
            ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
                "4.ts\n"    // missing chunk
                "#EXTINF:10,\n"
                "5.ts\n" <<
            DownloadRate(3000000) <<
            ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
            DelivererBurstPoint(10) <<
            // TS download triggers refreshStreams, subtitles enabled
            ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-VERSION:3\n"
                "#EXT-X-MEDIA-SEQUENCE:1\n"
                "#EXTINF:10,\n"
                "subs1.webvtt\n"
                "#EXTINF:10,\n"
                "subs2.webvtt\n"
                "#EXTINF:10,\n"
                "subs3.webvtt\n"
                "#EXTINF:10,\n"
                "subs4.webvtt\n"
                "#EXTINF:10,\n"
                "subs5.webvtt\n" <<
            ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
            TimeFromNow(1000) <<
            ExpectationDetail("http://unittest/eng/subs4.webvtt", TextSegment) <<"this is a subtitle file"<<
            ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
            TimeFromNow(1000) <<
            ExpectationDetail("http://unittest/eng/subs5.webvtt", TextSegment) <<"this is a subtitle file"<<
            ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
            TimeFromNow(1000) <<
            ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
                "6.ts\n"    <<
            ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-VERSION:3\n"
                "#EXT-X-MEDIA-SEQUENCE:2\n"
                "#EXTINF:10,\n"
                "subs2.webvtt\n"
                "#EXTINF:10,\n"
                "subs3.webvtt\n"
                "#EXTINF:10,\n"
                "subs4.webvtt\n"
                "#EXTINF:10,\n"
                "subs5.webvtt\n"
                "#EXTINF:10,\n"
                "subs6.webvtt\n" <<
            ExpectationDetail("http://unittest/eng/subs6.webvtt", TextSegment) <<"this is a subtitle file"<<

            Repeat(5) <<
                ExpectationDetail("http://unittest/6.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
            RepeatEnd() <<

            ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-VERSION:3\n"
                "#EXT-X-MEDIA-SEQUENCE:2\n"
                "#EXTINF:10,\n"
                "subs2.webvtt\n"
                "#EXTINF:10,\n"
                "subs3.webvtt\n"
                "#EXTINF:10,\n"
                "subs4.webvtt\n"
                "#EXTINF:10,\n"
                "subs5.webvtt\n"
                "#EXTINF:10,\n"
                "subs6.webvtt\n" <<

            Repeat(5) <<
                ExpectationDetail("http://unittest/6.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
            RepeatEnd() <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n" <<

        Repeat(5) <<
            ExpectationDetail("http://unittest/6.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "subs2.webvtt\n"
            "#EXTINF:10,\n"
            "subs3.webvtt\n"
            "#EXTINF:10,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n" <<

        Repeat(2) <<
            ExpectationDetail("http://unittest/6.ts", DownloadError) << ErrorCode(ABR_DOWNLOAD_OBJECT_NOT_FOUND) <<
                TimeFromNow(1000) <<
        RepeatEnd() <<

            ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
                "6.ts\n"
                "#EXTINF:10,\n"
                "7.ts\n"    <<

            ExpectationDetail("http://unittest/7.ts", Segment)
                << MissingSegmentData()
                << RepresentativeSegmentData(1000000, 10000) <<
            TimeFromNow(9000) <<
            ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
                "7.ts\n"
                "#EXTINF:10,\n"
                "8.ts\n"   <<
            ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
                "#EXTM3U\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-VERSION:4\n"
                "#EXT-X-MEDIA-SEQUENCE:4\n"
                "#EXTINF:10,\n"
                "subs4.webvtt\n"
                "#EXTINF:10,\n"
                "subs5.webvtt\n"
                "#EXTINF:10,\n"
                "subs6.webvtt\n"
                "#EXTINF:10,\n"
                "subs7.webvtt\n"
                "#EXTINF:10,\n"
                "subs8.webvtt\n"<<
            ExpectationDetail("http://unittest/eng/subs7.webvtt", TextSegment) <<"this is a subtitle file"<<
            ExpectationDetail("http://unittest/eng/subs8.webvtt", TextSegment) <<"this is a subtitle file"<<
            ExpectationDetail("http://unittest/8.ts", Segment) <<
                RepresentativeSegmentData(1000000, 10000) <<
            DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODHLSSubsWithBiggerDurationThanSegments) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "#EXT-X-ENDLIST" <<

        DownloadRate(3000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:40\n"  // bigger duration than 3 segments
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:30,\n"
            "subs1.webvtt\n"
            "#EXTINF:30,\n"
            "subs2.webvtt\n"
            "#EXTINF:30,\n"
            "subs3.webvtt\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/eng/subs1.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs2.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_LiveHLSIfSubsWithDifferentDurationThanSegments) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n" // time 0
            "#EXTINF:10,\n"
            "2.ts\n" // time 10
            "#EXTINF:10,\n"
            "3.ts\n" // time 20
            "#EXTINF:5,\n"
            "4.ts\n" // time 30
            "#EXTINF:5,\n"
            "5.ts\n"<<  // time 35

        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "subs1.webvtt\n" // time 0
            "#EXTINF:5,\n"
            "subs2.webvtt\n" // time 10
            "#EXTINF:5,\n"
            "subs3.webvtt\n" // time 15
            "#EXTINF:5,\n"
            "subs4.webvtt\n" // time 20
            "#EXTINF:10,\n"
            "subs5.webvtt\n" // time 25
            "#EXTINF:10,\n"
            "subs6.webvtt\n" << // time 35

        ExpectationDetail("http://unittest/eng/subs4.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/eng/subs5.webvtt", TextSegment) <<"this is a subtitle file"<<
        
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        
        TimeFromNow(5000) << 

        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        TimeFromNow(5000) << 

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"    <<
            
        ExpectationDetail("http://unittest/eng/subs6.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        TimeFromNow(10000) << 
        
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n" 
            "#EXTINF:5,\n"
            "7.ts\n"   <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "subs3.webvtt\n"
            "#EXTINF:5,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"
            "#EXTINF:5,\n"
            "subs7.webvtt\n"  <<
            
        ExpectationDetail("http://unittest/eng/subs7.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        TimeFromNow(5000) << 
        
        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n" 
            "#EXTINF:5,\n"
            "7.ts\n" 
            "#EXTINF:5,\n"
            "8.ts\n"  <<

        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "subs4.webvtt\n"
            "#EXTINF:10,\n"
            "subs5.webvtt\n"
            "#EXTINF:10,\n"
            "subs6.webvtt\n"
            "#EXTINF:5,\n"
            "subs7.webvtt\n"  
            "#EXTINF:10,\n"
            "subs8.webvtt\n" 
            "#EXTINF:5,\n"
            "subs9.webvtt\n" <<

        ExpectationDetail("http://unittest/eng/subs8.webvtt", TextSegment) <<"this is a subtitle file"<<

        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<

        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}

TEST_F(BufferReceiverNetworkInteractionTest, WebVTT_VODHLSSubsWithSmallerDurationThanSegments) {

    using namespace abr::mocks;
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=YES,LANGUAGE=\"eng\",URI=\"eng/subs.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,SUBTITLES=\"subs\"\n"
            "1000.m3u8\n"<<

        ExpectationDetail("http://unittest/1000.m3u8", Playlist) <<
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
            "#EXT-X-ENDLIST" <<

        DownloadRate(3000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        // TS download triggers refreshStreams, subtitles enabled
        ExpectationDetail("http://unittest/eng/subs.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:30\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:30,\n"
            "subs1.webvtt\n"
            "#EXTINF:30,\n"
            "subs2.webvtt\n"
            "#EXTINF:30,\n"
            "subs3.webvtt\n"
            "#EXT-X-ENDLIST\n"<<

        ExpectationDetail("http://unittest/eng/subs1.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/2.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DelivererBurstPoint(10) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs2.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/4.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        
        ExpectationDetail("http://unittest/eng/subs3.webvtt", TextSegment) <<"this is a subtitle file"<<
        ExpectationDetail("http://unittest/7.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/8.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        ExpectationDetail("http://unittest/9.ts", Segment) << RepresentativeSegmentData(1000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}

unsigned long BufferReceiverInternalStateTest::getAcquiredByteCount() {

    return m_bufferReceiver->m_acquiredByteCount;
}

TEST_F(BufferReceiverInternalStateTest, AfterARetune_acquiredByteCountShouldBeReset) {

    using namespace abr::mocks;
    trick_mode::TrickModeConfiguration trickMode;

    struct AcquiredByteCountCheckerAfterGetPosition: GetAttainedPositionChecker {
        AcquiredByteCountCheckerAfterGetPosition(BufferReceiverInternalStateTest& test,abr::BufferReceiver &bufferReceiver,
                                   int pos, ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping):
            GetAttainedPositionChecker(bufferReceiver,pos,boundaryClipping),self(test){
        }

        void check() {
           GetAttainedPositionChecker::check();
           EXPECT_EQ(0U,self.getAcquiredByteCount()) << "just after retune _acquiredByteCount should be 0";

        }
        Checker* clone() const {
            return new AcquiredByteCountCheckerAfterGetPosition(self,m_bufferReceiver,m_pos,m_boundaryClipping);
        }
        BufferReceiverInternalStateTest& self;
    };

    struct AcquiredByteCountChecker : public Checker {
        AcquiredByteCountChecker(BufferReceiverInternalStateTest& test) : self(test) {

        }

        void check() {
            EXPECT_GT(self.getAcquiredByteCount(),0U) << "after running some segments and before any retune _acquiredByteCount should be greater than 0";
        }

        Checker* clone() const {
            return new AcquiredByteCountChecker(self);
        }
        BufferReceiverInternalStateTest& self;
    };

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
            "8.ts\n"
            "#EXT-X-ENDLIST" <<
        ExpectationDetail("http://unittest/1.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/2.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/3.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/4.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        AcquiredByteCountChecker(*this) <<
        Seek(0,ABR_POSITION_START_POINT,true,trickMode) <<
        AcquiredByteCountCheckerAfterGetPosition(*this,*m_bufferReceiver,0,ABR_SEEK_NOT_CLIPPED) <<
        ExpectationDetail("http://unittest/1.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/2.ts", Segment) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
                             RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/3.ts", Segment) <<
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
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

// These tests use the UnitTest specific UrlBuilderFactory to inject a TestUrlBuilder into BufferReceiver
TEST_F(BufferReceiverNetworkInteractionRetryDownloadsTest, UrlBuilder_baseUrlAndToken) {
    using namespace abr::mocks;
    // Fixed base and token will be applied to partial urls to generate expected URLs
    // simulate PCShow behaviour
    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("http://unittest", "?token");
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/test/master.m3u8?token", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittest/test/variant.m3u8?token", Playlist) << 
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
        ExpectationDetail("http://unittest/test/2.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/test/3.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/test/4.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        TimeFromNow(10000) << 
        ExpectationDetail("http://unittest/test/variant.m3u8?token", Playlist) << 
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
        ExpectationDetail("http://unittest/test/5.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("/test/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}




// Abuse of Checker interface to trigger a change of UrlBuilder base url in Expectation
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

TEST_F(BufferReceiverNetworkInteractionTest, CQ1600237_dontRemoveRedirectInfoInVODafterSubchannelChange) {
    using namespace abr::mocks;

    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken( "http://redirected.unittest2/movies", "?token");

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/master.m3u8?token", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "2000.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "3000.m3u8\n" <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000.m3u8?token", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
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
            "#EXTINF:10,\n"
            "2000/9.ts\n"
            "#EXTINF:10,\n"
            "2000/10.ts\n"
            "#EXTINF:10,\n"
            "2000/11.ts\n"
            "#EXTINF:10,\n"
            "2000/12.ts\n"
            "#EXTINF:10,\n"
            "2000/13.ts\n"
            "#EXTINF:10,\n"
            "2000/14.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/1.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000.m3u8?token", Playlist) <<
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
            "#EXTINF:10,\n"
            "3000/9.ts\n"
            "#EXTINF:10,\n"
            "3000/10.ts\n"
            "#EXTINF:10,\n"
            "3000/11.ts\n"
            "#EXTINF:10,\n"
            "3000/12.ts\n"
            "#EXTINF:10,\n"
            "3000/13.ts\n"
            "#EXTINF:10,\n"
            "3000/14.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/2.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        TimeFromNow(4000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/3.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        TimeFromNow(4000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/4.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        DownloadRate(250000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/5.ts?token", Segment) << RepresentativeSegmentData(250000, 4000) <<
        TimeFromNow(4000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/6.ts?token", Segment) << RepresentativeSegmentData(250000, 4000) <<
        TimeFromNow(4000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/7.ts?token", Segment) << RepresentativeSegmentData(250000, 4000) <<
        TimeFromNow(4000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/8.ts?token", Segment) << RepresentativeSegmentData(250000, 4000) <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/9.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/10.ts?token", Segment)<< RepresentativeSegmentData(6000000, 1600) <<

        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/11.ts?token", DownloadError) << ErrorCode(ABR_DOWNLOAD_TIMEOUT) <<
        TimeFromNow(40000) <<

        ExpectationDetail("http://redirected.unittest2/movies/XXX/2000/11.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/12.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        ExpectationDetail("http://redirected.unittest2/movies/XXX/3000/13.ts?token", Segment) << RepresentativeSegmentData(6000000, 1600) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}


TEST_F(BufferReceiverNetworkInteractionRetryDownloadsTest, UrlBuilder_baseUrlAndToken2) {
    using namespace abr::mocks;
    // Fixed base and token will be applied to partial urls to generate expected URLs
    // base and token will be changed during session and master playlist read again
    // simulate PCShow behaviour
    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("http://unittestA", "?tokenA");
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittestA/test/master.m3u8?tokenA", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittestA/test/variant.m3u8?tokenA", Playlist) << 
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
        ExpectationDetail("http://unittestA/test/2.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittestA/test/3.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittestA/test/4.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        TimeFromNow(5000) << 
        ChangeUrlBuilderState(helper.builder, "http://unittestB", "?tokenB", false) << 
        ExpectationDetail("http://unittestB/test/master.m3u8?tokenB", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittestB/test/variant.m3u8?tokenB", Playlist) << 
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
        ExpectationDetail("http://unittestB/test/5.ts?tokenB", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("/test/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionRetryDownloadsTest, UrlBuilder_baseUrlAndToken3) {
    using namespace abr::mocks;
    // No base and token will be ready at start
    // base and token will be changed after first access attempt and will then work
    // simulate PCShow behaviour before DRM available
    TestUrlBuilder::Helper helper;
    // queue change after first base url access
    helper.builder->changeBaseAndToken("http://unittestA", "?tokenA", true);
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittestA/test/master.m3u8?tokenA", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittestA/test/variant.m3u8?tokenA", Playlist) << 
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
        ExpectationDetail("http://unittestA/test/2.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittestA/test/3.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittestA/test/4.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        TimeFromNow(5000) << 
        ExpectationDetail("http://unittestA/test/variant.m3u8?tokenA", Playlist) << 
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
        ExpectationDetail("http://unittestA/test/5.ts?tokenA", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("/test/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

// CQ1826408 Ensure that ever after a redirect, the handleStartOfAssetDownload callback is still raised.
TEST_F(BufferReceiverNetworkInteractionRetryDownloadsTest, StartOfAssetDownloadRaisedAfterRedirect) {
    using namespace abr::mocks;
    // Fixed base and token will be applied to partial urls to generate expected URLs
    // simulate PCShow behaviour
    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken("http://unittest", "?token");
    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/test/master.m3u8?token", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" << 
        ExpectationDetail("http://unittest/test/variant.m3u8?token", Playlist) << 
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
        ExpectationDetail("http://unittest/test/2.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/test/3.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/test/4.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        TimeFromNow(10000) << 
        ExpectationDetail("http://unittest/test/variant.m3u8?token", Playlist) << 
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
        ExpectationDetail("http://unittest/test/5.ts?token", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("/test/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(replaceStubCallbacks().wasHandleStartOfDownloadReceived());
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
TEST_F(BufferReceiverNetworkInteractionTest, xBitrateHeader) {
    using namespace abr::mocks;

    /* This Observer captures relevant stream statistics (the reported bit rate) to check during the test */
    struct StatisticsObserver : IStatisticsObserver {
        virtual void handleStatistics(const ABR_FEEDBACK_DETAIL &feedback) {
            m_labelledBitrate = feedback._downloadedChunkBitrate;
            LOG_MESSAGE("Stream Statistics have been observed: reported bitrate="  + porting::lexical_cast<porting::string>(m_labelledBitrate));
        }
        Primitive<BitsPerSecond> m_labelledBitrate;
    };
    m_observableCallbacksHandler.m_StatisticsObserver.reset(static_cast<IStatisticsObserver*>(new StatisticsObserver()));
    StatisticsObserver* StatsObserverPtr = static_cast<StatisticsObserver*>(m_observableCallbacksHandler.m_StatisticsObserver.get());

    /* This Checker is used to verify the reported bit rate during the test
       As a PreExpectationChecker it waits until the next expectation is ready and runs immediately before it */
    struct BitRateChecker : public PreExpectationChecker {
        BitRateChecker(BufferReceiverNetworkInteractionTest &test, StatisticsObserver *statsObserver, BitsPerSecond expected_bitrate) : 
            self(test), 
            m_statsObserver(statsObserver), 
            m_expected_bitrate(expected_bitrate) {
        }
        void check() {
            EXPECT_EQ(m_statsObserver->m_labelledBitrate, m_expected_bitrate);
        }
        Checker* clone() const {
            return new BitRateChecker(self, m_statsObserver, m_expected_bitrate);
        }
        BufferReceiverNetworkInteractionTest& self;
        StatisticsObserver *m_statsObserver;
        BitsPerSecond m_expected_bitrate;
    };

    //Record expectations ... master playlist + 1 variant containing 6 x 10s segments, network conditions fixed at 3Mb/s
    //Check that Stream Statistics update with X-BitRate headers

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
            "#EXTINF:10,\n"
            "5.ts\n" 
            "#EXTINF:10,\n"
            "6.ts\n" 
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(8000000) <<

        ExpectationDetail("http://unittest/1.ts", Segment) << XBitRateHeader("2000000") << "the contents of these segment data fields are not important to the test" <<
        BitRateChecker(*this, StatsObserverPtr, 2000000) <<
        ExpectationDetail("http://unittest/2.ts", Segment) << XBitRateHeader("invalid") << "if the bitrate is invalid we should revert back to the bitrate label (3000000)" <<
        BitRateChecker(*this, StatsObserverPtr, 3000000) <<
        ExpectationDetail("http://unittest/3.ts", Segment) << XBitRateHeader("4000000") << "the bit rate in the X-Bitrate header should be reported in the stream statistics" <<
        BitRateChecker(*this, StatsObserverPtr, 4000000) <<
        ExpectationDetail("http://unittest/4.ts", Segment) /* missing bitrate header */ << "if the bitrate is missing it should revert back to the bitrate label (3000000)" <<
        BitRateChecker(*this, StatsObserverPtr, 3000000) <<
        ExpectationDetail("http://unittest/5.ts", Segment) << XBitRateHeader("2000000") << "try multiple RepresentativeSegmentData()" <<
        RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        BitRateChecker(*this, StatsObserverPtr, 2000000) <<
        ExpectationDetail("http://unittest/6.ts", Segment) << "this segment is required for the previous check to complete" <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}
#endif // #ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

TEST_F(BufferReceiverNetworkInteractionTest, TargetTuningTimeSetInMasterPlaylist) {
    using namespace abr::mocks;
    //Record expectations ... master playlist + 2 variants containing 4 x 10s segments, network conditions varying.
    //Check position behind live (3) and then subsequence refresh of playlist when reached end of available list.
    //Rate selection will increase at refresh and remain there until end.
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-START:TIME-OFFSET=0,CISCO-TARGET-TUNING-TIME=2.233\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "variant1.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant2.m3u8\n" << 
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "2000/1.ts\n"
            "#EXTINF:10,\n"
            "2000/2.ts\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/2.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) <<
            "#EXTM3U\n"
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
            "3000/7.ts\n" <<
        ExpectationDetail("http://unittest/3000/3.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/3000/4.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(2000000) <<
        ExpectationDetail("http://unittest/3000/5.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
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
            "2000/8.ts\n" <<
        ExpectationDetail("http://unittest/2000/6.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    DurationMs tuneTime = m_bandwidthPolicy->getAfterChangeTuneTimeMs();
    EXPECT_EQ(2233, tuneTime);
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionTest, TargetTuningTimeSetInAllTheMediaPlaylists) {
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
            "#EXT-X-START:TIME-OFFSET=0,CISCO-TARGET-TUNING-TIME=1.234\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "2000/1.ts\n"
            "#EXTINF:10,\n"
            "2000/2.ts\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/2.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-START:TIME-OFFSET=0,CISCO-TARGET-TUNING-TIME=1.234\n"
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
            "3000/7.ts\n" <<
        ExpectationDetail("http://unittest/3000/3.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/3000/4.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(2000000) <<
        ExpectationDetail("http://unittest/3000/5.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-START:TIME-OFFSET=0,CISCO-TARGET-TUNING-TIME=1.234\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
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
            "2000/8.ts\n" <<
        ExpectationDetail("http://unittest/2000/6.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    DurationMs tuneTime = m_bandwidthPolicy->getAfterChangeTuneTimeMs();
    EXPECT_EQ(1234, tuneTime);
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_EQ(m_chunkPreprocessor->missingChunks(), 0);
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

//
// BufferReceiver does not reload manifest for 10s if required segment not available after switching subchannel
//
TEST_F(BufferReceiverNetworkInteractionTest, CQ1833344_BufferReceiverDoesNotReloadManifestFor10s) {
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
            "2000/1.ts\n"
            "#EXTINF:10,\n"
            "2000/2.ts\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/2.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"<<
        ExpectationDetail("http://unittest/3000/3.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/3000/4.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(2000000) <<
        ExpectationDetail("http://unittest/3000/5.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        Repeat(2) <<
            ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
                   "#EXTM3U\n"
                   "#EXT-X-TARGETDURATION:10\n"
                   "#EXT-X-MEDIA-SEQUENCE:2\n"
                   "#EXTINF:10,\n"
                   "2000/2.ts\n"
                   "#EXTINF:10,\n"
                   "2000/3.ts\n"
                   "#EXTINF:10,\n"
                   "2000/4.ts\n"
                   "#EXTINF:10,\n"
                   "2000/5.ts\n" <<
        RepeatEnd() <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "2000/3.ts\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n"
            "#EXTINF:10,\n"
            "2000/5.ts\n"
            "#EXTINF:10,\n"
            "2000/6.ts\n"<<
        ExpectationDetail("http://unittest/2000/6.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n"
            "#EXTINF:10,\n"
            "2000/5.ts\n"
            "#EXTINF:10,\n"
            "2000/6.ts\n"
            "#EXTINF:10,\n"
            "2000/7.ts\n"<<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/7.ts", Segment) <<
            RepresentativeSegmentData(2000000, 10000) <<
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





//
// BufferReceiver does not reload manifest for 10s if required segment not available after switching subchannel
// check that if we run out of data in the buffer we chose another subchannel to try to continue.
//
TEST_F(BufferReceiverNetworkInteractionTest,  CQ1833344_ChangeToAnotherSubchannelIfRunningOutofData) {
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

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
            "variant1.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "variant2.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant3.m3u8\n" <<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1000/1.ts\n"
            "#EXTINF:10,\n"
            "1000/2.ts\n"
            "#EXTINF:10,\n"
            "1000/3.ts\n"
            "#EXTINF:10,\n"
            "1000/4.ts\n" <<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/1000/2.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/variant3.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"<<
        ExpectationDetail("http://unittest/3000/3.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/3000/4.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/3000/5.ts", Segment) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
            RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        Repeat(1) <<
            ExpectationDetail("http://unittest/variant2.m3u8", Playlist) <<
                    "#EXTM3U\n"
                    "#EXT-X-TARGETDURATION:10\n"
                    "#EXT-X-MEDIA-SEQUENCE:2\n"
                    "#EXTINF:10,\n"
                    "2000/2.ts\n"
                    "#EXTINF:10,\n"
                    "2000/3.ts\n"
                    "#EXTINF:10,\n"
                    "2000/4.ts\n"
                    "#EXTINF:10,\n"
                    "2000/5.ts\n" <<
        RepeatEnd()<<
        ExpectationDetail("http://unittest/variant1.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:10,\n"
            "1000/3.ts\n"
            "#EXTINF:10,\n"
            "1000/4.ts\n"
            "#EXTINF:10,\n"
            "1000/5.ts\n"
            "#EXTINF:10,\n"
            "1000/6.ts\n"<<
        ExpectationDetail("http://unittest/1000/6.ts", Segment) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
            RepresentativeSegmentData(2000000, 2500) << RepresentativeSegmentData(2000000, 2500) <<
        ExpectationDetail("http://unittest/variant2.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:10,\n"
            "2000/4.ts\n"
            "#EXTINF:10,\n"
            "200/5.ts\n"
            "#EXTINF:10,\n"
            "2000/6.ts\n"
            "#EXTINF:10,\n"
            "2000/7.ts\n"<<
        DownloadRate(6000000) <<
        ExpectationDetail("http://unittest/2000/7.ts", Segment) <<
            RepresentativeSegmentData(2000000, 10000) <<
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


#ifdef ABR_BYTE_RANGE_SUPPORTED

TEST_F(BufferReceiverNetworkInteractionByteRangeTest, BasicTest) {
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
            "#EXT-X-BYTERANGE:3750000@0\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(3000000) <<
                ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,0) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,3750000) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) <<HttpByteRange (3750000,3750000*2) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,3750000*3) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

TEST_F(BufferReceiverNetworkInteractionByteRangeTest, IFramesBasicTest) {
    using namespace abr::mocks;
    trick_mode::TrickModeConfiguration trickModeConfig;
    m_bufferReceiver->setTrickModeConfig(trickModeConfig);

    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType << 
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,URI=\"variant_iframe.m3u8\"\n" <<
        ExpectationDetail("http://unittest/variant_iframe.m3u8", Playlist) << 
            "#EXTM3U\n"
            "#EXT-X-VERSION:4\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-I-FRAMES-ONLY\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "movie.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(3000000) <<
                ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,0) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,3750000) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) <<HttpByteRange (3750000,3750000*2) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        ExpectationDetail("http://unittest/movie.ts", Segment) << HttpByteRange (3750000,3750000*3) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
                RepresentativeSegmentData(3000000, 2500) << RepresentativeSegmentData(3000000, 2500) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}

#endif  // #ifdef ABR_BYTE_RANGE_SUPPORTED

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

}
}
