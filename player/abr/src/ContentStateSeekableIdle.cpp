/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateSeekableIdle.h"
#include "ContentStateContext.h"

#include "ContentActions.h"

#include "ContentStateShutdown.h"
#include "ContentStateIdle.h"
#include "ContentStateTuning.h"

#include "SyncContext.h"

namespace abr {

    SeekableIdleState::SeekableIdleState(porting::shared_ptr<StateContext>& ctx)
        : IdleStates(ctx)
    {
    }

    SeekableIdleState::SeekableIdleState(SeekableIdleState& seekableIdleState) 
        : IdleStates(seekableIdleState.m_ctx) 
    {
    }

    EventResult SeekableIdleState::visit(ExGracefulStop& event) {
        EventResult result;
        porting::shared_ptr<ExSeekRequest> pendingSeek;
        if(event.m_usePendingSeek) {
            pendingSeek = m_ctx->m_pendingSeekRequest;
        }
        m_ctx->m_pendingSeekRequest.reset();
        
        if(event.stopIsFinal) {
            // already idle, can move directly to shutdown
            failQueuedQueryPromises("Shutting down");
            // capture the protocol, it will be destroyed when we reach the ShutdownState
            event.protocol = m_ctx->m_protocol;
            m_ctx->m_protocol.reset();
            result.setNewState(new ShutdownState(m_ctx));
            result.setPostEventAction(new AQueueGracefulStop(event.move()));
        } else {
            // asked to stop but we are already idle, not much to do
            if(event.flushDelivererBuffer) {
                // in seekable idle we should have a protocol
                Protocol* protocol = m_ctx->m_protocol.get();
                if(protocol == NULL) {
                    protocol = event.protocol.get();
                }

                if(protocol != NULL) {
                    protocol->flush(event.flushContext);
                } else {
                    // shouldn't get here
                    LOG_MESSAGE("Can't flush deliverer as no protocol active");
                    event.notifySyncContext();
                }
            }

            // fulfill promise, we have stopped all transfers
            event.finaliseEvent();

            // continue with the pending seek if any. Otherwise fulfill the position queries.
            if(pendingSeek) {
                result.setPostEventAction(new AQueuePendingSeek(pendingSeek));
            } else {
                if(m_ctx->m_queryAttainedPosition.hasPromise() && m_ctx->m_protocol) {
                    ExQueryAttainedPosition queryAP;
                    m_ctx->m_queryAttainedPosition.releasePromise(queryAP.attainedPosition);
                    visit(queryAP);
                }
                if(m_ctx->m_queryCurrentPosition.hasRequest() && m_ctx->m_protocol) {
                    ExQueryCurrentPosition queryCP;
                    m_ctx->m_queryCurrentPosition.releaseRequest(queryCP.requestPosition);
                    visit(queryCP);
                }
                failQueuedQueryPromises("SeekableIdle");
            }
        }
        return result;
    }

    EventResult SeekableIdleState::visit(ExSetUrl& event) {
        // we want to reuse the logic from IdleState here to start a download
        // we probably already have a ExSeekRequest queued up, so we can't requeue this event
        // instead we create a temporary IdleState that is immediately replaced with TuneState
        ContentState* state = new IdleState(m_ctx);
        LOG_MESSAGE("New url while in SeekableIdle state - switching to Idle directly");
        EventResult result = state->visit(event);
        if (result.hasNewState()) {
            // expected case, going to TuneState
            delete state;
        } else {
            result.setNewState(state);
        }
        return result;
    }

    EventResult SeekableIdleState::visit(ECancelAllTransfers& event) {
        // we have stopped all transfers, nothing to do here
        return EventResult(event.nextState.release(), event.postCancelAction.release());
    }

    EventResult SeekableIdleState::visit(ExSeekRequest& event) {
        m_ctx->tuneQueryOnly = false;
        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));

        if (m_ctx->m_protocol) {
            // we successfully tuned once
            return EventResult(new TuningState(m_ctx), new ARestartPositioning(m_ctx->m_protocol));
        } else {
            // interrupted before tune completed successfully, revert to restart from idle
            LOG_MESSAGE("Seek request while in SeekableIdle state without protocol - restarting tune from Idle");
            ContentState* state = new IdleState(m_ctx);
            ERetrySetUrl retryTune;
            EventResult result = state->visit(retryTune);
            if (result.hasNewState()) {
                // expected case, going to TuneState
                delete state;
            } else {
                result.setNewState(state);
            }
            return result;
        }
    }

    EventResult SeekableIdleState::visit(ExQueryAttainedPosition& event) {
        if (m_ctx->m_protocol) {
            // Ask protocol where we seeked to
            ABR_SEEK_BOUNDARY_CLIPPING clipping;
            ABR_POSITION_TYPE mode;
            DurationMs position = m_ctx->m_protocol->getAttainedSeekPosition(mode, clipping);

            AttainedSeekPosition attainedPosition;
            attainedPosition.setSeekPosition(mode, position, clipping);
            // fulfill the Event Promise with the calculated value
            event.attainedPosition.set_value(attainedPosition);
        } else {
            // defend against early switch to SeekableIdle state, before tune completes
            LOG_MESSAGE("Can't provide attained position because SeekableIdle without protocol");
            AttainedSeekPosition failedRequest;
            event.attainedPosition.set_value(failedRequest);
        }
        return EventResult();
    }

    EventResult SeekableIdleState::visit(ExQueryCurrentPosition& event) {
        if (m_ctx->m_protocol) {
            // Get position from Protocol - and from Deliverer
            DurationMs position = m_ctx->m_protocol->getCurrentPosition(event.requestPosition.getMode());
            // Tell blocked AbrGetCurrentPosition what the position is
            event.requestPosition.setCurrentPosition(position);
        } else {
            LOG_MESSAGE("Can't provide current position because SeekableIdle without protocol");
            event.requestPosition.setInvalidPosition();
        }
        return EventResult();
    }

    EventResult SeekableIdleState::visit(ERetrySetUrl& event) {
        LOG_MILESTONE("Retrying last Url: " + m_ctx->m_sourceUrl);
        // use last set url - if not set then error?
        return startDownload();
    }


} // namespace abr // LCOV_EXCL_LINE
