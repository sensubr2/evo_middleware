/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATESEEKABLEIDLE_H
#define CONTENTSTATESEEKABLEIDLE_H

#include "ContentStateBase.h"

namespace abr {
    /// At this point, all transfers are stopped, a new seek request or tune request could restart everything
    /// Similar to idle, but seek allowed
    struct SeekableIdleState : public IdleStates
    {
        SeekableIdleState(porting::shared_ptr<StateContext>& ctx);
        SeekableIdleState(SeekableIdleState& seekableIdleState);

        ContentState* cloneState() { return new SeekableIdleState(*this); }

        virtual const porting::string getName() const { return "SeekableIdleState"; }

        virtual EventResult visit(ERetrySetUrl& event);
        virtual EventResult visit(EProtocolSelectionComplete& event) { return unhandled(event); }
        virtual EventResult visit(ETuneComplete& event) { return unhandled(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return unhandled(event); }
        virtual EventResult visit(EPositionComplete& event) { return unhandled(event); }
        virtual EventResult visit(EEndOfStream& event) { return unhandled(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return unhandled(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return unhandled(event); }

        virtual EventResult visit(EDocumentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EDocumentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentPieceReceived& event) { return unhandled(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return unhandled(event); }
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }

        virtual EventResult visit(ExGracefulStop& event);

        virtual EventResult visit(ECancelAllTransfers& event);

        virtual EventResult visit(ExSeekRequest& event);
        virtual EventResult visit(ExSetUrl& event);

        virtual EventResult visit(ExQueryAttainedPosition& event);
        virtual EventResult visit(ExQueryCurrentPosition& event);

        virtual EventResult visit(ExRefreshSubchannels& event) {
            LOG_MESSAGE("ExRefreshSubchannels event is received in SeekableIdle state and will be postponed until we perform a seek.");
            m_ctx->m_protocol->setRefreshSubchannelsOnSeek();
            return ignore(event);
        }

        virtual EventResult visit(ExRefreshStreams& event) {
            LOG_MESSAGE("ExRefreshStreams event is received in SeekableIdle state and will be postponed until we perform a seek.");
            m_ctx->m_protocol->setRefreshStreamsOnSeek();
            return ignore(event);
        }

        virtual EventResult visit(EStartDocumentTransfer& event) {
            LOG_MESSAGE("SeekableIdle, ignoring document transfer request");
            return EventResult();
        }

        virtual EventResult visit(EStartFragmentTransfer& event) {
            LOG_MESSAGE("SeekableIdle, ignoring fragment transfer request");
            return EventResult();
        }

        virtual EventResult visit(ETransferRedirected& event) {
            LOG_MESSAGE("SeekableIdle, ignoring redirection request");
            return EventResult();
        }

        virtual EventResult visit(EReloadPlaylist& event) {
            LOG_MESSAGE("SeekableIdle, ignoring playlist reload request");
            return EventResult();
        }
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }

        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return handle(event); }
        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return handle(event); }
    };
} // namespace abr

#endif // CONTENTSTATESEEKABLEIDLE_H
