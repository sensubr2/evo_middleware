/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef DOCUMENT_REQUESTER_H
#define DOCUMENT_REQUESTER_H

#include "PortableObjects.h"
#include "HttpTypesAsync.h"
#include "ByteRangeUri.h"
#include "IDocumentRequesterProgressNotificator.h"
#include "TimedWorkQueue.h"

namespace abr {

    class IDocumentRequester {
    public:
        /**
         * Starts the download of a media playlist
         * @param pool MemoryPool / Downloader to use for request
         * @param source Url to start new tune with
         * @param parent Url of parent playlist
         * @param requesterProgressNotificator the notificator
         */
        virtual void beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                            IDocumentRequesterProgressNotificator* requesterProgressNotificator) = 0;

        /**
         * Reloads a media playlist
         * @param pool MemoryPool / Downloader to use for request
         * @param source Url to start new tune with
         * @param parent Url of parent playlist
         * @param requesterProgressNotificator the notificator
         */
        virtual void reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
                                    IDocumentRequesterProgressNotificator* requesterProgressNotificator) = 0;

        /**
         * Queues a reload that will occur in the future
         * @param pool MemoryPool / Downloader to use for request
         * @param reloadTime is the time to reload
         * @param source Url to start new tune with
         * @param parent Url of parent playlist
         * @param requesterProgressNotificator the notificator
         */
        virtual porting::shared_ptr<CancellableWorkFunctor> delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
            const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator) = 0;
    };
}


#endif // DOCUMENT_REQUESTER_H
