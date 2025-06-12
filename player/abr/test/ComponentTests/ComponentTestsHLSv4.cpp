#include "ComponentTestsHLSv4.h"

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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

void ComponentTestsHLSv4::doNormalPlusSubtitlePESCreateAndSetSource(ABR_POSITION_TYPE relativePoint) {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, relativePoint),0);
    
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) << 
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) << 
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) << 
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";
    }
}

void ComponentTestsVodWebVTT::SetUp() {
    ComponentTests::SetUp();

    m_subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(m_subtitleCatcher));

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    
}

// Check that if some subtitles are missing (or contain no captions for the current time),
// we still sync up OK when they recover.
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_SomeSubtitlesMissing) {

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
    
    // make the second subtitle file empty
    WebVTTBlockingSecondSubtitleWaitInterface* subtitleBlocker = NULL;
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleDownloadProxy> subtitleBlockerProxy(new WebVTTAsyncBlockingSecondSubtitleDownloadProxy());
    // this copy of the pointer looks like a bad idea, but it will stay alive as long as m_asyncIssueHttpRequestCatcher is not cleared
    subtitleBlocker = subtitleBlockerProxy.get();
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(subtitleBlockerProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));
	//We don't know if we have a video chunk yet. order of chunk could be subtitle, video.
        EXPECT_TRUE(ptsTrack->NVideosSeen(1, 30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // comparing the last seen video and the last seen subtitle

        // move past the first video chunk
        EXPECT_TRUE(ptsTrack->NVideosSeen(2, 30 * 1000));
        // Now let's block the next subtitle chunk
        EXPECT_TRUE(subtitleBlocker->waitUntilSubtitlesBlocked(porting::milliseconds(30 * 1000)));
        EXPECT_FALSE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));

        // Stop blocking
        m_subtitleCatcher->resetSubtitlesSeen();
        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(100 * 1000));
	//2nd subtitle has to sync with 4th video chunk as subtitle and video lenth is 30 sec and 10 sec respectively
        EXPECT_TRUE(ptsTrack->NVideosSeen(4, 30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));

        doNormalStopAndDestroy();
    }
}


// DE3524 Crash on bad sub playlist download
// Ensure we dont crash after giving up due to failure of subtitle manifest fetch
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_MissingPlaylist) {

    StartOfChunkPtsTrack *ptsTrack = new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    retrievalFailureStateHolder state;
    porting::shared_ptr<GenericRetrievalErrorProxy> errorProxy(new GenericRetrievalErrorProxy("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testWebVTT/subtitles/eng/prog_index.m3u8", 404, 5, &state));

    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(errorProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT), 0);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
        "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

    // This will select the subtitle stream that will fail playlist retrieval
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
        "ABR_REFRESH_STREAMS not received, and no error status update seen";

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitStatus(ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT, &m_bailout, 20000UL)) <<
        "Not seen status raised";

    ::AbrStop(session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    ::AbrDestroySession(session);
}


void ComponentTestsVodWebVTT::checkSomeSubtitlesSeen(int timeout) {

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));

        doNormalStopAndDestroy();
    }
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles) {

    ASSERT_NO_FATAL_FAILURE(checkSomeSubtitlesSeen());
}

// test that content with a large gap at the start of the subtitles results in tune being completed
TEST_P(ComponentTestsVodWebVTT, largeGapAtStartOfSubs) {

    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    EXPECT_EQ(::AbrSetSourceURI(session, "file://TestSource/testWSubOffset.m3u8", 0, ABR_POSITION_START_POINT), 0);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    }
    else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) <<
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";
    }

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));


        doNormalStopAndDestroy();
    }

}

// test that we can enable subtitles after delivery starts and it results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, EnableSubtitlesDuringPlayback) {
    // refresh streams will not enable subtitles
    porting::shared_ptr<SelectStreamsBlocker> blocker(new SelectStreamsBlocker);
    m_refreshStreamsCatcher.addProxy(blocker);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // change refresh streams callback to enable subtitles
        blocker->allowStreamsToBeSelected();
        // trigger refresh streams
        ::AbrTriggerStreamRefresh(m_session);
        // get some subtitles
        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));

        doNormalStopAndDestroy();
    }
}

