/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
 
#include "ChunkPreprocessor.h"

#include "ABRBridgeBase.h"
#include "AbrCommon.h"
#include "Chunk.h"
#include "ChunkFlushTrigger.h"
#include "ChunkSendInfo.h"
#include "AbandonChunk.h"
#include "ChunkTsDemux.h"
#include "DownloadableSegment.h"
#include "TextParser.h"
#include "StringOverlay.h"
#include "SubtitleSegmentParser.h"
#include "ID3TagParser.h"

// amount of time after the first video PTS that we will accept an audio chunk as synced to the video
static const int AUDIO_SLACK = 40;

namespace legacy_abr {

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355)
#endif

ChunkPreprocessor::ChunkPreprocessor(const DEPRECATED_ABR_SESSION_CONFIG &sessionConfig,
                                     BaseDeliveryQueue &deliveryQueue,
                                     StreamReferencePoint &streamReferencePoint,
                                     PreprocessorCallback &preprocessorCallback,
                                     const bool isPlaybackSession) :
    m_sessionConfig(sessionConfig),
    m_deliveryQueue(deliveryQueue),
    m_streamReferencePoint(streamReferencePoint),
    m_callback(preprocessorCallback),
    m_moribund(false),
    m_isPlaybackSession(isPlaybackSession),
    m_lastCipherBlock(m_cipherBlockLength, 0),
    m_lastRaisedDecryptKeyUri(""),
    m_receiverInterface(0),
    m_doRefreshStreams(false) {
    ThreadObject<ChunkPreprocessor>::start(*this);
}

ChunkPreprocessor::~ChunkPreprocessor() {
    shutdown();
}

void ChunkPreprocessor::shutdown() {
    if (!m_moribund) {
        {
            // This is called from the application thread so we need to set the chunk received condition so that
            // the preprocessing thread wakes up - finds that moribund is set and quits
            porting::mutex::scoped_lock lock(m_receivedDataMutex);
            m_moribund = true;
            m_chunkReceivedCondition.notify_one();
        }
        ThreadObject<ChunkPreprocessor>::join();
    }
}

void ChunkPreprocessor::setStreamSyncingRequired() {
    m_streamSyncingRequired = true;
}

void ChunkPreprocessor::acceptChunk(porting::shared_ptr<Chunk> chunk) {
    // This function is called on the receiver thread so we need to lock the received data queue
    porting::mutex::scoped_lock lock(m_receivedDataMutex);
    //All chunks go into the received data queue for processing by the preprocessing thread
    m_receivedData.push_back(chunk);
    // Notify the preprocessing thread that a chunk has arrived
    m_chunkReceivedCondition.notify_one();

    // Increment the number of the incoming audio and subtitles chunks
    if(chunk->getChunkType() == Chunk::SEGMENT_AUDIO || chunk->getChunkType() == Chunk::SEGMENT_SUBTITLE) {
        m_pendingAudioOrSubtitleChunks++;
    }
}

void ChunkPreprocessor::operator()() {

    LOG_LOW("Chunk preprocessing thread started.");

    while (!m_moribund) {
        {
            porting::mutex::scoped_lock lock(m_receivedDataMutex);

            // Wait for a chunk to be received
            if(!m_segmentableDataAwaitingPublication) {
                // Wait for a chunk to be received
                while (!m_moribund && !dataIsPending()) {
                    LOG_LOW("No chunks currently available for pre-processing.  Waiting for chunk to arrive.");
                    m_chunkReceivedCondition.wait(lock);
                }
            } else {
                // already have data pending, but need more before we deliver anything
                if (!m_moribund && m_receivedData.empty()) {
                    LOG_LOW("Pre-processing chunks need more data for sync.  Waiting for chunk to arrive.");
                    m_chunkReceivedCondition.wait(lock);
                }
            }

            // Process any received data (adds chunks to the relevent preprocessing queue)
            if (!m_moribund) {
                processReceivedData();
            }
        }

        // Check that the moribund flag was not the cause of us waking up
        if (!m_moribund) {
            // And process all pending data
            processPendingData();
        }
    }

    LOG_MILESTONE("Chunk preprocessing thread exiting.");
}

void ChunkPreprocessor::raiseDecryptUrlChangeIfRequired(const porting::shared_ptr<DownloadableSegment> &downloadableSegment) {
    // If the segment contains valid content...
    if (downloadableSegment.get() && downloadableSegment->isValid()) {
       const Uri &latestKeyUri = downloadableSegment->getDecryptionKey().m_keyUri;
       // ... and the key URI has changed ...
       if (static_cast<const porting::string &>(latestKeyUri) != static_cast<const porting::string &>(m_lastRaisedDecryptKeyUri)) {
           // ... then raise the new key to the application.
           m_callback.handleKeyUriChange(static_cast<const porting::string &>(latestKeyUri).c_str());
           m_lastRaisedDecryptKeyUri = latestKeyUri;
       }
    }
}

void ChunkPreprocessor::processReceivedData() {

    // This function is called on the preprocessor thread once it has ownership of m_receivedDataMutex
    // so we don't need to worry about locking the received data queue

    porting::list<SyncContext> syncContexts;
    // Walk through all chunks in the received-data queue
    for (QueuedDataType::iterator iter = m_receivedData.begin(); iter != m_receivedData.end(); ++iter) {

        // Process according to chunk type
        porting::shared_ptr<Chunk> receivedChunk = *iter;
        Chunk::ChunkType chunkType = receivedChunk->getChunkType();
        switch (chunkType) {

            // Deal with an Abandon current segment chunk...
            case Chunk::ABANDON_CURRENT_SEGMENT:
                // Clear the raw and decrypted data queues
                m_rawData.clear();
                m_decryptedData.clear();
                syncContexts.push_back(static_cast<AbandonChunk*>(receivedChunk.get())->getFlushContext());
                break;

            case Chunk::BUFFER_RECEIVER_IS_STUCK:
                if(m_streamSyncingRequired && m_segmentableDataAwaitingPublication) {
                    LOG_LOW("Attempting to sync but got BufferReceiver is Stuck notification, flushing");
                    // Clear the raw and decrypted data queues
                    m_rawData.clear();
                    m_decryptedData.clear();
                    for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
                        streamIter->streamData.clear();
                    }
                    {
                        porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
                        for(unsigned int counter = 0; counter < m_notDownloadedChunks.size(); ++counter) {
                            m_notDownloadedChunks[counter].second.clear();
                        }
                    }
                    m_streamSyncingRequired = false;
                    // Add to the segmentable data queue
                    m_segmentableData.push_back(receivedChunk);
                } else {
                    LOG_LOW("Not attempting to sync, so ignoring BufferReceiver is Stuck notification");
                    static_cast<ChunkFlushTrigger*>(receivedChunk.get())->getFlushContext().notifyComplete();
                }
                break;

            // Deal with flushing chunks and missing chunks
            case Chunk::FLUSH:
            case Chunk::ASSET_CHANGE:
            case Chunk::SEND_INFO:

                // Clear the raw and decrypted data queues
                m_rawData.clear();
                m_decryptedData.clear();
                if(chunkType == Chunk::ASSET_CHANGE) {
                    m_externalStreams.clear();
                    {
                        porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
                        m_notDownloadedChunks.clear();
                    }
                } else {
                    for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
                        streamIter->streamData.clear();
                    }
                    {
                        porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
                        for(unsigned int counter = 0; counter < m_notDownloadedChunks.size(); ++counter) {
                            m_notDownloadedChunks[counter].second.clear();
                        }
                    }
                }
                m_streamSyncingRequired = false;

                // Add to the segmentable data queue
                m_segmentableData.push_back(receivedChunk);
                break;

            // Deal with content chunks and missing chunks in the same way, to ensure that they are never processed out of order
            case Chunk::SEGMENT_VIDEO_START:
            case Chunk::SEGMENT_VIDEO_END:
                processPendingData();
                // Raise the decryption URL if required.
                raiseDecryptUrlChangeIfRequired(receivedChunk->getDownloadableSegment());
                // Intentionally fall through.
            case Chunk::SEGMENT_VIDEO_MIDDLE:
            case Chunk::MISSING_VIDEO:
            
                // Add the chunk to the raw-data queue
                m_rawData.push_back(receivedChunk);
                m_processRawData = true;
                break;

            // Download initialiser chunk is published at the beginning of a download session
            // so it can be pushed straight on to the m_segmentableData queue
            case Chunk::DOWNLOAD_INITIALISER:
                m_segmentableData.push_back(receivedChunk);
                break;
                
            case Chunk::SEGMENT_AUDIO:
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                // needs more work to interleave video and audio chunks?
                // Raise the decryption URL if required.
                raiseDecryptUrlChangeIfRequired(receivedChunk->getDownloadableSegment());
                LOG_MESSAGE("Preprocessing: " + receivedChunk->getIdentifyingString());
                        
                if(preprocessAudio(*(receivedChunk.get()), true)) {
                    receivedChunk->parseSegment();
                    legacy_iso13818_1::PCR firstPTS = receivedChunk->getDownloadableSegment()->getSegmentParser()->getFirstPtsFromParsing();
                    LOG_LOW("Calculated first PTS: " + porting::lexical_cast<porting::string>(firstPTS.toMilliseconds()) + " for : " + receivedChunk->getIdentifyingString());
                    if(firstPTS.isValid()) {
                        receivedChunk->split();
                        bool found = false;
                        for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end() && !found; ++streamIter) {
                            if(streamIter->streamId == receivedChunk->getPesID()) {
                                streamIter->streamData.push_back(receivedChunk);
                                found = true;
                            }
                        }
                        if(!found) {
                            LOG_ERROR("No external stream found for: " + receivedChunk->getIdentifyingString());
                        }
                    } else {
                        LOG_LOW("PTS is invalid.")
                    }
                } else {
                    LOG_ERROR("Preprocessing failed for: " + receivedChunk->getIdentifyingString());
                }
