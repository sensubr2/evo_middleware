/*
 * Copyright (c) 2014: Cisco Systems Limited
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

#ifndef DOWNLOADDELIVERROLINLINE_H
#define DOWNLOADDELIVERROLINLINE_H

#include "DownloadDelivererRole.h"
#include "ChunkDownloadInitialiser.h"
#include "M3u8MediaSourceSet.h"

namespace legacy_abr {

namespace deliverer {

namespace paced {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

template <typename DownloadDelivererType>
DownloadDelivererType* DownloadDelivererRole<DownloadDelivererType>::self() {
    return static_cast<DownloadDelivererType*>(this);
}

template <typename DownloadDelivererType>
unsigned long DownloadDelivererRole<DownloadDelivererType>::deliverSegment(const UnsegmentedChunk &s) {


    const Chunk *chunk = s.getChunk();
    const DEPRECATED_ABR_CHUNK_INFO &chunkInfo = *chunk;
    porting::shared_ptr<DownloadableSegment> downloadableSegement = chunk->getDownloadableSegment();
    porting::string segmentURL = downloadableSegement->getRelativePath();
    if (!segmentURL.empty()) {

        //
        porting::string streamLabel = downloadableSegement->getLabelledBitrate();
        ByteRange ByteRange = downloadableSegement->getUriByteRange();

        // Check our URL length does not exceed the buffer
        if (segmentURL.length() < DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {


            // Setup a download progress structure for the persistFullSegment call
            DEPRECATED_ABR_DOWNLOAD_PROGRESS abrDownloadProgress;
            self()->m_downloadProgress->populateABRDownloadProgress(abrDownloadProgress, downloadableSegement, self()->getSystemCounter().get(),chunk->getChunkType());

            // Setup a segment info structure for the persistFullSegment call
            // segmentIndex is populated in the previous call. dont try to access segentIndex before populateABRDownloadProgress.
            DEPRECATED_ABR_SEGMENT_INFO segmentInfo;
            //
            // if the playlist is using byte-ranges the get the content, then add the sequence number to the url
            // to be persisted.
            if (ByteRange.isValid()){
                Uri uri(segmentURL);
                porting::string name = uri.getFileName();
                segmentURL = uri.removeFilename();
                segmentURL = segmentURL + "_" + porting::lexical_cast<porting::string>(self()->m_downloadProgress->getSegmentIndex()) +
                        "_" + name;
            }
            const size_t length = segmentURL.copy(segmentInfo._segmentURL, DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1);
            *(segmentInfo._segmentURL + length) = 0;
            segmentInfo._segmentIndex = self()->m_downloadProgress->getSegmentIndex();
            // Work out the segment type.
            // segmentType ABR_PERSIST_SEGMENT_MULTIPART currently not used in ABR download scenarios.
            if (s.isPart1ofSplitSegment()) {
                segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_FIRST;
                self()->m_previousSegmentWasSplit = true;
            } else {
                if (self()->m_previousSegmentIndex == segmentInfo._segmentIndex && self()->m_previousSegmentWasSplit) { // if this segment has the same segmentIndex, it is not wrapped and the previous segment was wrapped, then this is the second part of a 2-part segment
                    segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_LAST;
                } else {
                    segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_COMPLETE;
                }
                self()->m_previousSegmentWasSplit = false;
            }
            self()->m_previousSegmentIndex = segmentInfo._segmentIndex;


            // Ask the host app to persist this segment
            // segmentInfo should return with new segment URL

            if (self()->m_callback.persistFullSegment(s.ts, s.tsLength, &chunkInfo, &segmentInfo, &abrDownloadProgress)) {
                if (segmentInfo._segmentType == DEPRECATED_ABR_PERSIST_SEGMENT_COMPLETE) {
                    m_hostUrlMapping[segmentURL] = segmentInfo._segmentURL;
                }
                // Ask the host app to persist the new document
                struct PersistPlaylist : m3u8::ProcessTextRepr {
                public:
                    PersistPlaylist(m3u8::ProcessTextRepr::hostUrlMapping& mapping, legacy_abr::DelivererCallback& callback,bool isPart1ofSplitSegment):
                        m3u8::ProcessTextRepr(mapping),
                        m_callback(callback),m_isPart1ofSplitSegment(isPart1ofSplitSegment) {
                    }

                    void operator ()(const porting::string&  m3u8file,const porting::string& path) {
                        if (!m_callback.persistFullManifest(m3u8file.c_str(), m3u8file.length(),path.c_str())) {

                            // Move on to the next segment in the document as long as this chunk was not part 1 of a split segment
                            if (m_isPart1ofSplitSegment) {
                                LOG_ERROR("Download Deliverer - Unable to persist the local m3u8 file");
                                m_callback.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST);
                            }
                        }
                    }
                    legacy_abr::DelivererCallback &m_callback;
                    bool m_isPart1ofSplitSegment;
                };
                PersistPlaylist persistPlaylist(m_hostUrlMapping,self()->m_callback,s.isPart1ofSplitSegment());
                self()->m_downloadProgress->persistPlaylist(persistPlaylist,streamLabel);

            } else {
                LOG_ERROR("Download Deliverer - Host app was unable to store the segment locally");
                self()->m_callback.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT);
            }
        }
    }
    return s.tsLength;

}

template <typename DownloadDelivererType>
void DownloadDelivererRole<DownloadDelivererType>::initialiseDeliveryClock(const UnsegmentedChunk &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr) {
    self()->m_deliveryClock.initialiseDeliveryTime(s.pcr, totalFirstBurstPcr);
}

template <typename DownloadDelivererType>
void DownloadDelivererRole<DownloadDelivererType>::deliverStreamingReady(const UnsegmentedChunk::LIST &s, const UnsegmentedChunk::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    UnsegmentedChunk::LIST::const_iterator n = i;
    while (n != s.end()) {
        if(n->getChunk()->isSegmentAvailable()) {
            self()->m_callback.handleStreamingReady(*n->getChunk(), followingFlush, followingEcmPsiChange);
            self()->doDeliverStreamingReady(s, n, followingFlush, followingEcmPsiChange);
            n = s.end();
            self()->m_streamingReadyRaised = true;
        } else {
            ++n.ByChunk;
        }
    }
}

template <typename DownloadDelivererType>
bool DownloadDelivererRole<DownloadDelivererType>::isReadyToDeliverSegment(const UnsegmentedChunk::LIST::iterator &s) {
    bool readyToDeliver = true;
    if (s->getChunk()->getDeliveryStatus() == Chunk::DOWNLOAD_ONLY) {
        if (!self()->m_streamingReadyRaised) {
            deliverStreamingReady(self()->getSegmentsList(), s, true, false);
        }
    } else {
        readyToDeliver = self()->doIsReadyToDeliverSegment(s);
    }
    return readyToDeliver;

}

template <typename DownloadDelivererType>
void DownloadDelivererRole<DownloadDelivererType>::receiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    // Check for a DownloadInitialiser type chunk
    if (chunk->isDownloadInitialiser()) {

        // Get the DownloadProgress structure from the chunk
        legacy_abr::ChunkDownloadInitialiser *p = static_cast<legacy_abr::ChunkDownloadInitialiser*>(chunk.get());
        self()->m_downloadProgress = p->getDownloadProgress();

        struct PersistManifest : m3u8::ProcessTextRepr {
        public:
            PersistManifest(m3u8::ProcessTextRepr::hostUrlMapping& mapping,legacy_abr::DelivererCallback& callback): m3u8::ProcessTextRepr(mapping),
                m_callback(callback) {
            }

            void operator ()(const porting::string&  m3u8file,const porting::string& path) {
                if (!m_callback.persistFullManifest(m3u8file.c_str(), m3u8file.length(), path.c_str())) {
                    LOG_ERROR(porting::string("DownloadDeliverer - Unable to persist the local M3U8 manifest for :") +
                                path);
                }
            }
            legacy_abr::DelivererCallback &m_callback;
        };
        PersistManifest persistManifest(m_hostUrlMapping,self()->m_callback);
        self()->m_downloadProgress->persistManifest(persistManifest);

    } else {
        // Otherwise handle the chunk as usual
        self()->doReceiveOneChunk(chunk);
    }
}

#endif
}

}

}


#endif
