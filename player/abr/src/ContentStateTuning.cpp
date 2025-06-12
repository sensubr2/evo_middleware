/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ABRBridgeBase.h"
#include "ContentStateTuning.h"
#include "ContentStateContext.h"
#include "ProtocolSelector.h"
#include "ContentActions.h"
#include "ContentStateIdle.h"
#include "ContentStatePositioning.h"
#include "ContentStateSeekableIdle.h"

namespace abr {

    TuningState::TuningState(porting::shared_ptr<StateContext>& ctx)
            : BaseStateOperations(ctx) {}

    TuningState::TuningState(TuningState& tuningState)
        : BaseStateOperations(tuningState.m_ctx)
        , m_protocolLicenseAcquisition(tuningState.m_protocolLicenseAcquisition)
    {
    }

    TuningState::~TuningState() {
    }

    EventResult TuningState::visit(ExGracefulStop& event) {
        if (m_protocolLicenseAcquisition) {
            LOG_WARNING("Tune stopping with pending license acquisition!");
        }
        return handle(event);
    }

    EventResult TuningState::visit(ECancelAllTransfers& event) {
        if (m_protocolLicenseAcquisition) {
            LOG_WARNING("Tune cancelling transfers with pending license acquisition!");
        }
        return handle(event);
    }

    EventResult TuningState::visit(ExSeekRequest &event) {
        m_ctx->m_pendingSeekRequest.reset(new ExSeekRequest(event));
        // no need to change anything here, once tuned we will use the pending state
        return EventResult();
    }

    EventResult TuningState::visit(EDocumentTransferComplete &event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        porting::string responseTime = context.m_activeTransfer->getResponseTime();
        context.cleanup();
        // select protocol based on downloaded document
        if (m_ctx->m_protocol && m_ctx->m_protocol->getSourceUri() == event.getUrlState().m_redirectedUri) {
            LOG_MESSAGE("Not creating a new protocol, as the uri is the same.");
            // @TODO add call to protocol reloadMasterPlaylist() once https://gerrit-chf01.synamedia.com/63099 is delivered
            return EventResult(new ATune(m_ctx->m_protocol, m_ctx->m_currentDeliveryMode, m_ctx->tuneQueryOnly));
        }
        else {
            return EventResult(new AProtocolSelection(event.getUrlState().m_redirectedUri, event.getDocument(), m_protocolSelector, responseTime));
        }
    }

    EventResult TuningState::visit(EDocumentTransferFailed& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        context.cleanup();

        LOG_MESSAGE("Transfer " + event.logTransferStatus());

        ABR_STATUS errorCode = ConvertHttpStatusToAbrStatus<true, true>(event.getCompletionReason(), event.getStatusCode());
        if (RepresentAbrStatus::inHttpStatus(event.getStatusCode())) {
            // validation failures for manifest are translated to malformed uri to match protocol selection failure
            errorCode = ABR_STATUS_MALFORMED_URI;
        } else {
            if (event.getStatusCode() >= 500) {
                m_ctx->m_responseHandler.handleServerError(event.getUrlState());
                // we will let the host decide if a retry is appropriate inside the TuningFailed action
                // since this should only ever be for the master playlist a retry is likely
            }
        }

        ATuningFailed* failureAction = new ATuningFailed(m_ctx->m_sourceUrl, errorCode, event.getStatusCode(), event.getCompletionReason(), m_ctx->m_docRetryCount);
        if(m_ctx->m_queryAttainedPosition.hasPromise()) {
            failureAction->m_queryAttainedPosition.swap(m_ctx->m_queryAttainedPosition);
        }
        if(m_ctx->m_queryCurrentPosition.hasRequest()) {
            failureAction->m_queryCurrentPosition.swap(m_ctx->m_queryCurrentPosition);
        }
        return EventResult(new IdleState(m_ctx), failureAction);
    }

