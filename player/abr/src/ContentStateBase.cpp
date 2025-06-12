/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateBase.h"
#include "ContentStateContext.h"
#include "ContentActions.h"
#include "ContentEvents.h"

#include "ContentStateIdle.h"
#include "ContentStateStopping.h"
#include "ContentStateCancelling.h"
#include "ContentStateTuning.h"
#include "ContentStateReload.h"
#include "ContentStateShutdown.h"
#include "ContentStatePositioning.h"
#include "TrickModeConfiguration.h"

namespace abr {

    bool comparable(const Pts90KHzValue& a, const Pts90KHzValue& b) {
        if (a.source == b.source) {
            return true;
        } else {
            if (a.source == PTS_UNKNOWN || b.source == PTS_UNKNOWN) {
                return false;
            }
            if (a.source == PTS_FROM_POSITION || b.source == PTS_FROM_POSITION) {
                return false;
            }
            return true;
        }
    }

    AfterFinishTask::AfterFinishTask() : m_nextAction(NULL) {}
    AfterFinishTask::~AfterFinishTask() {
        delete m_nextAction;
    }

    void AfterFinishTask::runTask(EventResult &er) {
        LOG_LOW("About to run task after finishing transfer");
        (*this)();
        if (m_nextAction != NULL) {
            LOG_LOW("Ran task, got action to perform");
            er.setPostEventAction(m_nextAction);
            m_nextAction = NULL;
        } else {
            LOG_LOW("Ran task, no further action");
        }
    }

