/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FRAGMENTTRANSFERHANDLER_H
#define FRAGMENTTRANSFERHANDLER_H


#include "TransferHandler.h"
#include "FragmentRequesterCallbacks.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "PreprocessInfo.h"
#include "ContentEventQueue.h"
#include "ContiguousBuffer.h"

namespace abr {

    /**
     * TransferHandler for segments.
     */
    class FragmentTransferHandler : public TransferHandler
    {
        friend class FragmentTransferHandlerTest;

        /// Stores a list of every piece of data that arrives
        Fragment m_fragment;

        /// Queue to post events to
        IEventQueue &m_eventQueue;

        /// Notificator pointer for completion notifications
        IFragmentRequesterProgressNotificator* m_requesterProgressNotificator;
        /// Flag set to true for the first piece of data we get
        Primitive<bool, true> m_thisIsTheFirstPieceReceived;
        /// Preprocess metadata to use for the next piece
        PreprocessInfo m_preProcessInfo;

        /// Accumulated byte count since we last did a transfer rate calculation
        Primitive<abr_uint64_t> m_fragmentBytes;

        /// Value of X-Bitrate header, or 0 if no header provided - used to alter bitrate label
        Primitive<BitsPerSecond, 0> m_xbitrate;

        /// Holders for values given via proprietary http headers
        porting::shared_ptr<CsmLicense> m_vgdrm_license;
        crypt::InitializationVector m_ivOverride;
        Primitive<bool> m_httpDiscontinuityRaised;

    public:

        FragmentTransferHandler(const HttpHandleWrapper::Ptr& handle,
                                porting::auto_ptr<TimeoutModel> model,
                                IEventQueue& eventQueue,
                                IFragmentRequesterProgressNotificator* requesterProgressNotificator,
                                PreprocessInfo preprocesInfo,
                                trick_mode::TrickModeConfiguration& trickmode,
                                DurationMs minTimeBetweenIframes,
                                ABR_DELIVERY_MODE deliveryMode);


        /**
         * Handles success status code in http response
         * Uses Content-Length header
         * @see {TransferHandler::responseReceived}
         * Called on HTTP thread(s)
         */
        virtual bool processSuccessful(ABR_HTTP_HANDLE handle, const AbsoluteTimeValue arrivedTime);

        /// @see {TransferHandler::beginTransfer}
        virtual bool beginTransfer(const AbsoluteTimeValue& currentTime);

        /// @see {TransferHandler::failTransfer}
        virtual bool failTransfer(const AbsoluteTimeValue& currentTime, ABR_ASYNC_RESULT reason, const int statusCode);

        /**
         * @see {TransferHandler::dataReceived}
         * Called on HTTP thread(s)
         */
        virtual void dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime);

        /**
         * Triggers FragmentRequesterCallbacks based on transfer result
         * @see {TransferHandler::transferComplete}
         * Called on Event thread
         */
        virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);
    };

}

#endif // FRAGMENTTRANSFERHANDLER_H
