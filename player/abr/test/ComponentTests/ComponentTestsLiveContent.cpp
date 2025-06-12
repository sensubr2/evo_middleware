#include "ComponentTestsLiveContent.h"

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

void ComponentTestsLiveContent::SetUp() {

    ComponentTests::SetUp();

    m_FilterChannel.reset(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(m_FilterChannel);

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &fakeProxyPreProcessAsync;

}

void ComponentTestsLiveM3u8MultipleAudio::SetUp() {
    ComponentTests::SetUp();

    m_audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(m_audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
        myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    m_streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(m_streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    m_ptsTrack = new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(m_ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
}

void ComponentTestsLiveContent::createLiveManifest(int numSegments) {
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(m_downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(m_liveTimer, numSegments));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }
}

void ComponentTestsLiveContent::runPlaybackAndCheckPosition(int duration) {

    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

    porting::shared_ptr<PositionNotify> positionNotify = porting::shared_ptr<PositionNotify>(new PositionNotify());
    positionNotify->m_session = m_session;
    positionNotify->m_position = -1;

    struct predicate : public porting::ConditionPredicate::Predicate {
        porting::shared_ptr<PositionNotify> m_positionNotify;
        int m_targetTime;
        predicate(porting::shared_ptr<PositionNotify> positionNotify, int targetTime)
            : m_positionNotify(positionNotify)
            , m_targetTime(targetTime) {}
        bool operator ()() {
            return m_positionNotify->m_position == m_targetTime;
        }
    };
    predicate p(positionNotify, 0);
    AsynchronousCall<AsyncGetPosition>::makeCall(positionNotify, ABR_POSITION_END_POINT, duration);

    porting::mutex::scoped_lock l(positionNotify->m_lock);
    // Give an extra second for the predicate to be picked up, before we fail.
    ASSERT_TRUE(positionNotify->m_cond.timed_wait(l, porting::milliseconds(duration + 1000), porting::ConditionPredicate(p))) <<
        "Failed to achieve expected streaming position";
}

void proxyTestHandleTick(ABR_SESSION session, const ABR_PTS_90_KHZ tick) {
    CallbackProxySingleton2<ABR_HANDLE_DEMUX_TICK, ABR_SESSION, const ABR_PTS_90_KHZ>::instance().execute(session, tick);
}

/*
 * Test scenario for CQ1847011:
 * Start ABR. Download one playlist. Wait until network becomes unavailable, once network comes back delivery should continue.
 * If delivery clock continues during pause we can deliver the whole of the first chunk after recovery before the second chunk is downloaded
 * This will trigger a timeout on the second chunk download which is unnecessary.
 *
 * This test forces a "fresh burst" from the PacedDeliverer, no special handling is in place so delivery clock is stopped.
 * Once the chunk triggers a streamingReady callback it will start delivery clock.
 */
TEST_P(ComponentTestsLiveContent, DISABLED_MissingPlaylistUpdates) {

    const static int networkLossStart = 5;
    // Set this to a large enough number that the current segment will no longer be present in the new
    // manifest (for m3u8 manifest) when the library is started again to trigger resetting of the current
    // segment.
    const static int networkLossEnd = networkLossStart + 19;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(m_downloadRecorder.get())->getCommonData());
        
        porting::shared_ptr<NetworkLossAsyncRequest> networkLoss(new NetworkLossAsyncRequest(m_liveTimer, networkLossStart*1000, networkLossEnd*1000));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(networkLoss);

        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(m_liveTimer, 6));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack = new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Don't log a failure when the library reports loss of network
        m_callbackMonitor.setNetworkLossErrorStatus(false);

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Wait until network becomes unavailable, then stop ABR
        // should take networkLossStart seconds, fail test if extra 10 seconds pass without change
        EXPECT_TRUE(WaitForNetworkUnavailable(networkLossStart + 10));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        EXPECT_TRUE(WaitForNetworkAvailable(networkLossEnd - networkLossStart + 10));

        const int numberOfChunks = 7;
        // Shouldn't have seen 7 chunks yet since we only saw the m3u8 for 5 seconds
        EXPECT_LT(ptsTrack->numVideoChunksSeen(), numberOfChunks);
        // wait for seven video chunks to be delivered
        // if delivery is blocked this will not succeed
        EXPECT_TRUE(ptsTrack->NVideosSeen(numberOfChunks, 60 * 1000));

        EXPECT_EQ(0, m_downloadCancelled);

        // Stop
        doNormalStopAndDestroy();

        m_callbackMonitor.setNetworkLossErrorStatus(true);
    }
}


