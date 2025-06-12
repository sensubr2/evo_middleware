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

#ifndef _STREAMDOWNLOADER_H
#define _STREAMDOWNLOADER_H

#include "pkPAL.h"
#include "pkSockets.h"
#include "pkExecutive.h"
#include "platPrivate.h"

#include "ISmoothTransport.h"

#include "AbrCommon.h"
#include "Chunk.h"
#include "ScopedEventListenerRegistration.h"
#include "PublicationInterface.h"


namespace legacy_abr {

// Forward declarations
class AbrBridgeSmoothStreamDownload;
class ContentDownloader;

// A class to manage the download of a single stream
class StreamDownloader { 

public:

    /**
     * Constructor
     * @param abrBridge The owning AbrBridge
     * @param stream The stream to be downloaded
     * @param contentDownloader The content downloader to use
     * @param chunkClass The class of chunks to download (Fragments or KeyFrames)
     */
    StreamDownloader(AbrBridgeSmoothStreamDownload &abrBridge, 
                     AutoRefPtr<IManifestStream> stream, 
                     ContentDownloader &contentdownloader,
                     const std::string &chunkClass);
    
    /**
     * Return the total count of objects to be downloaded
     * @return The total object count to be downloaded
     */
    int64_t getTotalObjectCount();
    
    /**
     * Return the total count of objects already downloaded
     * @return The total object count already downloaded
     */
    int64_t getTotalObjectsDownloaded();
    
    /**
     * Get the timepoint at the current chunk
     * @return the timepoint at the current chunk
     */
    int64_t getTimePointMs() const;
    
    /**
     * Return the name of this stream
     * @return The name of tis stream
     */
    std::string getStreamName() const;
    
    /**
     * Log the details of this stream
     */
    void logStreamDetails() const;

    /**
     * Seek to the chunk in the stream that contains a particular timepoint
     * If the seekPos < 0 then the result will be a seek to the first chunk
     * If the seek pos > asset duration then the result will be a seek to the last chunk
     * @param seekPositionMs The position in the stream in ms to seek to
     */
    void seekToTime(const int64_t seekPositionMs);
    
    /**
     * Download the next chunk (all selected subchannels)
     * @param[out] pkResult Holds the value of any pkRESULT error encountered
     * @param[out] persistResult Holds the value of any persistFullSegment error encountered
     * @return a flag indicating if the download was successful
     */
    bool downloadNextChunk(pkRESULT &pkResult, DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS &persistResult);
    
    /**
     * Move to the next chunk in the stream
     * @return The result of the SSPK operation
     */
    pkRESULT moveNext();
    
private:
        
    /// Internal structure to handle ContentDownloader callback functionality
    class DownloadCallbackHandler : public ScopedEventListenerRegistration<PublicationInterface, ScopedEventInheritanceTarget<PublicationInterface> > 
    {
    public:
    
        /**
         * Constructor
         * @param abrBridge The owning AbrBridge
         * @param contentDownloader The content downloader to register with
         * @param bitrate The bitrate being downloaded
         * @param sourceUrl The source url of the chunk
         * @param localUrl The local url for persistence
         * @param chunkTime The start time of the chunk (in manifest timescale)
         */
        DownloadCallbackHandler(AbrBridgeSmoothStreamDownload &abrBridge, 
                                ContentDownloader &contentDownloader,
                                const std::string &bitrate, 
                                const std::string &sourceUrl, 
                                const std::string localUrl,
                                const int64_t chunkTime);
        
    private:
    
        /**
         * @see {PublicationInterface::handlePublicationOfChunk}
         */
        virtual void handlePublicationOfChunk(porting::shared_ptr<Chunk> chunk);

        /// The owning AbrBridge
        AbrBridgeSmoothStreamDownload &m_abrBridge; 
        
        /// The bitrate being downloaded
        std::string m_bitrate;
        
        /// The url being downloaded
        std::string m_sourceUrl;
        
        /// The local url for persistence
        std::string m_localUrl;
    
        /// The start time of the chunk (in manifest timescale)
        const int64_t m_chunkTime;  
    };

    /// A reference to the owning AbrBridge object
    AbrBridgeSmoothStreamDownload &m_abrBridge;
    
    /// The stream I am responsible for downloading
    AutoRefPtr<IManifestStream> m_stream;
    
    /// The Url specifier for this stream
    std::string m_streamUrl; 
    
    /// The tracks that need to be downloaded
    std::vector<AutoRefPtr<IManifestTrack> > m_tracks;
    
    /// An iterator pointing to the next chunk to be downloaded
    ChunkIterator m_iterChunk;
    
    /// The total number of chunks in this stream
    int64_t m_chunkCount;
    
    /// The number that have been downloaded
    int64_t m_chunksDownloaded;
    
    /// The content downloader in use
    ContentDownloader &m_contentDownloader;
            
    /// A string to indicate the chunk class (Fragments or KeyFrames)
    const std::string m_chunkClass;
};

}   //namespace legacy_abr

#endif /*STREAMDOWNLOADER_H_*/
