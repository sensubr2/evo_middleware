/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTDIRECTOR_H
#define CONTENTDIRECTOR_H

#include "ContentCommonTypes.h"

// to link to existing deliverer
#include "DeliveryQueue.h"
#include "SegmentParserBase.h"
#include "BandwidthPolicy.h"
#include "ISessionData.h"
#include "AsyncBridgeCallback.h"

namespace abr {

    class EventDispatcher {
    public:
        /**
         * Processes event and returns Action to be performed
         * @param event Event to process (double-dispatch used to route to correct state processing)
         * @returns Action to be performed before next event can be processed
         */
        virtual porting::auto_ptr<Action> dispatchEvent(Event& event) = 0;
        virtual ~EventDispatcher() {}
    };

    class ContentDirector : public EventDispatcher
    {
        porting::auto_ptr<ContentState> m_state;

    public:
        ContentDirector(ISessionData &sessionData,
                        BaseDeliveryQueue &deliveryQueue,
                        ChunkSegmenterProvider& segmenterProvider,
                        BaseBandwidthPolicy& bandwidthPolicy,
                        TimeoutPolicy& timeoutPolicy,
                        AsyncBridgeCallbacks& asyncBridgeCallback);

        ~ContentDirector();

        void linkHttpHandleToPool(const HttpHandleWrapper::Ptr& handle, MemoryPoolType pool);

        porting::auto_ptr<Action> dispatchEvent(Event& event);

        ContentState* getState() const;
    };
}

#endif // CONTENTDIRECTOR_H
