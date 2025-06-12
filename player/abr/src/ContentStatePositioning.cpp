/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStatePositioning.h"
#include "ContentStateContext.h"

#include "ContentActions.h"

// next state
#include "ContentStateStreaming.h"
// states we can go back to
#include "ContentStateIdle.h"
#include "ContentStateSeekableIdle.h"
#include "ContentStateTuning.h"
#include "ContentStateCancelling.h"

namespace abr {

    PositioningState::PositioningState(porting::shared_ptr<StateContext>& ctx)
        : BaseStateOperations(ctx) {}

    PositioningState::PositioningState(PositioningState& positioningState) 
        : BaseStateOperations(positioningState.m_ctx) {}

    EventResult PositioningState::visit(ExSeekRequest &event) {

        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));

        porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));
        cancelEvent->nextState.reset(new TuningState(m_ctx));
        cancelEvent->postCancelAction.reset(new ARestartPositioning(m_ctx->m_protocol));

        // need to:
        // 1. cancel in-progess positioning
        m_ctx->cancelActiveTransfers();
        // 2. go back to TuningState and trigger ETuneComplete event again
        CancellingState* cancelState = new CancellingState(m_ctx, cancelEvent);
        //failQueuedQueryPromises("Seek request");
        return EventResult(cancelState, new AEnsureCancelled(m_ctx));
    }


    EventResult PositioningState::visit(EPositionComplete &event) {
        if(event.successful) {
            // change state to Positioned
            AStream* streamAction = new AStream(m_ctx->m_protocol);
            if(m_ctx->m_queryAttainedPosition.hasPromise()) {
                streamAction->m_queryAttainedPosition.swap(m_ctx->m_queryAttainedPosition);
            }
            if(m_ctx->m_queryCurrentPosition.hasRequest()) {
                streamAction->m_queryCurrentPosition.swap(m_ctx->m_queryCurrentPosition);
            }
            // clear pending seek request now we have succeeded
            m_ctx->m_pendingSeekRequest.reset();
            // start stream task
            return EventResult(new StreamingState(m_ctx), streamAction);
        } else {
            /**
             * @TODO broken, is idle the right state?
             * Consider if we should move to SeekableIdle instead, so seeking will work
             * Do we have to signal anything to the Host?
             */
            // Need a local copy of the protocol since the IdleState constructor resets it
            porting::shared_ptr<Protocol> protocol = m_ctx->m_protocol;
            porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(protocol));
            cancelEvent->nextState.reset(new IdleState(m_ctx));
            // need to:
            // 1. cancel in-progess positioning
            m_ctx->cancelActiveTransfers();
            CancellingState* cancelState = new CancellingState(m_ctx, cancelEvent);
            failQueuedQueryPromises("Positioning failed");
            return EventResult(cancelState, new AEnsureCancelled(m_ctx));
        }
    }

    EventResult PositioningState::visit(EStartDocumentTransfer& event) {
    //    event.previousStateToReturn = cloneState();
        return handle(event);
    }

    EventResult PositioningState::visit(EStartFragmentTransfer& event) {
    //    event.previousStateToReturn = cloneState();
        return handle(event);
    }

    EventResult PositioningState::visit(EDocumentTransferFailed& event) {
        // if protocol says positioning document transfers can be handled, then treat as normal failure
        // otherwise, abort positioning, retry tune
        // correct behaviour depends on if this is first request, if error is network failure, timeout or 404

        if (m_ctx->m_protocol->positioningCanContinueAfterDocumentTransferError(event.getCompletionReason(), event.getStatusCode(), MemoryPoolTypeToStreamType(event.getPool()))) {
            // protocol thinks we can handle this failure with a retry
            // follow default document transfer failed logic
            return BaseStateOperations::handle(event);
        } else {
            // protocol doesn't think this can be handled with a retry, go through full failure logic
            TransferContext& context = m_ctx->getTransfer(event.getPool());
            context.cleanup();

            LOG_MESSAGE("Transfer " + event.logTransferStatus());

            if (event.getStatusCode() >= 500) {
                m_ctx->m_responseHandler.handleServerError(event.getUrlState());
            }

            APositionFailed* failureAction = new APositionFailed(m_ctx->m_sourceUrl, m_ctx, m_ctx->m_protocol, event.getStatusCode(), event.getCompletionReason());
            if (m_ctx->m_queryAttainedPosition.hasPromise()) {
                failureAction->m_queryAttainedPosition.swap(m_ctx->m_queryAttainedPosition);
            }
            if (m_ctx->m_queryCurrentPosition.hasRequest()) {
                failureAction->m_queryCurrentPosition.swap(m_ctx->m_queryCurrentPosition);
            }

            // need to:
            // 1. cancel in-progess positioning transfers
            m_ctx->cancelActiveTransfers();
            // 2. go to SeekableIdleState (we might need to retry)
            porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));
            cancelEvent->nextState.reset(new SeekableIdleState(m_ctx));
            cancelEvent->postCancelAction.reset(failureAction);

            return EventResult(new CancellingState(m_ctx, cancelEvent), new AEnsureCancelled(m_ctx));
        }
    }

} // namespace abr // LCOV_EXCL_LINE