// test that we can enable subtitles after delivery starts and it results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, EnableSubtitlesAtOffsettedStart) {
    // refresh streams will not enable subtitles
    porting::shared_ptr<SelectStreamsBlocker> blocker(new SelectStreamsBlocker);
    m_refreshStreamsCatcher.addProxy(blocker);

    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 10000, ABR_POSITION_START_POINT),0);
    
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) << 
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

     // change refresh streams callback to enable subtitles
     blocker->allowStreamsToBeSelected();
    // trigger refresh streams
    ::AbrTriggerStreamRefresh(m_session);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) << 
        "ABR_REFRESH_STREAMS not received, and no error status update seen";

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";

    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    EXPECT_EQ(9976, ::AbrGetLastSeekPosition(session, &clipping)); //  <- still seeked to position in from start
    EXPECT_EQ(clipping, ABR_SEEK_NOT_CLIPPED);

    if (!m_bailout) {

        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        doNormalStopAndDestroy();
    }
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_HalfBlank1) {

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxy> blockHalfSubtitles(new WebVTTAsyncBlockingEveryOtherProxy(false));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(blockHalfSubtitles);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));

        // Now the second subtitle chunk will be blocked
        m_subtitleCatcher->resetSubtitlesSeen();
        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(100 * 1000)); // Wait for another subtitle chunk

        doNormalStopAndDestroy();
    }
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
// Because the first WebVTT file has no PTS value, we disable syncing in chunk preprocessor
// probably needs to be handled better than this
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_HalfBlank2) {

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxy> blockHalfSubtitles(new WebVTTAsyncBlockingEveryOtherProxy(true));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(blockHalfSubtitles);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    ASSERT_NO_FATAL_FAILURE(checkSomeSubtitlesSeen());
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
// Because the first WebVTT file has no PTS value, we disable syncing in chunk preprocessor
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_EventHalfBlank) {
    
    ProxyTimer m_eventTimer;
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<EventPlaylistAsyncRequest> eventDownloadProxy(new EventPlaylistAsyncRequest(m_eventTimer, 30000));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(eventDownloadProxy);
    porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxy> blockHalfSubtitles(new WebVTTAsyncBlockingEveryOtherProxy(true));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(blockHalfSubtitles);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    m_eventTimer.start();
    ASSERT_NO_FATAL_FAILURE(checkSomeSubtitlesSeen(40 * 1000));
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_Event) {

    ProxyTimer m_eventTimer;
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<EventPlaylistAsyncRequest> eventDownloadProxy(new EventPlaylistAsyncRequest(m_eventTimer, 30000));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(eventDownloadProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    m_eventTimer.start();
    ASSERT_NO_FATAL_FAILURE(checkSomeSubtitlesSeen());
}

void ComponentTestsVodESAudio::SetUp() {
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

    m_ptsTrack =  new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(m_ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
}

void ComponentTestsVodESAudio::checkAudioSeen(int AVSeenTimeout) {
    EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(AVSeenTimeout));
    EXPECT_TRUE(m_ptsTrack->audioSeen());
    // wait for some data callbacks made
    EXPECT_TRUE(m_audioCatcher->waitForId(m_streamCatcher->getAudioId(), 10 * 1000));
}

// test that content with alternative audio but no HandleAllPES callback plays like content with no alternative audio
TEST_P(ComponentTestsVodESAudio,NoHandleAllPESCallbackTreatedLikeNormalContent) {


    m_callbacks._demux._handleAllPes = NULL;

    // Not using the PES CreateAndSetSource since there will not be a REFRESH_STREAMS callback
    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        doNormalStopAndDestroy();
    }

}

// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio) {

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        doNormalStopAndDestroy();

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getVideoPts(), m_ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}


// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudioThenSeek) {

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        ::AbrSeek(m_session, 10000, ABR_POSITION_START_POINT);
        // Get the seek position to ensure the seek has completed before we reset m_ptsTrack
        ::AbrGetLastSeekPosition(m_session, 0);
        m_ptsTrack->reset();

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        doNormalStopAndDestroy();

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getVideoPts(), m_ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}


// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_Event) {

    ProxyTimer m_eventTimer;
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<EventPlaylistAsyncRequest> eventDownloadProxy(new EventPlaylistAsyncRequest(m_eventTimer, 30000));
    m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(eventDownloadProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);

    m_eventTimer.start();

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        doNormalStopAndDestroy();

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getVideoPts(), m_ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Every second audio chunk starting with FIRST will be missing. Check that the SECOND audio and SECOND video are in sync.
// This triggers multiple downloads as the sync algorithm attempts to find matching audio and video chunks
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_HalfAudioDropped_StartWithFirst) {

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    // Make every second audio chunk missing, starting with the first one
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<BlockingEveryOtherAudioAsyncProxy> audioBlockerProxy(new BlockingEveryOtherAudioAsyncProxy(true));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(audioBlockerProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen(50 * 1000));

        doNormalStopAndDestroy();

        // check the first pair that we caught
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); 

        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Third audio chunk will be missing. Check that the FIRST audio and FIRST video are in sync.
// Does not drop any more audio chunks because that triggers resync of audio and video and outputs less chunks than we want (unpredictable)
// Making the second audio chunk missing causes some unpredictability as we don't know if the missing audio chunk will trigger audio 
// resyncing before or after we sync the first audio and video chunks, by the third audio chunk we expect to be synced and delivering and so
// the result is more predictable.
//
// This test has been disabled until the BufferReceiver-ChunkPreprocessor refactoring is completed as BufferReceiver
// currently downloads every audio chunk and then syncronization is checked. As a result if we've downloaded a lot of 
// chunks and video and audio are not synchronized we run out of buffer and BufferReceiver is blocked. 
// This behaviour causes intermittent failures.
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_ThirdAudioDropped) {
    
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    // Make third audio chunk missing
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<BlockingNthAudioAsyncProxy> audioBlockerProxy(new BlockingNthAudioAsyncProxy(3));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(audioBlockerProxy);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        // expected chunks are
        // Video, Audio
        // Video, Audio
        // Missing Chunk - Resync | Video?
        // Video, Audio
        EXPECT_TRUE(m_ptsTrack->NVideosAndMAudiosSeen(3, 3, 45 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        doNormalStopAndDestroy();

        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}

// test that content with Subtitles results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Starting near the end of asset triggers handleEndOfAssetDownload before the audio is downloaded
TEST_P(ComponentTestsVodESAudio, StartNearEndOfVOD) {

    // start new session at end of asset, should get data for last chunk through
    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource(ABR_POSITION_END_POINT));
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());
        // can stop now that start of chunk calls made and handleAllPes call made
        doNormalStopAndDestroy();

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getVideoPts(), m_ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));
    }
}

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// First video chunk will be missing
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_FirstVideoChunkMissing) {
    
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        LOG_WARNING("This test is currently disabled. It must be enabled ASAP.");
        // Sync algorithm does not deliver synced audio and video if the first video chunk is missing!
        // Delivers early audio chunk?
        FAIL_DISABLED_TEST();
        return;
    }
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        // Make the first video chunk missing
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<BlockingVideoAsyncProxy> blockFirstVideo(new BlockingVideoAsyncProxy(1, 1));
        m_asyncProxy->appendChainedAsyncRequestBeforeAbr(blockFirstVideo);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);
    }
    // We have to have a larger delay for the STREAMING_READY callback because we need to wait for the missing video 
    // segment to be consumed.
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
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) << 
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) << 
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) << 
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout, m_chunkDuration * 2)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";
    }
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());
        // expected chunks are:
        // Missing Video, Video, Audio, Video, Audio
        EXPECT_TRUE(m_ptsTrack->NVideosAndMAudiosSeen(2, 2, 30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); // check the first pair that we caught

        ABR_PTS_90_KHZ firstPts;
        EXPECT_TRUE(m_audioCatcher->idSeen(m_streamCatcher->getAudioId(), firstPts));

        doNormalStopAndDestroy();
    }
}

// Test for DE3452: end of stream is generated when last segment is missing
TEST_P(ComponentTestsVodESAudio, MissingFinalSegment) {

    int notFoundCounter = 0;
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        // Make the last video chunk missing
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<ObjectNotFoundOnFileName> missingLastVideo(new ObjectNotFoundOnFileName("45.ts", &notFoundCounter));
        m_asyncProxy->appendChainedAsyncRequestBeforeAbr(missingLastVideo);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);
    }
    // add a flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    // start a few chunks before end of asset so we are in normal streaming before the last chunk
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 50000, ABR_POSITION_START_POINT),0);
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout, 60000)) << 
            "ABR_END_OF_CONTENT not received, and no error status update seen";

        doNormalStopAndDestroy();
    }
}

