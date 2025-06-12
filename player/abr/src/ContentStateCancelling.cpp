/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateCancelling.h"
#include "ContentStateContext.h"

#include "ContentActions.h"

#include "ContentStateStopping.h"

namespace abr {

    ECancelAllTransfers::ECancelAllTransfers(const porting::shared_ptr<Protocol>& protocol) : m_protocol(protocol) {}
    ECancelAllTransfers::~ECancelAllTransfers() {}

    CancellingState::CancellingState(porting::shared_ptr<StateContext>& ctx, porting::shared_ptr<ECancelAllTransfers>& event)
        : AbortingStates(ctx)
        , m_cancelCtx(event)
        , m_checkCancelCompletion(true)
    {
        m_ctx->cancelActiveTransfers();
    }

    CancellingState::CancellingState(CancellingState& cancellingState)
        : AbortingStates(cancellingState.m_ctx)
        , m_cancelCtx(cancellingState.m_cancelCtx)
        , m_checkCancelCompletion(true)
    {
        m_ctx->cancelActiveTransfers();
    }

    EventResult CancellingState::visit(ExGracefulStop& event) {
        LOG_WARNING("Stop during cancellation");
        // keep protocol alive until Stop completes
        if(event.protocol.get() == NULL) {
            event.protocol = m_cancelCtx->getProtocol();
        }
        if(!event.m_usePendingSeek) {
            m_ctx->m_pendingSeekRequest.reset();
        }
        porting::shared_ptr<ExGracefulStop> nextEvent = event.move();
        EventResult result;
        result.setNewState(new StoppingState(m_ctx, nextEvent));
        result.setPostEventAction(new AQueueGracefulStop(nextEvent));
        return result;
    }

    EventResult CancellingState::visit(ECheckCancelCompletion& event) {
        EventResult result;
        checkCompletion(result);
        return result;
    }

    EventResult CancellingState::handleAllTransfersComplete(EventResult& originalResult) {
        EventResult result;
        if (m_checkCancelCompletion) {
            m_checkCancelCompletion = false;
            result.setPostEventAction(new AEnsureCancelled(m_ctx));
        } else {
            originalResult.resetNewState();
            originalResult.resetPostEventAction();

            if(m_cancelCtx->nextState.get() != NULL) {
                LOG_LOW("Cancelled operations, moving to " + m_cancelCtx->nextState->getName());
            } else {
                LOG_LOW("Cancelled operations, but not changing state");
            }
            result.setNewState(m_cancelCtx->nextState.release());
            result.setPostEventAction(m_cancelCtx->postCancelAction.release());
        }
        return result;
    }

} // namespace abr // LCOV_EXCL_LINE

