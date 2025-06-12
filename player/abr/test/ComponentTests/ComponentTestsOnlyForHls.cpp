#include "ComponentTestsOnlyForHls.h"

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

/**
 * @brief TEST_P
 * Old Name : UsingDefaultSegmentDurationOnHlsShouldResultInTwoCallsToRefreshSubChannelsIfTheHighestBitRatesAreFiltered
 *
 * intent:
 *      Due to the lack of information of the Segment Duration in hls, the first call to
 *      Refresh Subchannel is done with the default segment Duration, so we expect another call
 *      to refesh sunchannel once the estimated duration of the segment is known to know if the
 *      highest rates were eliminated just because the default duration.
 */

TEST_P(ComponentTestsOnlyForHls, DISABLED_DefaultSegmentDuration1) {

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        LOG_ERROR("This test is currently disabled. Only one call to refreshSubchannels is made, needs to make second call once duration is known.");
        FAIL_DISABLED_TEST();
        return;
    }

    // This test checks for a bitrate change ensure that we are filtering the highest one and wait until the
    // until the first change is done (Low-->next && next!=high)
    // this
    // - we will use a local file as source for it so we can guarantee the bitrate that we will get.


    struct filterChannelCallbackProxy: public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>{
        filterChannelCallbackProxy():m_timesCalled(0){

        }
        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
            LOG_MESSAGE("DURATION: " + porting::lexical_cast<porting::string>(chunkDurationMs));
            ++m_timesCalled;
            for(int counter = 0; counter < noOfSubchans; ++counter) {
                if (subchannels[counter]._bitrate==2000){
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    LOG_MESSAGE("Filtering subchannel: " +porting::lexical_cast<porting::string>(subchannels[counter]._bitrate));
                }
                else{
                    LOG_MESSAGE("bitrate "+porting::lexical_cast<porting::string>(subchannels[counter]._bitrate)+" is a subchannel option.\n"+);
                }
            }
        }
        unsigned m_timesCalled;
    };

    porting::shared_ptr<CallbackProxy>
        myFilterChannel(( CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>*)
        new filterChannelCallbackProxy());

    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
            "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        
        doNormalStopAndDestroy();

        EXPECT_EQ(((filterChannelCallbackProxy*)(myFilterChannel.get()))->m_timesCalled,2U);
    }
}

/**
 * Test for WP3041.2: check that we receive right subchannel names in the refreshSubchannels callback.
 */
TEST_P(ComponentTestsOnlyForHls, RefreshSubchannels_rightSubchannelNames) {

    // This is too specific to have re-usable value...
    struct CheckSubchannelNamesProxy: public RefreshSubchannelsProxy {
        int m_seenLowest;
        int m_seenMedium;
        int m_seenHighest;
        int m_seenRubbish;

        CheckSubchannelNamesProxy() : m_seenLowest(0), m_seenMedium(0), m_seenHighest(0), m_seenRubbish(0) {}

        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
            for(int i = 0; i < noOfSubchans; ++i) {
                if (subchannels[i]._name != NULL) {
                    // Let's check that we at least got "lowest" and "highest". No point to check them all.
                    if (strcmp(subchannels[i]._name, "lowest") == 0) {
                        m_seenLowest++;
                    } else if (strcmp(subchannels[i]._name, "medium") == 0) {
                        m_seenMedium++;
                    } else if (strcmp(subchannels[i]._name, "highest") == 0) {
                        m_seenHighest++;
                    } else {
                        m_seenRubbish++;
                    }
                }
            }
        }
    };

    // Proxy for checking subchannel names
    CheckSubchannelNamesProxy* checkSubchannelNamesProxy = new CheckSubchannelNamesProxy();
    porting::shared_ptr<CallbackProxy> myCheckSubchannelNamesProxy(static_cast<RefreshSubchannelsProxy*>(checkSubchannelNamesProxy));
    m_refreshSubChannelsCatcher.addProxy(myCheckSubchannelNamesProxy);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_GE(checkSubchannelNamesProxy->m_seenLowest, 1);
        EXPECT_GE(checkSubchannelNamesProxy->m_seenMedium, 1);
        EXPECT_GE(checkSubchannelNamesProxy->m_seenHighest, 1);

        EXPECT_EQ(0, checkSubchannelNamesProxy->m_seenRubbish);

        doNormalStopAndDestroy();
    }
}

enum RETRIEVAL_ERROR_ACTION proxyIndexingRetrievalError_RetryCorrupted(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action;
    switch (abrStatus) {
        case ABR_STATUS_POINTER_FILE_CORRUPT :
            action = ABR_RETRY;
            break;
        default :
            action = ABR_RETRY;
            break;
    }
    return action;
}

/**
 * Check that we reload a corrupted playlist twice. First time we do this automatically,
 * and then we try again because the host requests a retry.
 */
