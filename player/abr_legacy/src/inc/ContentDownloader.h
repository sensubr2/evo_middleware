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
#ifndef CONTENT_DOWNLOADER_H
#define CONTENT_DOWNLOADER_H

#include "ConsumerCallback.h"
#include "Chunk.h"
#include "HttpContentDownload_legacy.h"
#include "TimeoutPolicy.h"
#include "TSPacket.h"
#include "PublicationInterface.h"
#include "EventListenable.h"
#include "UrlBuilder.h"
#include "ByteRangeUri.h"

namespace legacy_abr {

class DownloadableSegment;
class BaseSystemCounter;
class SubChannel;


/**
 * Downloads content from a remote server.  Provides an encapsulated C++
 * interface to the HttpContentDownload C interface implemented by the client.
 */
struct ContentDownloader : public EventListenable<PublicationInterface> {
    /**
     * Constructor.
     * @param session The ABR session associated with this downloader.
     * @param downloadCallback The interface to use for download callback requests.
     * @param systemCounter The system counter instance for this session.
     * @param maximumMemoryPoolSize The maximum size of the memory pool to pass to the create http session call.
     * @param decryptMaximumBlockSize The maximum data block size the decryptor can handle
     * @param timeoutPolicy The policy to use for making decisions for timeouts.
     */
    ContentDownloader(
        DEPRECATED_ABR_SESSION session,
        HttpDownloadCallback &downloadCallback,
        BaseSystemCounter &systemCounter,
        const unsigned long maximumMemoryPoolSize,
        const unsigned long decryptMaximumBlockSize,
        TimeoutPolicy &timeoutPolicy,
        unsigned int maxConsecutiveRedirections);

    /**
     * Destructor.
     */
    ~ContentDownloader();
    
	/**
	 * Sets the duration of a chunk in milliseconds.
	 * @param blockDurationMs The estimated duration of a chunk in milliseconds.
	 */
	void setBlockDurationMs(const int blockDurationMs);
	
    /**
     * Download the requested smooth stream chunk (download only - not for playback)
     * @param chunkAbsoluteUrl The Url of the chunk to be downloaded
     * @param chunkRelativeUrl The Url of the chunk to be downloaded
     * @param manifestUrl The url of the manifest. Needed to pass into DownloadableSegment's constructor.
     * @param estimatedSegmentSize Estimate of segment size at current bitratepolicy.
     * @return The result of the download.
     */
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadSmoothStreamChunk(const porting::string &chunkAbsoluteUrl, const porting::string &chunkRelativeUrl, const porting::string &manifestUrl, const unsigned long estimatedSegmentSize);
    
#ifdef ABR_BYTE_RANGE_SUPPORTED
    /**
     * Download the requested segment.
     * @param downloadableSegment The segment to download
     * @param segmentCount The current segment counter
     * @param estimatedSegmentSize Estimate of segment size at current bitrate policy.
     * @param deliveryStatus The delivery status to associate with the segment if download is successful.
     * @param subChannel The current subchannel being used
     * @param byteRange A pointer to the byte range of the segment to download. NULL if no byte range is specified.
     * @param IFrameOnly indicates if this media playlist contains the EXT-X-I-FRAME-ONLY tag or not.
     * @param segmentLengthMs The segment's length if the segment is I-FRAME only.
     * @return The result of the download.
     */
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadSegment(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                        porting::shared_ptr<SegmentCount> segmentCount, 
                                        const unsigned long estimatedSegmentSize,
                                        const Chunk::DeliveryStatus deliveryStatus,
                                        const SubChannel &subChannel,
                                        const ByteRange &byteRange);
#else
    /**
     * Download the requested segment.
     * @param downloadableSegment The segment to be downlaoded
     * @param segmentCount The current segment counter
     * @param estimatedSegmentSize Estimate of segment size at current bitratepolicy.
     * @param deliveryStatus The delivery status to associate with the segment if download is successful.
     * @param subChannel The current subchannel being used
     * @return The result of the download.
     */
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadSegment(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                        porting::shared_ptr<SegmentCount> segmentCount, 
                                        const unsigned long estimatedSegmentSize,
                                        const Chunk::DeliveryStatus deliveryStatus,
                                        const SubChannel &subChannel);
#endif

