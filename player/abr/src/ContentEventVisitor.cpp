/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ContentEventVisitor.h"

namespace abr {

    // Event double-dispatch routing

    EventResult ExSetUrl::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ERetrySetUrl::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExSeekRequest::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExSetSeekBounds::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExQueryAttainedPosition::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExQueryCurrentPosition::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExQueryIframeDetails::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExRefreshSubchannels::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExRefreshStreams::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExGracefulStop::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ETransferRedirected::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ETimeoutCheck::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ECancelSingleTransfer::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EDocumentTransferComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EDocumentTransferFailed::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EProtocolSelectionComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ETuneComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExLicenseAcquired::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EPositionComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EEndOfStream::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ECancelAllTransfers::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EStartDocumentTransfer::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EStartFragmentTransfer::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EFragmentPieceReceived::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EFragmentTransferComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EFragmentTransferFailed::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EReloadPlaylist::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EPreprocessComplete::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ENetworkOffPeriod::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ECheckCancelCompletion::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EDispatchFrame::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult ExDeliveryModeChange::accept(EventVisitor& v) {
        return v.visit(*this);
    }
    EventResult EResetRedirection::accept(EventVisitor& v) {
        return v.visit(*this);
    }
} // namespace abr // LCOV_EXCL_LINE