#endif
                break;
            case Chunk::MISSING_AUDIO:
                {
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                LOG_MESSAGE("Got missing chunk : " + receivedChunk->getIdentifyingString());
                    m_streamSyncingRequired = true;
#endif
                }
                break;
            case Chunk::SEGMENT_SUBTITLE:
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                receivedChunk->parseSegment();

                {
                    porting::shared_ptr<DownloadableSegment> downloadableSegment = receivedChunk->getDownloadableSegment();

                    if (downloadableSegment->isValid()) {
                        receivedChunk->split();
                        bool found = false;
                        for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end() && !found; ++streamIter) {
                            if(streamIter->streamId == receivedChunk->getPesID()) {
                                streamIter->streamData.push_back(receivedChunk);
                                found = true;
                            }
                        }
                        if(!found) {
                            LOG_ERROR("No external stream found for: " + receivedChunk->getIdentifyingString());
                        }
                    } else {
                        // parsing failed on this chunk, stop waiting for sync
                        // Most likely cause is a period with no subtitles to display
                        LOG_MESSAGE("Something went wrong parsing subtitle segment: " +
                                    downloadableSegment->getAbsolutePath() + " so I'm dropping it down the memory hole.");
                        m_streamSyncingRequired = false;
                    }
                }
#endif
                break;

            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }
        if(receivedChunk->getChunkType() == Chunk::SEGMENT_AUDIO || receivedChunk->getChunkType() == Chunk::SEGMENT_SUBTITLE) {    
            m_pendingAudioOrSubtitleChunks--;
        }
    }

    // All received data now dealt with so clear the queue
    m_receivedData.clear();

    // deal with syncContexts.
    for (porting::list<SyncContext>::iterator it = syncContexts.begin(); it != syncContexts.end(); ++it) {
        it->notifyComplete();
    }

}

void ChunkPreprocessor::processPendingData() {

    // Decrypt any pending raw chunks
    if (!m_rawData.empty()) {

        // Decrypt what we can of the raw segment data (Adds decrypted chunks to m_decryptedData)
        processRawData();

        // At the moment we just test the last chunk in the decrypted list and if it is a SEGMENT_VIDEO_END or MISSING
        // then we can move it to the segmentable-data queue. Once segmented delivery is implemented we should
        // be able to get rid of this queue entirely...
        if (!m_decryptedData.empty()) {
            porting::shared_ptr<Chunk> lastDecryptedChunk = m_decryptedData.back();
            Chunk::ChunkType lastChunkType = lastDecryptedChunk->getChunkType();

            if ((lastChunkType == Chunk::SEGMENT_VIDEO_END) || (lastChunkType == Chunk::MISSING_VIDEO)) {
#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT

                for (porting::vector<trick_mode::TrickModeFilter*>::const_iterator i = m_enabledTrickModeFilters.begin(); i != m_enabledTrickModeFilters.end(); ++i) {
                    porting::vector<IndexData::Index> indexes;
                    lastDecryptedChunk->getIndexData(indexes);
                    (*i)->processStream(*lastDecryptedChunk->getSegmentBuffer(), indexes);
                }
#endif
                //Add the chunk to the queue
                m_segmentableData.push_back(lastDecryptedChunk);

                // And clear down the decrypted data chunk list
                m_decryptedData.clear();
            }
        }
    }

    // Test to see if there is any segmentable data for us to deliver
    if (!m_segmentableData.empty()) {
        porting::shared_ptr<Chunk> chunk;
        bool queueContainsFlush = false;
        bool queueContainsSendInfo = false;

        chunk = m_segmentableData.front();

        // Look for a flush chunk and a sendInfo chunk.
        for (QueuedDataType::const_iterator iter = m_segmentableData.begin(); 
             iter != m_segmentableData.end() && !queueContainsFlush && !queueContainsSendInfo; 
             ++iter) {
            queueContainsFlush = (*iter)->isFlushTrigger();
            queueContainsSendInfo = (*iter)->isSendInfoType();
        }

        if(m_segmentableDataAwaitingPublication) {
            // we tried to publish this before but are waiting for sync
            if(queueContainsFlush || queueContainsSendInfo) {
                // don't wait and sync if there is a flush or a sendInfo
                m_streamSyncingRequired = false;
            }
            if(attemptChunkPublication(chunk)) {
                // move on to the next chunk
                m_segmentableDataAwaitingPublication = false;
                m_segmentableData.pop_front();
            }
        } else {
            LOG_MESSAGE("Segmentable chunk " + formatSegmentNumber<legacy_abr::porting::string>(chunk->getSegmentId()) + ", type " + porting::lexical_cast<porting::string>(chunk->getChunkType()));

            // If the queue contains a flush or a sendInfo after this chunk, then don't preprocess this chunk at all.
            // We'll publish it unprocessed and the deliverer can free the chunks in order of creation.
            if (chunk->isFlushTrigger()) {
                LOG_LOW("Not delivering this chunk because it is a flush trigger.");
                m_streamReferencePoint.reset();
                m_lastChunkWasMissing = false;
                ChunkFlushTrigger &flushChunk = static_cast<ChunkFlushTrigger&>(*chunk);
                if (!setTrickModeFilters(flushChunk.getTrickModeConfiguration())) {
                    flushChunk.clearTrickModeData();
                }
            } else if (chunk->isSendInfoType()) {
                LOG_LOW("Not delivering this chunk because it is a sendInfo.");
                m_streamReferencePoint.reset();
                m_lastChunkWasMissing = false;

                if(static_cast<ChunkSendInfo*>(chunk.get())->isRefreshStreamsTrigger())
                {
                    porting::mutex::scoped_lock lock(m_streamContainerMutex);
                    // The mutex is being taken here to maintain the integrity of the pointers to strings during the callback and subsequent actions.

                    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> allStreams;
                    addMasterStreams(allStreams);

                    // PMT Update - refresh streams
                    if(!allStreams.empty()) {
                        m_doRefreshStreams = false; // do this before a call to refreshStreams in case the host wants to trigger another call as soon as the first callback is complete
                        m_callback.refreshStreamsCallback(&allStreams[0], allStreams.size());

                        // Update the selections in our internal structures
                        updateStreamSelection(allStreams);
                        
                        // Pass that information back to the receiver
                        if(m_receiverInterface != 0) {
                            m_receiverInterface->passSelectedStreams(m_extMediaData);
                        } else {
                            LOG_ERROR("Chunk preprocessor's Rx interface hasn't been set, and we are trying to pass back stream selections!");
                        }
                    } else {
                        m_doRefreshStreams = false; // do this before a call to refreshStreams in case the host wants to trigger another call as soon as the first callback is complete
                        m_callback.refreshStreamsCallback(NULL, 0);
                    }
                }


            } else if (!queueContainsFlush && !queueContainsSendInfo) {
                if (chunk->isSegmentDownloaded()) {
                    parseFullSegment(*chunk);

                    m_lastChunkWasMissing = false;

                } else {
                    // Segment chunks even if they're unavailable.
                    m_lastChunkWasMissing = true;
                    chunk->split();
                }

                if (!m_streamReferencePoint.isReferencePointSet()) {
                    m_streamReferencePoint.setReferenceSegmentAndStartPcr(chunk->getSegmentId(), chunk->getReferencePcr());
                }
            } else {
                LOG_LOW("Marking chunk as invalid before delivering this chunk because it is followed by a flush or a sendInfo.");
                chunk->invalidateSegment();
                chunk->split();
            }

            if(attemptChunkPublication(chunk)) {
                m_segmentableData.pop_front();
            } else {
                m_segmentableDataAwaitingPublication = true;
            }
        }
    }
   
    if(!m_streamSyncingRequired) {
        {
            porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
            m_notDownloadedChunks.clear();
        }
        bool delivered = false;
        for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
            while(!streamIter->streamData.empty()) {
#ifdef ABR_ENABLE_LOGGING
                {
                    const bool isAudio = streamIter->streamType == DEPRECATED_ABR_STREAM_AUDIO;
                    porting::shared_ptr<DownloadableSegment> segment(streamIter->streamData.front()->getDownloadableSegment());
                    const porting::string label(segment->getLabelledBitrate());
                    unsigned long segmentId = streamIter->streamData.front()->getSegmentId();
                    LOG_LOW((isAudio ? "Audio" : "Subtitle") + " stream " + label + " segment " + porting::lexical_cast<porting::string>(segmentId) + "  added to the deliverer");
                }
#endif
                streamIter->streamData.front()->setReferencePcr(streamIter->streamVideoPcr);
              m_receiverInterface->deliveredPTS(streamIter->streamData.front()->getDownloadableSegment()->getLabelledBitrate(), streamIter->streamData.front()->getFirstPts());
              m_deliveryQueue.publish(streamIter->streamData.front());
                streamIter->streamData.pop_front();
                delivered = true;
            }
        }
        if(delivered) {
            LOG_LOW("Delivered queued extra stream data while waiting for video data");
        }
    }
}

