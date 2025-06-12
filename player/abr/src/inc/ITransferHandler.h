/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ITRANSFERHANDLER_H
#define ITRANSFERHANDLER_H

#include "HttpTypesAsync.h"

namespace abr {
    /// Core interface for TransferHandler and derived classes to interface with HttpClient
    class ITransferHandler
    {
#ifdef ABR_DEBUG_BUILD
    private:
        bool m_transferCompleteCalled;
#endif
    protected:
        ITransferHandler()
#ifdef ABR_DEBUG_BUILD
            : m_transferCompleteCalled(false)
#endif
        {}

        /// Resets TransferComplete check when we start a new request
        void startingNewRequest() {
#ifdef ABR_DEBUG_BUILD
            m_transferCompleteCalled = false;
#endif
        }
    public:
        virtual ~ITransferHandler() {}

        /// In debug Builds, checks for misuse of the TransferComplete callback - such as calling it twice
        void checkTransferComplete() {
#ifdef ABR_DEBUG_BUILD
            LOG_ASSERT(m_transferCompleteCalled == false, "TransferComplete called twice");
            m_transferCompleteCalled = true;
#endif
        }

        /**
         * Called on HTTP thread(s)
         * @brief responseReceived
         * @param statusCode
         * @param headers
         * @param arrivedTime
         * @return
         */
        virtual size_t responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime) = 0;

        /**
         * Called on HTTP thread(s)
         * @brief dataReceived
         * @param handle
         * @param objectData
         * @param status
         * @param arrivedTime
         */
        virtual void dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, 
            ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime) = 0;

        /**
         * Called on Event thread
         * @brief transferComplete
         * @param handle
         * @param reason
         * @param arrivedTime
         */
        virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) = 0;
    };
}

#endif // ITRANSFERHANDLER_H
