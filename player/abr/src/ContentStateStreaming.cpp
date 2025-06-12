/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateStreaming.h"
#include "ContentStateContext.h"

#include "ContentActions.h"

#include "ContentStateSeekableIdle.h"

#include "ContentStateTuning.h"
#include "ContentStateCancelling.h"

namespace abr {

    StreamingState::StreamingState(porting::shared_ptr<StateContext>& ctx)
        : BaseStateOperations(ctx) {}

    StreamingState::StreamingState(StreamingState& streamingState) 
        : BaseStateOperations(streamingState.m_ctx) {
    }

    EventResult StreamingState::visit(ExSeekRequest &event) {

        //failQueuedQueryPromises("Seeking");

        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));

        porting::shared_ptr<ECancelAllTransfers> cancelEvent(new ECancelAllTransfers(m_ctx->m_protocol));
        cancelEvent->nextState.reset(new TuningState(m_ctx));
        cancelEvent->postCancelAction.reset(new ARestartPositioning(m_ctx->m_protocol));

        // Need to go back to TuningState and trigger ETuneComplete event again
        CancellingState* cancelState = new CancellingState(m_ctx, cancelEvent); // all active transfers will be cancelled when CancellingState is created
        //failQueuedQueryPromises("Seek request");
        return EventResult(cancelState, new AEnsureCancelled(m_ctx));
    }

    EventResult StreamingState::visit(ExQueryAttainedPosition& event) {
        // Ask protocol where we seeked to
        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        ABR_POSITION_TYPE mode;
        DurationMs position = m_ctx->m_protocol->getAttainedSeekPosition(mode, clipping);
        
        AttainedSeekPosition attainedPosition;
        attainedPosition.setSeekPosition(mode, position, clipping);
        // fulfill the Event Promise with the calculated value
        event.attainedPosition.set_value(attainedPosition);
        return EventResult();
    }
    EventResult StreamingState::visit(ExQueryCurrentPosition& event) {
        // Get position from Protocol - and from Deliverer
        DurationMs position = m_ctx->m_protocol->getCurrentPosition(event.requestPosition.getMode());
        // Tell blocked AbrGetCurrentPosition what the position is
        event.requestPosition.setCurrentPosition(position);
        return EventResult();
    }

    EventResult StreamingState::visit(EEndOfStream &event) {
        // change state to Tuned or another AwaitingSeek state?
        // tell host?
        return EventResult(new SeekableIdleState(m_ctx), new AHandleEndOfStream(m_ctx));
    }

    EventResult StreamingState::visit(EStartDocumentTransfer& event) { 
    //    event.previousStateToReturn = cloneState();
        return handle(event); 
    }

    EventResult StreamingState::visit(EStartFragmentTransfer& event) { 
    //    event.previousStateToReturn = cloneState();
        return handle(event); 
    }

} // namespace abr // LCOV_EXCL_LINE