bool ChunkPreprocessor::attemptChunkPublication(porting::shared_ptr<Chunk> chunk) {

    bool wasDelivered = false;
    // If we require syncing
    if(chunk->isFlushTrigger() || chunk->isSendInfoType()) {
        for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
            while (!streamIter->streamData.empty()) {
                streamIter->streamData.front()->setReferencePcr(streamIter->streamVideoPcr);
               m_receiverInterface->deliveredPTS(streamIter->streamData.front()->getDownloadableSegment()->getLabelledBitrate(), streamIter->streamData.front()->getFirstPts());
             m_deliveryQueue.publish(streamIter->streamData.front());
                streamIter->streamData.pop_front();
            }
        }
        
        LOG_LOW("Enabling stream syncing on flush chunk");
        m_streamSyncingRequired =true;
            m_receiverInterface->deliveredPTS(chunk->getDownloadableSegment()->getLabelledBitrate(), chunk->getFirstPts());
        m_deliveryQueue.publish(chunk);
        wasDelivered = true;
    } else {
        // Sync all streams if possible
        bool doDelivery = true;
        if (m_streamSyncingRequired) {
            if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
                LOG_WARNING("Can't sync against missing video, try again later");
                m_deliveryQueue.publish(chunk);
                doDelivery = false;
                wasDelivered = true;
            } else {
            // There will be an entry in the externalStreams container for EVERY stream that requires syncing.
            // Delivery must not start until each container is populated with the correct data.
            for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
                const bool isAudio = streamIter->streamType == DEPRECATED_ABR_STREAM_AUDIO;
                if(!streamIter->streamData.empty()) {
                    porting::shared_ptr<DownloadableSegment> segment(streamIter->streamData.front()->getDownloadableSegment());
                    const porting::string label(segment->getLabelledBitrate());
                    unsigned long segmentId = streamIter->streamData.front()->getSegmentId();
                    // difference between video chunk and audio chunk firstPts for logging
                    const DurationMs offset = (chunk->getFirstPts() - streamIter->streamData.front()->getFirstPts()).toMilliseconds();
                    DurationMs durationMs = 0;
                    DownloadableSegment::DurationAccuracy durationAccuracy = segment->getSegmentDurationMs(durationMs);
                    if(durationAccuracy <= DownloadableSegment::GuesstimatedDuration) {
                        LOG_WARNING("Attempting synchronisation using inaccurate duration information");
                    }

                    const legacy_iso13818_1::PCR chunkFirstPtsPlusSlack = chunk->getFirstPts() + legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_SLACK);
                    legacy_iso13818_1::PCR segmentLastPtsEstimate = streamIter->streamData.front()->getFirstPts() + legacy_iso13818_1::PCR().fromMilliseconds(durationMs);
#ifdef ABR_ENABLE_LOGGING
                    DurationMs overlap = ((segmentLastPtsEstimate > chunk->getFirstPts()) ? (segmentLastPtsEstimate - chunk->getFirstPts()).toMilliseconds() : 0);
#endif
                    bool audioStartBeforeVideoStart = streamIter->streamData.front()->getFirstPts() < chunkFirstPtsPlusSlack;
                    bool audioEndAfterVideoStart = segmentLastPtsEstimate > chunkFirstPtsPlusSlack;
                    LOG_MESSAGE((isAudio ? "Audio" : "Subtitle") + " stream " + label + " segment " + porting::lexical_cast<porting::string>(segmentId) + " offset " + porting::lexical_cast<porting::string>(offset) + " ms"
                        + (offset > 0 ? " (before video)": " (after video)") 
                        + " overlap: " + porting::lexical_cast<porting::string>(overlap) + " ms"
                        + " video segment " + chunk->getIdentifyingString());

                    if(audioStartBeforeVideoStart && audioEndAfterVideoStart) {
                        bool foundLaterChunk = false;
                        DurationMs newOffset = 0;
                        DurationMs durationOfDroppedChunks = 0;
                        unsigned long newSegmentId = 0;
                        // see if we have any other chunks waiting that might be a better match than this one
                        // must not delete last chunk because we are going to use it for syncing
                        while(streamIter->streamData.size() > 1) {
                            QueuedDataType::const_iterator nextChunkIter = streamIter->streamData.begin();
                            ++nextChunkIter;
                            const porting::shared_ptr<Chunk>& nextChunk = *nextChunkIter;
                            unsigned long nextSegmentId = nextChunk->getSegmentId();
                            porting::shared_ptr<DownloadableSegment> nextSegment = nextChunk->getDownloadableSegment();
                            DurationMs nextDurationMs = 0;
                            durationAccuracy = nextSegment->getSegmentDurationMs(nextDurationMs);
                            legacy_iso13818_1::PCR firstPTS = nextChunk->getFirstPts();
                            DurationMs nextOffset = (chunk->getFirstPts() - firstPTS).toMilliseconds();
                            segmentLastPtsEstimate = firstPTS + legacy_iso13818_1::PCR().fromMilliseconds(nextDurationMs);
#ifdef ABR_ENABLE_LOGGING
                            DurationMs newOverlap = ((segmentLastPtsEstimate > chunk->getFirstPts()) ? (segmentLastPtsEstimate - chunk->getFirstPts()).toMilliseconds() : 0);
#endif
                            audioStartBeforeVideoStart = firstPTS <= chunkFirstPtsPlusSlack;
                            audioEndAfterVideoStart = segmentLastPtsEstimate > chunkFirstPtsPlusSlack;

                            if(audioStartBeforeVideoStart && audioEndAfterVideoStart) {
                                LOG_MESSAGE((isAudio ? "Audio" : "Subtitle") + " stream " + label + " segment " + porting::lexical_cast<porting::string>(nextSegmentId) + " offset " + porting::lexical_cast<porting::string>(nextOffset) + " ms"
                                + (nextOffset > 0 ? " (before video)": " (after video)") 
                                + (audioStartBeforeVideoStart ? " (start before video start)" : " (start after video start)")
                                + (audioEndAfterVideoStart ? " (end after video start)" : " (end before video start)")
                                + " overlap: " + porting::lexical_cast<porting::string>(newOverlap) + " ms");

                                foundLaterChunk = true;
                                newOffset = nextOffset;
                                newSegmentId = nextSegmentId;

                                DurationMs segDuration = 0;
                                streamIter->streamData.front()->getDownloadableSegment()->getSegmentDurationMs(segDuration);
                                durationOfDroppedChunks += segDuration;

                                streamIter->streamData.pop_front();
                            } else {
                                break;
                            }
                        }

                        if(foundLaterChunk) {
                            LOG_MESSAGE("Found Synchronised stream (offset " + porting::lexical_cast<porting::string>(newOffset) + " ms) using segment " + porting::lexical_cast<porting::string>(newSegmentId) + " for " + label);
                            m_receiverInterface->syncedStreamPts(label, newOffset, durationOfDroppedChunks);
                        } else {
                            LOG_MESSAGE("Found Synchronised stream (offset " + porting::lexical_cast<porting::string>(offset) + " ms) using segment " + porting::lexical_cast<porting::string>(segmentId) + " for " + label);
                            m_receiverInterface->syncedStreamPts(label, offset, 0);
                        }
                        doDelivery &= true;
                        streamIter->streamVideoPcr = chunk->getFirstPts() - chunk->getReferencePcr();

                    } else {
                        // If no synchronized, only continue if there are no pendingAudioOrSubtitleChunks.
                        if (m_pendingAudioOrSubtitleChunks != 0) {
                            LOG_LOW("Not synced but more data pending, waiting until it is available before continuing with sync.");
                            return false;
                        } 
                        if((streamIter->streamData.front()->getFirstPts() + legacy_iso13818_1::PCR().fromMilliseconds(durationMs)) <= (chunk->getFirstPts()+ legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_SLACK))) {
                            //audio end before video start, get later
                            legacy_iso13818_1::PCR firstPTS = streamIter->streamData.front()->getFirstPts();
                            DurationMs durationOfDroppedChunks = durationMs;
                            DurationMs newOffset = (chunk->getFirstPts() - firstPTS).toMilliseconds();
                            streamIter->streamData.pop_front();

                            bool foundLaterChunk = false;
                            // see if we have any other chunks waiting
                            // ok to discard every chunk, if we don't find a match we will discard anyway
                            while(!streamIter->streamData.empty()) {
                                segmentId = streamIter->streamData.front()->getSegmentId();
                                segment = streamIter->streamData.front()->getDownloadableSegment();
                                durationAccuracy = segment->getSegmentDurationMs(durationMs);
                                firstPTS = streamIter->streamData.front()->getFirstPts();
                                newOffset = (chunk->getFirstPts() - firstPTS).toMilliseconds();
                                segmentLastPtsEstimate = firstPTS + legacy_iso13818_1::PCR().fromMilliseconds(durationMs);
#ifdef ABR_ENABLE_LOGGING
                                DurationMs newOverlap = ((segmentLastPtsEstimate > chunk->getFirstPts()) ? (segmentLastPtsEstimate - chunk->getFirstPts()).toMilliseconds() : 0);
#endif
                                audioStartBeforeVideoStart = firstPTS < chunkFirstPtsPlusSlack;
                                audioEndAfterVideoStart = segmentLastPtsEstimate > chunkFirstPtsPlusSlack;

                                LOG_MESSAGE((isAudio ? "Audio" : "Subtitle") + " stream " + label + " segment " + porting::lexical_cast<porting::string>(segmentId) + " offset " + porting::lexical_cast<porting::string>(newOffset) + " ms"
                                    + (newOffset > 0 ? " (before video)": " (after video)") 
                                    + (audioStartBeforeVideoStart ? " (start before video start)" : " (start after video start)")
                                    + (audioEndAfterVideoStart ? " (end after video start)" : " (end before video start)")
                                    + " overlap: " + porting::lexical_cast<porting::string>(newOverlap) + " ms");

                                if(audioStartBeforeVideoStart && audioEndAfterVideoStart) {
                                    foundLaterChunk = true;
                                    break;
                                }
                                durationOfDroppedChunks += durationMs;
                                streamIter->streamData.pop_front();
                            }

                            if(!foundLaterChunk) {
                                // still want something later than the last available chunk
                                LOG_MESSAGE("Asking for later segment in stream than " + porting::lexical_cast<porting::string>(segmentId) + " for " + label);
                                m_streamSyncingRequired = m_receiverInterface->ptsOutOfSync(label, segmentId, (chunkFirstPtsPlusSlack - firstPTS).toMilliseconds());
                                if (!m_streamSyncingRequired) {
                                    doDelivery &= true;
                                    streamIter->streamVideoPcr = chunk->getFirstPts() - chunk->getReferencePcr();
                                } else {
                                    doDelivery = false;
                                }
                                // this stream data is from too early in the stream, throw them away.
                                streamIter->streamData.clear();
                            } else {
                                // found a good match
                                LOG_MESSAGE("Found Synchronised stream (offset " + porting::lexical_cast<porting::string>(newOffset) + " ms)using segment " + porting::lexical_cast<porting::string>(segmentId) + " for " + label);
                                doDelivery &= true;
                                m_receiverInterface->syncedStreamPts(label, newOffset, durationOfDroppedChunks);
                                streamIter->streamVideoPcr = chunk->getFirstPts() - chunk->getReferencePcr();
                            }
                        } else {
                            // If neither of these conditions are met, then the Pts of the subtitles is too far ahead. Let the receiver know that we want an earlier one.
                            LOG_MESSAGE("Asking for earlier segment in stream than " + porting::lexical_cast<porting::string>(segmentId) + " for " + label);
                            m_streamSyncingRequired = m_receiverInterface->ptsOutOfSync(label, segmentId, (chunk->getFirstPts() - streamIter->streamData.front()->getFirstPts()).toMilliseconds());
                            if (!m_streamSyncingRequired) {
                                // we cant get earlier as desired... deliver this if it is relevant to some part of the chunk, if not keep it for later.
                                doDelivery &= true;
                                streamIter->streamVideoPcr = chunk->getFirstPts() - chunk->getReferencePcr();
                            } else {
                                // this stream data is from too late in the stream, throw them away.
                                streamIter->streamData.clear();
                                doDelivery = false;
                            }
                        }
                    }
                    if(!m_streamSyncingRequired && doDelivery) {
                        if(isAudio) {
                            LOG_WARNING("can't sync!!");
                            m_streamSyncingRequired = true;
                            doDelivery = false;
                            // throw away unsynced data
                            streamIter->streamData.clear();
                            m_receiverInterface->triggerStuckNotification();
                        } else {
                            LOG_WARNING("ignoring subtitle sync failure");
                        }
                    }
                } else {
                    LOG_LOW("Found an empty external segments streams iterator. Not sending data to deliverer.");
                    // One of our streams does not contain the data required.
                    doDelivery = false;
                }
            }
            }
        }
        // doDelivery should now only equal true if all streams are synced, or the ones that arent 
        // synced cannot be corrected by a call to PtsOutOfSync
        if(doDelivery) {
            m_streamSyncingRequired = false;
            {
                porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
                m_notDownloadedChunks.clear();
            }
            for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
                while(!streamIter->streamData.empty()) {
#ifdef ABR_ENABLE_LOGGING
                    {
                        porting::shared_ptr<DownloadableSegment> segment(streamIter->streamData.front()->getDownloadableSegment());
                        const porting::string label(segment->getLabelledBitrate());
                        unsigned long segmentId = streamIter->streamData.front()->getSegmentId();
                        const bool isAudio = streamIter->streamType == DEPRECATED_ABR_STREAM_AUDIO;
                        LOG_LOW((isAudio ? "Audio" : "Subtitle") + " stream " + label + " segment " + porting::lexical_cast<porting::string>(segmentId) + "  added to the deliverer");
                    }
#endif
                    streamIter->streamData.front()->setReferencePcr(streamIter->streamVideoPcr);
                    m_receiverInterface->deliveredPTS(streamIter->streamData.front()->getDownloadableSegment()->getLabelledBitrate(), 
                                                      streamIter->streamData.front()->getFirstPts());
                    m_deliveryQueue.publish(streamIter->streamData.front());
                    streamIter->streamData.pop_front();
                }
            }
            if(!m_externalStreams.empty()) {
                if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
                    LOG_LOW("Enabling stream syncing on missing video chunk");
                    m_streamSyncingRequired = true;
                } else {
                    legacy_iso13818_1::PCR delta = chunk->getFirstPts() - chunk->getReferencePcr();
                    LOG_LOW("Video clock / PTS delta: " + porting::lexical_cast<porting::string>(delta.getBase()) + " for chunk " + chunk->getIdentifyingString());
                    for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end(); ++streamIter) {
                        streamIter->streamVideoPcr = delta;
                    }
                }
            }
            m_receiverInterface->deliveredPTS(chunk->getDownloadableSegment()->getLabelledBitrate(), chunk->getFirstPts());
            m_deliveryQueue.publish(chunk);
            wasDelivered = true;
        }
    }
    return wasDelivered;
}