// Test for CQ1599963: preProcessAsync callback fails, but we still use the right metadata in handle startOfChunk callback.
TEST_P(ComponentTestsVodESAudio, DISABLED_preProcessFails_rightMetadataInHandleStartOfChunk) {

    m_callbacks._network._preProcessAsync = &proxyPreProcessAsyncFailed;

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_NO_FATAL_FAILURE(checkAudioSeen());

        EXPECT_EQ(0, m_ptsTrack->getLastVideoSegmentId());
        EXPECT_EQ(16384, m_ptsTrack->getLastAudioSegmentId());

        doNormalStopAndDestroy();
    }
}

// This test checks the transmission of the ID3 headers through the handleAllPes
// callback when the 2nd bit of sessionConfig._metadataParsingControl is not set.
TEST_P(ComponentTestsVodESAudio, DISABLED_CheckID3HeadersWithoutStrippedConfig) {

    ID3PesCatcher *m_audioCatcher = new ID3PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(m_audioCatcher));
    
    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_audioCatcher->waitForAllPesCallback(porting::milliseconds(30 * 1000)));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        doNormalStopAndDestroy();

        EXPECT_TRUE(m_audioCatcher->gotID3Header());
    }
}

// This test checks the transmission of the ID3 headers through the handleAllPes
// callback when the 2nd bit of sessionConfig._metadataParsingControl is set.
TEST_P(ComponentTestsVodESAudio, DISABLED_CheckID3HeadersWithStrippedConfig) {
    
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        LOG_WARNING("This test is currently disabled. It must be enabled ASAP.");
        // ABR_METADATA_PARSE_ID3_HEADER_STRIPPED is ignored
        FAIL_DISABLED_TEST();
        return;
    }

    ID3PesCatcher *m_audioCatcher = new ID3PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(m_audioCatcher));
    
    // Set the ID3HeaderStripped config option
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._metadataParsingControl |= ABR_METADATA_PARSE_ID3_HEADER_STRIPPED;

    // We have to pass our local copy of config to the session.
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) << 
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) << 
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) << 
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) << 
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) << 
            "ABR_STREAMING_READY not received, and no error status update seen";
    }
    
    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_audioCatcher->waitForAllPesCallback(porting::milliseconds(30 * 1000)));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        doNormalStopAndDestroy();

        EXPECT_FALSE(m_audioCatcher->gotID3Header());
    }
}

// Audio segments should be discarded when their matching video segments are missing and
// if at least one not missing video segment has been delivered until then.
// If no not missing segments are delivered until then, the audio segments are going to be discarded
// when the next not missing segment will be delivered.
// The test checks that when only one video is delivered and the others are missing then only one audio is delivered.
// NOTE: test exits too quickly to see more than one audio delivered?
TEST_P(ComponentTestsVodESAudio, DiscardAudioIfVideoMissingAndMaxBufferLevel) {
    
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        // Make all the video chunks missing starting from the second
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<BlockingVideoAsyncProxy> blockAllTheVideoChunks(new BlockingVideoAsyncProxy(2, -1));
        m_asyncProxy->appendChainedAsyncRequestBeforeAbr(blockAllTheVideoChunks);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);
    }

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->NVideosAndMAudiosSeen(1, 1, 30 * 1000));

        // wait for some data callbacks made
        EXPECT_TRUE(m_audioCatcher->waitForId(m_streamCatcher->getAudioId(), 10 * 1000));

        // We should get 1 video and 1 audio segments. 
        // All the audio segments after the first one are discarded
        // because all the video segments after the first are missing.
        EXPECT_EQ(1, m_ptsTrack->numAudioChunksSeen());
        EXPECT_EQ(1, m_ptsTrack->numVideoChunksSeen());

        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsVodESAudio, ChangeLanguage) {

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

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Change language
        m_ptsTrack->reset();
        m_ptsTrack->setExpectedAudioStreamId(16385);
        streamCatcher->setRequiredAudioSeq(1);
        ::AbrTriggerStreamRefresh(m_session);

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        doNormalStopAndDestroy();
    }
}

