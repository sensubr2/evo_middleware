/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATEIDLE_H
#define CONTENTSTATEIDLE_H

#include "ContentStateBase.h"

namespace abr {

    struct IdleState : public IdleStates {
        IdleState(porting::shared_ptr<StateContext>& ctx);
        IdleState(IdleState& idleState);

        IdleState* cloneState() { return new IdleState(*this); }

        virtual const porting::string getName() const { return "IdleState"; }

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

        virtual EventResult visit(EEndOfStream& event) {
            // Only posible during streaming
            return invalidInCurrentState(event);
        }

        virtual EventResult visit(EStartDocumentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EStartFragmentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(ETransferRedirected& event) { return unhandled(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return unhandled(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return unhandled(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return unhandled(event); }

        virtual EventResult visit(EDocumentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EDocumentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentPieceReceived& event) { return unhandled(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return unhandled(event); }

        virtual EventResult visit(ExSetUrl &event);
        virtual EventResult visit(ERetrySetUrl& event);

        virtual EventResult visit(ExSeekRequest& event);
        virtual EventResult visit(ExQueryAttainedPosition& event);
        virtual EventResult visit(ExQueryCurrentPosition& event);
        virtual EventResult visit(ExQueryIframeDetails& event) { return handle(event); }
        virtual EventResult visit(ExRefreshSubchannels& event) { return ignore(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return ignore(event); }

        virtual EventResult visit(ExGracefulStop& event);
        virtual EventResult visit(ECancelAllTransfers& event);
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }

        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return handle(event); }

        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
    };

} // namespace abr

#endif // CONTENTSTATEIDLE_H