TEST_P(ComponentTestsOnlyForHlsCorrupted, ReloadCorruptedPlaylistTest_HostRequestsRetry) {
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        m_callbacks._handleIndexingRetrievalError = &proxyIndexingRetrievalError_RetryCorrupted;
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> requestProxy(new ComponentTestsAsyncIssueHttpRequest());

        porting::map<porting::string, int> downloadedPlaylists;
        int counter = 0;
        bool threeSeen = false;
        porting::shared_ptr<RecordDownloadedPlaylistsProxy> recordDownloadedPlaylistsProxy(new RecordDownloadedPlaylistsProxy(&downloadedPlaylists, &counter, &threeSeen, 3));
        requestProxy->appendChainedAsyncRequestBeforeAbr(recordDownloadedPlaylistsProxy);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(requestProxy);

        ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
        ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
        m_session = session;
        EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
            "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

        if (!expectAbleToPlay(GetParam().uri)) {
            ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
            LOG_MESSAGE("BAILING OUT of test due to incompatible format");
        } else {
            // Wait until we download a playlist three times: the main playlist, and then variant playlist three times, as it is corrupted
            EXPECT_TRUE(recordDownloadedPlaylistsProxy->waitUntilPlaylistsSeen(3000));

            ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
            ::AbrDestroySession(m_session);
            m_session = NULL;
        }

        porting::map<porting::string, int>::iterator mainPlaylistIt = downloadedPlaylists.find(GetParam().uri);
        ASSERT_NE(downloadedPlaylists.end(), mainPlaylistIt);
        EXPECT_EQ(1, mainPlaylistIt->second);

        porting::map<porting::string, int>::iterator variantPlaylistIt = downloadedPlaylists.find("file://TestSource/128/cannot_parse.m3u8");
        ASSERT_NE(downloadedPlaylists.end(), variantPlaylistIt);
        EXPECT_GT(variantPlaylistIt->second, 2); // This playlist was corrupted, so we tried to reload it once, and then the host requested to retry again.
    }
}

enum RETRIEVAL_ERROR_ACTION proxyIndexingRetrievalError_DontRetryCorrupted(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action;
    switch (abrStatus) {
        case ABR_STATUS_POINTER_FILE_CORRUPT :
            action = ABR_DONT_RETRY;
            break;
        default :
            action = ABR_RETRY;
            break;
    }
    return action;
}

/**
 * Check that we reload a corrupted playlist once. We do this automatically,
 * and then we don't try again because the host doesn't request a retry.
 */
TEST_P(ComponentTestsOnlyForHlsCorrupted, ReloadCorruptedPlaylistTest_HostDoesntRequestRetry) {
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        m_callbacks._handleIndexingRetrievalError = &proxyIndexingRetrievalError_DontRetryCorrupted;
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> requestProxy(new ComponentTestsAsyncIssueHttpRequest());

        porting::map<porting::string, int> downloadedPlaylists;
        int counter = 0;
        bool threeSeen = false;
        porting::shared_ptr<RecordDownloadedPlaylistsProxy> recordDownloadedPlaylistsProxy(new RecordDownloadedPlaylistsProxy(&downloadedPlaylists, &counter, &threeSeen, 2));
        requestProxy->appendChainedAsyncRequestBeforeAbr(recordDownloadedPlaylistsProxy);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(requestProxy);

        ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
        ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
        m_session = session;
        EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
            "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

        if (!expectAbleToPlay(GetParam().uri)) {
            ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
            LOG_MESSAGE("BAILING OUT of test due to incompatible format");
        } else {
            // Wait until we download a playlist three times: the main playlist, and then variant playlist twice, as it is corrupted
            EXPECT_TRUE(recordDownloadedPlaylistsProxy->waitUntilPlaylistsSeen(3000));

            ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
            ::AbrDestroySession(m_session);
            m_session = NULL;
        }

        porting::map<porting::string, int>::iterator mainPlaylistIt = downloadedPlaylists.find(GetParam().uri);
        ASSERT_NE(downloadedPlaylists.end(), mainPlaylistIt);
        EXPECT_EQ(1, mainPlaylistIt->second);

        porting::map<porting::string, int>::iterator variantPlaylistIt = downloadedPlaylists.find("file://TestSource/128/cannot_parse.m3u8");
        ASSERT_NE(downloadedPlaylists.end(), variantPlaylistIt);
        EXPECT_EQ(variantPlaylistIt->second, 2); // This playlist was corrupted, so we tried to reload it once
    }
}

INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsOnlyForHls, testing::ValuesIn(getConfigsAndUris(ONLY_FOR_HLS, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsOnlyForHlsCorrupted, testing::ValuesIn(getConfigsAndUris(ONLY_FOR_HLS_CORRUPTED, ABR_HTTP_ASYNC_TYPE)));

}; // namespace abr