    /**
     * Abort all active downloads.
     */
    void abort();

    /**
     * Abort download of segment
     */
    void abortSegmentDownload();

	/**
	* Default timeout for download of document file
	*/
	static const int ABR_PTR_FILE_TIMEOUT_MS = 10000;
    /**
     * Read a document from the path specified.
     * @param[in] fullPath The path to the document, assuming no redirection.
     * @param[in] relativePath The path to the document that was listed in the parent document.
     * @param[in] parentPath The path to the parent document that references this document (ie master m3u8 for a variant m3u8 or empty).
     * @param[out] document The location to put the document.
     * @param[out] activeUri uri of the requested document.  This will return the uri used to attempt to download the document, this may be the re-directed uri.
     * @param[in] downloadTimeoutMsec timeout for document download.
     * @return The download status of the document retrieval.
     */
    DEPRECATED_ABR_DOWNLOAD_STATUS readDocument(const porting::string &fullPath, const porting::string &relativePath, const porting::string &parentPath, porting::vector<char>& document, porting::string &activeUri, int downloadTimeoutMs = ABR_PTR_FILE_TIMEOUT_MS);

    /**
     * Pass details of the last redirection seen to the UrlBuilder.
     * @param[in] fullUrl The URL of the originally requested object.
     */
    void clearRedirectionDetails(const porting::string &fullUrl);

    /**
     * Use a new UrlBuilder object.
     * ContentDownloader takes ownership of the pointer and will delete it
     * @param[in] urlBuilder UrlBuilder object allocated with new.
     */
    void setUrlBuilder(UrlBuilder* urlBuilder);

    /**
     * Clear the redirection map on the current UrlBuilder
     */
    void resetUrlBuilder();

private:
    enum DownloadState {
        /** The content downloader is not currently downloading anything. */
        NOT_DOWNLOADING,
        /** The content downloader is currently downloading a pointer file. */
        DOWNLOADING_POINTER_FILE,
        /** The content downloader is currently downloading a chunk. */
        DOWNLOADING_CHUNK
    };

    /**
     * Update the current download state of the content downloader.
     * param[in] newState The new download state.
     */
    void updateDownloadState(const DownloadState newState);

    /**
     * Run the transfer.
     * @param[in] downloadableSegment The segment to be downlaoded
     * @param[out] entry The buffer to place the download in.
     * @param[in] segmentCount The current segment counter
     * @param[in] estimatedSegmentSize Estimate of segment size at current bitratepolicy.
     * @param[in] deliveryStatus The delivery requirements for this segment.
     * @param[in] subChannel The current subchannel being used
     */
#ifdef ABR_BYTE_RANGE_SUPPORTED
    /*
     * @param[in] IFrameOnly indicates if there is the EXT-X-I-FRAME-ONLY tag in the media playlist
     * @param[in] byteRangeLength The length of the requested entry. Will be used to check that we do not download more than requested. Can be NULL if a byte range is not set.
     * @param[in] segmentLengthMs The segment length for I-Frame segment defined in #EXTIF tag. It is only used for I-Frame only media playlists.
     */
#endif
    /*
     * @return The download status
     */
    DEPRECATED_ABR_DOWNLOAD_STATUS completeNonBlockingTransfer(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                                    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry, 
                                                    const SegmentCount &segmentCount,
                                                    const unsigned long estimatedSegmentSize,
                                                    const Chunk::DeliveryStatus deliveryStatus,
                                                    const SubChannel &subChannel
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                    , const abr_uint64_t *byteRangeLength
#endif
                                                    );

    /**
     * Calculate the chunk size to be used for downloading
     * @param[in] segmentDivisor The no. of chunks we wish to download segments in
     * @param[in] estimatedSegmentSize Estimate of segment size at current bitratepolicy.
     * @return The chunk size to be used
     */

