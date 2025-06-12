/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef SEGMETREQUESTER_H
#define SEGMETREQUESTER_H

#include "PortableObjects.h"
#include "HttpTypesAsync.h"
#include "ByteRangeUri.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "PreprocessInfo.h"

#include "TimedWorkQueue.h"

namespace abr {

    class IFragmentRequester {
    public:
        /**
         * Starts the download of a media segment
         * @param pool MemoryPool / Downloader to use for request
         * @param source Url to start transfer with
         * @param parent Url of parent playlist
         * @param requesterProgressNotificator the notificator
         * @param preprocessInfo The decryption metadata
         */
        virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo,
            porting::string referenceId = porting::string("")) = 0;

        /**
         * Queues a future download of a media segment
         * @param pool MemoryPool / Downloader to use for request
         * @param source Url to start transfer with
         * @param parent Url of parent playlist
         * @param requesterProgressNotificator the notificator
         * @param preprocessInfo The decryption metadata
         * @param delayBeforeTransfer Number of milliseconds to wait before starting the transfer
         * @returns a cancellable object to stop the download occurring
         */
        virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
            porting::string referenceId = porting::string("")) = 0;
    };
}

#endif // SEGMETREQUESTER_H