/*
* Test scenario for CQ1847011:
* Same as ComponentTestsLiveContent.MissingPlaylistUpdates
* Once network is restored
*/
TEST_P(ComponentTestsLiveContent, DISABLED_MissingPlaylistUpdatesWithMissingChunkAfterNetworkRestore) {
    /// @TODO Since this is from a CQ, we should remake in async (even though it was just disabled :( )
}

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
/**
 * Try to seek by UTC time in HLS content.
 */
TEST_P(ComponentTestsLiveM3u8, UtcSeekCheck) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
    
    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //Expect some rounding down to the nearest segment; can't know exactly how much so
    //pick a safe guard
    EXPECT_GE(position,20000);
    // Due to the seg durations in this asset, there is 5 segs to the live point, so we do now clip
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);

    // Seek to invalid date/time
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        ::AbrSeekToDate(m_session, abr::UtcTimeInstant()());
        clipping = ABR_SEEK_NOT_CLIPPED;
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        //Should be equivalent to 0ms relative seek
        EXPECT_GE(position,0);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    }
    doNormalStopAndDestroy();
}

/**
 * UTC seek to a hole/disontinuity in the playlist.
 * Target behaviour is positioning just after the gap.
 */
TEST_P(ComponentTestsLiveM3u8, UtcSeekToGap) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy);
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcWithGapAsyncRequest> liveConvertor(new LivePlaylistUtcWithGapAsyncRequest(liveTimer, 20, refTime, 3600000, 10));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    //Ask to seek 30 minutes after the timestamp advertised in the playlist. 
    // This is right in the middle of the hour gap.
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:30:00Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);

    // We jumped over the hour gap and are behind the live point, but after the seek.

    // Program date time after discontinuity is something like 2014-01-01T01:00:50.461Z, so position should be around 3650000 (1 hr + 50 sec). However, the position calculation depends on the time of playlist generation in the test framework, so allowing some flexibility here.
    EXPECT_GT(position, 3640000);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    myWaitableProxy->waitDownload();
    int positionFromLive = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
    EXPECT_LT(positionFromLive, -22000); // this asset has wonky segment sizes, and now we are positioning compliant with spec, techhnically we are closer to the live point now

    doNormalStopAndDestroy();
}

/**
 * Try to seek by UTC time in HLS content that does not have an absolute time
 */
TEST_P(ComponentTestsLiveM3u8, UtcSeekNoProgramDateTime) {
    ProxyTimer liveTimer;
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));
        ::AbrStart(m_session);
        // Expect a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Seek to date, but playlist has no absolute time reference
        ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());
        ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
        // should be equivalent to 0ms relative seek
        int position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_LE(position, 30);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        doNormalStopAndDestroy();
    }
}

/**
 * Try to limit upper and lower bounds in the content using UTC time to allow VOD navigation of a review buffer.
 */
TEST_P(ComponentTestsLiveM3u8, UtcBoundsCheck) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    const abr::UtcTimeInstant lower("2014-01-01T00:01:00Z"); //fixed UTC time for predictability
    const abr::UtcTimeInstant upper("2014-01-01T00:01:30Z"); //fixed UTC time for predictability
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 24, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ::AbrSetSeekBounds(m_session, lower(), upper());
    /// @TODO: this behaviour is wrong but the expectations are met "by accident". As bounds are
    //set, the correct behaviour would be to seek to the start of the lower bound (like a VOD
    //asset). However, it seeks as though live ... but this gives the same position result!
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
    
    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:50Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //The seek will be clipped to the lower bound
    EXPECT_GE(position,0);
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);
    EXPECT_GE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));
    //The checks are commented out for sync as they should work but don't.
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        ::AbrSeek(m_session, 100000, ABR_POSITION_REVIEW_BUFFER_START);
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        //The seek will be clipped to the upper bound
        EXPECT_LE(position, 90000);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
        // Position still below upper bound
        position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_LE(position, 90000);
    }

    doNormalStopAndDestroy();
}


/**
 * NRT Recording session test
 */
TEST_P(ComponentTestsNRTM3u8, SimpleCase) {

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    /// @TODO - investigate: should NRT Work regardless of this?!
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<DelayResponseReceivedInAsyncRequest> responseDelay(new DelayResponseReceivedInAsyncRequest(4000));

        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 50, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(responseDelay);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:08Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //Expect some rounding down to the nearest segment; can't know exactly how much so
    //pick a safe guard
    EXPECT_EQ(position, 4800);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    porting::sleep(30000);

    doNormalStopAndDestroy();
}

