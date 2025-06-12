/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "StateOperationsTests.h"
#include "CopyTransferHandler.h"

#include "MockNotificators.h"

namespace abr {

    EventResult StateOperationsTests::startDownload(IdleState *idleState) {
        return idleState->startDownload();
    }

    StateOperationsTests::StateOperationsTests()
        : m_systemCounter(0)
        , m_cr(*this, m_systemCounter, m_deliveryMode, *this, *this, *this, m_config) {
        // Initializing Protocol
        const porting::string str = "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
            "1000.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
            "2000.m3u8\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "3000.m3u8\n";
        porting::vector<char> document(str.begin(), str.end());
        m_protocol.reset(new HlsProtocol(NULL, m_config, *this, *this, *this, "http://unittest/master.m3u8", "http://unittest/master.m3u8", document, *this, *this, *this, *this, ""));

        // Initializing state context
        m_dummyCtx.reset(new StateContext(m_config, *this, m_segmenterProvider, *this, *this, *this));
        m_dummyCtx->m_protocol = m_protocol;
        m_dummyCtx->m_protocolSelector.reset(new ProtocolSelector(NULL, m_config, *this, *this, *this, *this, *this, m_segmenterProvider, *this));

        m_dummyCtx->getTransfer(VideoMemoryPool).m_handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 1000000, 0);
        m_dummyCtx->getTransfer(AudioMemoryPool).m_handle = HttpHandleWrapper::create(*this, AudioMemoryPool, 1000000, 0);
        m_dummyCtx->getTransfer(SubtitleMemoryPool).m_handle = HttpHandleWrapper::create(*this, SubtitleMemoryPool, 1000000, 0);
    }

    TEST_F(StateOperationsTests, StartDownloadFromIdleState) {

        IdleState idleState(m_dummyCtx);

        // UrlBuilder's status is abr::Ok
        EventResult event = startDownload(&idleState);
        EXPECT_STREQ("TuningState", event.getNewState()->getName().c_str());
        EXPECT_STREQ("DownloadForTune", event.getPostEventAction()->getName().c_str());

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        event = startDownload(&idleState);
        EXPECT_STREQ("RetrySetUrl", event.getPostEventAction()->getName().c_str());

        (*event.getPostEventAction())(&m_cr);
        EXPECT_STREQ("ERetrySetUrl", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);
        EXPECT_EQ(0, m_cr.m_delay);
    }

    TEST_F(StateOperationsTests, handleQueryIframeDetailsOnInvalidStates) {

        EXPECT_EQ(0, m_uriDetailsCallbackCount);
        porting::shared_ptr<ECancelAllTransfers> cancelAllTransfers(new ECancelAllTransfers(m_protocol));
        CancellingState cancellingState(m_dummyCtx, cancelAllTransfers);
        checkEmptyUriCallbackResult(cancellingState, 1);
        ReloadState reloadState(m_dummyCtx, NULL);
        checkEmptyUriCallbackResult(reloadState, 2);
        porting::shared_ptr<ExGracefulStop> shutDownEvent;
        StoppingState stoppingState(m_dummyCtx, shutDownEvent);
        checkEmptyUriCallbackResult(stoppingState, 3);
        TuningState tunningState(m_dummyCtx);
        checkEmptyUriCallbackResult(tunningState, 4);
    }

    TEST_F(StateOperationsTests, ExitWhileCancelling) {
        MockAbrCallbacks callback;
        ExGracefulStop gracefulStopEvent(callback);
        porting::shared_ptr<ECancelAllTransfers> cancelAllTransfers(new ECancelAllTransfers(m_protocol));
        CancellingState cancellingState(m_dummyCtx, cancelAllTransfers);
        EventResult result = cancellingState.visit(gracefulStopEvent);

        EXPECT_FALSE(NULL == gracefulStopEvent.protocol.get()); // not null anymore
        EXPECT_STREQ("Stopping->SeekableIdle", result.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", result.getPostEventAction()->getName().c_str());
    }

    TEST_F(StateOperationsTests, HandleStartDocumentEventFromPositioningState) {

        // UrlBuilder's status is abr::NotReady
        EStartDocumentTransfer event(VideoMemoryPool, NULL);
        PositioningState positioningState(m_dummyCtx);

        EventResult nextEvent = positioningState.visit(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        //Try again
        nextEvent = positioningState.handle(event);
        EXPECT_STREQ("DownloadDocument", nextEvent.getPostEventAction()->getName().c_str());

        (*nextEvent.getPostEventAction())(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        nextEvent = positioningState.handle(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        // Trigger the cancel action
        AEnsureCancelled* nextActionCancel = static_cast<AEnsureCancelled*>(nextEvent.getPostEventAction());
        (*nextActionCancel)(&m_cr);

        // Trigger the reload manifest action for the master playlist
        porting::auto_ptr<CancellingState> cancelState(static_cast<CancellingState*>(nextEvent.releaseNewState()));
        AReload* nextActionReload = static_cast<AReload*>(cancelState->m_cancelCtx->postCancelAction.get());
        (*nextActionReload)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(3, m_cr.m_eventsQueued);

        // Trigger the DocumentTransferComplete action
        ReloadState* reloadState = static_cast<ReloadState*>(cancelState->m_cancelCtx->nextState.get());
        UriRedirection urlState;
        porting::string str("");
        porting::vector<char> document(str.begin(), str.end());
        EDocumentTransferComplete documentTransferCompleteEvent(VideoMemoryPool, 0, 200, urlState, document, this);
        nextEvent = reloadState->visit(documentTransferCompleteEvent);
        EXPECT_STREQ("PositioningState", nextEvent.getNewState()->getName().c_str());
        // There is no postEventAction for master playlist reload (when playlist URL changes)
        EXPECT_EQ(NULL, nextEvent.getPostEventAction());
        EXPECT_FALSE(notificatorCalled);

    }

    TEST_F(StateOperationsTests, HandleStartDocumentEventFromStreamingState) {

        // UrlBuilder's status is abr::NotReady
        EStartDocumentTransfer event(VideoMemoryPool, NULL);
        StreamingState streamingState(m_dummyCtx);
        EventResult nextEvent = streamingState.visit(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        //Try again
        nextEvent = streamingState.handle(event);
        EXPECT_STREQ("DownloadDocument", nextEvent.getPostEventAction()->getName().c_str());

        (*nextEvent.getPostEventAction())(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        nextEvent = streamingState.handle(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        // Trigget the cancel action
        AEnsureCancelled* nextActionCancel = static_cast<AEnsureCancelled*>(nextEvent.getPostEventAction());
        (*nextActionCancel)(&m_cr);

        // Trigger the reload manifest action for the master playlist
        porting::auto_ptr<CancellingState> cancelState(static_cast<CancellingState*>(nextEvent.releaseNewState()));
        AReload* nextActionReload = static_cast<AReload*>(cancelState->m_cancelCtx->postCancelAction.get());
        (*nextActionReload)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(3, m_cr.m_eventsQueued);

        // Trigger the DocumentTransferComplete action
        ReloadState* reloadState = static_cast<ReloadState*>(cancelState->m_cancelCtx->nextState.get());
        UriRedirection urlState;
        porting::string str("");
        porting::vector<char> document(str.begin(), str.end());
        EDocumentTransferComplete documentTransferCompleteEvent(VideoMemoryPool, 0, 200, urlState, document, this);
        nextEvent = reloadState->visit(documentTransferCompleteEvent);
        EXPECT_STREQ("StreamingState", nextEvent.getNewState()->getName().c_str());
        // There is no postEventAction for master playlist reload (when playlist URL changes)
        EXPECT_EQ(NULL, nextEvent.getPostEventAction());
        EXPECT_FALSE(notificatorCalled);
    }

    TEST_F(StateOperationsTests, HandleStartFragmentEventFromPositioningState) {

        MockFragmentRequesterProgressNotificator notifier;
        {
            using namespace testing;
            EXPECT_CALL(notifier, requestUpdatesObservedTransferRate()).Times(AnyNumber()).WillRepeatedly(Return(true));
            EXPECT_CALL(notifier, requestFixedTimeoutDuration()).Times(AnyNumber()).WillRepeatedly(Return(30 * MILLISECONDS_IN_SECOND));

            EXPECT_CALL(notifier, getSegmentCount()).Times(AnyNumber()).WillRepeatedly(Return(porting::shared_ptr<SegmentCount>(new SegmentCount(0, 1, 0))));
        }

        // UrlBuilder's status is abr::NotReady
        EStartFragmentTransfer event(VideoMemoryPool, &notifier);
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent = positioningState.visit(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        //Try again
        nextEvent = positioningState.handle(event);
        EXPECT_STREQ("DownloadFragment", nextEvent.getPostEventAction()->getName().c_str());

        (*nextEvent.getPostEventAction())(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        nextEvent = positioningState.handle(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        // Trigger the cancel action
        AEnsureCancelled* nextActionCancel = static_cast<AEnsureCancelled*>(nextEvent.getPostEventAction());
        (*nextActionCancel)(&m_cr);

        // Trigger the reload manifest action for the master playlist
        porting::auto_ptr<CancellingState> cancelState(static_cast<CancellingState*>(nextEvent.releaseNewState()));
        AReload* nextActionReload = static_cast<AReload*>(cancelState->m_cancelCtx->postCancelAction.get());
        (*nextActionReload)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(3, m_cr.m_eventsQueued);

        // Trigger the DocumentTransferComplete action
        ReloadState* reloadState = static_cast<ReloadState*>(cancelState->m_cancelCtx->nextState.get());
        UriRedirection urlState;
        porting::string str("");
        porting::vector<char> document(str.begin(), str.end());
        EDocumentTransferComplete documentTransferCompleteEvent(VideoMemoryPool, 0, 200, urlState, document, this);
        nextEvent = reloadState->visit(documentTransferCompleteEvent);
        EXPECT_STREQ("PositioningState", nextEvent.getNewState()->getName().c_str());
        // There is no postEventAction for master playlist reload (when playlist URL changes)
        EXPECT_EQ(NULL, nextEvent.getPostEventAction());
        EXPECT_FALSE(notificatorCalled);
    }

    TEST_F(StateOperationsTests, HandleStartFragmentEventFromStreamingState) {
        MockFragmentRequesterProgressNotificator notifier;
        {
            using namespace testing;
            EXPECT_CALL(notifier, requestUpdatesObservedTransferRate()).Times(AnyNumber()).WillRepeatedly(Return(true));
            EXPECT_CALL(notifier, requestFixedTimeoutDuration()).Times(AnyNumber()).WillRepeatedly(Return(30 * MILLISECONDS_IN_SECOND));

            EXPECT_CALL(notifier, getSegmentCount()).Times(AnyNumber()).WillRepeatedly(Return(porting::shared_ptr<SegmentCount>(new SegmentCount(0, 1, 0))));
        }
        // UrlBuilder's status is abr::NotReady
        EStartFragmentTransfer event(VideoMemoryPool, &notifier);
        StreamingState streamingState(m_dummyCtx);
        EventResult nextEvent = streamingState.visit(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        //Try again
        nextEvent = streamingState.handle(event);
        EXPECT_STREQ("DownloadFragment", nextEvent.getPostEventAction()->getName().c_str());

        (*nextEvent.getPostEventAction())(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        nextEvent = streamingState.handle(event);
        EXPECT_STREQ("CancellingState->ReloadState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextEvent.getPostEventAction()->getName().c_str());

        // Trigget the cancel action
        AEnsureCancelled* nextActionCancel = static_cast<AEnsureCancelled*>(nextEvent.getPostEventAction());
        (*nextActionCancel)(&m_cr);

        // Trigger the reload manifest action for the master playlist
        porting::auto_ptr<CancellingState> cancelState(static_cast<CancellingState*>(nextEvent.releaseNewState()));
        AReload* nextActionReload = static_cast<AReload*>(cancelState->m_cancelCtx->postCancelAction.get());
        (*nextActionReload)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(3, m_cr.m_eventsQueued);

        // Trigger the DocumentTransferComplete action
        ReloadState* reloadState = static_cast<ReloadState*>(cancelState->m_cancelCtx->nextState.get());
        UriRedirection urlState;
        porting::string str("");
        porting::vector<char> document(str.begin(), str.end());
        EDocumentTransferComplete documentTransferCompleteEvent(VideoMemoryPool, 0, 200, urlState, document, this);
        nextEvent = reloadState->visit(documentTransferCompleteEvent);
        EXPECT_STREQ("StreamingState", nextEvent.getNewState()->getName().c_str());
        // There is no postEventAction for master playlist reload (when playlist URL changes)
        EXPECT_EQ(NULL, nextEvent.getPostEventAction());
        EXPECT_FALSE(notificatorCalled);
    }

    TEST_F(StateOperationsTests, DownloadDocumentFailed) {

        // Vector of failure reasons and posted events
        porting::vector<porting::shared_ptr<ActionExpectation> > cases;
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_COMPLETE, 0, 200, ABR_STATUS_NOT_A_PROBLEM, -1, "")));
        // Will retry, so one extra event will be queued
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_CANCELLED, 1, 0, ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT, -1, "ERetrySetUrl")));
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE, 1, 0, ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, 2250, "ERetrySetUrl")));
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_SERVER_UNREACHABLE, 1, 0, ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, 2250, "ERetrySetUrl")));
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_SERVER_UNREACHABLE, 1, 500, ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, -1, "ERetrySetUrl")));
        // Will retry, so one extra event will be queued
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_CANCELLED, 2, 415, ABR_STATUS_MALFORMED_URI, -1, "ERetrySetUrl")));
        // Will retry, so one extra event will be queued
        cases.push_back(porting::shared_ptr<ActionExpectation>(new ActionExpectation(ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED, 3, 0, ABR_STATUS_MALFORMED_URI, -1, "ERetrySetUrl")));

        for (size_t i = 0; i < cases.size(); ++i) {

            ::testing::internal::ScopedTrace GTEST_CONCAT_TOKEN_(gtest_trace_, __LINE__)(__FILE__, __LINE__, ::testing::Message() << "Case " << i);

            UriRedirection urlState;
            TuningState tuningState(m_dummyCtx);

            // Pass the protocol
            ETuneComplete tuneEvent(true);
            tuneEvent.setProtocol(m_protocol);
            tuningState.visit(tuneEvent);

            // Create a failure
            EDocumentTransferFailed event(VideoMemoryPool, 0, cases[i]->failureReason, cases[i]->statusCode, urlState, this);
            EventResult nextEvent = tuningState.visit(event);
            EXPECT_STREQ("IdleState", nextEvent.getNewState()->getName().c_str());
            EXPECT_STREQ("TuningFailed", nextEvent.getPostEventAction()->getName().c_str());
            ATuningFailed* nextAction = static_cast<ATuningFailed*>(nextEvent.getPostEventAction());
            (*nextAction)(&m_cr);
            EXPECT_EQ(cases[i]->status, nextAction->m_status);
            checkQueuedAction(cases[i]);
        }
    }

    TEST_F(StateOperationsTests, DownloadDocumentRedirected) {

        IdleState idleState(m_dummyCtx);

        // UrlBuilder's status is abr::Ok
        EventResult event = startDownload(&idleState);
        EXPECT_STREQ("TuningState", event.getNewState()->getName().c_str());
        EXPECT_STREQ("DownloadForTune", event.getPostEventAction()->getName().c_str());

        porting::shared_ptr<ContentState> nextState(event.releaseNewState());
        porting::shared_ptr<Action> nextAction(event.releasePostEventAction());
       porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders(new porting::vector<porting::string>);

        (*nextAction)(&m_cr);
        ElapsedSystemTimer timer(m_systemCounter);
        porting::auto_ptr<TimeoutModel> timeoutModel(new FixedTimeoutModel(timer.elapsed(), 30000));

        m_dummyCtx->getTransfer(VideoMemoryPool).m_activeTransfer.reset(new CopyTransferHandler(m_dummyCtx->getTransfer(VideoMemoryPool).m_handle, timeoutModel, m_cr, NULL, -1, requestedPrivateHeaders));

        m_dummyCtx->getTransfer(VideoMemoryPool).m_activeTransfer->urlState().m_sourceUri = "http://source.location/test";
        m_dummyCtx->getTransfer(VideoMemoryPool).m_activeTransfer->urlState().m_tokenisedUri = "http://source.location/test";

        m_dummyCtx->getTransfer(VideoMemoryPool).m_timeoutTask.reset(new TestCancellableWorkFunctor());

        ETransferRedirected redirectEvent(VideoMemoryPool, "http://redirected.location/test", m_dummyCtx->getTransfer(VideoMemoryPool).m_handle, m_dummyCtx->getTransfer(VideoMemoryPool).m_activeTransfer.get());
        event = nextState->visit(redirectEvent);
        EXPECT_FALSE(event.hasNewState());

        nextAction.reset(event.releasePostEventAction());
        (*nextAction)(&m_cr);

        EXPECT_STREQ("http://redirected.location/test", m_dummyCtx->getTransfer(VideoMemoryPool).m_activeTransfer->urlState().m_tokenisedUri.c_str());
    }


    RETRIEVAL_ERROR_ACTION StateOperationsTests::handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
        RETRIEVAL_ERROR_ACTION result = ABR_RETRY;
        if (abrStatus == ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION) {
            result = ABR_DONT_RETRY;
        }
        return result;
    }

    void StateOperationsTests::checkQueuedAction(const porting::shared_ptr<ActionExpectation>& actionExpectation) {
        EXPECT_STREQ(actionExpectation->lastEventNameQueued.c_str(), m_cr.m_lastEventNameQueued.c_str());
        if (actionExpectation->delay >= 0) {
            EXPECT_EQ(actionExpectation->delay, m_cr.m_delay);
        }
        EXPECT_EQ(actionExpectation->eventsQueued, m_cr.m_eventsQueued);
    }

    TEST_F(StateOperationsTests, DownloadFragmentFailed) {

        porting::list<ABR_ASYNC_RESULT> results = porting::list_of<ABR_ASYNC_RESULT>
            (ABR_ASYNC_RESULT_COMPLETE)
            (ABR_ASYNC_RESULT_CANCELLED)
            (ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE)
            (ABR_ASYNC_RESULT_SERVER_UNREACHABLE)
            (ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED)
            (ABR_ASYNC_RESULT_PROXY_UNREACHABLE);

        const UriRedirection urlState;
        PositioningState positioningState(m_dummyCtx);
        StreamingState streamingState(m_dummyCtx);
        const porting::vector<ABR_HTTP_TRANSFER_PIECE> pieces;

        MockFragmentRequesterProgressNotificator notifier;
        {
            using namespace testing;
            EXPECT_CALL(notifier, requestUpdatesObservedTransferRate()).Times(AnyNumber()).WillRepeatedly(Return(true));
            EXPECT_CALL(notifier, requestFixedTimeoutDuration()).Times(AnyNumber()).WillRepeatedly(Return(30 * MILLISECONDS_IN_SECOND));

            EXPECT_CALL(notifier, getSegmentCount()).Times(AnyNumber()).WillRepeatedly(Return(porting::shared_ptr<SegmentCount>(new SegmentCount(0, 1, 0))));
        }

        for (porting::list<ABR_ASYNC_RESULT>::const_iterator result = results.begin(); result != results.end(); ++result) {
            // is this a useful test with no notifier and no pieces?
            EFragmentTransferFailed event(VideoMemoryPool, 0, m_dummyCtx->getTransfer(VideoMemoryPool).m_handle, urlState, *result, 0, pieces, 0, &notifier, porting::shared_ptr<CsmLicense>(), false);

            // From positioning state
            EventResult nextEvent = positioningState.visit(event);
            EXPECT_FALSE(nextEvent.hasNewState());
            EXPECT_FALSE(nextEvent.hasPostEventAction());

            // From streaming state
            nextEvent = streamingState.visit(event);
            EXPECT_FALSE(nextEvent.hasNewState());
            EXPECT_FALSE(nextEvent.hasPostEventAction());
        }
    }

    TEST_F(StateOperationsTests, TransitionsUsingContentDirector) {

        // Initializing content director
        m_contentDirector.reset(new ContentDirector(m_config, *this, m_segmenterProvider, *this, *this, *this));
        m_contentDirector->linkHttpHandleToPool(m_dummyCtx->getTransfer(VideoMemoryPool).m_handle, VideoMemoryPool);
        m_contentDirector->linkHttpHandleToPool(m_dummyCtx->getTransfer(AudioMemoryPool).m_handle, AudioMemoryPool);
        m_contentDirector->linkHttpHandleToPool(m_dummyCtx->getTransfer(SubtitleMemoryPool).m_handle, SubtitleMemoryPool);

        // From IdleState

        ExSetUrl eventExSetUrl("", ExSetUrl::FULL_TUNE);
        m_contentDirector->dispatchEvent(eventExSetUrl);

        // From TuningState
        ETuneComplete eventTuneComplete(true);
        eventTuneComplete.setProtocol(m_protocol);
        m_contentDirector->dispatchEvent(eventTuneComplete);

        // From Positioning state
        EStartDocumentTransfer event(VideoMemoryPool, NULL);
        porting::auto_ptr<Action> nextAction = m_contentDirector->dispatchEvent(event);
        EXPECT_STREQ("PositioningState", m_contentDirector->getState()->getName().c_str());
        EXPECT_STREQ("DownloadDocument", nextAction->getName().c_str());

        (*nextAction)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(1, m_cr.m_eventsQueued);

        // UrlBuilder's status is abr::StateChanged
        m_helper.builder->changeBaseAndToken("http://unittest", "?token");
        nextAction = m_contentDirector->dispatchEvent(event);
        EXPECT_STREQ("CancellingState->ReloadState", m_contentDirector->getState()->getName().c_str());
        EXPECT_STREQ("AEnsureCancelled", nextAction->getName().c_str());

        // Trigger the cancel action
        AEnsureCancelled* nextActionCancel = static_cast<AEnsureCancelled*>(nextAction.get());
        nextActionCancel->m_protocol = m_protocol;
        (*nextActionCancel)(&m_cr);
        CancellingState* cancellingState = static_cast<CancellingState*>(m_contentDirector->getState());
        EXPECT_STREQ("ReloadState", cancellingState->m_cancelCtx->nextState->getName().c_str());
        EXPECT_STREQ("Reload", cancellingState->m_cancelCtx->postCancelAction->getName().c_str());

        // Trigger the reload manifest action
        AReload* nextActionReload = static_cast<AReload*>(cancellingState->m_cancelCtx->postCancelAction.get());
        (*nextActionReload)(&m_cr);
        EXPECT_STREQ("ETimeoutCheck", m_cr.m_lastEventNameQueued.c_str());
        EXPECT_EQ(3, m_cr.m_eventsQueued);

    }

    TEST_F(StateOperationsTests, CheckPreProcessInfo) {

        IdleState idleState(m_dummyCtx);

        const porting::string masterPlaylist =
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";
        porting::vector<char> document(masterPlaylist.begin(), masterPlaylist.end());

        SubChannel subchannel("Bitrate/3000000", false);
        setActiveSubchannel(subchannel);

        porting::shared_ptr<HlsProtocol> protocol(new HlsProtocol(NULL, m_config, *this, *this, *this, "http://unittest/master.m3u8", "http://unittest/master.m3u8", document, *this, *this, *this, *this, ""));
        m_protocol = protocol;
        m_dummyCtx->m_protocol = m_protocol;

        // Tune
        ATune tuneAction(m_protocol, ABR_DELIVERY_MODE_DELIVERING);
        (tuneAction)(&m_cr);

        //Test hack to complete the tune.  Would normally be called as next event
        m_protocol->completeTune(0);

        // Position
        trick_mode::TrickModeConfiguration trickMode;
        UtcTimeBounds bounds;
        APosition positionAction(m_protocol, SeekPosition(0, ABR_POSITION_START_POINT), false, trickMode, bounds);
        (positionAction)(&m_cr);

        const porting::string videoMediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",IV=0x000102030405060708090A0B0C0D0E0F,URI=\"807011000000000000000000000000\"\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"80\",IV=0x000102030405060708090A0B0C0D0E0F\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n";
        porting::vector<char> videoMediaDocument(videoMediaPlaylist.begin(), videoMediaPlaylist.end());

        PositioningState positioningState(m_dummyCtx);
        HlsProtocolDocumentRequesterProgressNotificator documentNotificator(protocol);
        HlsProtocolFragmentNotificator fragmentNotificator(protocol);

        // DocumentTransferComplete
        const porting::string url("");
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        porting::shared_ptr<AfterFinishTask> nextTask;
        ADocumentTransferComplete documentTransferCompleteAction(url, 0, &documentNotificator, nextTask, videoMediaDocument,  "", customPrivateHeaders);
        (documentTransferCompleteAction)(&m_cr);

        // StartFragmentTransfer
        unsigned char initialKey[16] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
        crypt::InitializationVector initialIv(
            IntType<crypt::InitializationVector::IV_ENCODING_RAW>(),
            porting::make_pair(static_cast<const unsigned char *>(initialKey), 16));
        // after document transfer completed, fragment transfer should have started and initialised the preprocess info
        ASSERT_FALSE(m_preprocessInfo.getIV().empty());
        EXPECT_EQ(0, memcmp((void*)&m_preprocessInfo.getIV()[0], (void*)&initialIv[0], 16));
        EStartFragmentTransfer startFragmentTransferEvent(VideoMemoryPool, &fragmentNotificator);
        startFragmentTransferEvent.preprocess.clone(m_preprocessInfo);
        EventResult nextEvent = positioningState.visit(startFragmentTransferEvent);

        // ADownloadFragment
        (*nextEvent.getPostEventAction())(&m_cr);

        // Normally this context will be filled in FragmentTransferHandler::dataReceived
        PreprocessContext context(VideoMemoryPool);
        context.m_preProcessingInfo.clone(m_preprocessInfo);
        context.m_notificator = &fragmentNotificator;

        // FragmentPieceReceived
        EFragmentPieceReceived event(context);
        positioningState.visit(event);

        // FragmentTransferComplete
        const Fragment pieces;
        UriRedirection urlState;
        const AbsoluteTimeValue arrivedTime = 0;
        EFragmentTransferComplete fragmentTransferCompleteEvent(VideoMemoryPool, arrivedTime, m_dummyCtx->getTransfer(VideoMemoryPool).m_handle, urlState, 200, pieces, 7500, 1000, &fragmentNotificator, porting::shared_ptr<CsmLicense>(), crypt::InitializationVector(), false);
        nextEvent = positioningState.visit(fragmentTransferCompleteEvent);

        // StartPreprocessCall
        EXPECT_STREQ("StartPreprocessCall", nextEvent.getPostEventAction()->getName().c_str());
        (*nextEvent.getPostEventAction())(&m_cr);

        // PreprocessComplete
        EPreprocessComplete* preprocessEvent = static_cast<EPreprocessComplete*>(m_cr.m_nextEvent.get());
        /**
         * @todo: test fails if preprocessEvent->preProcessingInfo.m_referencePts is set to invalid value
         * Test assumes positioning will complete after one download, but invalid PTS triggers second download
         * Move to streaming state is forced and does not work with the second download
         */
        preprocessEvent->setReferencePts(90000);

        nextEvent = positioningState.visit(*preprocessEvent);

        // Stream
        AStream streamAction(m_protocol);
        (streamAction)(&m_cr);

        // ATriggerStoredEvent
        EXPECT_STREQ("TriggerStoredEvent", nextEvent.getPostEventAction()->getName().c_str());
        (*nextEvent.getPostEventAction())(&m_cr);

        // EFragmentTransferComplete again because previously there was a pending preprocessCallback and
        // the event was queued again.
        EFragmentTransferComplete* fragmentTransferCompleteEvent2 = static_cast<EFragmentTransferComplete*>(m_cr.m_nextEvent.get());
        nextEvent = positioningState.visit(*fragmentTransferCompleteEvent2);

        // Check the initialization vector is included in the second delivered chunk
        ASSERT_FALSE(m_chunk.get() == NULL);
#ifdef ABR_INTERNAL_DRM_HANDLING
        EXPECT_EQ(16, m_chunk->getDownloadableSegment()->getSegmentInfo()._info.initialisationVectorLength);
        EXPECT_EQ(0, memcmp((void*)&m_chunk->getDownloadableSegment()->getSegmentInfo()._info.initialisationVector[0],
            (void*)&initialIv[0], 16));
#else
        const ABR_PREPROCESS_INFO& info = m_chunk->getDownloadableSegment()->getSegmentInfo()._info;
        EXPECT_EQ(2, info.drmMetadataEntriesCount);
        EXPECT_EQ(0, strcmp("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",IV=0x000102030405060708090A0B0C0D0E0F,URI=\"807011000000000000000000000000\"", info.drmMetadataEntries[0]));
        EXPECT_EQ(0, strcmp("#EXT-X-KEY:METHOD=AES-128,URI=\"80\",IV=0x000102030405060708090A0B0C0D0E0F", info.drmMetadataEntries[1]));
        EXPECT_EQ(16, info.initialisationVectorOverrideLength);
        EXPECT_EQ(0, memcmp((void*)&info.initialisationVectorOverride[0], (void*)&initialIv[0], 16));
#endif

    }

    // Test the logic that handles different sized portions being delivered from the http client.
    // This test specifically deals with data that should fit perfectly into our logic
    TEST_F(StateOperationsTests, handleDataArrivalFitsPerfectly) {

        m_config.config._decrypt._blockSizeMax = 0xFFFFFFFF;
        m_config.config._decrypt._blockSizeMin = 752;
        m_config.config._decrypt._blockSizeStep = 16;

        EXPECT_TRUE(m_dummyCtx->m_pendingPreprocessCalls.empty());
        PreprocessContext ppc(VideoMemoryPool);
        unsigned char c[3760];
        ppc.m_block.data = c;
        ppc.m_block.dataByteCount = 3760;


        StreamingState streamingState(m_dummyCtx);
        EFragmentPieceReceived event(ppc);

        streamingState.handle(event);

        TransferContext& tc = m_dummyCtx->getTransfer(VideoMemoryPool);
        EXPECT_EQ(1U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(3760U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check nothing is left over
        EXPECT_TRUE(tc.m_preprocessContext.m_block.data == NULL);
        EXPECT_EQ(0U, tc.m_preprocessContext.m_block.dataByteCount);
    }

    // Test the logic that handles different sized portions being delivered from the http client.
    // This test should result in one portion of data being deemed ready for decryption, whilst
    // also keeping some back to be concatonated with a later data portion.
    TEST_F(StateOperationsTests, handleDataArrivalOnePlusChange) {

        m_config.config._decrypt._blockSizeMax = 0xFFFFFFFF;
        m_config.config._decrypt._blockSizeMin = 752;
        m_config.config._decrypt._blockSizeStep = 16;

        EXPECT_TRUE(m_dummyCtx->m_pendingPreprocessCalls.empty());
        PreprocessContext ppc(VideoMemoryPool);
        unsigned char c[1000];
        ppc.m_block.data = c;
        ppc.m_block.dataByteCount = 1000;

        this->overrideUsage(ABR_HTTP_POOL_IS_CIRCULAR);
        m_dummyCtx->getTransfer(VideoMemoryPool).m_handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 1000000, 0);

        StreamingState streamingState(m_dummyCtx);
        EFragmentPieceReceived event(ppc);
        streamingState.handle(event);

        TransferContext& tc = m_dummyCtx->getTransfer(VideoMemoryPool);
        EXPECT_EQ(1U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(752U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[752], tc.m_preprocessContext.m_block.data);
        EXPECT_EQ(248U, tc.m_preprocessContext.m_block.dataByteCount);
    }

    // Test the logic that handles different sized portions being delivered from the http client.
    // This test specifically should result in multiple data portions being queued ready for decryption,
    // whilist still having data left over that must be kept
    TEST_F(StateOperationsTests, handleDataArrivalMultiplePlusChange) {

        m_config.config._decrypt._blockSizeMax = 1504;
        m_config.config._decrypt._blockSizeMin = 752;
        m_config.config._decrypt._blockSizeStep = 16;

        EXPECT_TRUE(m_dummyCtx->m_pendingPreprocessCalls.empty());
        PreprocessContext ppc(VideoMemoryPool);
        unsigned char c[3058];
        ppc.m_block.data = c;
        ppc.m_block.dataByteCount = 3058;

        this->overrideUsage(ABR_HTTP_POOL_IS_CIRCULAR);
        m_dummyCtx->getTransfer(VideoMemoryPool).m_handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 1000000, 0);

        StreamingState streamingState(m_dummyCtx);
        EFragmentPieceReceived event(ppc);
        streamingState.handle(event);

        TransferContext& tc = m_dummyCtx->getTransfer(VideoMemoryPool);
        EXPECT_EQ(2U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(1504U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[1504], tc.m_pendingPreprocessCalls.back().m_block.data);
        EXPECT_EQ(1504U, tc.m_pendingPreprocessCalls.back().m_block.dataByteCount);
        //Check pointer to remaining data is where we expect
        EXPECT_EQ(&c[3008], tc.m_preprocessContext.m_block.data);
        EXPECT_EQ(50U, tc.m_preprocessContext.m_block.dataByteCount);
    }

    // Test the logic that handles different sized portions being delivered from the http client.
    // This test specifically should result in multiple decryptable portions with no data left over
    TEST_F(StateOperationsTests, handleDataArrivalMultipleNoLeftover) {

        m_config.config._decrypt._blockSizeMax = 1504;
        m_config.config._decrypt._blockSizeMin = 752;
        m_config.config._decrypt._blockSizeStep = 16;

        EXPECT_TRUE(m_dummyCtx->m_pendingPreprocessCalls.empty());
        PreprocessContext ppc(VideoMemoryPool);
        unsigned char c[3008];
        ppc.m_block.data = c;
        ppc.m_block.dataByteCount = 3008;

        this->overrideUsage(ABR_HTTP_POOL_IS_CIRCULAR);
        m_dummyCtx->getTransfer(VideoMemoryPool).m_handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 1000000, 0);

        StreamingState streamingState(m_dummyCtx);
        EFragmentPieceReceived event(ppc);

        streamingState.handle(event);

        TransferContext& tc = m_dummyCtx->getTransfer(VideoMemoryPool);
        EXPECT_EQ(2U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(1504U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[1504], tc.m_pendingPreprocessCalls.back().m_block.data);
        EXPECT_EQ(1504U, tc.m_pendingPreprocessCalls.back().m_block.dataByteCount);
        //Check nothing is left over
        EXPECT_TRUE(tc.m_preprocessContext.m_block.data == NULL);
        EXPECT_EQ(0U, tc.m_preprocessContext.m_block.dataByteCount);
    }

    // Test the logic that handles different sized portions being delivered from the http client.
    // This test specifically will test using data that has been left over, and adjoining it to newly arriving data.
    TEST_F(StateOperationsTests, handleDataArrivalMultipleDeliveries) {

        m_config.config._decrypt._blockSizeMax = 0xFFFFFFFF;
        m_config.config._decrypt._blockSizeMin = 752;
        m_config.config._decrypt._blockSizeStep = 16;

        EXPECT_TRUE(m_dummyCtx->m_pendingPreprocessCalls.empty());
        // add one of x size, call trim, check new size & pointers of .back & returned context.
        PreprocessContext ppc(VideoMemoryPool);
        // data portions must be contiguous
        unsigned char c[2000];
        ppc.m_block.data = c;
        ppc.m_block.dataByteCount = 1000;

        this->overrideUsage(ABR_HTTP_POOL_IS_CIRCULAR);
        m_dummyCtx->getTransfer(VideoMemoryPool).m_handle = HttpHandleWrapper::create(*this, VideoMemoryPool, 1000000, 0);

        StreamingState streamingState(m_dummyCtx);
        EFragmentPieceReceived event(ppc);

        streamingState.handle(event);

        TransferContext& tc = m_dummyCtx->getTransfer(VideoMemoryPool);
        EXPECT_EQ(1U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(752U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[752], tc.m_preprocessContext.m_block.data);
        EXPECT_EQ(248U, tc.m_preprocessContext.m_block.dataByteCount);

        PreprocessContext ppc2(VideoMemoryPool);
        ppc2.m_block.data = &c[1000];
        ppc2.m_block.dataByteCount = 1000;
        EFragmentPieceReceived event2(ppc2);
        streamingState.handle(event2);

        EXPECT_EQ(2U, tc.m_pendingPreprocessCalls.size());
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(c, tc.m_pendingPreprocessCalls.front().m_block.data);
        EXPECT_EQ(752U, tc.m_pendingPreprocessCalls.front().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[752], tc.m_pendingPreprocessCalls.back().m_block.data);
        EXPECT_EQ(752U, tc.m_pendingPreprocessCalls.back().m_block.dataByteCount);
        //Check pointer has been moved on to where we expect
        EXPECT_EQ(&c[1504], tc.m_preprocessContext.m_block.data);
        EXPECT_EQ(496U, tc.m_preprocessContext.m_block.dataByteCount);
    }

    TEST_F(StateOperationsTests, ShutdownWhileInSeekableIdleState) {

        MockAbrCallbacks callback;
        porting::shared_ptr<ExGracefulStop> stopEvent(new ExGracefulStop(callback));
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent = positioningState.visit(*stopEvent);
        EXPECT_STREQ("Stopping->SeekableIdle", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("InitialCancel", nextEvent.getPostEventAction()->getName().c_str());

        porting::shared_ptr<StoppingState> stoppingState(static_cast<StoppingState*>(nextEvent.releaseNewState()));
        ECancelAllTransfers cancelEvent(m_protocol);
        nextEvent = static_cast<porting::shared_ptr<AbortingStates> >(stoppingState)->visit(cancelEvent);
        EXPECT_STREQ("SeekableIdleState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent.getPostEventAction()->getName().c_str());

        porting::shared_ptr<SeekableIdleState> seekableIdleState(static_cast<SeekableIdleState*>(nextEvent.releaseNewState()));
        porting::shared_ptr<ExGracefulStop> shutDownEvent = ExGracefulStop::makeShutdownRequest(callback);
        nextEvent = seekableIdleState->visit(*shutDownEvent);
        EXPECT_STREQ("ShutdownState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent.getPostEventAction()->getName().c_str());
    }

    TEST_F(StateOperationsTests, SeekableIdleStateTransitions) {

        porting::shared_ptr<ExSetUrl> setUrlEvent(new ExSetUrl("testUrl", ExSetUrl::QUERY_ONLY));
        SeekableIdleState seekableIdleState(m_dummyCtx);
        EventResult nextEvent = seekableIdleState.visit(*setUrlEvent);
        EXPECT_STREQ("TuningState", nextEvent.getNewState()->getName().c_str());
        EXPECT_STREQ("DownloadForTune", nextEvent.getPostEventAction()->getName().c_str());

        m_dummyCtx->m_protocol.reset();
        ExSeekRequest seekRequestEvent(0);
        EventResult nextEvent2 = seekableIdleState.visit(seekRequestEvent);
        EXPECT_STREQ("TuningState", nextEvent2.getNewState()->getName().c_str());
        EXPECT_STREQ("DownloadForTune", nextEvent2.getPostEventAction()->getName().c_str());
    }

    TEST_F(StateOperationsTests, ShutdownWhileInStoppingState) {

        MockAbrCallbacks callback;
        porting::shared_ptr<ExGracefulStop> stopEvent(new ExGracefulStop(callback));
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent1 = positioningState.visit(*stopEvent);
        EXPECT_STREQ("Stopping->SeekableIdle", nextEvent1.getNewState()->getName().c_str());
        EXPECT_STREQ("InitialCancel", nextEvent1.getPostEventAction()->getName().c_str());

        porting::shared_ptr<StoppingState> stoppingState(static_cast<StoppingState*>(nextEvent1.releaseNewState()));
        porting::shared_ptr<ExGracefulStop> shutDownEvent = ExGracefulStop::makeShutdownRequest(callback);
        EventResult nextEvent2 = stoppingState->visit(*shutDownEvent);
        EXPECT_STREQ("ShutdownState", nextEvent2.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent2.getPostEventAction()->getName().c_str());

        porting::shared_ptr<ShutdownState> shutdownState(static_cast<ShutdownState*>(nextEvent2.releaseNewState()));
        ECancelAllTransfers cancelEvent(m_protocol);
        EventResult nextEvent3 = shutdownState->visit(cancelEvent);
        EXPECT_EQ(NULL, nextEvent3.getNewState());
        EXPECT_EQ(NULL, nextEvent3.getPostEventAction());
    }

    TEST_F(StateOperationsTests, SeekWhileInStoppingState) {

        MockAbrCallbacks callback;
        porting::shared_ptr<ExGracefulStop> stopEvent(new ExGracefulStop(callback));
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent1 = positioningState.visit(*stopEvent);
        EXPECT_STREQ("Stopping->SeekableIdle", nextEvent1.getNewState()->getName().c_str());
        EXPECT_STREQ("InitialCancel", nextEvent1.getPostEventAction()->getName().c_str());

        porting::shared_ptr<StoppingState> stoppingState(static_cast<StoppingState*>(nextEvent1.releaseNewState()));
        trick_mode::TrickModeConfiguration trickMode;
        ExSeekRequest seekEvent(0, ABR_POSITION_START_POINT, trickMode);
        EventResult nextEvent2 = seekEvent.accept(*stoppingState);
        EXPECT_EQ(NULL, nextEvent2.getNewState());
        EXPECT_EQ(NULL, nextEvent2.getPostEventAction());

        EventResult nextEvent3 = stoppingState->handleAllTransfersComplete(nextEvent2);
        EXPECT_STREQ("SeekableIdleState", nextEvent3.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent3.getPostEventAction()->getName().c_str());

        porting::shared_ptr<SeekableIdleState> seekableIdleState(static_cast<SeekableIdleState*>(nextEvent3.releaseNewState()));
        porting::shared_ptr<ExGracefulStop> gracefulStop(new ExGracefulStop(callback));
        EventResult nextEvent4 = seekableIdleState->visit(*gracefulStop);
        EXPECT_STREQ("QueuePendingSeek", nextEvent4.getPostEventAction()->getName().c_str());
    }

    // Test that if we get called to stop by a client while we are already stopping
    // (due to an error case) that we end up flushing and notifying the client once
    // their stop has completed.
    TEST_F(StateOperationsTests, FlushFromStopReplacedByNonFlushingStop) {

        MockAbrCallbacks callback;
        SyncContext userFlushContext = m_flushContextFactory.newContext();
        // Create the user stop request - going to idle state with a flush
        porting::shared_ptr<ExGracefulStop> userStopEvent = ExGracefulStop::makeStopRequest(callback, true, true, userFlushContext, false);
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent1 = positioningState.visit(*userStopEvent);
        EXPECT_STREQ("Stopping->Idle", nextEvent1.getNewState()->getName().c_str());
        EXPECT_STREQ("InitialCancel", nextEvent1.getPostEventAction()->getName().c_str());

        porting::shared_ptr<StoppingState> stoppingState(static_cast<StoppingState*>(nextEvent1.releaseNewState()));

        // Create the auto stop request - no flush
        SyncContext dummyFlushContext = m_flushContextFactory.newContext();
        porting::shared_ptr<ExGracefulStop> clientStopEvent = ExGracefulStop::makeStopRequest(callback, false, false, dummyFlushContext , false);
        EventResult nextEvent2 = stoppingState->visit(*clientStopEvent);
        EXPECT_STREQ("SeekableIdleState", nextEvent2.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent2.getPostEventAction()->getName().c_str());

        porting::shared_ptr<SeekableIdleState> seekableIdleState(static_cast<SeekableIdleState*>(nextEvent2.releaseNewState()));
        EventResult nextEvent3 = seekableIdleState->visit( *(reinterpret_cast<AQueueGracefulStop*>(nextEvent2.getPostEventAction()) )->m_stopEvent);
        EXPECT_EQ(NULL, nextEvent3.getNewState());
        EXPECT_EQ(NULL, nextEvent3.getPostEventAction());

        // Check that the user flush context has been signalled that the flush is complete
        userFlushContext.waitForCompletion();
    }

    // Test that if we get called to stop by a client while we are already stopping
    // (due to an error case) that we end up flushing and notifying the client once
    // their stop has completed.
    TEST_F(StateOperationsTests, FlushFromStopReplacedByFlushingStop) {

        MockAbrCallbacks callback;
        SyncContext userFlushContext = m_flushContextFactory.newContext();
        // Create the user stop request - going to idle state with a flush
        porting::shared_ptr<ExGracefulStop> userStopEvent = ExGracefulStop::makeStopRequest(callback, true, true, userFlushContext, false);
        PositioningState positioningState(m_dummyCtx);
        EventResult nextEvent1 = positioningState.visit(*userStopEvent);
        EXPECT_STREQ("Stopping->Idle", nextEvent1.getNewState()->getName().c_str());
        EXPECT_STREQ("InitialCancel", nextEvent1.getPostEventAction()->getName().c_str());

        porting::shared_ptr<StoppingState> stoppingState(static_cast<StoppingState*>(nextEvent1.releaseNewState()));

        // Create the auto stop request - no flush
        SyncContext autoFlushContext = m_flushContextFactory.newContext();
        porting::shared_ptr<ExGracefulStop> clientStopEvent = ExGracefulStop::makeStopRequest(callback, true, false, autoFlushContext, false);
        EventResult nextEvent2 = stoppingState->visit(*clientStopEvent);
        EXPECT_STREQ("SeekableIdleState", nextEvent2.getNewState()->getName().c_str());
        EXPECT_STREQ("QueueStop", nextEvent2.getPostEventAction()->getName().c_str());

        porting::shared_ptr<SeekableIdleState> seekableIdleState(static_cast<SeekableIdleState*>(nextEvent2.releaseNewState()));
        EventResult nextEvent3 = seekableIdleState->visit( *(reinterpret_cast<AQueueGracefulStop*>(nextEvent2.getPostEventAction()) )->m_stopEvent);
        EXPECT_EQ(NULL, nextEvent3.getNewState());
        EXPECT_EQ(NULL, nextEvent3.getPostEventAction());

        // Check that the user flush context has been signalled that the flush is complete
        userFlushContext.waitForCompletion();
        // Check that the auto flush context has also been signalled that the flush is complete
        autoFlushContext.waitForCompletion();
    }

    TEST_F(StateOperationsTests, postGetIframeAtWorkQueueFront) {
        pauseWorkThread();
        m_cr.refreshStreams(0);
        m_cr.refreshSubchannels(0);
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = 0;
        request.requestInfo._segmentRangeRequest._count =10;
        m_cr.getIFrameDetails(&request);
        receiveWorkThreadItems();
        checkResults();

    }

}
#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