// DE3702: Requesting AbrTriggerStreamRefresh or AbrTriggerSubchannelRefresh while in seekable idle state: refreshStreams/refreshSubchannels will be triggered on next seek.
TEST_P(ComponentTestsVodESAudio, ChangeLanguage_refreshStreamsAndSubchannelsAfterStop) {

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

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ::AbrStop(m_session, ABR_STOP_MOSTLY);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

        // Change language
        m_ptsTrack->reset();
        m_ptsTrack->setExpectedAudioStreamId(16385);
        streamCatcher->setRequiredAudioSeq(1);

        // Refresh streams and refresh subchannels will be called as soon as we seek
        ::AbrTriggerStreamRefresh(m_session);
        ::AbrTriggerSubchannelRefresh(m_session);
        ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
            "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        doNormalStopAndDestroy();
    }
}

void ComponentTestsInAndOutOfBandAudio::SetUp() {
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

    m_ptsTrack =  new StartOfChunkPtsTrack(16385);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(m_ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
}

void ComponentTestsInAndOutOfBandAudio::checkAudioSeen(int AVSeenTimeout) {
    EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(AVSeenTimeout));
    EXPECT_TRUE(m_ptsTrack->audioSeen());
    // wait for some data callbacks made
    EXPECT_TRUE(m_audioCatcher->waitForId(m_streamCatcher->getAudioId(), 10 * 1000));
}

// Switch from out-of-band to in-band audio. This test also verifies the fix for DE3702 - AbrTriggerStreamRefresh while in seekable idle state.
TEST_P(ComponentTestsInAndOutOfBandAudio, InAndOutOfBandAudio_switchFromInBandToOutOfBand) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    m_ptsTrack->setExpectedAudioStreamId(16385);
    streamCatcher->setRequiredAudioSeq(1);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen());

        ::AbrStop(m_session, ABR_STOP_MOSTLY);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

        // Change language
        m_ptsTrack->reset();
        streamCatcher->setRequiredAudioSeq(0); // Will choose in-band audio

        // Refresh streams and refresh subchannels will be called as soon as we seek
        ::AbrTriggerStreamRefresh(m_session);
        ::AbrSeek(m_session, 0, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        EXPECT_EQ(clipping, ABR_SEEK_NOT_CLIPPED);

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_FALSE(m_ptsTrack->audioAndVideoSeen(5 * 1000)); // no audio in a separate stream seen
        EXPECT_TRUE(m_ptsTrack->NVideosSeen(1, 5 * 1000));

        doNormalStopAndDestroy();
    }
}

// Switch from in-band to out-of-band audio. This test also verifies the fix for DE3702 - AbrTriggerStreamRefresh while in seekable idle state.
TEST_P(ComponentTestsInAndOutOfBandAudio, InAndOutOfBandAudio_switchFromOutOfBandToInBand) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    streamCatcher->setRequiredAudioSeq(0); // Will choose in-band audio

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_FALSE(m_ptsTrack->audioAndVideoSeen(5 * 1000)); // no audio in a separate stream seen
        EXPECT_TRUE(m_ptsTrack->NVideosSeen(1, 5 * 1000));

        ::AbrStop(m_session, ABR_STOP_MOSTLY);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

        // Change language
        m_ptsTrack->reset();
        m_ptsTrack->setExpectedAudioStreamId(16385);
        streamCatcher->setRequiredAudioSeq(1); // Will choose audio in a separate stream

        // Refresh streams and refresh subchannels will be called as soon as we seek
        ::AbrTriggerStreamRefresh(m_session);
        ::AbrSeek(m_session, 0, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        EXPECT_EQ(clipping, ABR_SEEK_NOT_CLIPPED);

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioSeen()); // We received audio 16385 (separate audio stream)

        doNormalStopAndDestroy();
    }
}

void ComponentTestsVodSubtitlesAudio::SetUp() {
    ComponentTests::SetUp();

    m_subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(m_subtitleCatcher));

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

    m_ptsTrack =  new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(m_ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

}