// In this test, we dont receive a single byte for over 10 seconds. Whilst this isnt sustainable long term, we should continue while we can without timeouts.
TEST_P(ComponentTestsNRTM3u8, longStarvationDoesntTimeOut) {

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    /// @TODO - investigate: should NRT Work regardless of this?!
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<DelayResponseReceivedInAsyncRequest> responseDelay(new DelayResponseReceivedInAsyncRequest(10000));
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 50, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(responseDelay);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:40Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //Expect some rounding down to the nearest segment; can't know exactly how much so
    //pick a safe guard
    EXPECT_GT(position, 35000);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    porting::sleep(30000);

    doNormalStopAndDestroy();
}

// In this test, we dont receive a single byte for over 10 seconds.
// We Also start need the beginning of the review buffer. This isnt sustainable for very long, 
// we will fall off the back, receive a 404, raise the error and go back to the oldest segment.
TEST_P(ComponentTestsNRTM3u8, longStarvationFallsOffBackOfReviewBuffer) {

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    /// @TODO - investigate: should NRT Work regardless of this?!
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<DelayResponseReceivedInAsyncRequest> responseDelay(new DelayResponseReceivedInAsyncRequest(10000));

        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 50, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(responseDelay);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:08Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);

    EXPECT_EQ(position, 4800);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REVIEW_BUFFER_EXPIRING, &m_bailout, 90000)) << 
            "ABR_REVIEW_BUFFER_EXPIRING not received, and no error status update seen";


    doNormalStopAndDestroy();
}

// Check that in NRT mode we can fall behind live and will not retune. DE3632.
TEST_P(ComponentTestsNRTM3u8, doNotRetuneToLive) {

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability

    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below

    unsigned int currentLiveSegmentId = 0;
    porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 0, 0, NULL, NULL, true, 5, 2, &currentLiveSegmentId));

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<DelayResponseReceivedInAsyncRequest> responseDelay(new DelayResponseReceivedInAsyncRequest(4000));

        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());

        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(responseDelay);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }
  
    porting::shared_ptr<CallbackProxy> myCatcher(static_cast<CallbackProxy*>(new StatisticsCatcher()));
    m_statisticsCatcher.addProxy(myCatcher);


    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

    myWaitableProxy->waitDownload(); // wait for a manifest reload
    myWaitableProxy->waitDownload();
    myWaitableProxy->waitDownload();

    // By now manifest would have advanced forward and we should be behind live. This doesn't work for some reason, I get 0. Positioning reporting broken? DE3637
    //EXPECT_LT(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT, 0));

    // Check that the latest delivered segment was behind live by at least 3 segments (in reality 5, but let's allow a margin for timing discrepancies).
    EXPECT_LT(static_cast<StatisticsCatcher*>(myCatcher.get())->m_previousFeedback._decoderChunkNo + 3, currentLiveSegmentId);

    doNormalStopAndDestroy();
}

// A test to check that position from ABR_POSITION_END_POINT is reported correctly while ABR is paused. CQ1820457.
TEST_P(ComponentTestsLiveM3u8, PositionFromEndReportedCorrectlyWhilePaused) {

    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    unsigned int liveSegmentNo = 0;
    const int maxNumberOfPlaylistReloadsWithNoChange = 5;

    //Using SystemDrivenPts
    useSystemClockDrivenPts();

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 0, 0, NULL, NULL, false, 0, 0, &liveSegmentNo));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    m_callbacks._demux._handleTick = &proxyHandleTick;
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrPause(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED));

        myWaitableProxy->waitDownload(); // wait enough to make sure that the manifest has been reloaded
        unsigned int lastCheckedSegmentNo = liveSegmentNo;
        const int positionBeforeSleep = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
        // wait enough to make sure that the manifest has been reloaded
        // keep waiting if the manifest was reloaded before it moved on to a new segment
        // as long as the same segment is at the end of the manifest, the end point will not move on
        int numberOfPlaylistReloads = 0;
        while (lastCheckedSegmentNo == liveSegmentNo) {
            myWaitableProxy->waitDownload();
            ASSERT_LT(++numberOfPlaylistReloads, maxNumberOfPlaylistReloadsWithNoChange);
        }
        lastCheckedSegmentNo = liveSegmentNo;
        // check the end position moved by at least one segment's length (some segments are short!)
        int expectedPosition = positionBeforeSleep - 2500;
        int actualPosition = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
        EXPECT_LE(actualPosition, expectedPosition);

        // check the position continues to update for 3 more reloads
        for (int i = 0; i < 3; ++i) {
            numberOfPlaylistReloads = 0;
            while (lastCheckedSegmentNo == liveSegmentNo) {
                myWaitableProxy->waitDownload();
                ASSERT_LT(++numberOfPlaylistReloads, maxNumberOfPlaylistReloadsWithNoChange);
            }
            lastCheckedSegmentNo = liveSegmentNo;
            expectedPosition = actualPosition - 2000; 
            actualPosition = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
            EXPECT_LE(actualPosition, expectedPosition);
        }

        ::AbrResume(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING));

        doNormalStopAndDestroy();
    }
}

