/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CONTENTSTATESHUTDOWN_H
#define CONTENTSTATESHUTDOWN_H

#include "ContentStateBase.h"

namespace abr {

    /// Final state for state machine, once you enter you can not leave
    struct ShutdownState : public ContentState
    {
        ShutdownState(porting::shared_ptr<StateContext>& ctx);
        ShutdownState(ShutdownState& shutdownState);

        ContentState* cloneState() { return new ShutdownState(*this); }

        virtual const porting::string getName() const { return "ShutdownState"; }

        /// Can not switch to a new state once you reach this state!
        virtual bool isShutdownState() const { return true; }

        virtual EventResult visit(ERetrySetUrl& event) { return ignore(event); }
        virtual EventResult visit(EProtocolSelectionComplete& event) { return ignore(event); }
        virtual EventResult visit(ETuneComplete& event) { return ignore(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return ignore(event); }
        virtual EventResult visit(EPositionComplete& event) { return ignore(event); }
        virtual EventResult visit(EEndOfStream& event) { return ignore(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return ignore(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return ignore(event); }

        virtual EventResult visit(EDocumentTransferComplete& event) { return ignore(event); }
        virtual EventResult visit(EDocumentTransferFailed& event) { return ignore(event); }
        virtual EventResult visit(EFragmentPieceReceived& event) { return ignore(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return ignore(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return ignore(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return ignore(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return ignore(event); }
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }

        virtual EventResult visit(ExGracefulStop& event);

        virtual EventResult visit(ExSeekRequest& event) { return ignore(event); }
        virtual EventResult visit(ExQueryAttainedPosition& event) {
            LOG_MESSAGE("Shutdown, ignoring query attained position request");
            AttainedSeekPosition attainedPosition;
            event.attainedPosition.set_value(attainedPosition);
            return EventResult();
        }
        virtual EventResult visit(ExQueryIframeDetails& event) { return ignore(event); }
        virtual EventResult visit(ExQueryCurrentPosition& event) {
            LOG_MESSAGE("Shutdown, ignoring query current position request");
            event.requestPosition.setInvalidPosition();
            return EventResult();
        }
        virtual EventResult visit(ExRefreshSubchannels& event) { return ignore(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return ignore(event); }
        virtual EventResult visit(ExSetUrl& event) { return ignore(event); }
        virtual EventResult visit(EStartDocumentTransfer& event) { return ignore(event); }
        virtual EventResult visit(EStartFragmentTransfer& event) { return ignore(event); }
        virtual EventResult visit(ETransferRedirected& event) { return ignore(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return ignore(event); }

        virtual EventResult visit(ECancelAllTransfers& event) { return ignore(event); }
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }
        virtual EventResult visit(ExDeliveryModeChange& event) { return ignore(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return ignore(event); }
        virtual EventResult visit(EResetRedirection& event) { return ignore(event); }
    };

} // namespace abr

#endif // CONTENTSTATESHUTDOWN_H
