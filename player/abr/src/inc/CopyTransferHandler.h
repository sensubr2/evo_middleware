/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COPYTRANSFERHANDLER_H
#define COPYTRANSFERHANDLER_H

#include "TransferHandler.h"
#include "ContentEventQueue.h"
#include "IDocumentRequesterProgressNotificator.h"
#include "TextFileDetector.h"

namespace abr {

    /**
     * TransferHandler that copies out of intermediate buffer and notifies ContentReceiver on completion.
     * Used for Playlists and similar documents.
     */
    class CopyTransferHandler : public TransferHandler
    {
        /// Document built from received data pieces
        porting::vector<char> m_document;
        Primitive<size_t, 0> m_combinedDataByteCount;
        IEventQueue &m_eventQueue;
        IDocumentRequesterProgressNotificator* m_progressNotificator;
        TextFileDetector m_textValidator;
        const porting::uint64_t m_maximumSupportedDocumentSize;
        porting::shared_ptr<porting::vector<porting::string> > m_additionalPrivateHeaders;
    public:

        CopyTransferHandler(const HttpHandleWrapper::Ptr& handle, porting::auto_ptr<TimeoutModel> model, IEventQueue& eventQueue, IDocumentRequesterProgressNotificator* notificator, porting::uint64_t maximumAllowedDownloadSize, porting::shared_ptr<porting::vector<porting::string> > additionaPrivateHeaders);

        /// @see {TransferHandler::beginTransfer}
        virtual bool beginTransfer(const AbsoluteTimeValue& currentTime);

        /// @see {TransferHandler::beginTransfer}
        virtual bool failTransfer(const AbsoluteTimeValue& currentTime, ABR_ASYNC_RESULT reason, const int statusCode);

        /**
         * Handles success status code in http response
         * Uses Content-Length header to reserve space for document
         * @see {TransferHandler::responseReceived}
         * Called on HTTP thread(s)
         */
        virtual bool processSuccessful(ABR_HTTP_HANDLE handle, const AbsoluteTimeValue arrivedTime);

        /**
         * Appends data to document. Using INTERMEDIATE_BUFFER so no need to free memory.
         * @see {TransferHandler::dataReceived}
         * Called on HTTP thread(s)
         */
        virtual void dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData,
            ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime);

        /**
         * Triggers ContentReceiverCallback based on transfer result
         * @see {TransferHandler::transferComplete}
         * Called on Event thread
         */
        virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);
    };

}

#endif // COPYTRANSFERHANDLER_H
