/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef I_DOCUMENT_REQUESTER_PROGRESS_NOTIFICATOR_H
#define I_DOCUMENT_REQUESTER_PROGRESS_NOTIFICATOR_H

#include "AbrCommon.h"
#include "HttpAsyncContentDownload.h"

namespace abr {
    class CancellableWorkFunctor;

    class IDocumentRequesterProgressNotificator {

    public:
        /**
         * @brief documentTransferStarting
         * @param startTime is the time that the document transfer started
         */
        virtual void documentTransferStarting(const AbsoluteTimeValue startTime) = 0;

        /**
         * @brief documentTransferComplete
         * @param completionTime is the time that the document arrived / transfer finished
         * @param document
         * @parm responseTime The responseTime of the response header from this download
         * @param requestedPrivateHeaders The additional private headers requested from this download
         */
        virtual void documentTransferComplete(const AbsoluteTimeValue completionTime, const porting::vector<char>& document, const porting::string& responseTime, const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > requestedPrivateHeaders) = 0;

        /**
         * @brief documentTransferFailed
         * @param completionTime is the time that the transfer finished
         * @param reason Reason that the transfer failed
         * @param statusCode Http status code for the transfer failure, or 0 if the transfer failed before http headers were provided
         */
        virtual void documentTransferFailed(const AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode) = 0;

        virtual ~IDocumentRequesterProgressNotificator() {};
    };
}

#endif // I_DOCUMENT_REQUESTER_PROGRESS_NOTIFICATOR_H