    class FinishAddSubtitlesTask : public AfterFinishTask
    {
        porting::shared_ptr<Protocol> m_protocol;
        BaseBandwidthPolicy& m_bandwidthPolicy;
    public:
        FinishAddSubtitlesTask(porting::shared_ptr<Protocol>& protocol, BaseBandwidthPolicy& bandwidthPolicy)
            : m_protocol(protocol)
            , m_bandwidthPolicy(bandwidthPolicy)
        {}
    protected:
        virtual void doWork() {
            if (m_protocol) {
                // no need to wait, can continue
                bool triggerNext = m_protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration());
                if (triggerNext) {
                    // set action to be used by AfterFinishTask::runTask()
                    m_nextAction = new ANetworkOffPeriod(m_protocol);
                }
            }
        }
    };

    /**
     * @param ctx The StateContext to use to get the protocol
     * @returns a task that calls finishAddSubtitles when executed
     */
    porting::shared_ptr<AfterFinishTask> make_finishAddSubtitlesTask(porting::shared_ptr<StateContext>& ctx);

    porting::shared_ptr<AfterFinishTask> make_finishAddSubtitlesTask(porting::shared_ptr<StateContext>& ctx) {
        porting::shared_ptr<FinishAddSubtitlesTask> task(new FinishAddSubtitlesTask(ctx->m_protocol, ctx->m_bandwidthPolicy));
        return task;
    }

    BaseStateOperations::BaseStateOperations(porting::shared_ptr<StateContext>& ctx)
        : ContentState(ctx)
    {}

    void BaseStateOperations::failQueuedQueryPromises(const porting::string& reason) {
        m_ctx->failOptionalQueryAttainedPosition(reason);
        m_ctx->failOptionalQueryCurrentPosition(reason);
    }

    EventResult BaseStateOperations::handle(ExGracefulStop& event) {
        if(!event.m_usePendingSeek) {
            m_ctx->m_pendingSeekRequest.reset();
        }
        porting::shared_ptr<Protocol> protocol = m_ctx->m_protocol;

        // tell the protocol we are cancelling
        if(m_ctx->m_protocol.get() != NULL) {
            m_ctx->m_protocol->cancel(m_ctx);
        }

        // stop the active transfers
        m_ctx->cancelActiveTransfers();

        failQueuedQueryPromises("ExGracefulStop");

        // capture the protocol so it lasts as long as the event
        event.protocol = protocol;

        return EventResult(new StoppingState(m_ctx, event.move()), new AInitialCancel(protocol));
    }

    EventResult BaseStateOperations::handle(ECancelAllTransfers& event) {

        // tell the protocol we are cancelling
        if(m_ctx->m_protocol.get() != NULL) {
            m_ctx->m_protocol->cancel(m_ctx);
        }

        // stop the active transfers
        m_ctx->cancelActiveTransfers();

        failQueuedQueryPromises("cancellation");

        porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(event.getProtocol()));
        cancelEvent->nextState = event.nextState;
        cancelEvent->postCancelAction = event.postCancelAction;

        return EventResult(new CancellingState(m_ctx, cancelEvent), new AInitialCancel(event.getProtocol()));
    }

    EventResult BaseStateOperations::handle(ExSetUrl& event) {
        struct AReQueueSetUrl : public Action
        {
            porting::shared_ptr<ExSetUrl> m_ev;

            AReQueueSetUrl(ExSetUrl& ev) : m_ev(new ExSetUrl(ev.getUrl(), ev.getRequestMode()))
            {
            }
            virtual const porting::string getName() const { return "ReQueueSetUrl"; }

            virtual void operator()(IDelayedEventQueue *eq) {
                eq->queueEvent(m_ev);
            }
        };

        if(m_ctx->m_protocol.get() != NULL) {
            m_ctx->m_protocol->cancel(m_ctx);
        }

        failQueuedQueryPromises("ExSetUrl");

        // keep protocol alive until cancellation finishes
        porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));
        cancelEvent->nextState.reset(new IdleState(m_ctx)); // resets protocol
        cancelEvent->postCancelAction.reset(new AReQueueSetUrl(event));

        // @FIXME doesn't handle seek request correctly?
        // need to queue pending seeks from now until we reach positioning state?

        return EventResult(new CancellingState(m_ctx, cancelEvent), new AInitialCancel(cancelEvent->getProtocol()));
    }

    EventResult BaseStateOperations::handle(ExQueryAttainedPosition& event) {
        if (m_ctx->m_queryAttainedPosition.hasPromise()) {
            failQueryAttainedPosition(m_ctx->m_queryAttainedPosition, "A second ExQueryAttainedPosition is in progress. Will fail that query and continue with the new one");
        }
        m_ctx->m_queryAttainedPosition.setPromise(event.attainedPosition);

        return EventResult();
    }

    EventResult BaseStateOperations::handle(ExQueryIframeDetails& event) {
        if (m_ctx->m_protocol) {
            m_ctx->m_protocol->getIframeDetails(event.m_uriRequestInfo);
        } else {
            LOG_ERROR("protocol not available in this state");
        }
        return EventResult();
    }

    EventResult BaseStateOperations::handle(ExQueryCurrentPosition& event) {
        if(m_ctx->m_queryCurrentPosition.hasRequest()) {
            LOG_ERROR("Can't handle second ExQueryCurrentPosition before first has completed!");
            event.requestPosition.setInvalidPosition();
        } else {
            m_ctx->m_queryCurrentPosition.setRequest(event.requestPosition);
        }
        return EventResult();
    }

    EventResult BaseStateOperations::handle(ExRefreshSubchannels& event) {
        EventResult result;
        if(m_ctx->m_protocol.get()) {
            result.setPostEventAction(new ARefreshSubchannels(m_ctx->m_protocol));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(ExRefreshStreams& event) {
        EventResult result;
        int streamChanges = 0;
        if(m_ctx->m_protocol.get()) {
            LOG_MESSAGE("Refreshing Streams");
            streamChanges = m_ctx->m_protocol->refreshStreams();

            // Parse Stream refresh & see if we should avoid flushing.
            if ((streamChanges & Audio_Changed) == Audio_Changed || !m_ctx->m_protocol->isStreaming()) {
                // If there is already a seek pending, leave that one in place
                if (!m_ctx->m_pendingSeekRequest.get()) {
                    m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(0, ABR_POSITION_RELATIVE, m_ctx->m_currentTrickMode));
                }
                porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));
                cancelEvent->nextState.reset(new TuningState(m_ctx));
                cancelEvent->postCancelAction.reset(new ARestartPositioning(m_ctx->m_protocol));


                // need to:
                // 1. cancel in-progess transfers
                m_ctx->cancelActiveTransfers();
                // 2. go back to TuningState and trigger ETuneComplete event again
                CancellingState* cancelState = new CancellingState(m_ctx, cancelEvent);
                result = EventResult(cancelState, new AEnsureCancelled(m_ctx));
            } else if ((streamChanges & Subtitles_Changed) == Subtitles_Changed) {

                // three cases:
                // 1. no subtitles yet, adding subtitles
                // 2. currently have subtitles, removing them
                // 3. switching from one subtitle stream to another one

                // if only subs change...
                // prepare protocol for subtitle download being cancelled
                if (m_ctx->m_protocol->beginAddSubtitles(m_ctx->getTransfer(SubtitleMemoryPool).m_activeTransfer.get() != NULL)) {
                    // no need to wait, can continue
                    bool triggerNext = m_ctx->m_protocol->finishAddSubtitles(m_ctx->m_bandwidthPolicy.getBufferDuration());
                    if (triggerNext) {
                        result.setPostEventAction(new ANetworkOffPeriod(m_ctx->m_protocol));
                    }
                } else {
                    // waiting for cancelled download to complete
                    if (m_ctx->getTransfer(SubtitleMemoryPool).m_activeTransfer.get() != NULL) {
                        m_ctx->getTransfer(SubtitleMemoryPool).m_handle->cancelAsyncHttpRequest();
                    }
                    m_ctx->getTransfer(SubtitleMemoryPool).m_doNotStartTransfer = true;
                    m_ctx->getTransfer(SubtitleMemoryPool).m_afterFinishedTask = make_finishAddSubtitlesTask(m_ctx);
                }
            }
        }
        return result;
    }

    EventResult BaseStateOperations::handle(ETransferRedirected& event) {
        TransferContext& context = m_ctx->getTransfer(event.m_pool);
        // original transfer and timeout policy stay active
        if(!context.m_doNotStartTransfer && m_ctx->m_responseHandler.handleRedirectionResponse(event.m_handler->urlState(), event.m_newLocation)) {
            // trigger download from redirected location
            return EventResult(new AFollowRedirect(event.m_handle, event.m_handler));
        } else {
            if (context.m_timeoutTask) {
                context.m_timeoutTask->cancel();
                context.m_timeoutTask.reset();
            }
            return EventResult(new ARedirectionFailure(event.m_handle, event.m_handler));
        }
    }

    EventResult BaseStateOperations::handle(ETimeoutCheck& event) {
        EventResult result;
        TransferContext& context = m_ctx->getTransfer(event.m_pool);
        if(context.m_transferInProgress) {
            result.setPostEventAction(new ACheckTimeout(event.m_pool, context, event.m_repeatingCheck));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(ECancelSingleTransfer& event) {
        EventResult result;
        TransferContext& context = m_ctx->getTransfer(event.m_pool);
        if (context.m_transferInProgress) {
            if (context.m_handle->matchingRequestId(event.m_transferId)) {
                result.setPostEventAction(new ACancelSingleTransfer(context));
            } else {
                LOG_MESSAGE("Ignoring stale request to cancel transfer for pool " + porting::lexical_cast<porting::string>(event.m_pool));
            }
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EStartDocumentTransfer& event) {
        EventResult result;
        /// @todo handle Application triggered CDN failover if this returns StateChanged
        UriRedirection state;
        switch(m_ctx->m_responseHandler.getRedirectedUrl(event.getRequestUrl(), event.getParentUrl(), true, state)) {
        case abr::Ok:
            {
                TransferContext& context = m_ctx->getTransfer(event.getPoolType());
                // start download
                result.setPostEventAction(new ADownloadDocument(state, context, event.getNotificator(),
                    m_ctx->getSessionConfig()._maximumDownloadManifestSize,
                    m_ctx->getSessionConfig()._sessionType,
                    m_ctx->getSessionRequestedPrivateHeaders()));
            }
            break;
        case abr::StateChanged:
            LOG_ERROR("UrlBuilder reset state");
            m_ctx->m_responseHandler.resetRedirectionState();
            result = cancelDownloadsAndReload(cloneState(), state, event.getNotificator());
            break;
        case abr::NotReady:
            LOG_ERROR("UrlBuilder not ready");
            failQueuedQueryPromises("UrlBuilder not ready");
            result = cancelDownloadsAndReload(cloneState(), state, event.getNotificator());
            // Initialize UrlBuilder for the next time
            /// TODO_TechDept: move into reload state?
            m_ctx->m_responseHandler.initialiseUrlBuilder(m_ctx->getSessionUserData());
            break;
        default:
            // Required by Misra
            break;
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EDocumentTransferComplete& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        porting::string responseTime = context.m_activeTransfer->getResponseTime();
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders = context.m_activeTransfer->getCustomPrivateHeaders();
        porting::shared_ptr<AfterFinishTask> task = context.m_afterFinishedTask;
        context.cleanup();

        LOG_LOW("Download " + event.logTransferStatus());

        m_ctx->m_responseHandler.documentTransferComplete(event.getUrlState());
        return EventResult(new ADocumentTransferComplete(event.getUrlState().m_redirectedUri,
            event.getCompletionTime(),
            event.getNotificator(),
            task,
            event.getDocument(),
            responseTime,
            customPrivateHeaders));
    }

    EventResult BaseStateOperations::handle(EDocumentTransferFailed& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        porting::shared_ptr<AfterFinishTask> task = context.m_afterFinishedTask;
        context.cleanup();

        LOG_LOW("Download " + event.logTransferStatus());

        if(event.getStatusCode() >= 500) {
            m_ctx->m_responseHandler.handleServerError(event.getUrlState());
        }

        return EventResult(new ADocumentTransferFailed(event.getUrlState().m_redirectedUri,
            event.getCompletionTime(),
            event.getNotificator(),
            task,
            event.getCompletionReason(),
            event.getStatusCode()));
    }

    EventResult BaseStateOperations::handle(EStartFragmentTransfer& event) {
        // expected fragment transfer
        EventResult result;
        /// @todo handle Application triggered CDN failover if this returns StateChanged
        UriRedirection state;
        state.setReferenceId(event.uniqueIdString);
        switch(m_ctx->m_responseHandler.getRedirectedUrl(event.requestUrl, event.parentUrl, false, state)) {
        case abr::Ok:
            {
                TransferContext& context = m_ctx->getTransfer(event.getPoolType());
                // start download
                result.setPostEventAction(
                    new ADownloadFragment(state, context, event.getNotificator(), event.preprocess, m_ctx->m_timeoutPolicy, m_ctx->m_currentTrickMode, m_ctx->m_protocol->minTimeBetweenIframes(), m_ctx->m_currentDeliveryMode, m_ctx->getSessionConfig()._minimumGapBetweenRateUpdatesMs));
            }
            break;
        case abr::StateChanged:
            LOG_ERROR("UrlBuilder reset state");
            m_ctx->m_responseHandler.resetRedirectionState();
            result = cancelDownloadsAndReload(cloneState(), state, m_ctx->m_protocol->getDocumentProgressNotifier(ABR_STREAM_VIDEO));
            break;
        case abr::NotReady:
            LOG_ERROR("UrlBuilder not ready");
            failQueuedQueryPromises("UrlBuilder not ready");
            result = cancelDownloadsAndReload(cloneState(), state, m_ctx->m_protocol->getDocumentProgressNotifier(ABR_STREAM_VIDEO));
            // Initialize UrlBuilder for the next time
            /// @todo: move into reload state?
            m_ctx->m_responseHandler.initialiseUrlBuilder(m_ctx->getSessionUserData());
            break;
        default:
            // Required by Misra
            break;
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EFragmentPieceReceived& event) {
        // Queue the preprocess callback
        TransferContext& context = m_ctx->getTransfer(event.m_context.m_pool);
        m_ctx->m_protocol->preParseProcess(context, event.m_context);

        EventResult result;
        if (!context.m_preprocesingInProgress && context.m_pendingPreprocessCalls.size() > 1) {
            result.setPostEventAction(new AStartPreprocessCall(m_ctx->m_protocol, context.m_pendingPreprocessCalls.front()));
            context.m_preprocesingInProgress = true;
        }
        return result;
    }

    void TransferContext::cleanup() {
        m_lastPtsFromPreprocess.reset();
        m_lastSubtitleMappingPtsFromPreprocess = ABR_PTS_90_KHZ_UNDEFINED;
        m_transferInProgress = false;
        m_activeTransfer.reset();

        if (m_timeoutTask.get()) {
            m_timeoutTask->cancel();
        }
        m_timeoutTask.reset();

        // clear old preprocessing data
        m_preprocessContext = PreprocessContext(m_pool);
        m_pendingPreprocessCalls.clear();

        m_afterFinishedTask.reset();
        m_doNotStartTransfer = false;
    }

    void TransferContext::runAfterFinishedTask(EventResult &er) {
        if (m_afterFinishedTask) {
            m_afterFinishedTask->runTask(er);
        }
    }

    void TransferContext::startNextPreprocessCallback(porting::shared_ptr<Protocol> protocol, EventResult &er) {
        if (m_preprocesingInProgress) {
            LOG_ERROR("Cannot start preprocessing callback: preprocessing already in progress");
        } else if (m_pendingPreprocessCalls.empty()) {
            LOG_ERROR("Cannot start preprocessing callback: pending preprocessing calls are empty");
        } else {
            PreprocessContext& nextPreprocessContext = m_pendingPreprocessCalls.front();
            nextPreprocessContext.m_preProcessingInfo.setReferencePts(m_lastPtsFromPreprocess.pts);
            nextPreprocessContext.m_preProcessingInfo.setSubtitleMappingPts(m_lastSubtitleMappingPtsFromPreprocess);
            er.setPostEventAction(new AStartPreprocessCall(protocol, nextPreprocessContext));
            m_preprocesingInProgress = true;
        }
    }

    EventResult BaseStateOperations::handle(EPreprocessComplete& event) {
        TransferContext& context = m_ctx->getTransferFromStreamId(event.getStreamID());

        EventResult result;
        if (context.m_preprocesingInProgress) {
            // get the context of the preprocess call, and remove it
            // from pending calls.
            PreprocessContext ctx = context.m_pendingPreprocessCalls.front();
            PreprocessInfo& procInfo = ctx.m_preProcessingInfo;
            if (ctx.m_block.dataByteCount != 0) {
                // no point replacing an empty buffer
                m_ctx->m_protocol->replaceBuffer(ctx);
            }
            context.m_pendingPreprocessCalls.pop_front();
            context.m_preprocesingInProgress = false;
            // Copy new IV from decryption - bulk localisation
            procInfo.setIV(event.getIV());
            // Get a copy of decryptionPadding
            PartialData& partialData(ctx.m_preProcessingInfo.getPartialData());
            if(procInfo.isFirstEncryptedSection()) {
                // Reset padding info
                context.m_paddingInfo.reset();
                // Process partial data case
                if(partialData.isEnabled()) {
                    // Readjust the buffer based on partionDecryptionInfo
                    porting::uint32_t shiftSize = partialData.getPadding().getFront();
                    ctx.m_block.data += shiftSize;
                    ctx.m_block.dataByteCount -= shiftSize;
                    // Set padding
                    // If this fragment is any part of partial data, total size after decryption does not matter
                    // The padding size is fixed all the way through. Therefore set padding at the beginning is enough.
                    // Note that setting the padding at last is not feasible because we do not set "LAST SECTION" flag
                    // in partial download.
                    context.m_paddingInfo.setFront(shiftSize);
                    context.m_paddingInfo.setRear(partialData.getPadding().getRear());
                }
            }
            // possible to have first and last section in same block for small content (WebVTT?)
            if(procInfo.isLastEncryptedSection()) {
                if(!partialData.isEnabled()) {
                    // If this fragment is a normal chunk, we only can detect the differences at the last fragment
                    // because the padding bytes can only exist at the end of a segment.
                    if(ctx.m_block.dataByteCount > event.getNewDataLength()) {
                        context.m_paddingInfo.setRear(static_cast<abr::porting::uint32_t>(ctx.m_block.dataByteCount - event.getNewDataLength()));
                    }
                }
            }

            bool doCancel = false;
            // handle preprocessed data
            Pts90KHzValue pts(event.getReferencePts(), PTS_FROM_PREPROCESS);
            if(pts.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                if(procInfo.isFirstEncryptedSection())  {
                    iso13818_1::PCR ptsValue;
                    iso13818_1::PCR subtitlePTS;
                    porting::vector<ABR_STREAM_DETAIL> streamDetails;
                    // @TODO_TechDebt This is probably the wrong place to do this, better at protocol level?
                    bool isVod = !m_ctx->m_protocol->isDynamicallyUpdating();
                    ptsValue = m_ctx->m_protocol->getPtsValue(ctx.m_pool, ctx.m_block.data, ctx.m_block.dataByteCount, subtitlePTS, streamDetails, isVod);

                    if(!streamDetails.empty()) {
                        if(NULL != ctx.m_notificator) {
                            ctx.m_notificator->addStreamDetails(streamDetails);
                        }
                    }

                    if(ptsValue.isValid()) {
                        LOG_LOW("Preprocess callback failed - Synchronously calculated PTS value: " + porting::lexical_cast<porting::string>(ptsValue.getBase()));
                        pts.set(ptsValue.getBase(), PTS_FROM_CONTENT);
                        procInfo.setSubtitleMappingPts(subtitlePTS.getBase());

                        event.setStatus(ABR_PREPROCESS_RESULT_SUCCESS, PREPROCESSING_SUCCESSFUL);
                    }
                    // if we STILL dont have a PTS, we're going to have to just estimate..
                    if (pts.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                        pts.set(m_ctx->m_protocol->getDownloadPositionFromStart(ctx.m_pool) * 90 +
                            ((subtitlePTS != iso13818_1::PCR()) ? subtitlePTS.getBase() : 0),
                            PTS_FROM_POSITION);
                        LOG_LOW("Estimating PTS using distance from start and first PTS (" + porting::lexical_cast<porting::string>((subtitlePTS != iso13818_1::PCR()) ? subtitlePTS.getBase() : 0) + "), value: " + porting::lexical_cast<porting::string>(pts.pts));
                    }
                }
            }
            if(pts.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                context.m_lastPtsFromPreprocess = pts;
            }
            if(procInfo.getSubtitleMappingPts() != ABR_PTS_90_KHZ_UNDEFINED) {
                context.m_lastSubtitleMappingPtsFromPreprocess = procInfo.getSubtitleMappingPts();
            }
            if(pts.pts == ABR_PTS_90_KHZ_UNDEFINED && context.m_lastPtsFromPreprocess.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                pts = context.m_lastPtsFromPreprocess;
            }

            bool continueTransfer = false;
            if(NULL != ctx.m_notificator) {
                continueTransfer = ctx.m_notificator->handleNextPiece(ctx.m_arriveTime, ctx.m_preProcessingInfo, pts, event.getCallbackResult());
            }
            if (!continueTransfer) {
                // protocol has asked to cancel the download
                LOG_LOW("Protocol has asked to cancel the download");
                doCancel = true;
                context.m_pendingPreprocessCalls.clear();
            }
            if (event.getPreprocessStatus() != ABR_PREPROCESS_RESULT_SUCCESS &&
                event.getCallbackResult() != PREPROCESSING_NO_CALLBACK)
            {
                LOG_ERROR("Asynchronous preprocessing not done. Return code = " + porting::lexical_cast<porting::string>(event.getPreprocessStatus()));
            }

            // Check the pending preprocess callbacks apart from the last one if it hasn't been marked as
            // ABR_LAST_ENCRYPTED_SECTION by transferComplete.
            if(context.m_pendingPreprocessCalls.size() > 1 ||
                (context.m_pendingPreprocessCalls.size() == 1 &&
                context.m_pendingPreprocessCalls.front().m_preProcessingInfo.isLastEncryptedSection())) {

                if(doCancel) {
                    result.setPostEventAction(new ACancelSingleTransfer(context));
                    // don't let new pieces start preprocessing while we are cancelling!
                    context.m_preprocesingInProgress = true;
                } else {
                    context.startNextPreprocessCallback(m_ctx->m_protocol, result);
                }
            } else {
                if(context.m_pendingTransferComplete.get() != NULL) {
                    result.setPostEventAction(new ATriggerStoredEvent(context.m_pendingTransferComplete));
                    context.m_pendingTransferComplete.reset();
                } else if(context.m_pendingTransferFailed.get() != NULL) {
                    result.setPostEventAction(new ATriggerStoredEvent(context.m_pendingTransferFailed));
                    context.m_pendingTransferFailed.reset();
                } else if(doCancel) {
                    result.setPostEventAction(new ACancelSingleTransfer(context));
                } else {
                    // nothing more to do
                }
            }
        } else {
            LOG_ERROR("Unexpected EPreprocessComplete - event streamId = " + porting::lexical_cast<porting::string>(event.getStreamID()));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EFragmentTransferComplete& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());

        if(context.m_timeoutTask.get()) {
            context.m_timeoutTask->cancel();
        }

        // trigger parse in dash. Protocol has downloadable segment, parse via that.
        // populate m_pendingPreprocessCalls with an entry per sample for decryption
        m_ctx->m_protocol->preParseProcessFinal(context, event.getFragment(), event.getCsmLicense());

        // TODO_TechDebt: should find a way to stop dash being parsed later, no need to do it twice...

        // move trailing unprocessed data to preprocessing list
        if(context.m_preprocessContext.m_block.data != NULL) {
            context.m_pendingPreprocessCalls.push_back(context.m_preprocessContext);
            context.m_preprocessContext = PreprocessContext(event.getPool());
        }

        EventResult result;
        if(context.m_pendingPreprocessCalls.empty()) {
            LOG_MESSAGE("Transfer " + event.logTransferStatus());
            event.notifyComplete(context.m_paddingInfo);
            context.runAfterFinishedTask(result);
            context.cleanup();
        } else {
            // handle(EPreprocessComplete) will start the next preprocess call automatically until there is
            // only one call required, unless it has been marked as the last section.
            // this means we can be sure there is a pending call here, waiting for the transfer complete notification
            abr::PreprocessContext& preprocessCtx = context.m_pendingPreprocessCalls.back();
            preprocessCtx.m_preProcessingInfo.applySectionInfoFlag(ABR_LAST_ENCRYPTED_SECTION);
            context.startNextPreprocessCallback(m_ctx->m_protocol, result);

            LOG_MESSAGE("Delaying Transfer Complete until preprocess finishes");
            context.m_pendingTransferComplete.reset(new EFragmentTransferComplete(event));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EFragmentTransferFailed& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        if(context.m_timeoutTask.get()) {
            context.m_timeoutTask->cancel();
        }

        // move trailing unprocessed data to preprocessing list
        if (context.m_preprocessContext.m_block.data != NULL) {
            context.m_pendingPreprocessCalls.push_back(context.m_preprocessContext);
            context.m_preprocessContext = PreprocessContext(event.getPool());
        }

        EventResult result;
        if(context.m_pendingPreprocessCalls.empty() || !context.m_preprocesingInProgress) {
            // We can stop immediately, no preprocess call in progress or no pending calls
            LOG_MESSAGE("Transfer " + event.logTransferStatus());
            event.notifyFailed();
            context.runAfterFinishedTask(result);
            context.cleanup();
        } else {
            // There is a call in progress and we want to stop
            // lets remove any other preprocessing calls so we stop when the current one ends
            while (context.m_pendingPreprocessCalls.size() > 1) {
                context.m_pendingPreprocessCalls.pop_back();
            }
            // store the failed transfer event to be triggered once the preprocess call finishes
            LOG_MESSAGE("Delaying Transfer Failed until preprocess finishes");
            context.m_pendingTransferFailed.reset(new EFragmentTransferFailed(event));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(EReloadPlaylist& event) {
        UriRedirection state;
        m_ctx->m_responseHandler.getRedirectedUrl(event.getRequestUrl(), event.getParentUrl(), true, state);

        TransferContext& context = m_ctx->getTransfer(event.getPoolType());
        return EventResult(new AReload(state, context, m_ctx, event.m_notificator, m_ctx->getSessionConfig()._maximumDownloadManifestSize, m_ctx->getSessionRequestedPrivateHeaders()));
    }

    EventResult BaseStateOperations::handleAndReportError(ExQueryIframeDetails& event) {
        LOG_ERROR("Event: " + event.getName() + " is invalid for the state " + getName());
        ABR_URI_LIST uriList_out = { NULL, 0 };
        m_ctx->m_asyncBridgeCallback.handleSegmentUriDetails(&uriList_out);
        return EventResult();
    }

    EventResult BaseStateOperations::cancelDownloadsAndReload(ContentState* previousStateToReturn, const UriRedirection& state,
                                                              IDocumentRequesterProgressNotificator* notificator) {
        UriRedirection masterState;
        UriPair masterPlaylistUri;

        LOG_MESSAGE("Cancelling to reload master playlist");

        m_ctx->cancelActiveTransfers();

        porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));

        masterPlaylistUri.absoluteUri = Uri(m_ctx->m_protocol->getBaseUri());
        masterPlaylistUri.relativeUri = Uri(m_ctx->m_protocol->getBaseUri());

        m_ctx->m_responseHandler.getRedirectedUrl(masterPlaylistUri, m_ctx->m_protocol->getSourceUri(), true, masterState);
        if (masterState.m_tokenisedUri.empty()) {
            masterState.m_tokenisedUri = masterState.m_sourceUri;
        }

        // After all the cancels have completed, go to reload the master playlist.
        TransferContext& context = m_ctx->getTransfer(VideoMemoryPool); // download uses video pool

        // After the master playlist has been reloaded we want to go back to whatever state
        // we were in before - selection of the correct sequence index in the subchannel
        // playlists should happed automagically.
        // After the master playlist has been reloaded we will do the reload of this
        // playlist. Other playlists will have been marked as needed a reload so will
        // get handled when their respective streams start downloading content.

        m_ctx->m_isReloadingMasterPlaylist = true;

        cancelEvent->nextState.reset(new ReloadState(m_ctx, previousStateToReturn));
        cancelEvent->postCancelAction.reset(new AReload(masterState, context, m_ctx, notificator, m_ctx->getSessionConfig()._maximumDownloadManifestSize, m_ctx->getSessionRequestedPrivateHeaders()));

        CancellingState* cancelState = new CancellingState(m_ctx, cancelEvent);

        EventResult result;
        result.setNewState(cancelState);
        result.setPostEventAction(new AEnsureCancelled(m_ctx));
        return result;
    }

    EventResult BaseStateOperations::handle(ENetworkOffPeriod& event) {
        EventResult result;
        if(m_ctx->m_protocol) {
            result.setPostEventAction(new ANetworkOffPeriod(m_ctx->m_protocol));
        }
        return result;
    }
    EventResult BaseStateOperations::handle(EDispatchFrame& event) {
        EventResult result;
        if(m_ctx->m_protocol) {
            result.setPostEventAction(new ADispatchFrame(m_ctx->m_protocol, event.handle));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(ExDeliveryModeChange& event) {
        EventResult result;
        m_ctx->deliveryModeChanged(event.getMode());
        if(m_ctx->m_protocol) {
            result.setPostEventAction(new ADeliveryModeChange(m_ctx->m_protocol, event.getMode()));
        }
        return result;
    }

    EventResult BaseStateOperations::handle(ExSetSeekBounds& event) {
        // save bounds for use in subsequent seek
        LOG_MESSAGE("Setting seek bounds");
        m_ctx->m_utcSeekBounds = event.getBounds();
        return EventResult();
    }
    EventResult BaseStateOperations::handle(EResetRedirection& event) {
        LOG_LOW("Clearing redirection information for " + event.uri.toString());
        m_ctx->m_responseHandler.resetRedirectionForSingleUrl(event.uri);
        return EventResult();
    }

    AbortingStates::AbortingStates(porting::shared_ptr<StateContext>& ctx)
        : BaseStateOperations(ctx)
    {}

    AbortingStates::~AbortingStates()
    {
        cleanupCancellationCheck();
    }

    bool AbortingStates::checkAllTransfersComplete() {
        bool complete = true;
        for(MemoryPoolList::const_iterator pool = MemoryPoolTypes.begin(); pool != MemoryPoolTypes.end(); ++pool) {
            TransferContext& tc = m_ctx->getTransfer(*pool);
            if(tc.m_transferInProgress) {
                complete = false;
            }
        }
        return complete;
    }

    EventResult AbortingStates::visit(ExSeekRequest& event) {
        LOG_MESSAGE(getName() + ", storing seek request");
        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));
        return EventResult();
    }

    bool AbortingStates::checkCompletion(EventResult& result) {
        bool transfersCompleted = false;
        if(checkAllTransfersComplete()) {
            cleanupCancellationCheck();
            result = handleAllTransfersComplete(result);
            transfersCompleted = true;
        }
        return transfersCompleted;
    }

    EventResult AbortingStates::visit(ECancelAllTransfers& event) {
        // poll for completion every 100ms, should be unnecessary as TransferComplete event will automatically move on to next state
        static const DurationMs RETRY_DELAY = 100;

        EventResult nextEvent;
        if(!checkCompletion(nextEvent)) {
            cleanupCancellationCheck();
            LOG_LOW("Cancellation not complete after " + porting::lexical_cast<porting::string>(++m_cancelCounter) + " attempts, waiting longer");
            /*
                * This passes reference to an internal variable to the action, so that we can cancel the deferred event.
                * This is safe because we know the action is processed before any other events can be processed
                * and so this state is still valid.
                */
            nextEvent.setPostEventAction(new ARetryCancel(RETRY_DELAY, m_cancellationCheck, event.getProtocol()));
        }
        return nextEvent;
    }

    void AbortingStates::cleanupCancellationCheck() {
        if(m_cancellationCheck) {
            m_cancellationCheck->cancel();
            m_cancellationCheck.reset();
        }
        // make sure the transfers are cleaned up
        // resets any tasks or events attached to the transfer - eg FinishSubtitlesTask
        for (MemoryPoolList::const_iterator pool = MemoryPoolTypes.begin(); pool != MemoryPoolTypes.end(); ++pool) {
            TransferContext& tc = m_ctx->getTransfer(*pool);
            if (!tc.m_transferInProgress) {
                tc.cleanup();
            }
        }
    }


    IdleStates::IdleStates(porting::shared_ptr<StateContext>& ctx)
        : BaseStateOperations(ctx)
    {}

    EventResult IdleStates::startDownload() {

        EventResult result;

        UriPair source;
        source.absoluteUri = Uri(m_ctx->m_sourceUrl);

        UriRedirection state;
        switch(m_ctx->m_responseHandler.getRedirectedUrl(source, "", true, state)) {
        case abr::Ok:
            {
                // start download
                TuningState *nextState = new TuningState(m_ctx);
                TransferContext& context = m_ctx->getTransfer(VideoMemoryPool); // tune uses video pool
                result.setNewState(nextState);
                result.setPostEventAction(new ADownloadForTune(nextState->m_protocolSelector, m_ctx->getSession(), m_ctx->getSessionConfig(),
                    state, context, m_ctx->m_deliveryQueue, m_ctx->m_segmenterProvider, m_ctx->m_bandwidthPolicy, m_ctx->getSessionRequestedPrivateHeaders()));
            }
            break;
        case abr::StateChanged:
            LOG_ERROR("UrlBuilder reset state");
            m_ctx->m_responseHandler.resetRedirectionState();
            // queue event to trigger retry, will create new ADownloadForTune action
            /// @TODO slight chance of failing a queued position query, might be better to call startDownload() again?
            result.setPostEventAction(new ARetrySetUrl(0, m_ctx->m_docRetryCount));
            break;
        case abr::NotReady:
            LOG_ERROR("UrlBuilder not ready");
            // queues retry event every so often
            result.setPostEventAction(new ARetrySetUrl(250, m_ctx->m_docRetryCount));
            break;
        }
        return result;
    }

} // namespace abr // LCOV_EXCL_LINE
