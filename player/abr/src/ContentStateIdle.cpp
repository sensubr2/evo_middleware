/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateIdle.h"
#include "ContentStateContext.h"

#include "ContentActions.h"
#include "ContentStateTuning.h"
#include "ContentStateShutdown.h"

namespace abr {

    IdleState::IdleState(porting::shared_ptr<StateContext>& ctx)
        : IdleStates(ctx)
    {
        m_ctx->m_protocol.reset();
        m_ctx->m_responseHandler.initialiseUrlBuilder(m_ctx->getSessionUserData());
    }

    IdleState::IdleState(IdleState& idleState) 
        : IdleStates(idleState.m_ctx)
    {
        m_ctx->m_protocol.reset();
        m_ctx->m_responseHandler.initialiseUrlBuilder(m_ctx->getSessionUserData());
    }
        
    EventResult IdleState::visit(ExGracefulStop& event) {
        EventResult result;
        if(!event.m_usePendingSeek) {
            m_ctx->m_pendingSeekRequest.reset();
        }
        if(event.stopIsFinal) {
            // already idle, can move directly to shutdown
            failQueuedQueryPromises("Shutting down");
            result.setNewState(new ShutdownState(m_ctx));
            result.setPostEventAction(new AQueueGracefulStop(event.move()));
        } else {
            // asked to stop but we are already idle, not much to do
            if(event.flushDelivererBuffer) {
                // protocol should be NULL in idle state
                Protocol* protocol = event.protocol.get();

                if(protocol != NULL) {
                    // shouldn't get here
                        protocol->flush(event.flushContext);
                } else {
                    LOG_MESSAGE("Can't flush deliverer as no protocol active");
                    event.notifySyncContext();
                }
                event.protocol.reset();
            }

            // fulfill promise, we have stopped all transfers
            event.finaliseEvent();

            failQueuedQueryPromises("Idle");
        }
        return result;
    }
        
    EventResult IdleState::visit(ECancelAllTransfers& event) {
        failQueuedQueryPromises("Idle");

        return EventResult(event.nextState.release(), event.postCancelAction.release());
    }
    EventResult IdleState::visit(ExSetUrl &event) {
        if(event.isQueryOnly()) {
            LOG_MILESTONE("New Url, performing query only: " + event.getUrl());
        } else {
            LOG_PROD_MILESTONE("New Url, resetting seek position: " + event.getUrl());
            // Set the channel change time here.
            m_ctx->m_bandwidthPolicy.setChannelChangeTime();
        }
        // Url has changed, so reset the master doc retry counter
        m_ctx->m_docRetryCount = 0;

        // default positioning if not told anything else
        m_ctx->m_pendingSeekRequest.reset();
        // get new Url
        m_ctx->m_sourceUrl = event.getUrl();
        m_ctx->tuneQueryOnly = event.isQueryOnly();
        return startDownload();
    }
        
    EventResult IdleState::visit(ExSeekRequest& event) {
        EventResult result;
        // queue seek until download starts, only takes effect if we get a ERetrySetUrl since new ExSetUrl events reset the position
        LOG_MESSAGE("Storing seek request until tuned");
        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));
            
        if(!m_ctx->m_sourceUrl.empty()) {
            LOG_MESSAGE("Seek while Idle, retrying last Url: " + m_ctx->m_sourceUrl);
            // instead of queuing a ERetrySetUrl event, this does the download directly
            // we want to avoid ExQuery* events failing due to still being in the Idle state
            result = startDownload();
        }
        return result;
    }
        
    EventResult IdleState::visit(ExQueryAttainedPosition& event) {
        LOG_MESSAGE("Can't provide attained position because Idle");
        AttainedSeekPosition failedRequest;
        event.attainedPosition.set_value(failedRequest);
        return EventResult();
    }
        
    EventResult IdleState::visit(ExQueryCurrentPosition& event) {
        LOG_MESSAGE("Can't provide current position because Idle");
        event.requestPosition.setInvalidPosition();
        return EventResult();
    }

    EventResult IdleState::visit(ERetrySetUrl& event) {
        LOG_MILESTONE("Retrying last Url: " + m_ctx->m_sourceUrl);
        // use last set url - if not set then error?
        m_ctx->m_docRetryCount = event.m_retryCount;
        return startDownload();
    }

} // namespace abr // LCOV_EXCL_LINE