void ChunkPreprocessor::processRawData() {
    
    // Sanity check
    if (!m_rawData.empty()) {

        // Find the start chunk
        const porting::shared_ptr<Chunk> startChunk = *(m_rawData.begin());
        // Declare the stop-chunk stuff
        porting::shared_ptr<Chunk> stopChunk;
        Chunk::ChunkType stopChunkType = Chunk::MISSING_VIDEO;

        // Walk through the raw data queue to get a pointer to the chunk where we have to stop decryption
        bool stop = false;
        unsigned int countDecryptableChunks = 0;
        for (QueuedDataType::iterator stopIter = m_rawData.begin(); stopIter != m_rawData.end() && !stop; ++stopIter) {

            // Keep track of where we are
            countDecryptableChunks++;
            stopChunk = *stopIter;
            stopChunkType = stopChunk->getChunkType();

            // We can only decrypt up to a SEGMENT_VIDEO_END and if we hit a missing chunk we should stop
            if ((stopChunkType == Chunk::SEGMENT_VIDEO_END) || (stopChunkType == Chunk::MISSING_VIDEO)) {
                stop = true;
            } else {                        
                // If the data wraps the circular buffer then we have to stop at the wrap point
                if (stopChunk->getCircularBufferWrapBytes() > 0) {
                    stop = true;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }
            }
        }

        // If we encountered a MISSING chunk here, then a segment was partially downloaded but we will not be able to deliver it
        // (until the delivery of sub-segments is implemented)
        if (stopChunkType == Chunk::MISSING_VIDEO) {

            // So...  ditch whatever data we were hoping to decrypt
            for (unsigned int i = 0; i < countDecryptableChunks; i++) {
                m_rawData.pop_front();
            }

            // Also have to clear the decrypted-data queue because it may contain a partial segment
            m_decryptedData.clear();

            //  And add the missing chunk to the decrypted queue
            m_decryptedData.push_back(stopChunk);
        } else {

            // Otherwise we may have enough data to decrypt so have a go!
            if (!decryptRawSegmentData(startChunk, stopChunk, countDecryptableChunks) && stopChunkType == Chunk::SEGMENT_VIDEO_END) {

                // Publish a missing chunk in place of the downloadable segment.
                m_segmentableData.push_back(
                    porting::shared_ptr<Chunk>(
                        new Chunk(
                            stopChunk->getDownloadableSegment(),
                            Chunk::MISSING_VIDEO,
                            stopChunk->getDeliveryStatus())
                    )
                );

                // Clear the raw and decrypted data queues
                m_rawData.clear();
                m_decryptedData.clear();

            }
        }

    } else {
        LOG_ERROR("ChunkPreprocessor::processRawData Raw data queue is empty!");
    }
}