// DE4802 Review buffer expired not raised when paused
TEST_P(ComponentTestsLiveM3u8, RaiseBufferExpired) {

    ProxyTimer liveTimer;
    unsigned int liveSegmentNo = 0;

    if (GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 0, 0, NULL, NULL, false, 0, 0, &liveSegmentNo));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));



        ::AbrPause(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED));

        
        // First ensure review buffer expired will work in normal case
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REVIEW_BUFFER_EXPIRING, &m_bailout, 90000)) <<
            "ABR_REVIEW_BUFFER_EXPIRING not received, and no error status update seen";

        ::AbrResume(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING));

        doNormalStopAndDestroy();
    }
}



TEST_P(ComponentTestsLiveM3u8, Live404Test) {
    int notFoundCounter = 0;
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    porting::shared_ptr<ObjectNotFoundOnFileName> onfOnSeg(new ObjectNotFoundOnFileName("9.ts", &notFoundCounter));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(onfOnSeg);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);


    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    /* Expected behaviour:
        will download 5.ts
        will download 6.ts
        will download 7.ts
        will download 8.ts
        while 10.ts !inManifest
            will 404 on 9.ts
            will back off before retry
        publish missing chunk
        will download 10.ts
    */

    //In HLS live ABR find the first segment to download by calculating accumulatedTargetDuration using sum of all segment duration
    //From edge of media playlist towards backward until greater then (targetduration * 3);
    //livePosition = totalDuration - accumulatedTargetDuration; targetDuration is 8 here;
    //will start downloading from segmentNo 5
    // wait for the delivery of of 5,6,7, 8, 9(missing)
    const int waitForStartCount = 5;
    int counter = 0;
    while (counter < waitForStartCount) {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) << 
                "ABR_START_OF_CHUNK not received, and no error status update seen";
        ++counter;
    }

    // Check that there was multiple attempts, and that we didnt just move on straight away like in VOD
    EXPECT_GT(notFoundCounter, 1);

    doNormalStopAndDestroy();
}

/**
  When network recovers, we should be at live point.
*/

