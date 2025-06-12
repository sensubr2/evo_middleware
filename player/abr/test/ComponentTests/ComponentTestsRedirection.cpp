#include "ComponentTestsRedirection.h"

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

void ComponentTestsRedirection::SetUp() {
    ComponentTests::SetUp();
    
    m_lastSlash = GetParam().uri.find_last_of("/")+1;
    m_uriStem = GetParam().uri.substr(0, m_lastSlash);
    m_masterPlaylist = GetParam().uri.substr(m_lastSlash);
    m_subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(m_lastSlash) : "";
    m_subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(m_lastSlash) : "";

    m_filterChannel.reset(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(m_filterChannel);
}

// test iv override scenario
TEST_P(ComponentTestsIvOverride, OverrideIvToUseViaHttpHeader) {
    // Make the preprocess callback available.
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;
    // Then reset the one we are about
    m_customResponseHeader.reset(static_cast<CallbackProxy *>(new ResponseHeaderProxy(m_redirector, true, false)));
    m_responseHeaderCatcher.addProxy(m_customResponseHeader);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
        "ABR_STREAMING_READY not received, and no error status update seen";
    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Sleep for 10 seconds so we know we will process a few segments
        abr::porting::sleep(10000);
        doNormalStopAndDestroy();

        /** Check the 'seenIvs' container
            The original IV will be used for the first segment; entry 1
            All other entries will use the new IV; entry 2
            If it reverts back to the old segment, this will result in a 3rd entry, as the list is unsorted when unique is called
        */
        EXPECT_EQ(static_cast<size_t>(2), m_startOfChunkCatcher.m_seenIvs.size());
        EXPECT_EQ("0123456789ABCDEF", *m_startOfChunkCatcher.m_seenIvs.rbegin());
        EXPECT_GT(m_startOfChunkCatcher.m_startCounter, 2); // Ensure that at least 3 segments have been processed, to ensure that the same iv is used for number 2 and 3.

    }
}
#ifdef ABR_USE_STREAM_FLAGS
// A test where we flag a discontinuity
TEST_P(ComponentTestsIvOverride, HttpTriggerDiscontinuity) {

    // Then reset the one we are about
    m_customResponseHeader.reset(static_cast<CallbackProxy *>(new ResponseHeaderProxy(m_redirector, false, true)));
    m_responseHeaderCatcher.addProxy(m_customResponseHeader);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
        "ABR_STREAMING_READY not received, and no error status update seen";
    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Sleep for 10 seconds so we know we will process a few segments
        abr::porting::sleep(10000);
        doNormalStopAndDestroy();

        EXPECT_EQ(1, m_handleDataCatcher.m_discontinuityCounter);

    }
}
#endif

// A test to check that LIVE master manifest m_redirection works
TEST_P(ComponentTestsLiveRedirected, DISABLED_MasterManifestRedirected) {
    const porting::string redirect = "http://redirector.invalid/redirect/";
    const porting::string original = "http://redirector.invalid/original/";

    // Downloads to http://redirector.invalid/redirect/ actually download from http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/
    m_redirector.addRewriteUrl(redirect, m_uriStem);

    // m_redirection of master playlist
    m_redirector.addRedirectStemUrl(original, redirect);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (original + m_masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
        "ABR_STREAMING_READY not received, and no error status update seen";
    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        doNormalStopAndDestroy();

        // master manifest fails with m_redirection
        EXPECT_EQ(0, m_recordedDownloads->getSuccessCount(original + m_masterPlaylist));
        EXPECT_EQ(1, m_recordedDownloads->getFailureCount(original + m_masterPlaylist));
        // download from m_redirection location
        EXPECT_EQ(1, m_recordedDownloads->getSuccessCount(redirect + m_masterPlaylist));

        const char* const m3u8 = ".m3u8";
        size_t pos = GetParam().uri.find(m3u8);
        if (pos != porting::string::npos) {
            EXPECT_GT(m_recordedDownloads->getSuccessCount(redirect + m_subchannelPlaylistLow), 0);

            // no attempts to download subchannel m3u8 from m_original URL
            EXPECT_EQ(0, m_recordedDownloads->getSuccessCount(original + m_subchannelPlaylistLow));
            EXPECT_EQ(0, m_recordedDownloads->getFailureCount(original + m_subchannelPlaylistLow));
        } else {
            // successfully downloaded at least 1 segment
            const porting::string tsUriLowest = GetParam().tsUriLowest.substr(m_lastSlash);
            EXPECT_EQ(1, m_recordedDownloads->getSuccessCount(redirect + tsUriLowest));
        }
    }
}

}; // namespace abr
