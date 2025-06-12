/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ContentActions.h"
#include "ContentReceiver.h"
#include "CopyTransferHandler.h"
#include "ContentStateIdle.h"

namespace abr {

    // Default length of time to wait before timing out playlist transfers
    static const DurationMs PlaylistTransferTimeout = 15 * MILLISECONDS_IN_SECOND;
    // Maximum time that can pass between timeout checks
    static const DurationMs MaximumTimeoutCheckGap = 2 * MILLISECONDS_IN_SECOND;
    // Minimum time that can pass between timeout checks
    static const DurationMs MinimumTimeoutCheckGap = 100;

    void Action::operator()(AsyncInterfaceRequester* air) {
        // For actions that just want to use the event queue, this forwards the AsyncInterfaceRequester to them
        (*this)(static_cast<IDelayedEventQueue*>(air));
    }
    void Action::operator()(IDelayedEventQueue* eq) {
        LOG_ASSERT_ALWAYS("Action " + getName() + " didn't implement IEventQueue override!");
    }

    void ARetrySetUrl::operator()(IDelayedEventQueue* eq) {
        porting::shared_ptr<ERetrySetUrl> event(new ERetrySetUrl(m_retryCount));
        eq->queueDelayedEvent(m_delay, event);
    }

    void ADownloadForTune::operator()(AsyncInterfaceRequester* air) {
        // start MasterPlaylistDownloadTask
        const AbsoluteTimeValue now = air->getCurrentTime();

        LOG_MESSAGE("Doing Download For Tune");

        m_refToProtocolSelector.reset(new ProtocolSelector(m_session, m_sessionConfig, air->getFragmentRequester(), air->getAsyncBridgeCallbacks(), air->getDocumentRequester(), *air, m_deliveryQueue, m_segmenterProvider, m_bandwidthPolicy));
        LOG_LOW("Starting download of: " + m_urlState.toString());
        porting::auto_ptr<TimeoutModel> timeoutModel(new FixedTimeoutModel(now, m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING? NRT_TIMEOUT_ONE_DAY : PlaylistTransferTimeout));

        porting::shared_ptr<TransferHandler> handler = m_refToProtocolSelector->getDocumentTransferHandler(m_context.m_handle, m_urlState.m_sourceUri, timeoutModel, m_urlState, m_requestedPrivateHeaders);
        handler->urlState() = m_urlState;

        if (m_context.m_doNotStartTransfer) {
            if (handler->failTransfer(now, ABR_ASYNC_RESULT_CANCELLED, 200)) {
                // failTransfer will trigger transfer failed event 
                LOG_MESSAGE("Not allowed to start transfer " + m_urlState.toString());
                m_context.m_transferInProgress = true;
                m_context.m_activeTransfer = handler;
            } else {
                LOG_ASSERT_ALWAYS("Attempt to start transfer while one in progress");
            }
        } else if (handler->beginTransfer(now)) {
            m_context.m_transferInProgress = true;
            m_context.m_activeTransfer = handler;
            porting::shared_ptr<ETimeoutCheck> event(new ETimeoutCheck(m_context.m_pool));
            LOG_LOW("Checking for transfer timeout in " + porting::lexical_cast<porting::string>(MaximumTimeoutCheckGap) + "ms");
            m_context.m_timeoutTask = air->queueDelayedEvent(MaximumTimeoutCheckGap, event);
        } else {
            LOG_ERROR("Can't download: " + static_cast<const porting::string&>(m_urlState.m_tokenisedUri));
            m_context.m_transferInProgress = false;
            // beginTransfer triggered transfer failed event
        }
    }

    void AFollowRedirect::operator()(IDelayedEventQueue* eq) {
        const AbsoluteTimeValue now = eq->getCurrentTime();
        LOG_LOW("Starting redirected download of: " + static_cast<const porting::string&>(m_handler->urlState().m_tokenisedUri));
        if(!m_handler->beginTransfer(now)) {
            // beginTransfer will trigger transfer failed event
            LOG_ERROR("Can't download: " + m_handler->urlState().m_tokenisedUri);
        }
        // original timeout remains in effect?
        // transfer is still active
    }