TEST_P(ComponentTestsLiveM3u8, LiveServerErrorButRecoversTest) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    retrievalFailureStateHolder state;
    porting::shared_ptr<GenericRetrievalErrorProxy> netDown(new GenericRetrievalErrorProxy("9.ts", 500, 5000, &state));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
    
    porting::sleep(15000);

    /* Expected behaviour:
        will download 7.ts
        will download 8.ts
        while buffer not empty and network unavailable
            will request 9.ts
            will back off before retry
        will download 9.ts (as network will recover before buffer empties)
        will download 10.ts
    */
    
    // Check that there were no missing chunks
    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);

    
    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveM3u8, LiveServerErrorMoveOnTest) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    retrievalFailureStateHolder state;
    porting::shared_ptr<GenericRetrievalErrorProxy> netDown(new GenericRetrievalErrorProxy("9.ts", 500, 20000, &state));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    /* Expected behaviour:
        will download 7.ts
        will download 8.ts
        while buffer not empty and network unavailable
            will request 9.ts
            will back off before retry
        PublishMissingChunk
        will download 10.ts
    */

    // wait for the delivery of of 7, 8, 9(missing), 10
    const int waitForStartCount = 5;
    int counter = 0;
    while (counter < waitForStartCount) {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) << 
                "ABR_START_OF_CHUNK not received, and no error status update seen"; 
        ++counter;
    }
    // Check that we eventually published a missing chunk - maybe 2 missing chunks if Paced deliverer forced burst
    EXPECT_GE(m_startOfChunkCatcher.m_missingChunkCount, 1);
    EXPECT_LE(m_startOfChunkCatcher.m_missingChunkCount, 2);

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveM3u8, LiveNetworkUnavailableButRecoversTest) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    porting::shared_ptr<NetworkLossTriggerBySegmentAsyncRequest> netDown(new NetworkLossTriggerBySegmentAsyncRequest(liveTimer, "9.ts", 5000));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    porting::sleep(15000);

    /* Expected behaviour:
    will download 7.ts
    will download 8.ts
    while buffer not empty and network unavailable
    will request 9.ts
    will back off before retry
    will download 9.ts (as network will recover before buffer empties)
    will download 10.ts
    */

    // Check that there were no missing chunks
    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);


    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveM3u8, LiveNetworkUnavailableMoveOnTest) {

   //using SystemDrivenPts
    useSystemClockDrivenPts();
   //combination of fast processing of download and normal playback speed did not hit the buffer level to zero condition in given timeout so no SoC for missing chunk(9.ts).
   //use multiplier to speed up the LDPTS
   //Multiple LDPTS speed by 2.0
    static_cast<SystemClockDrivenPts*>(clockProvider)->setLdptsMultiplierToUse(2.0);

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    //9.ts will be down until liveTimer not exceeds the downtime after that 9.ts will be available for download.
    //Test wait for 10.ts to deliver 9.ts downtime must not timeout
    porting::shared_ptr<NetworkLossTriggerBySegmentAsyncRequest> netDown(new NetworkLossTriggerBySegmentAsyncRequest(liveTimer, "9.ts", 25000));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();

    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);


    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    /* Expected behaviour:
    will download 5.ts
    will download 6.ts
    will download 7.ts
    will download 8.ts
    while buffer not empty and network unavailable
    will request 9.ts
    will back off before retry
    PublishMissingChunk
    will download 10.ts
    */
    //In HLS live ABR find the first segment to download by calculating accumulatedTargetDuration using sum of all segment duration
    //From edge of media playlist towards backward until greater then (targetduration * 3);
    //livePosition = totalDuration - accumulatedTargetDuration; targetDuration is 8 here;
    //will start downloading from segmentNo 5
    // wait for the delivery of of 5, 6, 7, 8, 9(missing), 10
    const int waitForStartCount = 6;
    int counter = 0;
    while (counter < waitForStartCount) {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
            "ABR_START_OF_CHUNK not received, and no error status update seen";
        ++counter;
    }
    // Check that we eventually published a missing chunk - maybe 2 missing chunks if Paced deliverer forced burst
    EXPECT_GE(m_startOfChunkCatcher.m_missingChunkCount, 1);
    EXPECT_LE(m_startOfChunkCatcher.m_missingChunkCount, 2);

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveM3U8AndDash, LiveNetworkUnavailableAndResyncWithPacedDeliverer) {

    // Specific override containing expectations for this test, so leaving here.
    struct DeliveryModeChangeCatcher : public CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const enum ABR_DELIVERY_MODE, const enum ABR_DELIVERY_MODE> {

        void execute(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
            ++m_callsNo;

            if (1 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_DELIVERING, newDeliveryMode);
            }
            else if (2 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_DELIVERING, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, newDeliveryMode);
            }
            else if (3 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, newDeliveryMode);
            }
        }

        Primitive<size_t> m_callsNo;
    };
    porting::shared_ptr<CallbackProxy> deliveryModeProxy(static_cast<CallbackProxy*>(new DeliveryModeChangeCatcher()));
    m_deliveryModeChangeCatcher.addProxy(deliveryModeProxy);

    struct myStreamingReadyCatcher : public CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int> {
        void execute(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
            ++m_callsNo;
        }

        Primitive<size_t> m_callsNo;
    };
    porting::shared_ptr<CallbackProxy> myReadyCatcher(static_cast<CallbackProxy*>(new myStreamingReadyCatcher()));
    m_handleReadyCatcher.addProxy(myReadyCatcher);

    // Use PacedDeliverer
    m_callbacks._demux._handleTick = &proxyTestHandleTick;

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    // Queue vod to live conversion
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    
    // Queue network unavailability
    retrievalFailureStateHolder state;
    porting::shared_ptr<GenericRetrievalErrorProxy> netDown(new GenericRetrievalErrorProxy("9.ts", 500, 5000, &state));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);
    porting::sleep(5000);

    ::AbrStop(m_session, ABR_STOP_RESYNC | ABR_STOP_ASYNCHRONOUS);

    porting::sleep(15000);

    // Normal stop and delivery without the delivery mode expectations
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION, &m_bailout)) <<
        "ABR_FLUSH_COMPLETE_NOTIFICATION,not received, and no error status update seen";

    ::AbrDestroySession(m_session);
    m_session = NULL;

    // Check the delivery mode and streaming ready callbacks
    EXPECT_GE(static_cast<DeliveryModeChangeCatcher*>(deliveryModeProxy.get())->m_callsNo, 3U);
    EXPECT_GE(static_cast<myStreamingReadyCatcher*>(myReadyCatcher.get())->m_callsNo, 1U);
}

