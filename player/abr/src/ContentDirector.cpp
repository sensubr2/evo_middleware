/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentDirector.h"
#include "ContentEvents.h"
#include "ContentActions.h"
#include "ContentEventVisitor.h"
#include "ContentState.h"

#include "ContentStateIdle.h"
#include "ContentStateContext.h"

namespace abr {

    MemoryPoolType StreamTypeToMemoryPoolType(ABR_STREAM_TYPE streamType) {
        MemoryPoolType poolType;
        switch(streamType)
        {
        case ABR_STREAM_VIDEO:
            poolType = VideoMemoryPool;
            break;
        case ABR_STREAM_AUDIO:
            poolType = AudioMemoryPool;
            break;
        case ABR_STREAM_SUBTITLE:
            poolType = SubtitleMemoryPool;
            break;
        default:
            // error
            poolType = VideoMemoryPool;
            break;
        }
        return poolType;
    }

    ABR_STREAM_TYPE MemoryPoolTypeToStreamType(MemoryPoolType poolType) {
        ABR_STREAM_TYPE streamType;
        switch(poolType)
        {
        case VideoMemoryPool:
            streamType = ABR_STREAM_VIDEO;
            break;
        case AudioMemoryPool:
            streamType = ABR_STREAM_AUDIO;
            break;
        case SubtitleMemoryPool:
            streamType = ABR_STREAM_SUBTITLE;
            break;
        default:
            // error
            streamType = ABR_STREAM_VIDEO;
            break;
        }
        return streamType;
    }

    ContentDirector::ContentDirector(ISessionData &sessionData,
                                        BaseDeliveryQueue &deliveryQueue,
                                        ChunkSegmenterProvider& segmenterProvider,
                                        BaseBandwidthPolicy& bandwidthPolicy,
                                        TimeoutPolicy& timeoutPolicy,
                                        AsyncBridgeCallbacks& asyncBridgeCallback) {

        porting::shared_ptr<StateContext> ctx(new StateContext(sessionData, deliveryQueue, segmenterProvider, bandwidthPolicy, timeoutPolicy, asyncBridgeCallback));
        m_state.reset(new IdleState(ctx));
    }

    ContentDirector::~ContentDirector() {
    }

    void ContentDirector::linkHttpHandleToPool(const HttpHandleWrapper::Ptr& handle, MemoryPoolType pool) {
        m_state->linkHttpHandleToPool(handle, pool);
    }

    porting::auto_ptr<Action> ContentDirector::dispatchEvent(Event& event) {
        LOG_LOW("dispatching event " + event.getName());
        porting::auto_ptr<Action> postEventAction;
        EventResult er = event.accept(*m_state);

        if(er.hasNewState()) {
            if(m_state->isShutdownState()) {
                LOG_ERROR("Not allowed to transition from ShutdownState to " + er.getNewState()->getName());
            } else {
                LOG_MILESTONE("Transitioned from " + m_state->getName() + " to " + er.getNewState()->getName());
                m_state.reset(er.releaseNewState());
            }
        }
        if(er.hasPostEventAction()) {
            postEventAction.reset(er.releasePostEventAction());
        }
        return postEventAction;
    }

    ContentState* ContentDirector::getState() const {
        return m_state.get();
    }
} // namespace abr // LCOV_EXCL_LINE