bool ChunkPreprocessor::decryptRawSegmentData(porting::shared_ptr<Chunk> startChunk,
                                              porting::shared_ptr<Chunk> stopChunk,
                                              unsigned int countDecryptableChunks) {

    bool didDecryption = false;

    // Get the start and stop chunk types
    Chunk::ChunkType startChunkType = startChunk->getChunkType();
    Chunk::ChunkType stopChunkType = stopChunk->getChunkType();

    // Catch a segment that was downloaded in one chunk
    // in which case start chunk == stop chunk
    if (stopChunk->getBufferOffset() == 0 && stopChunkType == Chunk::SEGMENT_VIDEO_END) {
        startChunkType = Chunk::SEGMENT_VIDEO_START;
    }
    
    // If the stop chunk wraps the circular buffer then we need to know by how much
    const unsigned int stopChunkAuxBufLen = stopChunk->getCircularBufferWrapBytes();
    
    // If the start chunk is a SEGMENT_VIDEO_START we need to re-initialise m_lastPreProcessInfo;
    if (startChunkType == Chunk::SEGMENT_VIDEO_START) {
        m_lastPreProcessInfo = PreprocessInfo();
    }
    
    // Get the offset of the first chunk within the buffer
    const unsigned int bufferOffsetFirstChunk = startChunk->getBufferOffset();

    //Get the total size of the raw data buffer
    const unsigned int rawBufferSize = stopChunk->getSegmentBufferUsage() - bufferOffsetFirstChunk;

    // Check that we have enough data to decrypt
    const unsigned int minDecryptSize = static_cast<unsigned int>(m_sessionConfig._decrypt._blockSizeMin);
    if (startChunk->canPreprocess() && 
            (
                rawBufferSize >= minDecryptSize || 
                stopChunkType == Chunk::SEGMENT_VIDEO_END ||
                stopChunkAuxBufLen > 0
            )
        ) {

        // Log if we are not sending the decryptor as much data as it would like
        if (rawBufferSize < minDecryptSize) {
            LOG_MESSAGE("Preprocessing will send less data than min-decryption size. Data Length = " +
                        porting::lexical_cast<porting::string>(rawBufferSize) + " stopChunkType = " +
                        porting::lexical_cast<porting::string>(stopChunkType) + " stopChunkAuxBufLen = " +
                        porting::lexical_cast<porting::string>(stopChunkAuxBufLen));
                        
        }
        
        // Work out how much data is left over.
        unsigned int remainingData;
        if (stopChunkAuxBufLen > 0) {
            // We can only decrypt up to the circular buffer wrap point
            remainingData = stopChunkAuxBufLen;
        } else if (stopChunkType == Chunk::SEGMENT_VIDEO_END) {
            // If we haven't wrapped the buffer and the stop chunk is a SEGMENT_VIDEO_END then we must decrypt all the data
            remainingData = 0;
        } else {
            // Otherwise we should ensure the data sits on a decryptMultiple boundary
            const unsigned int decryptMultiple = static_cast<unsigned int>(m_sessionConfig._decrypt._blockSizeStep);
            remainingData = rawBufferSize % decryptMultiple;
        }

        // We have to make a chunk out of any left over data in the stop chunk
        porting::shared_ptr<Chunk> remainingChunk;
        if (remainingData) {

            // Work out the type of the remaining chunk
            Chunk::ChunkType remainingChunkType;
            if (stopChunkType == Chunk::SEGMENT_VIDEO_END) {
                remainingChunkType = Chunk::SEGMENT_VIDEO_END;
                
                // Catch a segment that was downloaded in one chunk
                if (stopChunk->getBufferOffset() == 0) {
                    stopChunk->setChunkType(Chunk::SEGMENT_VIDEO_START);
                } else {
                    stopChunk->setChunkType(Chunk::SEGMENT_VIDEO_MIDDLE);
                }
            } else {
                remainingChunkType = Chunk::SEGMENT_VIDEO_MIDDLE;
            }

            const unsigned int bufferOffsetRemainingChunk = bufferOffsetFirstChunk + rawBufferSize - remainingData;
            remainingChunk = porting::shared_ptr<Chunk>(new Chunk(stopChunk, bufferOffsetRemainingChunk, 0, remainingChunkType));
        }

        // And loop to create decryptable chunks that do not exceed the max decryption block size
        const unsigned int decryptableBufferSize = rawBufferSize - remainingData;
        const unsigned int maxDecryptSize = static_cast<unsigned int>(m_sessionConfig._decrypt._blockSizeMax);
        for (unsigned int offset = 0; offset < decryptableBufferSize; offset += maxDecryptSize) {

            // Work out the size of this decryptable chunk
            unsigned int remainingDecryptableBuffer = decryptableBufferSize - offset;
            Primitive<unsigned int> decryptableChunkSize = remainingDecryptableBuffer > maxDecryptSize ?
                                                           maxDecryptSize :
                                                           remainingDecryptableBuffer;

            // Default the chunk type of the next chunk
            Chunk::ChunkType nextChunkType = Chunk::SEGMENT_VIDEO_MIDDLE;

            // If the maximum decrypt block size is smaller than the downloaded chunk then we will end up splitting
            // a raw SEGMENT_VIDEO_START chunk into 2 or more decryptable chunks. In this case we only want the first of
            // those decryptable chunks (the one at offset zero) to be labelled SEGMENT_VIDEO_START
            bool isStartOfSegment = false;
            if (startChunkType == Chunk::SEGMENT_VIDEO_START && offset == 0) {
                nextChunkType = Chunk::SEGMENT_VIDEO_START;
                isStartOfSegment = true;
            }

            // The same is true for the SEGMENT_VIDEO_END chunk. We only want to label the last decrypted SEGMENT_VIDEO_END chunk
            // as the SEGMENT_VIDEO_END. It is also possible for an entire segment to be downloaded and decrypted in one go,
            // in which case startChunk == stopChunk and SEGMENT_VIDEO_END overrides SEGMENT_VIDEO_START.
            if (stopChunkType == Chunk::SEGMENT_VIDEO_END && remainingChunk.get() == 0) {
                nextChunkType = Chunk::SEGMENT_VIDEO_END;
            }

            // Make the next decryptable chunk
            const unsigned int bufferOffsetLeft = bufferOffsetFirstChunk + offset;
            const unsigned int bufferOffsetRight = rawBufferSize - (offset + decryptableChunkSize);
            porting::shared_ptr<Chunk> decryptableChunk(new Chunk(stopChunk, bufferOffsetLeft, bufferOffsetRight, nextChunkType));

            //Log the decryption
            LOG_LOW("Decrypting chunk: buffer offset = " +
                      porting::lexical_cast<porting::string>(bufferOffsetLeft) +
                      " length = " +
                      porting::lexical_cast<porting::string>(decryptableChunkSize));


            // Decrypt the decryptable chunk
            if (preprocess(*decryptableChunk, isStartOfSegment)) {

                // Add the decrypted chunk to the decrypted segment data
                m_decryptedData.push_back(decryptableChunk);

                didDecryption = true;
            }
        }

        // Clear the raw segment data of all the decrypted chunks
        for (unsigned int i = 0; i < countDecryptableChunks; i++) {
            m_rawData.pop_front();
        }

        // And now put back in the remainder of the last decrypted chunk if there is one
        if (remainingChunk.get()) {
            m_rawData.push_front(remainingChunk);
        }
    } else {

        // The raw data that we have is not currently decryptable
        m_processRawData = false;
    }

    return didDecryption;
}

bool ChunkPreprocessor::preprocess(Chunk &chunk, const bool isStartOfSegment){
    
    // Initialise the return flag
    bool success = true;
    
    // Initialise info for pre-processing
    PreprocessInfo preProcessInfo;
    
    // Set up the encryption flags
    preProcessInfo.m_sectionInfoFlag = DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION;
    if (isStartOfSegment || chunk.getChunkType() == Chunk::SEGMENT_VIDEO_START) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_FIRST_ENCRYPTED_SECTION;
    }
    if (chunk.getChunkType() == Chunk::SEGMENT_VIDEO_END) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_LAST_ENCRYPTED_SECTION;
    }
    if (preProcessInfo.m_sectionInfoFlag == DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_MIDDLE_ENCRYPTED_SECTION;
    }

    // Get the initial IV and polarity if we don't already have it
    if (m_lastPreProcessInfo.m_iv.empty() || 
        (chunk.getDownloadableSegment().get() &&
        m_lastPreProcessInfo.m_encryptionMethod != chunk.getDownloadableSegment()->getDecryptionKey().m_encryptionMethod)) {
        crypt::InitializationVector iv;

        // If we have an IV from the index file...
        if (chunk.getDownloadableSegment().get() && !chunk.getDownloadableSegment()->getDecryptionKey().m_initializationVector.empty()) {
            // Use IV from index file.
            iv = chunk.getDownloadableSegment()->getDecryptionKey().m_initializationVector;
            preProcessInfo.m_oddPolarity = isUriKeyOdd(chunk.getDownloadableSegment()->getDecryptionKey().m_keyUri);
            preProcessInfo.m_encryptionMethod = chunk.getDownloadableSegment()->getDecryptionKey().m_encryptionMethod;
        } else {
            // Retrieve IV from plaintext fragment.
            char polarity = preProcessInfo.m_oddPolarity;
            chunk.getEncryptionData(polarity, iv);
            preProcessInfo.m_oddPolarity = (polarity != 0);
            preProcessInfo.m_encryptionMethod = crypt::ENCRYPTION_METHOD_UNKNOWN;
        }
        
        if (!iv.empty()) {
            preProcessInfo.m_iv.swap(iv);
        }
    
        // Save needed info for next time
        m_lastPreProcessInfo = preProcessInfo;
        // Save preProcessInfo taken from mediaSources in order to set the chunk's preProcessInfo later.
        // m_lastPreProcessInfo cannot be used for this purpose because it's going to be modified below.
        m_asyncPreprocessResultInfo = m_lastPreProcessInfo;
    } else {
        // Otherwise fill in from previous info
        preProcessInfo.m_iv = m_lastPreProcessInfo.m_iv;
        preProcessInfo.m_oddPolarity = m_lastPreProcessInfo.m_oddPolarity;
    }

    // Copy end of chunk to use next time.
    ContiguousBuffer tmpBuf(chunk.getChunkBuffer());
    m_lastPreProcessInfo.m_iv.resize(m_cipherBlockLength);
    const unsigned long offsetFromEnd = (tmpBuf.getSize() - m_cipherBlockLength);
    for (unsigned int i = 0; i < m_cipherBlockLength; i++) {
        m_lastPreProcessInfo.m_iv[i] = tmpBuf[offsetFromEnd + i];
    }


    DEPRECATED_ABR_PREPROCESS_INFO abrPreprocessInfo = preProcessInfo;

    // Attempt the asynchronous decrypt
    if (callPreProcessAsync(chunk, isStartOfSegment, abrPreprocessInfo, success) == DEPRECATED_PREPROCESSING_NO_CALLBACK) {
        
        // Since the async callback was not defined, try preProcessChunk
        callPreProcessChunk(chunk, isStartOfSegment, abrPreprocessInfo, success);
    }
    
    return success;
}