TEST_P(ComponentTestsLiveContent, LiveNetworkUnavailableAndResyncWithUnpacedDeliverer) {

    // Specific override containing expectations for this test, so leaving here.
    struct DeliveryModeChangeCatcher : public CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const enum ABR_DELIVERY_MODE, const enum ABR_DELIVERY_MODE> {

        void execute(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
            ++m_callsNo;

            if (1 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_DELIVERING, newDeliveryMode);
            }
            else if (2 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_DELIVERING, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, newDeliveryMode);
            }
            else if (3 == m_callsNo) {
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, oldDeliveryMode);
                EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, newDeliveryMode);
            }
        }

        Primitive<size_t> m_callsNo;
    };
    porting::shared_ptr<CallbackProxy> deliveryModeProxy(static_cast<CallbackProxy*>(new DeliveryModeChangeCatcher()));
    m_deliveryModeChangeCatcher.addProxy(deliveryModeProxy);

    struct myStreamingReadyCatcher : public CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int> {

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
            ++m_callsNo;
            if(m_callsNo <= 2) {
                EXPECT_EQ(1, chunkInfo->_psiChangedFlag);
            } else {
                EXPECT_EQ(0, chunkInfo->_psiChangedFlag);
            }
        }

        Primitive<size_t> m_callsNo;
    };
    porting::shared_ptr<CallbackProxy> myReadyCatcher(static_cast<CallbackProxy*>(new myStreamingReadyCatcher()));
    m_streamingReadyCatcher.addProxy(myReadyCatcher);

    // Use UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    // Queue vod to live conversion
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    
    // Queue network unavailability
    retrievalFailureStateHolder state;
    porting::shared_ptr<GenericRetrievalErrorProxy> netDown(new GenericRetrievalErrorProxy("9.ts", 500, 20000, &state));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);
    porting::sleep(20000);

    ::AbrStop(m_session, ABR_STOP_RESYNC | ABR_STOP_ASYNCHRONOUS);

    porting::sleep(15000);

    // Normal stop and delivery without the delivery mode expectations
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION, &m_bailout)) <<
        "ABR_FLUSH_COMPLETE_NOTIFICATION,not received, and no error status update seen";

    ::AbrDestroySession(m_session);
    m_session = NULL;

    // Check the delivery mode and streaming ready callbacks
    EXPECT_GE(static_cast<DeliveryModeChangeCatcher*>(deliveryModeProxy.get())->m_callsNo, 3U);
    EXPECT_GE(static_cast<myStreamingReadyCatcher*>(myReadyCatcher.get())->m_callsNo, 2U);
}

TEST_P(ComponentTestsLiveM3u8, LiveBadPlaylistTest) {
    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);
    // return bad playlist for high rate manifest - any non-parseable m3u8 file will do
    porting::shared_ptr<ChangeDataForSegment> badM3u8(new ChangeDataForSegment("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8", "TestSource/128/cannot_parse.m3u8"));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(badM3u8);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);

    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;   // use PANDA
    m_session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    /* Expected behaviour:
        1. download master playlist
        2. start using lowest bitrate (1000.m3u8) and download 7.ts
        3. switch to highest bitrate (2000.m3u8) and load bad playlist
        4. after 500ms repeat attempt to load bad playlist
        5. switch to lower bitrate to get segment, then repeat from step 3

        test for long enough to deliver >1 chunk in normal playback mode
    */

    // wait for the delivery of of 7, 8, 9, 10
    const int waitForStartCount = 4;
    int counter = 0;
    while (counter < waitForStartCount) {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) << 
                "ABR_START_OF_CHUNK not received, and no error status update seen"; 
        ++counter;
    }
    // should not have any missing chunks
    EXPECT_EQ(m_startOfChunkCatcher.m_missingChunkCount, 0);

    doNormalStopAndDestroy();
}

#ifdef ABR_USE_STREAM_FLAGS

