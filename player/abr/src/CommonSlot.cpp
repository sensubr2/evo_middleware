/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "CommonSlot.h"
#include "AsyncToSyncChunkAdaptor.h"

namespace abr {

    bool SlotEntry::freeFragment() {
        bool freedData = false;
        // cleanup old fragment
        if(!fragment.empty()) {
            handle->freeFragmentReverse(fragment);
            freedData = true;
        }
        fragment.clear();
        handle.reset();
        downloadableSegment.reset();
        return freedData;
    }

    porting::shared_ptr<Chunk> SlotEntry::getChunk(ABR_STREAM_TYPE streamType, bool isFirst) {
        if(missingSegment) {
            porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, (streamType == ABR_STREAM_VIDEO) ? Chunk::MISSING_VIDEO : Chunk::MISSING_AUDIO, Chunk::NOTIFICATION_ONLY));
            chunk->setFlags(streamInfo);
            downloadableSegment->getSegmentParser()->setManifestStreamType(streamType);
            chunk->split();

            DurationMs segDuration = 0;
            downloadableSegment->getSegmentDurationMs(segDuration);
            downloadableSegment->getSegmentParser()->notifyOfMissingChunk(segDuration);

            return chunk;
        } else {
            if(isFirst) {
                downloadableSegment->setIsFirst();
                downloadableSegment->setFirstSegmentAfterInternalDiscontinuity();
            }
            // takes ownership of the ABR_HTTP_TRANSFER_PIECE, handles freeing memory
            return AsyncToSyncChunkAdaptor::makeChunk(downloadableSegment, streamType, handle, fragment, padding, streamInfo);
        }
    }
} // namespace abr // LCOV_EXCL_LINE
