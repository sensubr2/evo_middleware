/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateStopping.h"
#include "ContentStateContext.h"

#include "ContentActions.h"

#include "ContentStateShutdown.h"
#include "ContentStateIdle.h"
#include "ContentStateSeekableIdle.h"

namespace abr {

    StoppingState::StoppingState(porting::shared_ptr<StateContext>& ctx, porting::shared_ptr<ExGracefulStop> event)
        : AbortingStates(ctx)
        , m_stopEvent(event)
    {
    }

    StoppingState::StoppingState(StoppingState& shuttingDownState) 
        : AbortingStates(shuttingDownState.m_ctx) 
        , m_stopEvent(shuttingDownState.m_stopEvent)
    {
    }

    EventResult StoppingState::handleAllTransfersComplete(EventResult& originalResult) {
        EventResult result;
        originalResult.resetPostEventAction();
        originalResult.resetNewState();

        if(!m_stopEvent || m_stopEvent->stopIsFinal) {
            porting::shared_ptr<Protocol> protocol = m_ctx->m_protocol;
            if(!protocol && m_stopEvent) {
                // If we were going to go to Idle state before stopping, we might have the protocol in the event instead of the context
                protocol = m_stopEvent->protocol;
            }
            if(protocol) {
                protocol->flush(SyncContext());
            }
            failQueuedQueryPromises("Shutting down");
            result.setNewState(new ShutdownState(m_ctx));
        } else if(m_stopEvent->requireChannelChangeToResume) {
            result.setNewState(new IdleState(m_ctx));
        } else {
            result.setNewState(new SeekableIdleState(m_ctx));
        }
        if(m_stopEvent) {
            result.setPostEventAction(new AQueueGracefulStop(m_stopEvent));
        }
        return result;
    }

    EventResult StoppingState::visit(ECheckCancelCompletion& event) {
        EventResult result;
        checkCompletion(result);
        return result;
    }

} // namespace abr // LCOV_EXCL_LINE