    void ARedirectionFailure::operator()(IDelayedEventQueue* eq) {
        const AbsoluteTimeValue now = eq->getCurrentTime();
        LOG_ERROR("Redirection Loop Detected");
        // trigger failure that results in ABR_STATUS_MALFORMED_URI
        if(m_handler->failTransfer(now, ABR_ASYNC_RESULT_CANCELLED, 414)) {
            // failTransfer will trigger transfer failed event 
            LOG_ERROR("Can't download: " + m_handler->urlState().m_tokenisedUri);
        }
    }

    void AProtocolSelection::operator()(IDelayedEventQueue* eq) {
        // use protocol selector to get protocol
        LOG_MESSAGE("Doing Protocol Selection");

        if(m_protocolSelector.get() != NULL) {

            porting::shared_ptr<EProtocolSelectionComplete> event(new EProtocolSelectionComplete);
            event->protocol = m_protocolSelector->documentTransferComplete(getUrl(), getDoc(), getResponseTime());
            if(event->protocol.get() != NULL) {
                event->successful = true;
                LOG_MILESTONE("ProtocolSelector recognised the document and selected a protocol");
            } else {
                event->successful = false;
                LOG_ERROR("Got document, but is not a recognised document format");
            }
            m_protocolSelector.reset();

            eq->queueEvent(event);
        }
    }

    void ATune::operator()(IDelayedEventQueue* eq) {
        // start Tune
        LOG_MESSAGE("Doing Tune");
        const AbsoluteTimeValue now = eq->getCurrentTime();

        // tell protocol what the current mode is
        m_protocol->deliveryModeChanged(now, m_deliveryMode);
        TuneResult result = m_protocol->beginTune(now);
        LOG_ASSERT(result != TuneComplete, "Error: TuneComplete not allowed after beginTune()");
        if (result == TuneStage1Complete) {
            result = m_protocol->completeTune(now, m_queryOnlyTune);
            LOG_ASSERT(result != TuneStage1Complete, "Error: TuneStage1Complete not allowed after completeTune()");
            LOG_ASSERT(result != TuneWaitingForLicenseAcquisition, "Error: TuneWaitingForLicenseAcquisition not allowed after completeTune()");
        }
        if (result != TuneWaitingForLicenseAcquisition) {
            porting::shared_ptr<ETuneComplete> event(new ETuneComplete(result == TuneComplete));
            event->setProtocol(m_protocol);
            eq->queueEvent(event);
        } else {
            // License Acquisition notification will trigger ETuneComplete
        }
    }