DEPRECATED_ABR_PREPROCESS_RESULT ChunkPreprocessor::callPreProcessAsync(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success) {

    // Lock our preprocessing mutex before calling the async decrypt
    porting::mutex::scoped_lock lockPreprocessing(m_mutexPreprocessing);
    
    // Get the circular buffer details (which we know do not wrap) for decryption
    const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY chunkBuffer = chunk.getChunkBuffer();

    // Set up the source data buffer accordingly
    unsigned char *sourceData = reinterpret_cast<unsigned char*>(chunkBuffer.p_buff);
    const unsigned long sourceDataLength = chunkBuffer.buff_length;

    // Call the asynchronous decrypt - we are assuming decrypt in-place for the moment
    DEPRECATED_ABR_PREPROCESS_RESULT preprocessResult;
    const int preprocessStatus = m_callback.preProcessAsync(&preProcessInfo,
                                                            sourceData,
                                                            sourceData,
                                                            sourceData,
                                                            sourceDataLength,
                                                            &preprocessResult);
    
    // Act on the result
    switch (preprocessStatus) {
        
        case DEPRECATED_PREPROCESSING_NO_CALLBACK:
            break;
            
        case DEPRECATED_PREPROCESSING_FAILED:
            success = handlePreprocessingFailed(chunk);
            break;
        
        case DEPRECATED_PREPROCESSING_NOT_DONE:
            success = handlePreprocessingNotDone(chunk, isStartOfSegment, m_asyncPreprocessResultInfo);
            break;
        
        case DEPRECATED_PREPROCESSING_SUCCESSFUL:
                    
            // Set a value for the preprocessing result and wait for AbrNotifyPreProcessingComplete to be called.
            // AbrNotifyPreProcessingComplete ultimately sets m_asyncPreprocessResult & m_asyncPreprocessResultInfo
            m_asyncPreprocessResult = DEPRECATED_ABR_PREPROCESS_RESULT_PENDING;
            m_asyncPreprocessDataLength = 0;
            while (m_asyncPreprocessResult == DEPRECATED_ABR_PREPROCESS_RESULT_PENDING) {
                m_conditionPreprocessing.wait(lockPreprocessing);
            }
            
            // Check the result
            if (m_asyncPreprocessResult == DEPRECATED_ABR_PREPROCESS_RESULT_SUCCESS) {
                LOG_LOW("Asynchronous preprocessing completed successfully.");
                
                // For the first encrypted chunk of a segment we need to persist the updated preprocessInfo at the segment
                // so that if the segment is localised we have the new IV to update the plain text fragments
                if (isStartOfSegment) {
                    chunk.setSegmentPreprocessInfo(m_asyncPreprocessResultInfo);
                }
                // The buffer for the ABR_LAST_ENCRYPTED_SECTION chunk may have been padded for decryption. If that's the case then the
                // decrypted chunk data will now be packet aligned but the chunk (and downloadable segment) buffers will not reflect that
                if (sourceDataLength > m_asyncPreprocessDataLength) {
                    if (m_asyncPreprocessDataLength == 0) {
                        LOG_WARNING("Asynchronous preprocessing set length to 0");
                    }
                    chunk.trimBufferLength(sourceDataLength - m_asyncPreprocessDataLength);
                }
            } else {
                LOG_ERROR("Asynchronous preprocessing failed. Return code = " + porting::lexical_cast<porting::string>(m_asyncPreprocessResult));
                chunk.invalidateSegment();
                m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
                success = false;
            }
            break;

        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
    
    return preprocessStatus;
}

void ChunkPreprocessor::callPreProcessChunk(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success) {
    
    // Set up a circular buffer entry for use by the callback
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY chunkBuffer = chunk.getChunkBuffer();
    const unsigned long originalLength = chunkBuffer.buff_length + chunkBuffer.buff_aux_length;
    
    const int preProcessStatus = m_callback.preProcessChunk(&chunkBuffer, preProcessInfo.initialisationVectorLength== 0 ? NULL : &preProcessInfo);
    
    const unsigned long newLength = chunkBuffer.buff_length + chunkBuffer.buff_aux_length;

    switch(preProcessStatus) {
        
        case DEPRECATED_PREPROCESSING_FAILED:
            success = handlePreprocessingFailed(chunk);
            break;
        
        case DEPRECATED_PREPROCESSING_NO_CALLBACK:
            LOG_MESSAGE("No preprocessing callback assigned.");
            
            // Intentionally fall through to PREPROCESSING_NOT_DONE
                    
        case DEPRECATED_PREPROCESSING_NOT_DONE:
            success = handlePreprocessingNotDone(chunk, isStartOfSegment, preProcessInfo);
            break;  
        
        case DEPRECATED_PREPROCESSING_SUCCESSFUL:
            // For the first encrypted chunk of a segment we need to persist the updated preprocessInfo at the segment
            // so we have the new IV if the segment has been localised and we need to update the plain text fragments
            if (isStartOfSegment) {
                chunk.setSegmentPreprocessInfo(preProcessInfo);
            }
            if (newLength < originalLength) {
                if (newLength == 0) {
                    LOG_WARNING("Preprocessing set length to 0");
                }
                chunk.trimBufferLength(originalLength - newLength);
            }
            break;

        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}


bool ChunkPreprocessor::preprocessAudio(Chunk &chunk, const bool isStartOfSegment){
    
    // Initialise the return flag
    bool success = true;
    
    // Initialise info for pre-processing
    PreprocessInfo preProcessInfo;
    preProcessInfo.m_streamId = chunk.getPesID();
    
    // Set up the encryption flags
    preProcessInfo.m_sectionInfoFlag = DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION;
    if (isStartOfSegment || chunk.getChunkType() == Chunk::SEGMENT_AUDIO) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_FIRST_ENCRYPTED_SECTION;
        m_lastAudioPreProcessInfo = PreprocessInfo();
    }
    if (chunk.getChunkType() == Chunk::SEGMENT_AUDIO) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_LAST_ENCRYPTED_SECTION;
    }
    if (preProcessInfo.m_sectionInfoFlag == DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION) {
        preProcessInfo.m_sectionInfoFlag |= DEPRECATED_ABR_MIDDLE_ENCRYPTED_SECTION;
    }

    // Get the initial IV and polarity if we don't already have it
    if (m_lastAudioPreProcessInfo.m_iv.empty() || 
        (chunk.getDownloadableSegment().get() &&
        m_lastAudioPreProcessInfo.m_encryptionMethod != chunk.getDownloadableSegment()->getDecryptionKey().m_encryptionMethod)) {
        crypt::InitializationVector iv;

        // If we have an IV from the index file...
        if (chunk.getDownloadableSegment().get() && !chunk.getDownloadableSegment()->getDecryptionKey().m_initializationVector.empty()) {
            // Use IV from index file.
            iv = chunk.getDownloadableSegment()->getDecryptionKey().m_initializationVector;
            preProcessInfo.m_oddPolarity = isUriKeyOdd(chunk.getDownloadableSegment()->getDecryptionKey().m_keyUri);
            preProcessInfo.m_encryptionMethod = chunk.getDownloadableSegment()->getDecryptionKey().m_encryptionMethod;
        } else {
            // Retrieve IV from plaintext fragment.
            char polarity = preProcessInfo.m_oddPolarity;
            chunk.getEncryptionData(polarity, iv);
            preProcessInfo.m_oddPolarity = (polarity != 0);
            preProcessInfo.m_encryptionMethod = crypt::ENCRYPTION_METHOD_UNKNOWN;
        }
        
        if (!iv.empty()) {
            preProcessInfo.m_iv.swap(iv);
        }
    
        // Save needed info for next time
        m_lastAudioPreProcessInfo = preProcessInfo;
        // Save preProcessInfo taken from mediaSources in order to set the chunk's preProcessInfo later.
        // m_lastPreProcessInfo cannot be used for this purpose because it's going to be modified below.
        m_asyncPreprocessResultInfo = m_lastAudioPreProcessInfo;
    } else {
        // Otherwise fill in from previous info
        preProcessInfo.m_iv = m_lastAudioPreProcessInfo.m_iv;
        preProcessInfo.m_oddPolarity = m_lastAudioPreProcessInfo.m_oddPolarity;
    }
    
    // Copy end of chunk to use next time.
    // CBC needs previous block for IV of current block
    const porting::vector<char>& chunkBuffer = chunk.getSubtitleBuffer();
    m_lastAudioPreProcessInfo.m_iv.resize(m_cipherBlockLength);
    const unsigned long offsetFromEnd = (chunkBuffer.size() - m_cipherBlockLength);
    for (unsigned int i = 0; i < m_cipherBlockLength; i++) {
        m_lastAudioPreProcessInfo.m_iv[i] = chunkBuffer[offsetFromEnd + i];
    }

    DEPRECATED_ABR_PREPROCESS_INFO abrPreprocessInfo = preProcessInfo;

    // Attempt the asynchronous decrypt
    if (callPreProcessAudioAsync(chunk, isStartOfSegment, abrPreprocessInfo, success) == DEPRECATED_PREPROCESSING_NO_CALLBACK) {
        
        // Since the async callback was not defined, try preProcessChunk
        callPreProcessAudioChunk(chunk, isStartOfSegment, abrPreprocessInfo, success);
    }
    
    return success;
}