// Test that plays an asset that contains audio and subtitles
TEST_P(ComponentTestsVodSubtitlesAudio, DISABLED_GetSomeAudioAndSubtitles) {

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastAudioPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // We don't know if we have a video chunk yet, so let's compare subtitles to audio

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        doNormalStopAndDestroy();
    }
}

// Check that if some subtitle chunks are missing (or contain no captions for the current time),
// we still sync video, audio and subtitles OK when they recover and video and audio stay synced while subtitles are missing.
TEST_P(ComponentTestsVodSubtitlesAudio, DISABLED_GetSomeAudioAndSubtitles_SomeSubtitleChunksMissing) {

    // make the second subtitle file empty
    WebVTTBlockingSecondSubtitleWaitInterface* subtitleBlocker = NULL;
    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncVodToLiveManifestProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleDownloadProxy> subtitleBlockerProxy(new WebVTTAsyncBlockingSecondSubtitleDownloadProxy());
        // this copy of the pointer looks like a bad idea, but it will stay alive as long as m_asyncIssueHttpRequestCatcher is not cleared
        subtitleBlocker = subtitleBlockerProxy.get();
        m_asyncVodToLiveManifestProxy->appendChainedAsyncRequestBeforeAbr(subtitleBlockerProxy);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncVodToLiveManifestProxy);
    }

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastAudioPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // We don't know if we have a video chunk yet (CQ1837962), so let's compare subtitles to audio

        EXPECT_TRUE(m_ptsTrack->NVideosAndMAudiosSeen(2, 2, 60 * 1000)); // The first video start chunk sometimes is not delivered (CQ1837962), but by the time we get second audio we should definitely have at least one video!
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        // Now let's block the next subtitle chunk
        EXPECT_TRUE(subtitleBlocker->waitUntilSubtitlesBlocked(porting::milliseconds(50 * 1000)));

        // Subtitles out of sync, the rest in sync
        EXPECT_FALSE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); // audio and video should still be in sync

        // Stop blocking subtitles
        m_subtitleCatcher->resetSubtitlesSeen();
        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(60 * 1000));

        // All in sync again
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        doNormalStopAndDestroy();
    }
}

// Check that if the second audio chunk is missing (or contain no captions for the current time),
// we still sync video, audio and subtitles OK when audio recovers
TEST_P(ComponentTestsVodSubtitlesAudio, DISABLED_GetSomeAudioAndSubtitles_BlockSecondAudio) {

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        // Block the second audio chunk
        porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
        porting::shared_ptr<BlockingNthAudioAsyncProxy> audioBlockerProxy(new BlockingNthAudioAsyncProxy(3));
        m_asyncProxy->appendChainedAsyncRequestBeforeAbr(audioBlockerProxy);
        m_asyncIssueHttpRequestCatcher.m_proxies.clear();
        m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);
    }

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));

        // Audio and video are in sync
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));
        // Mising audio segment is not delivered, so expected sequence is
        // Video, Audio, Subtitle
        // Video
        // Audio, Video
        // Subtitle, Audio, Video
        // Wait for second video chunk to arrive before testing audio sync for 3rd video chunk
        EXPECT_TRUE(m_ptsTrack->NVideosSeen(2, 30 * 1000));

        // Wait for subtitles and next audio and video and check everything again
        m_subtitleCatcher->resetSubtitlesSeen();
        m_ptsTrack->reset();
        EXPECT_TRUE(m_subtitleCatcher->subtitlesSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->audioAndVideoSeen(30 * 1000));
        EXPECT_TRUE(m_ptsTrack->NVideosAndMAudiosSeen(2, 2, 30 * 1000));

        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
        EXPECT_TRUE(twoPtsValuesAreInSync(m_ptsTrack->getLastVideoPts(), m_ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

        doNormalStopAndDestroy();
    }
}

// Tests the results of API method AbrQuerySourceUri. 
// No chunks should be delivered and the refreshSubchannels callback should be raised normally.

