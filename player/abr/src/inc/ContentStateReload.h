/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATERELOAD_H
#define CONTENTSTATERELOAD_H

#include "ContentStateBase.h"

namespace abr {

    struct ReloadState : public BaseStateOperations {

        porting::auto_ptr<ContentState> m_previousStateToReturn;

        ReloadState(porting::shared_ptr<StateContext>& ctx, ContentState* previousStateToReturn);
        ReloadState(ReloadState& reloadState);
        ~ReloadState() {}

        ContentState* cloneState() { return new ReloadState(*this); }

        virtual EventResult visit(ExSetUrl& event) { return unhandled(event); }
        virtual EventResult visit(ERetrySetUrl& event) { return ignore(event); }
        virtual EventResult visit(EProtocolSelectionComplete& event) { return unhandled(event); }
        virtual EventResult visit(ETuneComplete& event) { return unhandled(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return unhandled(event); }
        virtual EventResult visit(EPositionComplete& event) { return unhandled(event); }
        virtual EventResult visit(EEndOfStream& event) { return ignore(event); }
        virtual EventResult visit(EStartDocumentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(EStartFragmentTransfer& event) { return unhandled(event); }
        virtual EventResult visit(ETransferRedirected& event) { return unhandled(event); }
        virtual EventResult visit(EReloadPlaylist& event) { return handle(event); }
        virtual EventResult visit(ETimeoutCheck& event) { return unhandled(event); }
        virtual EventResult visit(ECancelSingleTransfer& event) { return unhandled(event); }
        virtual EventResult visit(ECancelAllTransfers& event) { return unhandled(event); }

        virtual EventResult visit(EDocumentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentPieceReceived& event) { return unhandled(event); }
        virtual EventResult visit(EPreprocessComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) { return unhandled(event); }
        virtual EventResult visit(EFragmentTransferFailed& event) { return unhandled(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return ignore(event); }

        virtual const porting::string getName() const { return "ReloadState"; }

        virtual EventResult visit(ExGracefulStop& event) { return handle(event); }

        virtual EventResult visit(EDocumentTransferComplete& event);

        virtual EventResult visit(ExQueryAttainedPosition& event) { return handle(event); }
        virtual EventResult visit(ExQueryCurrentPosition& event) { return handle(event); }
        virtual EventResult visit(ExRefreshSubchannels& event) { return unhandled(event); }
        virtual EventResult visit(ExRefreshStreams& event) { return unhandled(event); }
        virtual EventResult visit(ExSeekRequest& event) { return ignore(event); } // FIXME: store this seek request and requeue when leaving reload state?
        virtual EventResult visit(ECheckCancelCompletion& event) { return ignore(event); }
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }
        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(ExSetSeekBounds& event) { return ignore(event); }
        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return handleAndReportError(event); }
    };

} // namespace abr

#endif // CONTENTSTATERELOAD_H