DEPRECATED_ABR_PREPROCESS_RESULT ChunkPreprocessor::callPreProcessAudioAsync(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success) {

    // Lock our preprocessing mutex before calling the async decrypt
    porting::mutex::scoped_lock lockPreprocessing(m_mutexPreprocessing);
    
    // Get the circular buffer details (which we know do not wrap) for decryption
    const porting::vector<char>& chunkBuffer = chunk.getSubtitleBuffer();

    // Set up the source data buffer accordingly
    unsigned char *sourceData = reinterpret_cast<unsigned char*>(const_cast<char*>(&chunkBuffer[0]));
    const unsigned long sourceDataLength = chunkBuffer.size();

    // Call the asynchronous decrypt - we are assuming decrypt in-place for the moment
    DEPRECATED_ABR_PREPROCESS_RESULT preprocessResult;
    const int preprocessStatus = m_callback.preProcessAsync(&preProcessInfo,
                                                            sourceData,
                                                            sourceData,
                                                            sourceData,
                                                            sourceDataLength,
                                                            &preprocessResult);
    
    // Act on the result
    switch (preprocessStatus) {
        
        case DEPRECATED_PREPROCESSING_NO_CALLBACK:
            break;
            
        case DEPRECATED_PREPROCESSING_FAILED:
            success = handlePreprocessingFailed(chunk);
            break;
        
        case DEPRECATED_PREPROCESSING_NOT_DONE:
            success = handlePreprocessingNotDone(chunk, isStartOfSegment, m_asyncPreprocessResultInfo);
            break;
        
        case DEPRECATED_PREPROCESSING_SUCCESSFUL:
                    
            // Set a value for the preprocessing result and wait for AbrNotifyPreProcessingComplete to be called.
            // AbrNotifyPreProcessingComplete ultimately sets m_asyncPreprocessResult & m_asyncPreprocessResultInfo
            m_asyncPreprocessResult = DEPRECATED_ABR_PREPROCESS_RESULT_PENDING;
            m_asyncPreprocessDataLength = 0;
            m_conditionPreprocessing.wait(lockPreprocessing);
            
            // Check the result
            if (m_asyncPreprocessResult == DEPRECATED_ABR_PREPROCESS_RESULT_SUCCESS) {
                LOG_LOW("Asynchronous preprocessing completed successfully.");
                
                // For the first encrypted chunk of a segment we need to persist the updated preprocessInfo at the segment
                // so that if the segment is localised we have the new IV to update the plain text fragments
                if (isStartOfSegment) {
                    chunk.setSegmentPreprocessInfo(m_asyncPreprocessResultInfo);
                }
                // The buffer for the ABR_LAST_ENCRYPTED_SECTION chunk may have been padded for decryption. If that's the case then the
                // decrypted chunk data will now be packet aligned but the chunk (and downloadable segment) buffers will not reflect that
                if (m_asyncPreprocessDataLength == 0) {
                    LOG_WARNING("Asynchronous preprocessing set length to 0");
                }
                chunk.getDownloadableSegment()->trimSubtitleBuffer(m_asyncPreprocessDataLength);
            } else {
                LOG_ERROR("Asynchronous preprocessing failed. Return code = " + porting::lexical_cast<porting::string>(m_asyncPreprocessResult));
                chunk.invalidateSegment();
                m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
                success = false;
            }
            break;

        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
    
    return preprocessStatus;
}

void ChunkPreprocessor::callPreProcessAudioChunk(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success) {
    
    // Set up a circular buffer entry for use by the callback
    const porting::vector<char>& buffer = chunk.getSubtitleBuffer();
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY chunkBuffer = {const_cast<char*>(&buffer[0]), buffer.size(), NULL, 0, NULL};
    
    const int preProcessStatus = m_callback.preProcessChunk(&chunkBuffer, preProcessInfo.initialisationVectorLength== 0 ? NULL : &preProcessInfo);
    switch(preProcessStatus) {
        
        case DEPRECATED_PREPROCESSING_FAILED:
            success = handlePreprocessingFailed(chunk);
            break;
        
        case DEPRECATED_PREPROCESSING_NO_CALLBACK:
            LOG_MESSAGE("No preprocessing callback assigned.");
            
            // Intentionally fall through to PREPROCESSING_NOT_DONE
                    
        case DEPRECATED_PREPROCESSING_NOT_DONE:
            success = handlePreprocessingNotDone(chunk, isStartOfSegment, preProcessInfo);
            break;  
        
        case DEPRECATED_PREPROCESSING_SUCCESSFUL:
            // For the first encrypted chunk of a segment we need to persist the updated preprocessInfo at the segment
            // so we have the new IV if the segment has been localised and we need to update the plain text fragments
            if (isStartOfSegment) {
                chunk.setSegmentPreprocessInfo(preProcessInfo);
            }
            if (chunkBuffer.buff_length == 0) {
                LOG_WARNING("Preprocessing set length to 0");
            }
            chunk.getDownloadableSegment()->trimSubtitleBuffer(chunkBuffer.buff_length);
            break;

        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}

void ChunkPreprocessor::parseFullSegment(Chunk &chunk) {

    if (chunk.isSegmentDownloaded()) {
        LOG_LOW("Preprocessing Successful");

        porting::string lastBitrate(chunk.getDownloadableSegment()->getLabelledBitrate());
        // Change the priority flag if the bitrate has changed
        if (lastBitrate != m_lastBitrate) {
            m_lastBitrate = lastBitrate;
            if (chunk.isTsSegment() &&
                (!m_lastChunkWasMissing && chunk.getEncryptionState(true) != ENCRYPTION_STATE_FILE)) {
                legacy_iso13818_1::TSPacket p(reinterpret_cast<unsigned char*>(chunk.getSegmentBuffer()->p_buff));
                p.updatePriority(true);
            }
        }
        
        chunk.parseSegment();
        MultipleStreamContext *ctx = chunk.getMultipleStreamContext();
        //The pre-process ought to allow parsing to take place.
        if(ctx != NULL && (ctx->availabilityHasChanged() || m_doRefreshStreams)) {
            porting::mutex::scoped_lock lock(m_streamContainerMutex);
            // The mutex is being taken here to maintain the integrity of the pointers to strings during the callback and subsequent actions.

            porting::vector<DEPRECATED_ABR_STREAM_DETAIL> allStreams(ctx->getDetails());
            addMasterStreams(allStreams);

            // PMT Update - refresh streams
            if(!allStreams.empty()) {
                m_doRefreshStreams = false; // do this before a call to refreshStreams in case the host wants to trigger another call as soon as the first callback is complete
                m_callback.refreshStreamsCallback(&allStreams[0], allStreams.size());

                // Update the selections in our internal structures
                updateStreamSelection(allStreams);

                ctx->setDetails(allStreams);

                // Pass that information back to the receiver
                if(m_receiverInterface != 0) {
                    m_receiverInterface->passSelectedStreams(m_extMediaData);
                } else {
                    LOG_ERROR("Chunk preprocessor's Rx interface hasn't been set, and we are trying to pass back stream selections!");
                }
            } else if (m_doRefreshStreams) {
                m_doRefreshStreams = false; // do this before a call to refreshStreams in case the host wants to trigger another call as soon as the first callback is complete
                m_callback.refreshStreamsCallback(NULL, 0);
            } else { // MISRA compliance
            }
        } else {
            // Update the IV and polarity in the plaintext fragment.
            chunk.updateSegmentPlaintext();
        }
    } else {
        LOG_ERROR("Preprocessing returned successful, but no usable data in chunk");
    }

    chunk.split();
}

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
template<typename T>
void ChunkPreprocessor::addFilter(T &filter, bool &configureDeliverer, const trick_mode::TrickModeConfiguration &trickModeConfiguration) {
    configureDeliverer &= T::CONFIGURE_DOWNSTREAM_FILTERS;
    filter = T(trickModeConfiguration);
    m_enabledTrickModeFilters.push_back(&filter);
}
#endif

bool ChunkPreprocessor::setTrickModeFilters(const trick_mode::TrickModeConfiguration &trickModeConfiguration) {
    bool configureDeliverer = true;
#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
    LOG_MILESTONE(
        "Configuring trick mode to type " +
        porting::lexical_cast<porting::string>(static_cast<int>(trickModeConfiguration.m_trickModeType)) +
        ", speed " +
        porting::lexical_cast<porting::string>(static_cast<int>(trickModeConfiguration.m_trickModeSpeedDirection)) +
        ".");
    m_enabledTrickModeFilters.clear();
    switch (static_cast<DEPRECATED_ABR_TRICK_MODE_TYPE>(trickModeConfiguration.m_trickModeType)) {
        case DEPRECATED_ABR_TRICK_MODE_TYPE_SMOOTH:
            addFilter(m_smoothTrickModeFilter, configureDeliverer, trickModeConfiguration);
            break;
        case DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME:
            addFilter(m_iFrameTrickModeFilter, configureDeliverer, trickModeConfiguration);
            break;
        case DEPRECATED_ABR_TRICK_MODE_TYPE_NONE:
            // No filters required.
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
   }
#endif

    return configureDeliverer;
}

trick_mode::TrickModeConfiguration ChunkPreprocessor::getTrickModeConfiguration() const {
    trick_mode::TrickModeConfiguration trickModeConfiguration;

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
    if (!m_enabledTrickModeFilters.empty()) {
        trickModeConfiguration = m_enabledTrickModeFilters.front()->getConfiguration();
    }
#endif

    return trickModeConfiguration;
}

bool ChunkPreprocessor::dataIsPending() {
    return !m_receivedData.empty() ||
           (!m_rawData.empty() && m_processRawData) ||
           !m_segmentableData.empty() ||
           externalStreamsHaveData();
}

bool ChunkPreprocessor::externalStreamsHaveData() {
    bool hasData = false;
    for(porting::vector<StreamContent>::iterator streamIter = m_externalStreams.begin(); streamIter != m_externalStreams.end() && !hasData; ++streamIter) {
        if(!streamIter->streamData.empty()) {
            hasData = true;
        }
    }
    return hasData;
}

void ChunkPreprocessor::notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result, const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo, const unsigned long resultantDataLength) {
    
    // Grab the preprocessing mutex
    porting::mutex::scoped_lock lockPreprocessing(m_mutexPreprocessing);

    //Set the preprocessing results
    m_asyncPreprocessResult = result;
    if (preProcessingResultInfo) {
        m_asyncPreprocessResultInfo = *preProcessingResultInfo;
    } else {
        m_asyncPreprocessResultInfo.clear();
    }
    m_asyncPreprocessDataLength = resultantDataLength;
    
    // Wake up the preprocessor thread
    m_conditionPreprocessing.notify_one();
}

bool ChunkPreprocessor::handlePreprocessingFailed(Chunk &chunk) {
    
    LOG_ERROR("preProcess callback available, but preprocessing failed.");
    chunk.invalidateSegment();
    m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
    
    // Always return an indication that preprocessing failed
    return false;
}

bool ChunkPreprocessor::handlePreprocessingNotDone(Chunk &chunk, const bool isStartOfSegment, const PreprocessInfo& preProcessInfo) {
    
    // Initialise the return code
    bool success = false;

    if(chunk.getChunkType() == Chunk::SEGMENT_AUDIO) {
        const porting::vector<char>& buffer = chunk.getSubtitleBuffer();
        if(!buffer.empty()) {
            bool clearTsContent = buffer[0] == legacy_iso13818_1::SYNC_BYTE;
            bool clearAacContent = id3::hasID3Tag(&buffer[0], buffer.size());
            if(!clearTsContent && !clearAacContent && m_isPlaybackSession) {
                LOG_LOW("Content Fully Encrypted (acceptable).");
                success = true;
            } else {
                LOG_LOW("preprocessing not done, but not required");
                success = true;
            }
        } else {
            LOG_ERROR("Segment too small for preprocessing.");
            chunk.invalidateSegment();
            m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
        }
    } else {

        bool clearContent = chunk.getSegmentBuffer()->p_buff[0] == legacy_iso13818_1::SYNC_BYTE;

        if (chunk.requiresClearContentForSplit() && m_isPlaybackSession && !clearContent) {
            LOG_ERROR("No preprocessing done, and this is required in this mode.");
            chunk.invalidateSegment();
            m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
        } else if (m_isPlaybackSession && chunk.getEncryptionState(false) == ENCRYPTION_STATE_FILE) {
            LOG_LOW("Content Fully Encrypted (acceptable).");
            success = true;
        } else {
            LOG_LOW("preprocessing not done, but not required");
            success = true;
        }
    }
    // For the first encrypted chunk of a segment we need to update preprocessInfo
    // at the segment in order to have the new or the first (taken from mediaSources) IV.
    if (isStartOfSegment) {
        chunk.setSegmentPreprocessInfo(preProcessInfo);
    }
    return success;
}

bool ChunkPreprocessor::isUriKeyOdd(Uri uriKey) const {
    // a URI key that begins with "81" has an odd polarity
    porting::string odd_polarity("81");
    porting::string uri = static_cast<const porting::string &>(uriKey);
    size_t pos = uri.rfind('/');
    return uri.substr(pos + 1, 2) == odd_polarity;
}

void ChunkPreprocessor::acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData) {
    porting::mutex::scoped_lock lock(m_streamContainerMutex);
    m_extMediaData = extMediaData;
}