// US12888.
// Test scenario: After a reload sequence numbers jump forward and target sequence id is no longer present.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpForward_NotInPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 2, 10, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload(); // wait for a manifest reload
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        // Internal discontinuity counter is set to 0 when sequence jumps forward. After that we should get 1 discontinuity in the chunk information.
        // Sometimes we get a second discontinuity through if we don't get data for too long, so this is not an EXPECT_EQ, but EXPECT_GE.
        EXPECT_GE(m_handleDataCatcher.m_internalDiscontinuityCounter, 1);

        doNormalStopAndDestroy();
    }
}

// US12888.
// Test scenario: Seek back from live point. After a reload sequence numbers jump forward and target sequence id is no longer present.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpForward_SeekBackward_NotInPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 2, 10, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Start
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrSeek(m_session, 5000, ABR_POSITION_REVIEW_BUFFER_START);
        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        int position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_LE(position, 5000);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        myWaitableProxy->waitDownload(); // wait for a manifest reload

        EXPECT_GT(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        // Check that after sequence jump we stayed behind live
        EXPECT_GT(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        doNormalStopAndDestroy();
    }
}

// US12888.
// Test scenario: After a reload sequence numbers jump forward, but target sequence id is still present in the playlist.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpForward_inPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 10, 3, 3, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload(); // wait for a manifest reload
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        // Internal discontinuity counter is set to 0 when sequence jumps forward. After that we should get 1 discontinuity in the chunk information.
        // Sometimes we get a second discontinuity through if we don't get data for too long, so this is not an EXPECT_EQ, but EXPECT_GE.
        EXPECT_GE(m_handleDataCatcher.m_internalDiscontinuityCounter, 1);

        doNormalStopAndDestroy();
    }
}

// US12888.
// Test scenario: After a reload sequence numbers jump backward and target sequence id is no longer present.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpBackward_notInPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 5, 6, -4, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload(); // wait for a manifest reload
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        // Internal discontinuity counter is set to 0 when sequence jumps forward. After that we should get 1 discontinuity in the chunk information.
        // Sometimes we get a second discontinuity through if we don't get data for too long, so this is not an EXPECT_EQ, but EXPECT_GE.
        EXPECT_GE(m_handleDataCatcher.m_internalDiscontinuityCounter, 1);

        doNormalStopAndDestroy();
    }
}

// US12888.
// Test scenario: After a reload sequence numbers jump backward, but target sequence id is still present in the playlist.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpBackward_inPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 5, 6, -2, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload(); // wait for a manifest reload
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        // Internal discontinuity counter is set to 0 when sequence jumps forward. After that we should get 1 discontinuity in the chunk information.
        // Sometimes we get a second discontinuity through if we don't get data for too long, so this is not an EXPECT_EQ, but EXPECT_GE.
        EXPECT_GE(m_handleDataCatcher.m_internalDiscontinuityCounter, 1);

        doNormalStopAndDestroy();
    }
}

// US12888.
// Test scenario: Seek back from live point. After a reload sequence numbers jump backward, but target sequence id is still present in the playlist.
// Expected behaviour: missing data and resync.
TEST_P(ComponentTestsLiveM3u8, SequenceNumbersJumpBackward_SeekBackward_inPlaylist) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below
    bool m_internalDiscontinuityCounterReset = false;

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 5, 6, -2, &(m_handleDataCatcher.m_internalDiscontinuityCounter), &m_internalDiscontinuityCounterReset));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrSeek(m_session, 5000, ABR_POSITION_REVIEW_BUFFER_START);
        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        int position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_LE(position, 5000);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        myWaitableProxy->waitDownload(); // wait for a manifest reload
        EXPECT_GT(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        // Check that after sequence jump we didn't retune and stayed behind live
        EXPECT_GT(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        doNormalStopAndDestroy();
    }
}

// DE3457
// Seeks using ABR_POSITION_REVIEW_BUFFER_START in live are clipped to the virtual live point.
TEST_P(ComponentTestsLiveM3u8, SeekClippedToVLP) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below


    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 5));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

    porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrSeek(m_session, 10000, ABR_POSITION_REVIEW_BUFFER_START);
        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        int position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, 9600); // two segments, 4.8 s each
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);

        // Seek right to the VLP and check that the seek does not get clipped
        ::AbrSeek(m_session, 9600, ABR_POSITION_REVIEW_BUFFER_START);
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, 9600);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        myWaitableProxy->waitDownload(); // wait for a few manifest reloads, so that a 7.2 s segment appears
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();
        myWaitableProxy->waitDownload();

        ::AbrSeek(m_session, 40000, ABR_POSITION_REVIEW_BUFFER_START);
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, 12000); // first two segments: 4.8 s + 7.2 s
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);

        doNormalStopAndDestroy();
    }
}

