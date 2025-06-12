/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CONTENTSTATESTREAMING_H
#define CONTENTSTATESTREAMING_H

#include "ContentStateBase.h"

namespace abr {

    class ProtocolSelector;

    struct StreamingState : public BaseStateOperations {

        StreamingState(porting::shared_ptr<StateContext>& ctx);
        StreamingState(StreamingState& streamingState);

        ContentState* cloneState() { return new StreamingState(*this); }

        virtual const porting::string getName() const { return "StreamingState"; }

        virtual EventResult visit(EProtocolSelectionComplete& event) {
            // Only posible during tuning
            return invalidInCurrentState(event);
        }

        virtual EventResult visit(ETuneComplete& event) {
            // Only posible during tuning
            return invalidInCurrentState(event);
        }

        virtual EventResult visit(ExLicenseAcquired& event) {
            // Spurious license acquisition, 
            // normal license acquisition is only posible during tuning
            return ignore(event);
        }

        virtual EventResult visit(EPositionComplete& event) {
            // Only posible during positioning
            return invalidInCurrentState(event);
        }

        virtual EventResult visit(EDocumentTransferFailed& event) { return handle(event); }

        /// Only used to retry Url from Idle or SeekableIdle state, otherwise can be ignored
        virtual EventResult visit(ERetrySetUrl& event) { return ignore(event); }

        virtual EventResult visit(ExSeekRequest& event);
        virtual EventResult visit(ExQueryAttainedPosition& event);
        virtual EventResult visit(ExQueryCurrentPosition& event);
        virtual EventResult visit(ExRefreshSubchannels& event) { return handle(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return handle(event); }

        virtual EventResult visit(EStartDocumentTransfer& event);
        virtual EventResult visit(ETransferRedirected& event) { return handle(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return handle(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return handle(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return handle(event); }
        virtual EventResult visit(EDocumentTransferComplete& event) { return handle(event); }
    //    virtual EventResult visit(EDocumentTransferFailed& event);
        virtual EventResult visit(EStartFragmentTransfer& event);
        virtual EventResult visit(EFragmentPieceReceived& event) { return handle(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return handle(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return handle(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return handle(event); }
        virtual EventResult visit(EEndOfStream &event);
        virtual EventResult visit(ENetworkOffPeriod &event) { return handle(event); }

        virtual EventResult visit(ExGracefulStop& event) { return handle(event); }
        virtual EventResult visit(ECancelAllTransfers& event) { return handle(event); }
        virtual EventResult visit(ExSetUrl& event) { return handle(event); }
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }
        virtual EventResult visit(EDispatchFrame& event) { return handle(event); }
        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return ignore(event); }
        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return handle(event); }
    };
} // namespace abr

#endif // CONTENTSTATESTREAMING_H
