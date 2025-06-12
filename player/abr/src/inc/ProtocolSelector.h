/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef PROTOCOLSELECTOR_H
#define PROTOCOLSELECTOR_H

#include "MemoryManagement.h"
#include "AbrCommon.h"
#include "TransferHandler.h"
#include "AsyncBridgeCallback.h"
#include "IFragmentRequester.h"
#include "IDocumentRequester.h"
#include "ContentEventQueue.h"
#include "DeliveryQueue.h"
#include "SegmentParserBase.h"
#include "BandwidthPolicy.h"

namespace abr {

    class Protocol;

    class ProtocolSelector : public Allocatable
    {
        const ABR_SESSION m_session;
        const ABR_SESSION_CONFIG& m_sessionConfig;
        IFragmentRequester& m_fragmentRequester;
        AsyncBridgeCallbacks& m_asyncBridgeCallback;
        IDocumentRequester& m_documentRequester;
        IDelayedEventQueue& m_eventQueue;
        BaseDeliveryQueue& m_deliveryQueue;
        ChunkSegmenterProvider& m_segmenterProvider;
        BaseBandwidthPolicy& m_bandwidthPolicy;
        porting::string m_sourceUri; // from setSourceUri
    public:

        ProtocolSelector(ABR_SESSION session,
                            const ABR_SESSION_CONFIG& sessionConfig,
                            IFragmentRequester& fragmentRequester,
                            AsyncBridgeCallbacks& asyncBridgeCallback,
                            IDocumentRequester& documentRequester,
                            IDelayedEventQueue& eventQueue,
                            BaseDeliveryQueue& deliveryQueue,
                            ChunkSegmenterProvider& segmenterProvider,
                            BaseBandwidthPolicy& bandwidthPolicy);

        porting::shared_ptr<TransferHandler> getDocumentTransferHandler(const HttpHandleWrapper::Ptr& handle, const porting::string& sourceUri, porting::auto_ptr<TimeoutModel> timeout, const UriRedirection& state, porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders);

        porting::shared_ptr<Protocol> documentTransferComplete(const porting::string& finalUri, const porting::vector<char>& document, const porting::string& responseTime);

        ~ProtocolSelector() {}
    };
}

#endif // PROTOCOLSELECTOR_H