    int determineDownloadChunkSize(const unsigned int  segmentDivisor,
                                   const unsigned long estimatedSegmentSize);


    /**
     * Create a content chunk and publish to the receiver
     * @param[in] downloadableSegment The segment to be downlaoded
     * @param[in] entry The current circular buffer and underlying TS data for this chunk.
     * @param[in] bufferOffset The offset of this chunk within the buffer
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] chunkType The type of this chunk.
     * @param[in] subChannel The current subchannel being used
     */
    void createAndPublishChunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                               DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry,
                               const unsigned int bufferOffset,
                               const Chunk::DeliveryStatus deliveryStatus,
                               Chunk::ChunkType chunkType,
                               const SubChannel &subChannel);


    /**
     * Record the observed bitrate of the last chunk fetched.
     * @param elapsedTimeMs The time taken to retrieve the chunk in ms
     * @param receivedDataBytes The number of bytes received in the elapsed time
     */
    void recordTransferRate(DurationMs elapsedTimeMs, const porting::int64_t receivedDataBytes);

    /**
     * Uses UrlBuilder to construct full url and applies stored redirection information
     * @param[in] fullPath The path to the document, assuming no redirection.
     * @param[in] relativePath The path to the document that was listed in the parent document.
     * @param[in] parentPath The path to the parent document that references this document (ie master m3u8 for a variant m3u8 or empty).
     * @param[in] isPlaylist Flag to tell UrlBuilder this is a playlist path and redirection information should be updated for any child paths.
     * @param[out] fullUrl Full url to download from before redirection has been applied
     * @param[out] redirectedUrl Full url to download from after redirection has been applied
     * @param[out] tokenisedUrl redirectedUrl after adding token query string
     * @returns UrlBuilder status
     */
    UrlBuilderStatus getRedirectedUrl(const porting::string &fullPath, 
                                      const porting::string &relativePath,
                                      const porting::string &parentPath,
                                      const bool isPlaylist,
                                      porting::string &fullUrl, 
                                      porting::string& redirectedUrl,
                                      porting::string& tokenisedUrl);

    /**
     * Gets Location header from HTTP client after a redirection status and generates new Url
     * @param[in] requestedUrl The URL that gave the redirection response
     * @param[out] newUrl The URL the redirection points to
     * @returns false if the Location header is unavailable
     */
    bool handleRedirectionResponse(const porting::string &requestedUrl, porting::string &newUrl);

    /** Cap on download timeouts */
    static const int m_downloadTimeoutCapMs = 3000;
    
    /** A lock for the current state*/
    porting::mutex m_stateLock;

    /** The current state of the content downloader. */
    Primitive<DownloadState, NOT_DOWNLOADING> m_downloadState;

    /** An interface to use for making download related requests to the client. */
    HttpDownloadCallback &m_downloadCallback;
    
	/** The estimated duration of a chunk in milliseconds. */
	Primitive<int> m_blockDurationMs;
    
    /** The Maximum block size for decryption. */
    const unsigned long m_decryptMaximumBlockSize;
    
    /** The HTTP session handle. */
    DEPRECATED_ABR_HTTP_HANDLE m_httpHandle;
    
    /** The session handle for this ABR session. */
    DEPRECATED_ABR_SESSION m_session;
    
    /** The system counter instance to use for this session. */
    BaseSystemCounter &m_systemCounter;
    
    /** The policy used to govern timeouts */
    TimeoutPolicy &m_timeoutPolicy;

    /*
     * Instance of UrlBuilder class used to store redirection details.
     */
    porting::auto_ptr<UrlBuilder> m_urlBuilder;

    /** A mutex to wait for handleUrlBuilderStateChange notification. */
    porting::mutex m_urlBuilderStateChangeMutex;

    /** A condition to wait for handleUrlBuilderStateChange notification. */
    porting::condition m_urlBuilderStateChangeCondition;

    /** 
     * The maximum number of consecutive redirections allowed. Set in ABR session config. 10 by deafult.
     */
    unsigned int m_maxConsecutiveRedirections;
};

} // namespace abr

#endif
