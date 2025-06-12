#include "ComponentTestsShortFileContent.h"

#include "HttpAsyncContentDownload.h"
#include "SystemClockDrivenPts.h"
#include "StreamPcrDrivenPts.h"
#include "HttpCurlUtils.h"
#include "HttpTypesAsync.h"

#include "../src/inc/AbrCommon.h"
#include "../src/inc/SystemCounter.h"
#include "../src/inc/ThreadObject.h"
#include "../src/inc/TSPacket.h"

namespace abr {
   
TEST_P(ComponentTestsShortFileContent, StartStreamToEndAndStop) {

    struct HandleStartOfChunkCatcher: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {

        HandleStartOfChunkCatcher() {}
        void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo){
            if(chunkInfo != NULL) {
                const long msFromStart = static_cast<const long>(chunkInfo->_msFromStart);
                EXPECT_GE(msFromStart, 0); // VOD position should not be negative

                // check msFromStart always increases for VOD content
                if(m_firstChunk) {
                    m_lastMsFromStart = msFromStart;
                    m_firstChunk = false;
                } else {
                    EXPECT_GE(msFromStart, m_lastMsFromStart);
                    m_lastMsFromStart = chunkInfo->_msFromStart;
                }
            } else {
                // missing chunk?
            }
        }
        Primitive<bool, true> m_firstChunk;
        Primitive<long> m_lastMsFromStart;
    };

    porting::shared_ptr<CallbackProxy> myOtherCatcher(static_cast<CallbackProxy *>(new HandleStartOfChunkCatcher()));
    m_startOfChunkCatcher.addProxy(myOtherCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Ensure we have a few "START_OF_CHUNK" notifications. Segment duration of 10 seconds means subsequent segments need a longer delay.
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout)) << 
            "ABR_START_OF_CHUNK not received, and no error status update seen"; 
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 60000)) << 
            "ABR_START_OF_CHUNK not received, and no error status update seen"; 
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 60000)) << 
            "ABR_START_OF_CHUNK not received, and no error status update seen"; 

        // Stop playback in readiness to seek
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        // Now do a seek forward within the content
        ::AbrSeek(m_session, 39000, ABR_POSITION_START_POINT);
        // Wait for another streaming ready notification
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";
        // Check that the attained seek position was as expected - should have been the start of the fourth segment
        ABR_SEEK_BOUNDARY_CLIPPING  boundaryClipping;
        ASSERT_GE(::AbrGetLastSeekPosition(m_session, &boundaryClipping), 30000) <<
            "Attained seek position not as expected";
        ASSERT_LT(::AbrGetLastSeekPosition(m_session, &boundaryClipping), 31000) <<
            "Attained seek position not as expected";
        ASSERT_EQ(ABR_SEEK_NOT_CLIPPED, boundaryClipping) << 
            "Seek was clipped, when we expect it not to be";
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Now continue playback until we get to the end of the content
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout, 60000)) << 
            "ABR_END_OF_CONTENT not received, and no error status update seen"; 

    }
    doNormalStopAndDestroy();
}

/**
 * @brief TEST_P
 * Old Name : ConvivaNotResetAcquiredBytesCountTest
 *
 * intent:
 *  This test try to show that if no tune is done, acquiredBytesCount is not Reset.
 */

TEST_P(ComponentTestsShortFileContent, DISABLED_NoNewTune_acquiredBytesCountIsNotReset) {

    porting::shared_ptr<CallbackProxy> myCatcher(new StatisticsCatcher());

    m_statisticsCatcher.addProxy(myCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Now we're delivering, we wait for another segment to be downloaded.
        EXPECT_TRUE(static_cast<StatisticsCatcher *>(myCatcher.get())->waitAcquiredBytesChange(5000));
        // The byte count should keep increasing if we don't seek to a new position.
        EXPECT_FALSE(static_cast<StatisticsCatcher *>(myCatcher.get())->m_hasAcquiredBytesCountBeenReset);// the stats are cleared at exit, so check it before...

        doNormalStopAndDestroy();
    }
}

// Tests the API method AbrQuerySourceUri. 
// No chunks should be delivered and the refreshSubchannels callback should be raised normally.
TEST_P(ComponentTestsShortFileContent, CallAbrQuerySourceUri) {

    // Create session
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    // Ask for asset info
    EXPECT_EQ(0, ::AbrQuerySourceUri(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) << 
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_FALSE(!m_bailout && m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout, 1000)) << 
            "ABR_STREAMING_READY received, when not expected";

        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        // Stop
        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsShortFileContent, WP3041_statisticsTest) {

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    m_callbacks._demux._handleTick = &proxyHandleTick;
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // wait until we change the delivery mode to DELIVERING
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // wait for some bytes to be acquired, should take less than 2 seconds
        EXPECT_TRUE(static_cast<StatisticsCatcher *>(statisticsCatcher.get())->waitAcquiredBytesChange(2000));

        EXPECT_EQ(true, static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_bufferFullnessPercentageHasGrown); // Buffer fullness has changed from 0 to some positive number

        // check that the uri was set correctly in the stream statistics - we only care about m3u8 for now
        if (GetParam().uri == "file://TestSource/test.m3u8") {
            char const *statsUri = static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_uri.c_str();
            int posLastSlash = GetParam().uri.rfind('/');
            porting::string stem = GetParam().uri.substr(0, posLastSlash + 1);
            porting::vector<porting::string>::const_iterator mediaPlayList;
            bool uri_matches_statistics = false;
            for (mediaPlayList = GetParam().mediaPlaylists.begin(); mediaPlayList != GetParam().mediaPlaylists.end(); ++mediaPlayList) {
                porting::string uri = stem + *mediaPlayList;
                if (strcmp(uri.c_str(), statsUri) == 0) {
                    uri_matches_statistics = true;
                    break;
                }
            }
            EXPECT_TRUE(uri_matches_statistics);
        }

        // Stop
        doNormalStopAndDestroy();
    }
}

#ifdef ABR_USE_STREAM_FLAGS
TEST_P(ComponentTestsShortFileContentWithDiscontinuity, DISABLED_DetectDiscontinuityInHandleData) {
    porting::shared_ptr<CallbackProxy> handleDataCatcher(new HandleDataCatcher(this));
    m_handleDataCatcher.addProxy(handleDataCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Now continue playback until we get to the end of the content
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout, 60000)) << 
            "ABR_END_OF_CONTENT not received, and no error status update seen"; 
        doNormalStopAndDestroy();
    }

    EXPECT_GT(static_cast<HandleDataCatcher*>(handleDataCatcher.get())->m_discontinuityCounter, 0);
}
#endif

// instantiate Test cases for Asynchronous HTTP client 
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsShortFileContent, testing::ValuesIn(getConfigsAndUris(SHORT_FILE_CONTENT, ABR_HTTP_ASYNC_TYPE)));
#ifdef ABR_USE_STREAM_FLAGS
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsShortFileContentWithDiscontinuity, testing::ValuesIn(getConfigsAndUris(SHORT_FILE_DISCONTINUITY_CONTENT, ABR_HTTP_ASYNC_TYPE)));
#endif

}; // namespace abr
