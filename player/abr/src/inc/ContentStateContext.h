/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATECONTEXT_H
#define CONTENTSTATECONTEXT_H

#include "ContentCommonTypes.h"

#include "Protocol.h"
#include "ProtocolSelector.h"
#include "ResponseHandler.h"
#include "TransferContext.h"

#include "DeliveryQueue.h"
#include "SegmentParserBase.h"
#include "BandwidthPolicy.h"
#include "UtcTimeBounds.h"

#include "ISessionData.h"

namespace abr {

    struct StateContext : public Allocatable
    {
        /// handles state of url redirection, reset on channel change
        ResponseHandler m_responseHandler;
        /// current source url from host (not necessarily where we are downloading from
        porting::string m_sourceUrl;

        // Track the number of retries for the master manifest
        int m_docRetryCount;

        /// current protocol
        porting::shared_ptr<Protocol> m_protocol;

        // Protocol selector
        porting::shared_ptr<ProtocolSelector> m_protocolSelector;

        // list of pieces awaiting preprocessing
        porting::list<PreprocessContext> m_pendingPreprocessCalls;
        Primitive<bool, false> m_preprocesingInProgress;

        porting::shared_ptr<ExSeekRequest> m_pendingSeekRequest;

        trick_mode::TrickModeConfiguration m_currentTrickMode;

        Primitive<bool> tuneQueryOnly;

        OptionalPromise<AttainedSeekPosition> m_queryAttainedPosition;
        OptionalPositionRequest m_queryCurrentPosition;

        BaseDeliveryQueue& m_deliveryQueue;
        ChunkSegmenterProvider& m_segmenterProvider;
        BaseBandwidthPolicy& m_bandwidthPolicy;
        TimeoutPolicy& m_timeoutPolicy;

        Primitive<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE_NOT_DELIVERING> m_currentDeliveryMode;

        UtcTimeBounds m_utcSeekBounds;

        Primitive<bool, false> m_isReloadingMasterPlaylist;

	AsyncBridgeCallbacks& m_asyncBridgeCallback;

        StateContext(ISessionData &sessionData,
                        BaseDeliveryQueue &deliveryQueue,
                        ChunkSegmenterProvider& segmenterProvider,
                        BaseBandwidthPolicy& bandwidthPolicy,
                        TimeoutPolicy& timeoutPolicy,
                        AsyncBridgeCallbacks& asyncBridgeCallback);

        TransferContext& getTransfer(MemoryPoolType pool);
        TransferContext& getTransferFromStreamId(int streamId);

        ABR_SESSION getSession() const;
        ABR_USER_DATA getSessionUserData() const;
        const ABR_SESSION_CONFIG& getSessionConfig() const;
        porting::shared_ptr<porting::vector<porting::string> > getSessionRequestedPrivateHeaders() const;

        void failOptionalQueryAttainedPosition(const porting::string& reason);
        void failOptionalQueryCurrentPosition(const porting::string& reason);

        void cancelActiveTransfers();

        /* Notify attached transfer handlers that the delivery mode has changed
         */
        void deliveryModeChanged(ABR_DELIVERY_MODE newDeliveryMode);

    private:
        const ISessionData& m_sessionData;
        /// Context for active transfers, reset at end of CancellingState?
        porting::map<MemoryPoolType, TransferContext > m_poolContext;
    };

} // namespace abr

#endif // CONTENTSTATECONTEXT_H
