/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentState.h"
#include "ContentStateContext.h"
#include "ContentStateShutdown.h"

namespace abr {

    /// TransferContext used if can't find real one
    static TransferContext nullPool(static_cast<MemoryPoolType>(InvalidMemoryPool));

    StateContext::StateContext(ISessionData &sessionData,
        BaseDeliveryQueue &deliveryQueue,
        ChunkSegmenterProvider& segmenterProvider,
        BaseBandwidthPolicy& bandwidthPolicy,
        TimeoutPolicy& timeoutPolicy,
        AsyncBridgeCallbacks& asyncBridgeCallback)
        : m_responseHandler(static_cast<int>(sessionData.getSessionConfig()->_maxConsecutiveRedirections))
        , m_deliveryQueue(deliveryQueue)
        , m_segmenterProvider(segmenterProvider)
        , m_bandwidthPolicy(bandwidthPolicy)
        , m_timeoutPolicy(timeoutPolicy)
        , m_asyncBridgeCallback(asyncBridgeCallback)
        , m_sessionData(sessionData)

    {
        for(MemoryPoolList::const_iterator pool = MemoryPoolTypes.begin(); pool != MemoryPoolTypes.end(); ++pool) {
            m_poolContext.insert(porting::make_pair(*pool, TransferContext(*pool)));
        }
    }

    ABR_SESSION StateContext::getSession() const {
        return m_sessionData.getSession();
    }

    ABR_USER_DATA StateContext::getSessionUserData() const {
        return m_sessionData.getUserData();
    }

    const ABR_SESSION_CONFIG& StateContext::getSessionConfig() const {
        return *m_sessionData.getSessionConfig();
    }

    porting::shared_ptr<porting::vector<porting::string> > StateContext::getSessionRequestedPrivateHeaders() const {
        return m_sessionData.getRequestedPrivateHeaders();
    }

    TransferContext& StateContext::getTransfer(MemoryPoolType pool) {
        porting::map<MemoryPoolType, TransferContext >::iterator tc = m_poolContext.find(pool);
        if(tc != m_poolContext.end()) {
            return tc->second;
        } else {
            LOG_ERROR("Wrong pool used! " + porting::lexical_cast<porting::string>(static_cast<int>(pool)) );
            return nullPool;
        }
    }

    TransferContext& StateContext::getTransferFromStreamId(int streamId) {
        porting::map<MemoryPoolType, TransferContext >::iterator tc = m_poolContext.begin();
        for(; tc != m_poolContext.end(); ++tc) {
            if(!tc->second.m_pendingPreprocessCalls.empty()) {
                if(tc->second.m_pendingPreprocessCalls.front().m_id == streamId) {
                    break;
                }
            }
        }

        if(tc != m_poolContext.end()) {
            return tc->second;
        } else {
            LOG_ERROR("Can't find pool from streamId! " + porting::lexical_cast<porting::string>(streamId) );
            return nullPool;
        }
    }

    void StateContext::cancelActiveTransfers() {
        LOG_MESSAGE("Cancelling active transfers");
        porting::map<MemoryPoolType, TransferContext >::const_iterator tc = m_poolContext.begin();
        for(; tc != m_poolContext.end(); ++tc) {
            if(tc->second.m_transferInProgress) {
                tc->second.m_handle->cancelAsyncHttpRequest();
            }
        }
    }

    void StateContext::deliveryModeChanged(ABR_DELIVERY_MODE newDeliveryMode) {
        m_currentDeliveryMode = newDeliveryMode;
        /* Pass the delivery mode to the transfer handlers to allow them to action
         * it as appropriate. */
        porting::map<MemoryPoolType, TransferContext >::const_iterator tc = m_poolContext.begin();
        for(; tc != m_poolContext.end(); ++tc) {
            tc->second.deliveryModeChanged(m_currentDeliveryMode);
        }
    }

    void failQueryAttainedPosition(OptionalPromise<AttainedSeekPosition>& query, const porting::string& reason) {
        if(query.hasPromise()) {
            LOG_WARNING("Failing ExQueryAttainedPosition due to " + reason + "!");
            porting::promise<AttainedSeekPosition> promise;
            query.releasePromise(promise);

            AttainedSeekPosition failedRequest;
            promise.set_value(failedRequest);
        }
    }
    void failQueryCurrentPosition(OptionalPositionRequest& query, const porting::string& reason) {
        if(query.hasRequest()) {
            LOG_WARNING("Failing ExQueryCurrentPosition due to " + reason + "!");
            PositionRequest request;
            query.releaseRequest(request);

            request.setInvalidPosition();
        }
    }

    void StateContext::failOptionalQueryAttainedPosition(const porting::string& reason) {
        failQueryAttainedPosition(m_queryAttainedPosition, reason);
    }

    void StateContext::failOptionalQueryCurrentPosition(const porting::string& reason) {
        failQueryCurrentPosition(m_queryCurrentPosition, reason);
    }

    ContentState::ContentState(porting::shared_ptr<StateContext>& ctx)
        : m_ctx(ctx)
    {}

    ContentState::~ContentState()
    {}

    void ContentState::linkHttpHandleToPool(const HttpHandleWrapper::Ptr& handle, MemoryPoolType pool) {
        TransferContext& tc = m_ctx->getTransfer(pool);
        tc.m_handle = handle;
    }

    EventResult ContentState::unhandled(Event& event) {
        LOG_ERROR("---------------------------------------------------------------------------------------");
        LOG_ERROR("Unhandled event: " + event.getName() + " in state " + getName());
        LOG_ERROR("---------------------------------------------------------------------------------------");

        // since we are going to the Shutdown state, make sure there are no pending queries
        m_ctx->failOptionalQueryAttainedPosition("Unhandled event");
        m_ctx->failOptionalQueryCurrentPosition("Unhandled event");

        if(isShutdownState()) {
            LOG_LOW("Already in ShutdownState");
            return EventResult();
        } else {
            LOG_ERROR("Event: " + event.getName() + " triggered switch to ShutdownState!");
            LOG_MILESTONE("Investigate how this happened and fix!");
            return EventResult(new ShutdownState(m_ctx));
        }
    }

    EventResult ContentState::invalidInCurrentState(Event& event) {
        LOG_ERROR("---------------------------------------------------------------------------------------");
        LOG_ERROR("Event: " + event.getName() + " is not allowed in state " + getName());
        LOG_ERROR("---------------------------------------------------------------------------------------");

        // since we are going to the Shutdown state, make sure there are no pending queries
        m_ctx->failOptionalQueryAttainedPosition("Invalid event");
        m_ctx->failOptionalQueryCurrentPosition("Invalid event");

        if(isShutdownState()) {
            LOG_LOW("Already in ShutdownState");
            return EventResult();
        } else {
            LOG_ERROR("Event: " + event.getName() + " triggered switch to ShutdownState!");
            LOG_MILESTONE("Investigate how this happened and fix!");
            return EventResult(new ShutdownState(m_ctx));
        }
    }

    /// accepts event and does nothing
    EventResult ContentState::ignore(Event& event) {
        LOG_MESSAGE(getName() + ", ignoring " + event.getName());
        return EventResult();
    }

    bool ContentState::isShutdownComplete() const { 
        return isShutdownState() && (!m_ctx || !m_ctx->m_protocol); 
    }

} // namespace abr // LCOV_EXCL_LINE