// DE3401 - Positioning calculations with VLP are incorrect - position is sometimes reported negative in normal live playback.
TEST_P(ComponentTestsLiveM3u8, CheckVlpPositioning) {
    ProxyTimer liveTimer;
    porting::shared_ptr<WaitableProxy> myWaitableProxy(new WaitableProxy); // we need access to this below


    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<LivePlaylistAsyncRequest> liveConvertor(new LivePlaylistAsyncRequest(liveTimer, 5));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

    porting::shared_ptr<ChainedAsyncRequest> waitablePlaylist(new WaitableAsyncPlaylistRequest(myWaitableProxy));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(waitablePlaylist);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    EXPECT_EQ(0, m_startOfChunkCatcher.m_missingChunkCount);
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        bool positionIsZero = true;
        for (int i = 0; i < 50 && positionIsZero; i++) {
            abr::porting::sleep(1000);
            if (::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT) != 0) {
                positionIsZero = false;
            }
        }
        EXPECT_TRUE(positionIsZero);

        ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;

        ::AbrSeek(m_session, -5000, ABR_POSITION_END_POINT);
        EXPECT_LT(::AbrGetLastSeekPosition(m_session, &clipping), -3000);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
        abr::porting::sleep(2000);
        EXPECT_NE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrSeek(m_session, 3000, ABR_POSITION_END_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        abr::porting::sleep(2000);
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        EXPECT_EQ(ABR_SET_TRICK_SPEED_OK, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        ::AbrSeek(m_session, 3000, ABR_POSITION_END_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        abr::porting::sleep(1000);
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT));

        doNormalStopAndDestroy();
    }
}

#endif // ABR_USE_STREAM_FLAGS

TEST_P(ComponentTestsLiveM3u8MultipleAudio, ChangeAudioStreamAndCheckForNonZeroCurrentPosition) {

    ProxyTimer liveTimer;
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    if (GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        //m_asyncVodToLiveManifestProxy->addDownloadRecorder(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData());
        porting::shared_ptr<LivePlaylistUtcAsyncRequest> liveConvertor(new LivePlaylistUtcAsyncRequest(liveTimer, 10, refTime));
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(liveConvertor);

        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    m_ptsTrack->setExpectedAudioStreamId(16384);
    streamCatcher->setRequiredAudioSeq(0);
    // Test using StreamPcrDrivenPts clock- If video has actual stream id then need to override
    //default(0) stream id to hookup StreamPcrDrivenPts clock with _ABR_PES->_pts
    static_cast<StreamPcrDrivenPts*>(clockProvider)->setIdToUse(481);

    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    if (!m_bailout) {

        ::AbrStart(m_session);

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        //CurrentPosition for Live does not update by ABR immediately on first startOfChunk.
        //let happen the EndOfChunk for first delivery
        EXPECT_TRUE(m_ptsTrack->NVideosSeen(2, 30*1000));

        for (size_t i = 0; i < 10; ++i) {
            EXPECT_NE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_REVIEW_BUFFER_START));
        }

        // Change language
        m_ptsTrack->reset();
        m_ptsTrack->setExpectedAudioStreamId(16385);
        streamCatcher->setRequiredAudioSeq(1);
        ::AbrTriggerStreamRefresh(m_session);

        for (size_t i = 0; i < 20; ++i) {
            // Immediately after flush the last position of the Deliverer should be used
            // in order not to return 0 for current position in ABR_POSITION_REVIEW_BUFFER_START mode.
            EXPECT_NE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_REVIEW_BUFFER_START));
        }

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        doNormalStopAndDestroy();
    }
}


#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

// Many of these tests fail, disabled until they can be fixed
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsLiveContent, testing::ValuesIn(getConfigsAndUris(LIVE_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsLiveM3U8AndDash, testing::ValuesIn(getConfigsAndUris(LIVE_CONTENT, DASH_ISOBMFF_H265_DEMUX_VOD_CONTENT, ABR_HTTP_ASYNC_TYPE)));
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsLiveM3u8, testing::ValuesIn(getConfigsAndUris(LIVE_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsNRTM3u8, testing::ValuesIn(getConfigsAndUris(NRT_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsLiveM3u8MultipleAudio, testing::ValuesIn(getConfigsAndUris(VOD_MULTI_AUDIO, ABR_HTTP_ASYNC_TYPE)));
#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

}; // namespace abr
