/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATETUNING_H
#define CONTENTSTATETUNING_H

#include "ContentStateBase.h"

namespace abr {

    class ProtocolSelector;

    struct TuningState : public BaseStateOperations {

        porting::auto_ptr<ProtocolSelector> m_protocolSelector;
        porting::shared_ptr<Protocol> m_protocolLicenseAcquisition;

        TuningState(porting::shared_ptr<StateContext>& ctx);
        TuningState(TuningState& tuningState);
        ~TuningState();

        ContentState* cloneState() { return new TuningState(*this); }

        virtual const porting::string getName() const { return "TuningState"; }
                        
        virtual EventResult visit(ExSetUrl& event) { return unhandled(event); }
        virtual EventResult visit(EPositionComplete& event) { return unhandled(event); }
        virtual EventResult visit(EEndOfStream& event) { return unhandled(event); }
        virtual EventResult visit(EStartDocumentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EStartFragmentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentPieceReceived& event) { return unhandled(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return unhandled(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return unhandled(event); }

        /// Only used to retry Url from Idle or SeekableIdle state, otherwise can be ignored
        virtual EventResult visit(ERetrySetUrl& event) { return ignore(event); }

        virtual EventResult visit(ExSeekRequest& event);
        virtual EventResult visit(ExQueryAttainedPosition& event) { return handle(event); }
        virtual EventResult visit(ExQueryCurrentPosition& event) { return handle(event); }
        virtual EventResult visit(ExRefreshSubchannels& event) { return ignore(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return ignore(event); }
        virtual EventResult visit(ETransferRedirected& event) { return handle(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return handle(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return handle(event); }
        virtual EventResult visit(EDocumentTransferComplete& event);
        virtual EventResult visit(EDocumentTransferFailed& event);
        virtual EventResult visit(EProtocolSelectionComplete &event);
        virtual EventResult visit(ETuneComplete &event);
        virtual EventResult visit(ExLicenseAcquired &event);

        virtual EventResult visit(ExGracefulStop& event);
        virtual EventResult visit(ECancelAllTransfers& event);
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }
        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return ignore(event); }
        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return handleAndReportError(event); }
    };
} // namespace abr

#endif // CONTENTSTATETUNING_H
