/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CONTENTEVENTVISITOR_H
#define CONTENTEVENTVISITOR_H

#include "ContentEventQueue.h"
#include "ContentEvents.h"

namespace abr {
    class EventVisitor {
    public:
        // Event handlers

        // Externally triggered events

        /// Sets a new source URL to stream from
        virtual EventResult visit(ExSetUrl& event) = 0;
        /// Request to seek to a new playback position
        virtual EventResult visit(ExSeekRequest& event) = 0;
        /// Requests resulting playback position from last seek request
        virtual EventResult visit(ExQueryAttainedPosition& event) = 0;
        /// Requests current playback position
        virtual EventResult visit(ExQueryCurrentPosition& event)  = 0;
        /// Requests iframe details
        virtual EventResult visit(ExQueryIframeDetails& event) = 0;
        /// Requests refreshing the subchannels
        virtual EventResult visit(ExRefreshSubchannels& event) = 0;
        /// Requests refreshing the streams
        virtual EventResult visit(ExRefreshStreams& event) = 0;
        /// Requests all playback ends and switch into Idle or Shutdown state
        virtual EventResult visit(ExGracefulStop& event) = 0;
        /// Notification that license acquisition has finished
        virtual EventResult visit(ExLicenseAcquired& event) = 0;
        /// Set seek bounds
        virtual EventResult visit(ExSetSeekBounds& event) = 0;

        // Internally generated events

        /// Retries setting a new source URL if download attempt failed
        virtual EventResult visit(ERetrySetUrl& event) = 0;
        /// Internal request to move back to an earlier state
        virtual EventResult visit(ECancelAllTransfers& event) = 0;

        // State transition events

        /// ProcolSelector has chosen a Protocol for further processing
        virtual EventResult visit(EProtocolSelectionComplete& event) = 0;
        /// Protocol has completed Tuning
        virtual EventResult visit(ETuneComplete& event) = 0;
        /// Protocol has completed Positioning
        virtual EventResult visit(EPositionComplete& event) = 0;
        /// Protocol has reached end of VOD asset
        virtual EventResult visit(EEndOfStream& event) = 0;

        // Download events

        /// Requests a Document to be downloaded (INTERMEDIATE_BUFFER http request)
        virtual EventResult visit(EStartDocumentTransfer& event) = 0;
        /// Requests a Fragment to be downloaded (MEMORY_POOL http request)
        virtual EventResult visit(EStartFragmentTransfer& event) = 0;
        /// Transfer Request was redirected and should be restarted from new location
        virtual EventResult visit(ETransferRedirected& event) = 0;
        /// Reloads a playlist
        virtual EventResult visit(EReloadPlaylist& event) = 0;

        /// Signals the transfer should check for timeout conditions being met
        virtual EventResult visit(ETimeoutCheck& event) = 0;

        /// Cancels the transfer
        virtual EventResult visit(ECancelSingleTransfer& event) = 0;

        /// Document transfered successfully
        virtual EventResult visit(EDocumentTransferComplete& event) = 0;
        /// Document transfer failed
        virtual EventResult visit(EDocumentTransferFailed& event) = 0;
            
        /// Piece of Fragment transfered
        virtual EventResult visit(EFragmentPieceReceived& event) = 0;
        /// Piece of Fragment localised
        virtual EventResult visit(EPreprocessComplete& event) = 0;
            
        /// Fragment transfered successfully
        virtual EventResult visit(EFragmentTransferComplete& event) = 0;
        /// Fragment transfer failed
        virtual EventResult visit(EFragmentTransferFailed& event) = 0;

        /// Signals transfers should continue after a pause due to high buffer levels
        virtual EventResult visit(ENetworkOffPeriod& event) = 0;
            
        /// Protocol has started cancelling the active transfers
        /// Check the cancellation completion in case there is no other queued event
        virtual EventResult visit(ECheckCancelCompletion& event) = 0;
        /// Dispatch a frame (if required).
        virtual EventResult visit(EDispatchFrame& event) = 0;
        /// Delivery mode has changed
        virtual EventResult visit(ExDeliveryModeChange& event) = 0;

        /// Redirection information for a playlist needs to be cleared
        virtual EventResult visit(EResetRedirection& event) = 0;
    };
}

#endif // CONTENTEVENTVISITOR_H
