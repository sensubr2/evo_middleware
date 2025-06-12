/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateShutdown.h"
#include "ContentStateContext.h"

namespace abr {

    ShutdownState::ShutdownState(porting::shared_ptr<StateContext>& ctx)
        : ContentState(ctx)
    {
    }

    ShutdownState::ShutdownState(ShutdownState& shutdownState) 
        : ContentState(shutdownState.m_ctx) 
    {
    }

    EventResult ShutdownState::visit(ExGracefulStop& event) {
        m_ctx->m_pendingSeekRequest.reset();

        m_ctx->m_protocol.reset();
        event.protocol.reset();

        if(event.stopIsFinal) {
            LOG_LOW("Asked to shutdown but already in Shutdown State");
        } else {
            LOG_LOW("Asked to stop but already in Shutdown State");
            if(event.flushDelivererBuffer) {
                LOG_MESSAGE("Can't flush deliverer as no protocol active");
            }
            event.notifySyncContext();
        }

        event.finaliseEvent();

        return EventResult();
    }

} // namespace abr // LCOV_EXCL_LINE

