/*
 * Copyright (c) 2012: NDS Limited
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

#include "StreamDownloader.h"
#include "ABR_legacy.h"
#include "ABRBridgeSmoothStreamDownload.h"
#include "Chunk.h"
#include "DownloadableSegment.h"

namespace legacy_abr {

StreamDownloader::StreamDownloader(AbrBridgeSmoothStreamDownload &abrBridge, 
                                   AutoRefPtr<IManifestStream> stream,
                                   ContentDownloader &contentDownloader,
                                   const std::string &chunkClass) : 
    m_abrBridge(abrBridge),
    m_stream(stream),
    m_chunksDownloaded(0),
    m_contentDownloader(contentDownloader),
    m_chunkClass(chunkClass) {
    
    // Find out which tracks (subchannels) we want to download
    m_stream->GetSelectedTracks(&m_tracks);
    
    // Initialise our chunk iterator to the first chunk in the stream
    m_iterChunk = m_stream->GetIterator(0, 0);
    
    // Get a count of all chunks in this stream
    std::wstring strChunkCount;
    m_stream->GetAttribute(L"Chunks", &strChunkCount);
    m_chunkCount = porting::lexical_cast<int>(wstringToString(strChunkCount));

    // Get the url specifier
    m_streamUrl = wstringToString(m_stream->Url());
}
    
int64_t StreamDownloader::getTimePointMs() const {
    
    int64_t chunkPosMs = 0;
    
    CHUNK_INFO chunkInfo;
    pkRESULT pkResult = m_stream->TryGetChunkInfo(m_iterChunk, &chunkInfo);
    if (SUCCEEDED(pkResult)) {
        chunkPosMs = m_abrBridge.convertToMs(chunkInfo.chunkTime);
    } else {
        LOG_ERROR("m_stream->TryGetChunkInfo failed - getTimePointMs will return zero");
    }
    
    return chunkPosMs;
}

std::string StreamDownloader::getStreamName() const {
    return wstringToString(m_stream->Name());
}
    
void StreamDownloader::logStreamDetails() const {
    
    std::wstring msg, name, type, url, index, bitrate;
    
    // Stream details
    name = m_stream->Name();
    m_stream->GetAttribute(L"Type", &type);
    m_stream->GetAttribute(L"Url", &url);
    msg = L"Stream name = " + name + L" Type = " + L" Url = " + url;
    
    // Track details        
    for (std::vector<AutoRefPtr<IManifestTrack> >::const_iterator iterTrack = m_tracks.begin(); 
         iterTrack != m_tracks.end();
         ++iterTrack) {

        (*iterTrack)->GetAttribute(L"Index", &index);
        (*iterTrack)->GetAttribute(L"Bitrate", &bitrate);
        (*iterTrack)->GetAttribute(L"Url", &url);
        msg += L" TrackIndex = " + index + L" Bitrate = " + bitrate + L" Url = " + url;
    }
    
    LOG_MESSAGE(wstringToString(msg));     
}

void StreamDownloader::seekToTime(const int64_t seekPositionMs) {
    
    // Work out the correct units for the seek
    int64_t timeScale = m_stream->TimeScale();
    int64_t seekPos = seekPositionMs * (timeScale / 1000);
    
    // Initialise to the beginning of the stream
    CHUNK_INFO chunkInfo;
    chunkInfo.chunkTime = 0;
    m_iterChunk = m_stream->GetIterator(0, 0);
    pkRESULT pkResult = m_stream->TryGetChunkInfo(m_iterChunk, &chunkInfo);
    
    // Walk through the stream until we find the required chunk
    if (seekPositionMs > 0) {
        for (m_chunksDownloaded = 0; (chunkInfo.chunkTime <= seekPos) && (pkResult == pkS_OK); ++m_chunksDownloaded) {
    
            pkResult = m_iterChunk.MoveNext();
            if (pkResult == pkS_OK) {
                pkResult =  m_stream->TryGetChunkInfo(m_iterChunk, &chunkInfo);
            }
        }
    }
    
    // Check everything was ok
    if (pkResult != pkS_OK) {
        LOG_ERROR("StreamDownloader seek failed! Seek will be to timepoint zero");
        m_iterChunk = m_stream->GetIterator(0, 0);
        m_chunksDownloaded = 0;
    } 
}

bool StreamDownloader::downloadNextChunk(pkRESULT &pkResult, 
                                         DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS &persistResult) {
    
    // Start out with optimism!
    bool success = true;
    
    // Retrieve the details of the next chunk to be downloaded
    CHUNK_INFO chunkInfo;
    pkResult =  m_stream->TryGetChunkInfo(m_iterChunk, &chunkInfo );
    if (pkSUCCEEDED(pkResult)) {

        // Walk through all selected tracks      
        for (std::vector< AutoRefPtr<IManifestTrack> >::iterator iterTrack = m_tracks.begin(); 
             iterTrack != m_tracks.end() && success;
             ++iterTrack) {
                 
            // Generate the Url for this chunk
            std::wstring wstrBitrate;
            (*iterTrack)->GetAttribute(L"Bitrate", &wstrBitrate);
            std::string bitrate = wstringToString(wstrBitrate);
            
            int posBitrate = m_streamUrl.find("{");
            std::string relativeUrl = m_streamUrl.substr(0, posBitrate) + 
                           bitrate + ")/" +
                           m_chunkClass + "(" +
                           getStreamName() + "=" +
                           porting::lexical_cast<std::string>(chunkInfo.chunkTime) + ")";
            
            
            std::string sourceUrl = m_abrBridge.getBaseUri() + "/" + relativeUrl;                           
            
            // Generate the local url
            std::string localUrl = "file://QualityLevels(" +
                                bitrate + ")/" +
                                m_chunkClass + "(" +
                                getStreamName() + "=" + 
                                porting::lexical_cast<std::string>(chunkInfo.chunkTime) +
                                ")";
            LOG_LOW("Storing chunk locally in:" + localUrl);
            
            // Register a handler for the contentDownloader callbacks
            DownloadCallbackHandler callbackHandler(m_abrBridge, m_contentDownloader, bitrate, sourceUrl, localUrl, chunkInfo.chunkTime);
            
            // We need to work out an estimated chunk size for the content downloader
            int64_t iBitrate = static_cast<int64_t>(porting::lexical_cast<int>(bitrate));
            int64_t aveChunkDurationMs = m_abrBridge.getAssetDurationMs() / m_chunkCount;
            int64_t estimatedChunkSizeBytes = aveChunkDurationMs * iBitrate / 8 / 1000;

            // Download the entire chunk - a maximum of 3 retries
            DEPRECATED_ABR_DOWNLOAD_STATUS downloadStatus = DEPRECATED_ABR_DOWNLOAD_IO_PENDING;
            for (int attempt = 0; attempt < 3 && 
                                  downloadStatus != DEPRECATED_ABR_DOWNLOAD_COMPLETE &&
                                  m_abrBridge.shouldContinue(); attempt++) {
                downloadStatus = m_contentDownloader.downloadSmoothStreamChunk(sourceUrl, relativeUrl, m_abrBridge.getManifestUri(), estimatedChunkSizeBytes);
            }
            
            // If the download failed then log an error and quit
            if (downloadStatus != DEPRECATED_ABR_DOWNLOAD_COMPLETE) {
                LOG_ERROR("Download of " + sourceUrl + "failed. Aborting download.");
                success = false;
            }
        }
    }
    
    //Unable to get chunk info
    else {
        success = false;
    }
    
    // Update our stats
    if (success) {
        ++m_chunksDownloaded;
    }
    
    return success;
}

pkRESULT StreamDownloader::moveNext() {
    
    // Sometimes MoveNext will succeed, only for GetChunkInfo to subsequently fail so test both
    pkRESULT pkResult = m_iterChunk.MoveNext();
    if (pkResult == pkS_OK) {
        CHUNK_INFO chunkInfo;
        pkResult = m_stream->TryGetChunkInfo(m_iterChunk, &chunkInfo);
    }
    return pkResult;
}
    
int64_t StreamDownloader::getTotalObjectCount() {
    return m_chunkCount * m_tracks.size();
}

int64_t StreamDownloader::getTotalObjectsDownloaded() {
    return m_chunksDownloaded * m_tracks.size();
}

StreamDownloader::DownloadCallbackHandler::DownloadCallbackHandler(
                                                 AbrBridgeSmoothStreamDownload &abrBridge, 
                                                 ContentDownloader &contentDownloader,
                                                 const std::string &bitrate, 
                                                 const std::string &sourceUrl, 
                                                 const std::string localUrl,
                                                 const int64_t chunkTime) : 
    ScopedEventListenerRegistration<PublicationInterface, ScopedEventInheritanceTarget<PublicationInterface> >(contentDownloader),
    m_abrBridge(abrBridge),
    m_bitrate(bitrate),
    m_sourceUrl(sourceUrl),
    m_localUrl(localUrl),
    m_chunkTime(chunkTime) {
}

void StreamDownloader::DownloadCallbackHandler::handlePublicationOfChunk(porting::shared_ptr<Chunk> chunk) {

    // Only continue and persist full segment if it's SEGMENT_VIDEO_END
    if (chunk->getChunkType() == Chunk::SEGMENT_VIDEO_END) {

        // Setup the ABR_CHUNK_INFO structure
        DEPRECATED_ABR_CHUNK_INFO abrChunkInfo;
        memset(&abrChunkInfo, 0, sizeof(DEPRECATED_ABR_CHUNK_INFO));
        abrChunkInfo._msFromStart = m_abrBridge.convertToMs(m_chunkTime);
        abrChunkInfo._firstPTS = abrChunkInfo._msFromStart * 90; //PTS is in 90KHZ
    
        // The segmentIndex member of ABR_SEGMENT_INFO is not used
        DEPRECATED_ABR_SEGMENT_INFO segmentInfo;
        segmentInfo._segmentIndex = 0;
        strncpy(segmentInfo._segmentURL, m_localUrl.c_str(), sizeof segmentInfo._segmentURL - 1);
        segmentInfo._segmentURL [sizeof segmentInfo._segmentURL - 1] = 0;
        segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_COMPLETE;

        // Persist the segment (part1)
        const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY* cb = chunk->getDownloadableSegment()->getBuffer();
        if (cb->p_buff_aux) {
            // If the chunk buffer crosses the circular buffer wrap point then we need to persist in two halves
            segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_FIRST;
        }

        DEPRECATED_ABR_DOWNLOAD_PROGRESS downloadProgress = m_abrBridge.getDownloadProgress();
        DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS persistResult = m_abrBridge.persistSegment(
                            (const unsigned char*)cb->p_buff,
                            cb->buff_length,
                            &abrChunkInfo,
                            &segmentInfo,
                            &downloadProgress);
                        
        // Persist the segment (part2 if required)
        if (persistResult == DEPRECATED_ABR_PERSIST_FULL_SEGMENT_SUCCESS && cb->p_buff_aux) {
            strncpy(segmentInfo._segmentURL, m_localUrl.c_str(), sizeof segmentInfo._segmentURL - 1);
            segmentInfo._segmentURL [sizeof segmentInfo._segmentURL - 1] = 0;
            segmentInfo._segmentType = DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_LAST;

            persistResult = m_abrBridge.persistSegment(
                                (const unsigned char*)cb->p_buff_aux,
                                cb->buff_aux_length,
                                &abrChunkInfo,
                                &segmentInfo,
                                &downloadProgress);
        }
                        
        // If any persist fails raise a notification (is this necessary?)
        if (persistResult != DEPRECATED_ABR_PERSIST_FULL_SEGMENT_SUCCESS) {
            LOG_ERROR("PersistFullSegment Failed! Raising status notification.");
            m_abrBridge.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT);
        }
    }
 };

}   //namespace legacy_abr