/// @TODO : This test currently causes a core dump (probably something to do with the refresh streams and subchannels callback 
// handlers that are registered for this class) so will need to be fixed....
TEST_P(ComponentTestsVodSubtitlesAudio, DISABLED_CallAbrQuerySourceUri) {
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

TEST_P(ComponentTestsAudioContentWithDiscontinuity, DISABLED_DetectDiscontinuityInHandleAllPes) {

    if(GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        LOG_WARNING("This test is currently disabled. It must be enabled ASAP.");
        FAIL_DISABLED_TEST();
        return;
    }

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack(16384);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
   
    ::AbrStart(m_session);
    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    EXPECT_TRUE(audioCatcher->waitToDetectDiscontinuity(70 * 1000));

    doNormalStopAndDestroy();

}

// DE3766 - We do not send endOfContent if we refresh streams while network is down.
// ** No longer tested** DE3792 - We do RetrySetUrl in SeekableIdle.
// DE5380 implementation changed behaviour when playlist downloads fail during network unavailable
// no longer go back to master playlist - prevents positioning giving up while network is down
TEST_P(ComponentTestsVodESAudio, RefreshStreamsWhileNetworkUnavailable_noEndOfContent) {

    struct MyEndOfContentCatcher: public CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION> {
        bool m_endOfContentSeen;
        porting::condition m_conditionEndOfContent;
        mutable porting::mutex m_lockEndOfContentStatus;

        MyEndOfContentCatcher() : m_endOfContentSeen(false) {}

        void execute(ABR_SESSION session) {
            m_endOfContentSeen = true;
        }

        bool waitForEndOfContent(DurationMs timeout = 5000) {
            porting::mutex::scoped_lock lock(m_lockEndOfContentStatus);
            m_conditionEndOfContent.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_endOfContentSeen));
            return m_endOfContentSeen;
        }
    };

    MyEndOfContentCatcher *myEndOfContentProxy = new MyEndOfContentCatcher();
    m_endOfContentCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy*>(myEndOfContentProxy)));

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    streamCatcher->setRequiredAudioSeq(0); // start with Italian language
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    m_ptsTrack->setExpectedAudioStreamId(16384);

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    ProxyTimer liveTimer;
    liveTimer.start();
    porting::shared_ptr<NetworkLossTriggerBySegmentAsyncRequest> netDown(new NetworkLossTriggerBySegmentAsyncRequest(liveTimer, "indexAudioENG.m3u8", 30000)); // block network when we try to download the new audio playlist after refreshing streams
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(netDown);

    int mainPlaylistCount = 0;
    porting::shared_ptr<CatchPlaylistDownload> catchPlaylistDownload(new CatchPlaylistDownload("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testMultiAudio/index.m3u8", &mainPlaylistCount));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(catchPlaylistDownload);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        EXPECT_TRUE(m_ptsTrack->NVideosSeen(1, 5 * 1000));

        // Change language to English
        m_ptsTrack->reset();
        m_ptsTrack->setExpectedAudioStreamId(16385);
        streamCatcher->setRequiredAudioSeq(1);
        ::AbrTriggerStreamRefresh(m_session);
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_STREAMS, &m_bailout)) <<
            "ABR_REFRESH_STREAMS not received, and no error status update seen";

        // DE3766: There should be no end of content.
        EXPECT_FALSE(myEndOfContentProxy->waitForEndOfContent());

        // DE3792: Main playlist should be downloaded twice. Second time comes from ERetrySetUrl, which is not ignored in SeekableIdle.
        // EXPECT_EQ(2, mainPlaylistCount);

        doNormalStopAndDestroy();
    }
}

// instantiate Test cases for Asynchronous HTTP client 
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsVodWebVTT, testing::ValuesIn(getConfigsAndUris(VOD_WEBVTT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsVodESAudio, testing::ValuesIn(getConfigsAndUris(VOD_MULTI_AUDIO, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsInAndOutOfBandAudio, testing::ValuesIn(getConfigsAndUris(VOD_IN_AND_OUT_OF_BAND_AUDIO, ABR_HTTP_ASYNC_TYPE)));

// It must be enabled ASAP
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsVodSubtitlesAudio, testing::ValuesIn(getConfigsAndUris(VOD_SUBTITLES_MULTI_AUDIO, ABR_HTTP_ASYNC_TYPE)));

#ifdef ABR_USE_STREAM_FLAGS
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsAudioContentWithDiscontinuity, testing::ValuesIn(getConfigsAndUris(AUDIO_DISCONTINUITY_CONTENT, ABR_HTTP_ASYNC_TYPE)));
#endif // ABR_USE_STREAM_FLAGS
#endif

}; // namespace abr