    void ATuningFailed::operator()(AsyncInterfaceRequester* air) {
        LOG_WARNING("Tune failure for: " + m_url);
            
        failQueryAttainedPosition(m_queryAttainedPosition, "Tuning failed");
        failQueryCurrentPosition(m_queryCurrentPosition, "Tuning failed");

        if(m_status != ABR_STATUS_NOT_A_PROBLEM) {
            air->getAsyncBridgeCallbacks().handleStatusNotification(m_status);

            RETRIEVAL_ERROR_ACTION retry = air->getAsyncBridgeCallbacks().handleIndexingRetrievalError(m_status);
            switch(retry) {
            case ABR_RETRY:
                {
                    LOG_MESSAGE("Application requested retry.  Will retry shortly.");
                    // we must be able to ignore this delayed event if an external SetUrl event is generated by the host
                    porting::shared_ptr<ERetrySetUrl> event(new ERetrySetUrl());
                    // 2250ms is similar to default BufferReceiver retry delay of expected segment duration + 250ms, could be tuned to avoid hammering servers
                    air->queueDelayedEvent(2250, event);
                }
                break;
            case ABR_DONT_RETRY:
                LOG_MESSAGE("Application didn't request retry.");
                // we have tried twice, so signal error.  And wait for new channel change
                LOG_ERROR("Tune failed - Waiting for new channel.  " + m_url);
                break;
            case ABR_RETRIEVAL_ERROR_CALLBACK_UNSET:
            default:
                // make extended callback
                porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
                downloadStatus->_documentType = ABR_DOCUMENT_TYPE_MASTER;
                downloadStatus->_statusCode = m_httpStatus;
                downloadStatus->_httpClientResponse = m_httpClientReason;
                strncpy(downloadStatus->_manifestUri, m_url.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
                if (m_url.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
                    LOG_ERROR("Cannot copy full length of playlist url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
                    downloadStatus->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1] = 0; // null-terminate
                }
                
                downloadStatus->_countOfRetriesSoFar = m_retryCount;
                
                retry = air->getAsyncBridgeCallbacks().handleIndexingRetrievalErrorEx(m_status, downloadStatus.get());
                switch (retry) {
                case ABR_RETRY:
                {
                    LOG_MESSAGE("Application requested retry.  Will retry shortly.");
                    // we must be able to ignore this delayed event if an external SetUrl event is generated by the host
                    porting::shared_ptr<ERetrySetUrl> event(new ERetrySetUrl(m_retryCount + 1));
                    // 2250ms is similar to default BufferReceiver retry delay of expected segment duration + 250ms, could be tuned to avoid hammering servers
                    air->queueDelayedEvent(2250, event);
                }
                break;
                case ABR_DONT_RETRY:
                default:
                    LOG_MESSAGE("Application didn't request retry.");
                    // we have tried twice, so signal error.  And wait for new channel change
                    LOG_ERROR("Tune failed - Waiting for new channel.  " + m_url);
                    break;
                }
            }
        } else {
            LOG_ERROR("Tune failure not mapped to error code?");
            LOG_ERROR("Tune failed - Waiting for new channel.  " + m_url);
        }
    }

    void APosition::operator()(IDelayedEventQueue* eq) {
        // start position
        LOG_MESSAGE("Doing Position");
        const AbsoluteTimeValue now = eq->getCurrentTime();
        m_protocol->position(now, m_position, m_trickMode, m_seekBounds, m_seekSkipFlush, m_seekToDate);
    }

    void APositionFailed::operator()(AsyncInterfaceRequester* air) {
        LOG_WARNING("Position failure for: " + m_url);

        ABR_STATUS status = ConvertHttpStatusToAbrStatus<true, false>(static_cast<ABR_ASYNC_RESULT>(m_httpClientReason), m_httpStatus);
        air->getAsyncBridgeCallbacks().handleStatusNotification(status);

        failQueryAttainedPosition(m_queryAttainedPosition, "Position failed");
        failQueryCurrentPosition(m_queryCurrentPosition, "Position failed");

        RETRIEVAL_ERROR_ACTION retry = air->getAsyncBridgeCallbacks().handleIndexingRetrievalError(status);
        if (retry == ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
            // Do the extended one and use that return value
            porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
            downloadStatus->_documentType = ABR_DOCUMENT_TYPE_MASTER;
            downloadStatus->_statusCode = m_httpStatus;
            downloadStatus->_httpClientResponse = m_httpClientReason;
            strncpy(downloadStatus->_manifestUri, m_url.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
            if (m_url.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
                LOG_ERROR("Cannot copy full length of playlist url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
                downloadStatus->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1] = 0; // null-terminate
            }
            downloadStatus->_countOfRetriesSoFar = m_stateContext->m_docRetryCount;

            retry = air->getAsyncBridgeCallbacks().handleIndexingRetrievalErrorEx(status, downloadStatus.get());
        }
        switch(retry) {
        case ABR_RETRY:
            {
                LOG_MESSAGE("Application requested retry. Will retry shortly.");
                // we must be able to ignore this delayed event if an external SetUrl event is generated by the host
                porting::shared_ptr<ERetrySetUrl> event(new ERetrySetUrl());
                // 2250ms is similar to default BufferReceiver retry delay of expected segment duration + 250ms, could be tuned to avoid hammering servers
                air->queueDelayedEvent(2250, event);
            }
            break;
        case ABR_DONT_RETRY:
        default:
            LOG_MESSAGE("Application didn't request retry.");
            // we have tried twice, so signal error.  And wait for new channel change
            LOG_ERROR("Position failed - Waiting for new channel. " + m_url);

            // Need a local copy of the protocol since the IdleState constructor resets it
            porting::shared_ptr<Protocol> protocol = m_protocol;
            porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(protocol));
            cancelEvent->nextState.reset(new IdleState(m_stateContext));
            air->queueEvent(cancelEvent);
            break;
        }
    }

    void ARestartPositioning::operator()(IDelayedEventQueue *eq) {
        porting::shared_ptr<ETuneComplete> ev(new ETuneComplete(true));
        m_protocol->getBandwidthPolicy().setChannelChangeTime();
        ev->setProtocol(m_protocol);
        eq->queueEvent(ev);
    }

    void ADownloadDocument::operator()(IDelayedEventQueue* eq) {
        LOG_LOW("Starting download of: " + m_urlState.toString());
        // TODO_TechDebt: pass current time into all Action operator functions
        const AbsoluteTimeValue now = eq->getCurrentTime();

        porting::auto_ptr<TimeoutModel> timeoutModel(new FixedTimeoutModel(now, m_sessionType == ABR_SESSION_TYPE_NRTRECORDING ? NRT_TIMEOUT_ONE_DAY : PlaylistTransferTimeout));

        porting::shared_ptr<TransferHandler> handler(new CopyTransferHandler(m_context.m_handle, timeoutModel, *eq, m_notificator, m_maximumDocumentSize, m_RequestedPrivateHeaders));
        handler->urlState() = m_urlState;

        if(m_notificator != NULL) {
            // notify start of download, useful for delayed start
            m_notificator->documentTransferStarting(now);
        }

        if (m_context.m_doNotStartTransfer) {
            if (handler->failTransfer(now, ABR_ASYNC_RESULT_CANCELLED, 200)) {
                // failTransfer will trigger transfer failed event 
                LOG_MESSAGE("Not allowed to start transfer " + m_urlState.toString());
                m_context.m_transferInProgress = true;
                m_context.m_activeTransfer = handler;
            } else {
                LOG_ASSERT_ALWAYS("Attempt to start transfer while one in progress");
            }
        } else if(handler->beginTransfer(now)) {
            m_context.m_transferInProgress = true;
            m_context.m_activeTransfer = handler;
            porting::shared_ptr<ETimeoutCheck> event(new ETimeoutCheck(m_context.m_pool));
            LOG_LOW("Checking for transfer timeout in " + porting::lexical_cast<porting::string>(MaximumTimeoutCheckGap) + "ms");
            m_context.m_timeoutTask = eq->queueDelayedEvent(MaximumTimeoutCheckGap, event);
        } else {
            // beginTransfer will trigger transfer failed event 
            LOG_ERROR("Can't download: " + m_urlState.toString());
            m_context.m_transferInProgress = false;
        }
    }

    void ACheckTimeout::operator()(IDelayedEventQueue *eq) {
        // TODO_TechDebt: pass current time into all Action operator functions
        const AbsoluteTimeValue now = eq->getCurrentTime();

        DurationMs remainingTime = 0;
        if (m_context.m_activeTransfer.get()) {
            remainingTime = m_context.m_activeTransfer->checkTimeout(now);
        }
        if (m_repeatingCheck && remainingTime > 0) {
            // check for timeout twice before timeout occurs
            remainingTime /= 2;
            // must wait 100ms between checks, don't wait more than 2000ms between checks
            const DurationMs timeoutCheck = porting::min(porting::max(MinimumTimeoutCheckGap, remainingTime), MaximumTimeoutCheckGap);
            porting::shared_ptr<ETimeoutCheck> event(new ETimeoutCheck(m_pool));
            LOG_LOW("Checking for transfer timeout in " + porting::lexical_cast<porting::string>(timeoutCheck) + "ms");
            m_context.m_timeoutTask = eq->queueDelayedEvent(timeoutCheck, event);
        }
    }

    void ADocumentTransferComplete::operator()(IDelayedEventQueue* cr) {
        LOG_LOW("Doing DocumentTransferComplete");
        m_progressNotificator->documentTransferComplete(m_completionTime, m_document, m_responseTime, m_customPrivateHeaders);
        afterFinish(cr);
    }
    void ADocumentTransferFailed::operator()(IDelayedEventQueue* cr) {
        LOG_LOW("Doing DocumentTransferFailed");
        m_progressNotificator->documentTransferFailed(m_completionTime, m_reason, m_statusCode);
        afterFinish(cr);
    }

    void ADownloadFragment::operator()(IDelayedEventQueue* eq) {
        if(!m_context.m_transferInProgress) {
            LOG_LOW("Starting download of: " + m_urlState.toString());
            const AbsoluteTimeValue now = eq->getCurrentTime();

            porting::auto_ptr<TimeoutModel> timeoutModel;
            if(m_context.m_pool == VideoMemoryPool && m_notificator->requestUpdatesObservedTransferRate()) {
                timeoutModel.reset(new AdaptiveTimeoutModel(now, m_timeoutPolicy, m_notificator->getSegmentCount(), m_minimumGapBetweenRateUpdatesMs));
            } else {
                timeoutModel.reset(new FixedTimeoutModel(now, m_notificator->requestFixedTimeoutDuration()));
            }

            m_notificator->fragmentTransferStarting(now);

            porting::shared_ptr<TransferHandler> handler(
                new FragmentTransferHandler(m_context.m_handle, timeoutModel, *eq, m_notificator, m_preprocess, m_trickmode, m_minTimeBetweenIframes, m_currentDeliveryMode));
            handler->urlState() = m_urlState;

            if (m_context.m_doNotStartTransfer) {
                if (handler->failTransfer(now, ABR_ASYNC_RESULT_CANCELLED, 200)) {
                    // failTransfer will trigger transfer failed event 
                    LOG_MESSAGE("Not allowed to start transfer " + m_urlState.toString());
                    m_context.m_transferInProgress = true;
                    m_context.m_activeTransfer = handler;
                } else {
                    LOG_ASSERT_ALWAYS("Attempt to start transfer while one in progress");
                }
            } else if(handler->beginTransfer(now)) {
                m_context.m_transferInProgress = true;
                m_context.m_activeTransfer = handler;
                porting::shared_ptr<ETimeoutCheck> event(new ETimeoutCheck(m_context.m_pool));
                LOG_LOW("Checking for transfer timeout in " + porting::lexical_cast<porting::string>(MaximumTimeoutCheckGap) + "ms");
                m_context.m_timeoutTask = eq->queueDelayedEvent(MaximumTimeoutCheckGap, event);
            } else {
                // beginTransfer will trigger transfer failed event 
                LOG_ERROR("Can't download: " + m_urlState.toString());
                // If a request was already in process, do not mark that request as no longer in progress.
            }
        } else {
            LOG_ERROR("Transfer already in progress! Not starting next one, will hopefully self resolve as current transfer completes.");
            // This generally means something really bad. If in debug mode, assert so it can be investigated
            ABR_ASSERT(!m_context.m_transferInProgress);
        }
    }

    void AStartPreprocessCall::operator()(AsyncInterfaceRequester* air) {

        ABR_PREPROCESS_RESULT preprocessStatus = ABR_PREPROCESS_RESULT_FAILED;

        if (m_context.m_preProcessingInfo.getKeyUri() != air->getLastPublishedUri()) {
            air->getAsyncBridgeCallbacks().handleKeyUriChange(m_context.m_preProcessingInfo.getKeyUri().toString().c_str());
            air->setLastPublishedUri(m_context.m_preProcessingInfo.getKeyUri());
        }

        // Adjust byte range and initialisation vector for encrypted byterange transfer
        PreprocessInfo& pInfo(m_context.m_preProcessingInfo);
        if(pInfo.isFirstEncryptedSection()) {
            if(pInfo.getPartialData().hasExtraBlockForIV()) {
                if(pInfo.getIV().empty()){
                    const abr_uint32_t ivBlockSize = pInfo.getPartialData().getBlockSize();
                    pInfo.setIV(m_context.m_block.data, ivBlockSize);
                    m_context.m_block.data += ivBlockSize;
                    m_context.m_block.dataByteCount -= ivBlockSize;
                }
            }
        }
        m_protocol->prepareDecryptBuffer(m_context);
            
        ABR_PREPROCESS_INFO pi = m_context.m_preProcessingInfo;

        if (m_context.m_preProcessingInfo.handlingPartialData()) {
            // byte-range request within the segment, changes rules for decryption
            // strip out last section flag - no padding if we are not the last part of the full segment
            /// FIXME: Can the byte range request include the padding at the end of a segment?
            pi.sectionInfoFlag = EncryptionFlags::ensureEncryptedNotLast(pi.sectionInfoFlag);
        }

        int preprocessingResult = PREPROCESSING_NOT_DONE;
        if(m_context.m_pool != SubtitleMemoryPool && m_context.m_block.dataByteCount > 0 && m_context.m_block.data != NULL) {
            preprocessingResult = air->getAsyncBridgeCallbacks().preProcessAsync(
                &pi,
                m_context.m_block.data,
                m_context.m_block.data,
                m_context.m_block.data,
                m_context.m_block.dataByteCount,
                &preprocessStatus);
        }

        if (preprocessingResult != PREPROCESSING_SUCCESSFUL) {
            // Preprocessing failed, need our own EPreprocessComplete event to make everything work
            porting::shared_ptr<EPreprocessComplete> event(new EPreprocessComplete);
            // Assumption here that the failed callback did not touch the IV block pointed to by pi, as that would scribble over m_preProcessingInfo
            event->initialise(m_context.m_preProcessingInfo, m_context.m_block.dataByteCount);

            if (preprocessingResult == PREPROCESSING_NO_CALLBACK || preprocessingResult == PREPROCESSING_FAILED) {
                event->setStatus(ABR_PREPROCESS_RESULT_FAILED, preprocessingResult);
            }
            air->queueEvent(event);
        } // If preprocessing was successful, async notification will move processing along
    }

    void ACancelSingleTransfer::operator()(IDelayedEventQueue* cr) {
        m_context.m_handle->cancelAsyncHttpRequest();
    }

    void AStream::operator()(IDelayedEventQueue* eq) {
        // start streaming
        LOG_MESSAGE("Doing Stream");
        const AbsoluteTimeValue now = eq->getCurrentTime();
            
        AttainedSeekPosition attainedPosition;
        // Ask protocol where we seeked to
        {
            ABR_SEEK_BOUNDARY_CLIPPING clipping;
            ABR_POSITION_TYPE mode;
            DurationMs position = m_protocol->getAttainedSeekPosition(mode, clipping);
            attainedPosition.setSeekPosition(mode, position, clipping);
            m_protocol->seekComplete(clipping, position);
        }

        if(m_queryAttainedPosition.hasPromise()) {
            porting::promise<AttainedSeekPosition> promise;
            m_queryAttainedPosition.releasePromise(promise);
            LOG_LOW("Completing attained seek position query on start of Stream");
            promise.set_value(attainedPosition);
        }
        if(m_queryCurrentPosition.hasRequest()) {
            PositionRequest request;
            m_queryCurrentPosition.releaseRequest(request);
            DurationMs position = m_protocol->getCurrentPosition(request.getMode());
            LOG_LOW("Completing current position query on start of Stream");
            request.setCurrentPosition(position);
        }

        m_protocol->stream(now);
    }

    void AHandleEndOfStream::operator()(AsyncInterfaceRequester* air) {
        // reached end of streaming
        LOG_MESSAGE("Doing End Of Stream");
        m_protocol->cancel(m_stateContext);
        air->getAsyncBridgeCallbacks().handleEndOfAssetDownload();
    }

    void AEnsureCancelled::operator()(IDelayedEventQueue *eq) {
        LOG_MESSAGE("Ensuring that cancellation completes successfully.");
        if(m_protocol.get()) {
            m_protocol->cancel(m_stateContext); // Protocol will start cancelling active transfers
        }
        porting::shared_ptr<ECheckCancelCompletion> event(new ECheckCancelCompletion);
        eq->queueEvent(event);
    }

    void AReload::operator()(IDelayedEventQueue* eq) {
        LOG_LOW("[Reload] Starting download of: " + m_urlState.toString());
        const AbsoluteTimeValue now = eq->getCurrentTime();
        porting::auto_ptr<TimeoutModel> timeoutModel(new FixedTimeoutModel(now, m_sessionType == ABR_SESSION_TYPE_NRTRECORDING ? NRT_TIMEOUT_ONE_DAY : PlaylistTransferTimeout));

        porting::shared_ptr<TransferHandler> handler(new CopyTransferHandler(m_context.m_handle, timeoutModel, *eq, m_notificator, m_maximumDocumentSize, m_RequestedPrivateHeaders));
        handler->urlState() = m_urlState;

        if(m_notificator != NULL) {
            // notify start of download, useful for delayed start
            m_notificator->documentTransferStarting(now);
        }

        if (m_context.m_doNotStartTransfer) {
            if (handler->failTransfer(now, ABR_ASYNC_RESULT_CANCELLED, 200)) {
                // failTransfer will trigger transfer failed event 
                LOG_MESSAGE("Not allowed to start transfer " + m_urlState.toString());
                m_context.m_transferInProgress = true;
                m_context.m_activeTransfer = handler;
            } else {
                LOG_ASSERT_ALWAYS("Attempt to start transfer while one in progress");
            }
        } else if(handler->beginTransfer(now)) {
            m_context.m_transferInProgress = true;
            m_context.m_activeTransfer = handler;
            porting::shared_ptr<ETimeoutCheck> event(new ETimeoutCheck(m_context.m_pool));
            LOG_LOW("Checking for transfer timeout in " + porting::lexical_cast<porting::string>(MaximumTimeoutCheckGap) + "ms");
            m_context.m_timeoutTask = eq->queueDelayedEvent(MaximumTimeoutCheckGap, event);
        }else {
            // beginTransfer will trigger transfer failed event
            LOG_ERROR("Can't download: " + static_cast<const porting::string&>(m_urlState.m_tokenisedUri));
            m_context.m_transferInProgress = false;
        }
    }

    void ARefreshSubchannels::operator()(IDelayedEventQueue* eq) {
        LOG_MESSAGE("Refreshing Subchannels");
        m_protocol->refreshSubchannels();
    }

    void ANetworkOffPeriod::operator()(IDelayedEventQueue* eq) {
        LOG_MESSAGE("Signalling after network off period");
        const AbsoluteTimeValue now = eq->getCurrentTime();
        m_protocol->startPendingSlot(now);
    }

    void ADeliveryModeChange::operator()(IDelayedEventQueue* eq) {
        const AbsoluteTimeValue now = eq->getCurrentTime();
        m_protocol->deliveryModeChanged(now, m_deliveryMode);
    }

    void ADispatchFrame::operator()(IDelayedEventQueue*eq) {
        const AbsoluteTimeValue now = eq->getCurrentTime();
        m_protocol->dispatchFrame(m_handle, now);
      
    }

    void ARaiseStatus::operator()(AsyncInterfaceRequester* air) {
        air->getAsyncBridgeCallbacks().handleStatusNotification(m_status);
    }

} // namespace abr // LCOV_EXCL_LINE