    EventResult TuningState::visit(EProtocolSelectionComplete &event) {
        if(event.successful) {
            // save protocol, in case we are going to wait for license acquisition
            m_protocolLicenseAcquisition = event.protocol;
            // start tune task
            bool shouldChangeProtocol = true;
            if (m_ctx->m_protocol && event.protocol) {
                if (m_ctx->m_protocol->getSourceUri() == event.protocol->getSourceUri()) {
                    LOG_MESSAGE("Not changing current protocol, as the uri is the same.");
                    shouldChangeProtocol = false;
                }
            }
            if (shouldChangeProtocol) {
                m_ctx->m_protocol = event.protocol;
                return EventResult(new ATune(event.protocol, m_ctx->m_currentDeliveryMode, m_ctx->tuneQueryOnly));
            } else {
                return EventResult(new ATune(m_ctx->m_protocol, m_ctx->m_currentDeliveryMode, m_ctx->tuneQueryOnly));
            }
        } else {
            // broken, not a valid object recognised by the ProtocolSelector, use malformed URI to report because BufferReceiver did, 
            // and this was a successful download so 200, and transfer complete are accurate
            ATuningFailed* failureAction = new ATuningFailed(m_ctx->m_sourceUrl, ABR_STATUS_MALFORMED_URI, 200, ABR_ASYNC_RESULT_COMPLETE, m_ctx->m_docRetryCount);
            if(m_ctx->m_queryAttainedPosition.hasPromise()) {
                failureAction->m_queryAttainedPosition.swap(m_ctx->m_queryAttainedPosition);
            }
            if(m_ctx->m_queryCurrentPosition.hasRequest()) {
                failureAction->m_queryCurrentPosition.swap(m_ctx->m_queryCurrentPosition);
            }
            return EventResult(new IdleState(m_ctx), failureAction);
        }
    }

    EventResult TuningState::visit(ExLicenseAcquired &event) {
        bool tuneSuccessful;
        switch (event.result()) {
        case ABR_LICENSE_ACQUISITION_SUCCESSFUL:
            tuneSuccessful = true;
            break;
        case ABR_LICENSE_ACQUISITION_FAILED:
        default:
            tuneSuccessful = false;
            break;
        }

        if (m_protocolLicenseAcquisition) {
            if (tuneSuccessful) {
                tuneSuccessful = m_protocolLicenseAcquisition->completeTune(event.getCompletionTime(), m_ctx->tuneQueryOnly) == TuneComplete;
            }
            ETuneComplete localEvent(tuneSuccessful);
            localEvent.setProtocol(m_protocolLicenseAcquisition);
            m_protocolLicenseAcquisition.reset();
            LOG_LOW("Continuing Tune after License acquisition");
            return visit(localEvent);
        } else {
            // getting here implies we have a spurious notification from a previous tune attempt
            LOG_WARNING("Ignoring License acquired notification as no protocol available!");
            return EventResult();
        }
    }

    EventResult TuningState::visit(ETuneComplete &event) {
        if(event.isSuccessful()) {
            if(m_ctx->tuneQueryOnly) {
                LOG_MILESTONE("Tune Query-Only completed");
                failQueuedQueryPromises("QueryOnlyTune");
                m_ctx->tuneQueryOnly = false;
                // we have tuned and provided query infomation, going to idle state, cannot seek to resume
                m_ctx->m_protocol = event.getProtocol();
                return EventResult(new SeekableIdleState(m_ctx), new ARaiseStatus(ABR_STATUS_QUERY_URI_COMPLETE));
            } else {
                LOG_LOW("Tune completed");
                // change state to Tuned
                m_ctx->m_protocol = event.getProtocol();
                // start position task, use pending seek information
                porting::shared_ptr<ExSeekRequest> targetPosition = m_ctx->m_pendingSeekRequest;
                // @TODO_TechDebt do we want to clear the old position or keep it for retune attempts?
                //m_ctx->m_pendingSeekRequest.reset();
                if(!targetPosition) {
                    // should have a target position already, if not use 0
                    targetPosition.reset(new ExSeekRequest(0));
                }
                m_ctx->m_currentTrickMode = targetPosition->getTrickModeConfiguration();
                return EventResult(new PositioningState(m_ctx), new APosition(m_ctx->m_protocol, 
                    targetPosition->getPosition(), targetPosition->getSkipFlush(), targetPosition->getTrickModeConfiguration(), m_ctx->m_utcSeekBounds));
            }
        } else {
            // broken, tune failed so file is corrupt
            ATuningFailed* failureAction = new ATuningFailed(m_ctx->m_sourceUrl, ABR_STATUS_POINTER_FILE_CORRUPT, 200, ABR_ASYNC_RESULT_COMPLETE, m_ctx->m_docRetryCount);
            if(m_ctx->m_queryAttainedPosition.hasPromise()) {
                failureAction->m_queryAttainedPosition.swap(m_ctx->m_queryAttainedPosition);
            }
            if(m_ctx->m_queryCurrentPosition.hasRequest()) {
                failureAction->m_queryCurrentPosition.swap(m_ctx->m_queryCurrentPosition);
            }
            return EventResult(new IdleState(m_ctx), failureAction);
        }
    }

} // namespace abr // LCOV_EXCL_LINE