void ChunkPreprocessor::addMasterStreams(porting::vector<DEPRECATED_ABR_STREAM_DETAIL> &streamCollection) {
    // Make sure you have the m_streamContainerMutex before calling
    // TODO: consider eliminating duplication of PMT audio streams and EXT-X-MEDIA referencing main stream
    for (porting::vector<ExtMediaStreamData>::iterator iter = m_extMediaData.begin(); iter != m_extMediaData.end(); ++iter) {
        DEPRECATED_ABR_STREAM_DETAIL detail = {};
        detail._friendlyName = iter->getName().c_str();
        detail._id = iter->getId();
        detail._isSelected = iter->isSelected();
        enum {charArraySize = 3};
        if (iter->getLang().size() <= charArraySize) {
            strcpy(&detail._lang[0], iter->getLang().c_str());
        } else {
            detail._extendedLang = iter->getLang().c_str();
            detail._lang[0] = '\0';
        }
        detail._parentGroup = iter->getGroupId().c_str();
        detail._selectionProperties = iter->getMediaSelectionFlags();
        detail._type = iter->getStreamType();
        detail._fullCodecName = iter->getCodec().c_str();
        streamCollection.push_back(detail);
    }
}

void ChunkPreprocessor::setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface) {
    m_receiverInterface = receiverInterface;
}

void ChunkPreprocessor::saveNotDownloadedChunk(const porting::string label, const unsigned long segmentNumber) {
    porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
    bool added = false;
    if (!m_notDownloadedChunks.empty()) {
        for (unsigned int counter = 0; counter < m_notDownloadedChunks.size(); ++counter) {
            if (label == m_notDownloadedChunks[counter].first) { // found the vector for this media stream
                // duplication should not occur, as we do not retry loading subtitle and audio data. For the same reason we probably do not need to remove segment ids from this vector once they are there.
                m_notDownloadedChunks[counter].second.push_back(segmentNumber);
                added = true;
            }
        }
    }
    if (!added) { // a vector for this label does not yet exist
        NotDownloadedChunksForStream chunksForNewStream;
        chunksForNewStream.first = label;
        chunksForNewStream.second.push_back(segmentNumber);
        m_notDownloadedChunks.push_back(chunksForNewStream);
    }
}

bool ChunkPreprocessor::chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber) {
    porting::mutex::scoped_lock lock(m_notDownloadedChunksMutex);
    bool found = false;
    if (!m_notDownloadedChunks.empty()) {
        for (unsigned int counterStream = 0; counterStream < m_notDownloadedChunks.size(); ++counterStream) {
            if (label == m_notDownloadedChunks[counterStream].first && !m_notDownloadedChunks[counterStream].second.empty()) { // found the vector for this media stream
                for (unsigned int counterSegmentNumber = 0; counterSegmentNumber < m_notDownloadedChunks[counterStream].second.size(); ++counterSegmentNumber) {
                    if (m_notDownloadedChunks[counterStream].second[counterSegmentNumber] == segmentNumber) {
                        found = true;
                        break;
                    }
                }
            }
            if (found) {
                break;
            }
        }
    }
    return found;
}

void ChunkPreprocessor::updateStreamSelection(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>& allstreams) {
    // Make sure you have the m_streamContainerMutex before calling

    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> temp;

    for(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>::iterator streamIter = allstreams.begin(); streamIter != allstreams.end(); ++streamIter) {
        for(porting::vector<ExtMediaStreamData>::iterator extDataIter = m_extMediaData.begin(); extDataIter != m_extMediaData.end(); ++extDataIter) {
            if (streamIter->_id == extDataIter->getId()) {
                extDataIter->setSelected(streamIter->_isSelected == 1);
                if (extDataIter->isSelected()) {
                    if(!extDataIter->getUri().absoluteUri.empty()) {
                        bool newStream = true;
                        for(porting::vector<StreamContent>::const_iterator knownStreams = m_externalStreams.begin(); knownStreams != m_externalStreams.end(); ++knownStreams) {
                            if(knownStreams->streamId == streamIter->_id) {
                                newStream = false;
                                LOG_LOW("External stream " + porting::lexical_cast<porting::string>(streamIter->_id) + " already added");
                                break;
                            }
                        }
                        if(newStream) {
                            m_streamSyncingRequired = true;
                            StreamContent sc;
                            sc.streamId = streamIter->_id;
                            sc.streamType = streamIter->_type;
                            m_externalStreams.push_back(sc);
                            LOG_LOW("Adding external stream " + porting::lexical_cast<porting::string>(streamIter->_id));
                        }
                    } else {
                        // EXT-X-MEDIA tag referencing the media in the main stream, nothing to do here
                    }
                } else {
                    // selection removed
                    for(porting::vector<StreamContent>::iterator knownStreams = m_externalStreams.begin(); knownStreams != m_externalStreams.end(); ++knownStreams) {
                        if(knownStreams->streamId == streamIter->_id) {
                            LOG_LOW("Removing external stream " + porting::lexical_cast<porting::string>(streamIter->_id));
                            m_externalStreams.erase(knownStreams);
                            break;
                        }
                    }
                    if(m_externalStreams.empty()) {
                        m_streamSyncingRequired = false;
                        LOG_LOW("NO external stream after filter them.");
                    }
                }
            } else {
                // If it cannot be found in the extMedia container, then it must belong to the stream.
                temp.push_back(*streamIter);
            }
        }
    }
    // Doing a swap now will mean that only the streams from the PMT will now be inside the allStreams container.
    if (!temp.empty()) {
        allstreams.swap(temp);
    }
}

void ChunkPreprocessor::setDoRefreshStreams(const bool refreshStreams) {
    m_doRefreshStreams = refreshStreams;
}

} // namespace legacy_abr

