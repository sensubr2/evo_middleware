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
#include "AbrCommon.h"

#include "Chunk.h"
#include "ContentDownloader.h"
#include "DownloadableSegment.h"
#include "BandwidthPolicy.h"
#include "SegmentCount.h"
#include "SubChannel.h"
#include "SystemCounter.h"
// for paramToStr to log pointer addresses of circular buffer
#include "UserCallLogger.h"

namespace legacy_abr {

unsigned int getTotalBufferLength(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry);

ContentDownloader::ContentDownloader(
    DEPRECATED_ABR_SESSION session,
    HttpDownloadCallback &downloadCallback,
    BaseSystemCounter &systemCounter,
    const unsigned long maximumMemoryPoolSize,
    const unsigned long decryptMaximumBlockSize,
    TimeoutPolicy &timeoutPolicy,
    unsigned int maxConsecutiveRedirections) :
    m_downloadCallback(downloadCallback),
    m_decryptMaximumBlockSize(decryptMaximumBlockSize),
    m_httpHandle(m_downloadCallback.createHttpContentDownload(maximumMemoryPoolSize)),
    m_session(session),
    m_systemCounter(systemCounter),
    m_timeoutPolicy(timeoutPolicy),
    m_maxConsecutiveRedirections(maxConsecutiveRedirections) {
}

ContentDownloader::~ContentDownloader() {
    if (DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle)) {
        m_downloadCallback.destroyHttpContentDownload(m_httpHandle);
        m_httpHandle = DEPRECATED_ABR_INVALID_HTTP_HANDLE;
    }
}

void ContentDownloader::setBlockDurationMs(const int blockDurationMs) {
    m_blockDurationMs = blockDurationMs;
}

unsigned int getTotalBufferLength(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry) {
    return entry.buff_length + entry.buff_aux_length;
}

int ContentDownloader::determineDownloadChunkSize(const unsigned int  segmentDivisor,
                                                  const unsigned long estimatedSegmentSize) {
    return m_decryptMaximumBlockSize ?
           porting::min(m_decryptMaximumBlockSize, estimatedSegmentSize / segmentDivisor) :
           estimatedSegmentSize / segmentDivisor;
}

DEPRECATED_ABR_DOWNLOAD_STATUS ContentDownloader::completeNonBlockingTransfer(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                                                   DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry, 
                                                                   const SegmentCount &segmentCount,
                                                                   const unsigned long estimatedSegmentSize,
                                                                   const Chunk::DeliveryStatus deliveryStatus,
                                                                   const SubChannel &subChannel
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                                   , const abr_uint64_t *byteRangeLength
#endif
                                                                   ) {
    ElapsedSystemTimer timer(m_systemCounter);
    DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE contentLength = 0;
    DEPRECATED_ABR_DOWNLOAD_STATUS result = DEPRECATED_ABR_DOWNLOAD_IO_PENDING;

    unsigned int timeoutDivisor = 4;
    
    // Get the response headers and look for the content length...
    {
        const int objectSizeQueryResult = m_downloadCallback.getPendingDownloadCyclicObjectSize(m_httpHandle, &contentLength);
        const DurationMs elapsedTimeMs = timer.elapsed();
        // Retrieve the content length if it was published in the HTTP response.
        if (objectSizeQueryResult <= 0) {
            LOG_MESSAGE("Content length is unknown for this download.");
            // The content length was unknown or an error occurred.
            contentLength = 0;
            // We received a content length.  See if we should timeout.
        } else if (m_timeoutPolicy.isTimeoutRequired(0, elapsedTimeMs, static_cast<unsigned long>(contentLength), m_timeoutPolicy.getUpdatedDownloadTimeout(elapsedTimeMs), segmentCount)) {
            LOG_MESSAGE("Timeout specified after receiving content length.");
            result = DEPRECATED_ABR_DOWNLOAD_TIMEOUT;
            updateDownloadState(NOT_DOWNLOADING);
            m_downloadCallback.cancelDownload(m_httpHandle);
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }

    const DurationMs responseDelay = timer.elapsed();
    // The response headers have been received but the download has yet to 
    // start. Reset the timer to measure content download time.
    timer.restart();

    // Work out the mimimum chunk size we wish to download
    const unsigned int segmentDivisor = 4;
    int downloadChunkSize = determineDownloadChunkSize(segmentDivisor, estimatedSegmentSize);
    
    // Initialise the chunk type and buffer offset
    Chunk::ChunkType chunkType = Chunk::SEGMENT_VIDEO_START;
    // Record the current buffer offset, which will be used to mark the beginning of the chunk on all chunk types except the start
    //  (we will just use the start of the buffer for the start)
    unsigned long bufferOffset = getTotalBufferLength(entry);
    if (bufferOffset != 0 ) {
        LOG_WARNING("Call to AbrDownloadCyclicObject is updating the entry with "+
                    porting::lexical_cast<porting::string>(bufferOffset)+
                    " bytes  when it is supposed to return without any data " +
                    " adjusting buffer offset to 0 to prevent mising data.");

        bufferOffset = 0; // ensure that the first portion always begins at the start of the buffer
    }

    while (result == DEPRECATED_ABR_DOWNLOAD_IO_PENDING) {

        // Calculate a timeout for the next chunk - but cap it
        int timeoutMs = m_timeoutPolicy.getUpdatedDownloadTimeout(timer.elapsed()) / timeoutDivisor;
        if (timeoutMs > m_downloadTimeoutCapMs) {
            timeoutMs = m_downloadTimeoutCapMs;
        }
        
        // Download the next chunk.
        result = m_downloadCallback.continueDownloadCyclicObject(m_httpHandle, 
                                                                 timeoutMs, 
                                                                 downloadChunkSize, 
                                                                 &entry, 
                                                                 &contentLength);
         
        // How much cumulative time has elapsed?
        const DurationMs elapsedTimeMs = timer.elapsed();
        const unsigned int downloadedEntryLength = getTotalBufferLength(entry);

        // Record the observed transfer rate - using cumulative time and content 
        // The 1st chunk may be skewed by latency so only record this if we received a timeout
        if (bufferOffset > 0 || result == DEPRECATED_ABR_DOWNLOAD_TIMEOUT) {
            recordTransferRate(elapsedTimeMs, downloadedEntryLength);
        }
        
        if (timeoutDivisor > 1) {
            --timeoutDivisor;
        }

#ifdef ABR_BYTE_RANGE_SUPPORTED
        if (byteRangeLength != NULL && downloadedEntryLength > *byteRangeLength) {
            LOG_ERROR("We have downloaded more bytes than were requested!");
        }
#endif

        LOG_MESSAGE(
            "Downloading content: " +
            " Received " +
            porting::lexical_cast<porting::string>(getTotalBufferLength(entry)) +
            " of " +
            porting::lexical_cast<porting::string>(contentLength) +
            " bytes, continue returned " +
            porting::lexical_cast<porting::string>(result));

        switch(result) {
            case DEPRECATED_ABR_DOWNLOAD_COMPLETE:
            {                
                // Make sure to publish a MISSING chunk in place of a zero-sized chunk
                Chunk::ChunkType lastChunkType = getTotalBufferLength(entry) > 0 ? Chunk::SEGMENT_VIDEO_END : Chunk::MISSING_VIDEO;
                downloadableSegment->setDownloadTime(responseDelay + timer.elapsed());
                
                // Create and publish the last data chunk of this segment
                createAndPublishChunk(downloadableSegment, 
                                      entry,
                                      bufferOffset,
                                      deliveryStatus, 
                                      lastChunkType,
                                      subChannel);
                break;
            }
            case DEPRECATED_ABR_DOWNLOAD_IO_PENDING:
                
                // Create and publish the data chunk
                if (contentLength > 0) {
                    createAndPublishChunk(downloadableSegment,
                                          entry,
                                          bufferOffset,
                                          deliveryStatus, 
                                          chunkType,
                                          subChannel);
                     
                    // Reset the chunk type to SEGMENT_VIDEO_MIDDLE for the subsequent chunks
                    chunkType = Chunk::SEGMENT_VIDEO_MIDDLE;
                }
                
               //Intentionally fall through to evaluate time-out
            case DEPRECATED_ABR_DOWNLOAD_TIMEOUT:
            
                // For both of these status's we can opt to continue or cancel the current download.
                if (m_timeoutPolicy.isTimeoutRequired(getTotalBufferLength(entry), elapsedTimeMs, static_cast<unsigned long>(contentLength), m_timeoutPolicy.getUpdatedDownloadTimeout(elapsedTimeMs) + elapsedTimeMs, segmentCount)) {
                    LOG_MESSAGE("Timeout policy indicated timeout after download has started.");
                    // The timeout policy indicates we should timeout.
                    updateDownloadState(NOT_DOWNLOADING);
                    m_downloadCallback.cancelDownload(m_httpHandle);
                    if (result != DEPRECATED_ABR_DOWNLOAD_IO_PENDING) {
                        createAndPublishChunk(downloadableSegment,
                                              entry,
                                              bufferOffset,
                                              deliveryStatus,
                                              chunkType,
                                              subChannel);
                    }
                    result = DEPRECATED_ABR_DOWNLOAD_TIMEOUT;
                } else {
                    // Timeout policy indicates we shouldn't timeout.
                    result = DEPRECATED_ABR_DOWNLOAD_IO_PENDING;
                }
                break;
            case DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE:
            case DEPRECATED_ABR_DOWNLOAD_CANCELLED:
            case DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND:
            case DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED:
            case DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE:
            case DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY:
            case DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI:
            case DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR:
            case DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR:
            case DEPRECATED_ABR_DOWNLOAD_REDIRECTED:
            case DEPRECATED_ABR_DOWNLOAD_SERVER_ERROR:
            default: // default case required for MISRA compliance - check for new enum values that should have different handling
                // For all these return values, we shall consider the download ended. But we don't want the segment progress in the preprocessor,
                // so the type will be SEGMENT_VIDEO_MIDDLE.
                // If some content has been received (even if we have received an error status) we will 
                // want to create a chunk for it so that the memory can be freed when the downloadable
                // segment is destroyed.
                createAndPublishChunk(downloadableSegment,
                                      entry,
                                      bufferOffset,
                                      deliveryStatus,
                                      Chunk::SEGMENT_VIDEO_MIDDLE,
                                      subChannel);
                break;
        }
        bufferOffset = getTotalBufferLength(entry);
    }
    return result;
}

DEPRECATED_ABR_DOWNLOAD_STATUS ContentDownloader::downloadSmoothStreamChunk(const porting::string &chunkAbsoluteUrl, const porting::string &chunkRelativeUrl, const porting::string &manifestUrl, const unsigned long estimatedSegmentSize) {

    // Dummy subchannel
    SubChannel subChannel;
    
    // Dummy decryption key
    crypt::InitializationVector emptyIv;
    porting::shared_ptr<crypt::DecryptionKey> unknownDecryptionKey(new crypt::DecryptionKey(
                                                    crypt::ENCRYPTION_METHOD_UNKNOWN, 
                                                    Uri(""), 
                                                    emptyIv));
         
    // Dummy SegmentCounter
    porting::shared_ptr<SegmentCount> segmentCounter(new SegmentCount(0, 0, 0));
    
    // Segment Parser to satisfy the DS constructore
    porting::shared_ptr<SegmentParserBase> segmentParser;

    // Setup a downloadable segment for use
    ByteRangeUri uriDetails(make_pair(Uri(chunkAbsoluteUrl),Uri(chunkRelativeUrl)));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(
                        m_session,
                        segmentCounter,
                        uriDetails,
                        manifestUrl,
                        0,
                        "", 
                        0,
                        segmentParser,
                        unknownDecryptionKey));

    // Call the regular download
#ifdef ABR_BYTE_RANGE_SUPPORTED
    return downloadSegment(downloadableSegment, segmentCounter, estimatedSegmentSize, Chunk::DOWNLOAD_ONLY, subChannel, uriDetails.getByteRange());
#else
    return downloadSegment(downloadableSegment, segmentCounter, estimatedSegmentSize, Chunk::DOWNLOAD_ONLY, subChannel);
#endif
}


DEPRECATED_ABR_DOWNLOAD_STATUS ContentDownloader::downloadSegment(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                                       porting::shared_ptr<SegmentCount> segmentCount, 
                                                       const unsigned long estimatedSegmentSize,
                                                       const Chunk::DeliveryStatus deliveryStatus,
                                                       const SubChannel &subChannel
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                       , const ByteRange &byteRange
#endif
                                                       ) {

    //Initilialise the return result
    DEPRECATED_ABR_DOWNLOAD_STATUS result = DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    
    if(m_urlBuilder.get()) {

        // Get some info out of the downloadable segment
        const porting::string &path = downloadableSegment->getAbsolutePath();
        const porting::string &relativePath = downloadableSegment->getRelativePath();
        const porting::string &manifestUri = downloadableSegment->getManifestUri();

        // Set the download callbacks on the downloadable segment so it can use them 
        // in destruction to free cyclic object data.
        downloadableSegment->setDownloadCallbacks(&m_downloadCallback);

        // Update my state
        updateDownloadState(DOWNLOADING_CHUNK);

        if (DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle)) {
            m_downloadCallback.setRequestTimeout(m_httpHandle, m_timeoutPolicy.getDownloadTimeout());

            // Initialise a circular buffer entry for the host app to populate
            DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY circular_buffer;
            memset(&circular_buffer, 0, sizeof(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY));
            
            porting::string fullUrl;
            porting::string redirectedUrl;
            porting::string tokenisedUrl;

            UrlBuilderStatus urlStatus = getRedirectedUrl(path, relativePath, manifestUri, false, fullUrl, redirectedUrl, tokenisedUrl);
            if (urlStatus == NotReady) {
                LOG_ERROR("An attempt to download was made, but there is insufficient information to build a full URL.");
                result = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
            } else if (urlStatus == StateChanged) {
                LOG_ERROR("An attempt to download was made, but redirection information must be refreshed.");
                result = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
            } else {

                ElapsedSystemTimer timer(m_systemCounter);

                const porting::string firstUrl = tokenisedUrl;
                porting::string urlUsed = tokenisedUrl;
                unsigned int consecutiveRedirections = 0;
                bool completedInNonBlockingTransfer = false;
                do {
                    timer.restart();
                    completedInNonBlockingTransfer = false;

#ifdef ABR_BYTE_RANGE_SUPPORTED
                    if (byteRange.isValid()) {
                        abr_uint64_t byteRangeOffset = byteRange.getOffset();
                        abr_uint64_t byteRangeLength = byteRange.getLength();
                        LOG_MESSAGE("Starting download of " + tokenisedUrl +
                                    "  ByteRange( len:" +
                                    porting::lexical_cast<porting::string>(byteRangeLength) +
                                    " , offset: " +
                                    porting::lexical_cast<porting::string>(byteRangeOffset) + " )");
                        result = m_downloadCallback.downloadCyclicObject(m_httpHandle, tokenisedUrl.c_str(), &circular_buffer, &byteRangeOffset, &byteRangeLength);
                    } else {
                        LOG_MESSAGE("Starting download of " + tokenisedUrl);
                        result = m_downloadCallback.downloadCyclicObject(m_httpHandle, tokenisedUrl.c_str(), &circular_buffer, NULL, NULL);
                    }
#else
                    LOG_MESSAGE("Starting download of " + tokenisedUrl);

                    result = m_downloadCallback.downloadCyclicObject(m_httpHandle, tokenisedUrl.c_str(), &circular_buffer);
#endif

                    //If the HTTP client is using non-blocking I/O then let it complete before continuing.
                    if(result == DEPRECATED_ABR_DOWNLOAD_IO_PENDING) {
                        completedInNonBlockingTransfer = true;

#ifdef ABR_BYTE_RANGE_SUPPORTED
                        if (byteRange.isValid()) {
                            abr_uint64_t byteRangeLength = byteRange.getLength();
                            result = completeNonBlockingTransfer(downloadableSegment,
                                circular_buffer,
                                *segmentCount,
                                estimatedSegmentSize,
                                deliveryStatus,
                                subChannel,
                                &byteRangeLength);
                        } else {
                            result = completeNonBlockingTransfer(downloadableSegment,
                                circular_buffer,
                                *segmentCount,
                                estimatedSegmentSize,
                                deliveryStatus,
                                subChannel,
                                NULL);
                        }
#else
                        result = completeNonBlockingTransfer(downloadableSegment,
                            circular_buffer,
                            *segmentCount,
                            estimatedSegmentSize,
                            deliveryStatus,
                            subChannel);
#endif
                        // this gets complicated if we move the non-blocking I/O completion out of this function
                    }
                    // check if there was a redirect and then retry
                    if(result == DEPRECATED_ABR_DOWNLOAD_REDIRECTED) {
                        porting::string newLocation;
                        if(handleRedirectionResponse(urlUsed, newLocation)) {
                            urlUsed = newLocation;
                            m_urlBuilder->appendQueryString(urlUsed, tokenisedUrl);
                            consecutiveRedirections++;
                        } else {
                            LOG_ERROR("Requested to redirect but failed to determine new location");
                            consecutiveRedirections = m_maxConsecutiveRedirections;
                        }
                    }
                } while(result == DEPRECATED_ABR_DOWNLOAD_REDIRECTED && consecutiveRedirections <= m_maxConsecutiveRedirections);

                // check if we have to handle the response or if it was already handled
                if (consecutiveRedirections >= m_maxConsecutiveRedirections) {
                    m_urlBuilder->handleHttpErrorStatusCode(fullUrl, 307);
                } 
                if(!completedInNonBlockingTransfer) {
                    
                    if (result != DEPRECATED_ABR_DOWNLOAD_SERVER_ERROR) {

                        // Record the transfer time if relevant
                        unsigned int segmentSize = getTotalBufferLength(circular_buffer);
                        if (segmentSize > 0 || result == DEPRECATED_ABR_DOWNLOAD_TIMEOUT) {
                            recordTransferRate(timer.elapsed(), segmentSize);
                        }

                        downloadableSegment->setDownloadTime(timer.elapsed());

                        // If the whole segment arrived in one go...
                        if (result == DEPRECATED_ABR_DOWNLOAD_COMPLETE) {

                            // Publish a corresponding chunk
                            Chunk::ChunkType chunkType = segmentSize > 0 ? Chunk::SEGMENT_VIDEO_END : Chunk::MISSING_VIDEO;
                            createAndPublishChunk(downloadableSegment, 
                                circular_buffer,
                                0, 
                                deliveryStatus, 
                                chunkType,
                                subChannel);
                        }
                    }
                }
#ifdef ABR_ENABLE_LOGGING
                porting::string messageRedirected;
                if (urlUsed != firstUrl) {
                    porting::string redirected = " (redirected from ";
                    messageRedirected = redirected + firstUrl + " )";
                }
#endif

                switch (result) {
                case DEPRECATED_ABR_DOWNLOAD_COMPLETE:
                    if (circular_buffer.buff_length + circular_buffer.buff_aux_length == 0) {
                        LOG_MESSAGE("0 byte file whilst downloading " + urlUsed + messageRedirected);
                    }
                    break;
                case DEPRECATED_ABR_DOWNLOAD_SERVER_ERROR:
                    m_urlBuilder->handleHttpErrorStatusCode(urlUsed, 500);
                    LOG_MESSAGE("Received a ABR_DOWNLOAD_SERVER_ERROR while downloading " + urlUsed + messageRedirected);
                    break;
                case DEPRECATED_ABR_DOWNLOAD_CANCELLED:
                    LOG_MESSAGE("Cancelled download of " + urlUsed + messageRedirected);
                    break;
                default:
                    LOG_WARNING("Failed to download " + urlUsed + messageRedirected + ", return val " + porting::lexical_cast<porting::string>(result));
                    break;
                }
            }
        } else {
            LOG_ERROR("An attempt to download was made, but the application has provided an invalid HTTP client handle");
        }

        updateDownloadState(NOT_DOWNLOADING);

    } else {
        LOG_ERROR("No Url Builder available for download");
        result = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
    }
    return result;
}

void ContentDownloader::abort() {
    porting::mutex::scoped_lock lock(m_stateLock);
    if(DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle) && m_downloadState != NOT_DOWNLOADING) {
        m_downloadState = NOT_DOWNLOADING;
        m_downloadCallback.cancelDownload(m_httpHandle);
    }
}

void ContentDownloader::abortSegmentDownload() {
    porting::mutex::scoped_lock lock(m_stateLock);
    if(DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle) && m_downloadState == DOWNLOADING_CHUNK) {
        m_downloadState = NOT_DOWNLOADING;
        m_downloadCallback.cancelDownload(m_httpHandle);
    }
}

void ContentDownloader::updateDownloadState(const DownloadState newState) {
    porting::mutex::scoped_lock lock(m_stateLock);
    m_downloadState = newState;
}

void ContentDownloader::createAndPublishChunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                              DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry,
                                              const unsigned int bufferOffset,
                                              const Chunk::DeliveryStatus deliveryStatus,
                                              Chunk::ChunkType chunkType,
                                              const SubChannel &subChannel) {

    // Log the cyclic-buffer-entry supplied by the host app
    LOG_LOW("createAndPublishChunk: segmentID: " +
              porting::lexical_cast<porting::string>(downloadableSegment->getSegmentId()) +
              " chunkType: " +
              porting::lexical_cast<porting::string>(chunkType) +
              " cyclicBuf: " +
              ((entry.p_buff)?paramToStr(entry.p_buff):"null")+ " " +
              porting::lexical_cast<porting::string>(entry.buff_length) + " " +
              ((entry.p_buff_aux)?paramToStr(entry.p_buff_aux):"null")+ " " +
              porting::lexical_cast<porting::string>(entry.buff_aux_length));
              
    // Defense against a bad cyclic buffer entry
    if (entry.p_buff == 0 && entry.buff_length > 0) {
        LOG_ERROR("Cyclic buffer has NULL p_buff but non-zero buff_length - publishing missing chunk");
        entry.buff_length = 0;
        chunkType = Chunk::MISSING_VIDEO;
    }
    if (entry.p_buff_aux == 0 && entry.buff_aux_length > 0) {
        LOG_ERROR("Cyclic buffer has NULL p_buff_aux but non-zero buff_aux_length");
        entry.buff_aux_length = 0;
    }

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    if(DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle) && chunkType == Chunk::SEGMENT_VIDEO_END) {
        const char* x_bitrate = NULL;
        if(m_downloadCallback.getResponseHeader(m_httpHandle, "X-Bitrate", &x_bitrate) == DEPRECATED_ABR_HEADER_PRESENT) {
            porting::string bitrateStr(x_bitrate);
            BitsPerSecond bitrate = porting::lexical_cast<int>(bitrateStr);
            if(bitrate > 0) {
                LOG_MESSAGE("Updating labelled bitrate to " + bitrateStr + " from X-Bitrate header");
                downloadableSegment->updateLabelledBitrateAsBitsPerSecond(bitrate);
            }
        }
    }
#endif

    // Create a matching chunk
    porting::shared_ptr<Chunk> chunk;
    
    if (chunkType == Chunk::MISSING_VIDEO) {
        chunk.reset(new Chunk(downloadableSegment,
                              chunkType, 
                              deliveryStatus));
    } else {
        chunk.reset(new Chunk(downloadableSegment, 
                              chunkType,
                              deliveryStatus, 
                              entry, 
                              bufferOffset,
                              subChannel.getObservedBitrate()));
    }

    if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
        LOG_MESSAGE("Dropping empty download chunk");
    } else {
        // Publish the chunk for pre-processing
        fireEvent(&PublicationInterface::handlePublicationOfChunk, porting::ref(chunk));
    }
}

void ContentDownloader::recordTransferRate(DurationMs elapsedTimeMs, const porting::int64_t receivedDataBytes) {
    
    // Avoid divide by zero - So everything takes at least a ms
    if (elapsedTimeMs < 1) {
        elapsedTimeMs = 1;
    }
    
    const BitsPerSecond transferRateBps = (receivedDataBytes * 8 * 1000) / elapsedTimeMs;
    m_timeoutPolicy.setObservedTransferRate(transferRateBps, elapsedTimeMs, 0);
}

UrlBuilderStatus ContentDownloader::getRedirectedUrl(const porting::string &fullPath, const porting::string &relativePath, const porting::string &parentPath, const bool isPlaylist, porting::string& fullUrl, porting::string& redirectedUrl, porting::string& tokenisedUrl) {
   porting::string fullParentUrl;
   // add any base url to path we have
   UrlBuilderStatus urlStatus = m_urlBuilder->prependBaseUrl(fullPath, fullUrl);
   if(urlStatus == Ok) {
       if(!parentPath.empty()) { // no need to add a base url if we have no parent
            urlStatus = m_urlBuilder->prependBaseUrl(parentPath, fullParentUrl);
       }
        if(urlStatus == Ok) {
            redirectedUrl = m_urlBuilder->getRedirectedUrl(fullUrl, fullParentUrl, relativePath, isPlaylist);
            m_urlBuilder->appendQueryString(redirectedUrl, tokenisedUrl);
        }
   }
   return urlStatus;
}

bool ContentDownloader::handleRedirectionResponse(const porting::string &requestedUrl, porting::string &newUrl) {
    bool result = false;
    newUrl.clear();
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    const char *headerLocation = NULL; 
    DEPRECATED_ABR_HEADER_PARSE_STATUS headerStatus = m_downloadCallback.getResponseHeader(m_httpHandle, "Location", &headerLocation);
    if(headerStatus == DEPRECATED_ABR_HEADER_PRESENT) {
        porting::string newLocation(headerLocation);
        if(newLocation.find("://") == porting::string::npos) { // can't find a scheme/authority separator, probably relative redirect
            porting::string originalRedirect = newLocation;
            if(newLocation[0] == '/') { // redirect is relative to original host
                // find first slash after the scheme/authority separator in the original url
                porting::string::size_type host = requestedUrl.find('/', requestedUrl.find("://")+3);
                // cut off url after host and attach new location
                newLocation = requestedUrl.substr(0, host) + newLocation;
            } else {
                // redirection is relative to url location (can this happen?)
                porting::string::size_type lastSlash = requestedUrl.find_last_of("/");
                // cut off url filename and attach new location
                newLocation = requestedUrl.substr(0, lastSlash+1) + newLocation;
            }
            LOG_MILESTONE("Requested to redirect from " + requestedUrl + " to " + originalRedirect + " now using " + newLocation);
        } else {
            LOG_MILESTONE("Requested to redirect from " + requestedUrl + " to " + newLocation);
        }
        newUrl = newLocation;
        result = true;
    }
#else 
    // I wish header parsing was available now, HTTP client should not have given us the redirection status
    LOG_ERROR("Requested to redirect but Header Parsing is not implemented");
#endif
    return result;
}

DEPRECATED_ABR_DOWNLOAD_STATUS ContentDownloader::readDocument(const porting::string &fullPath, const porting::string &relativePath, const porting::string &parentPath, porting::vector<char> &document, porting::string &activeUri, int dowloadTimeoutMs) {
    DEPRECATED_ABR_DOWNLOAD_STATUS status = DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE;

    // setting the activeUri parameter to default to the full path of the requested document, in case no re-direction happens below.
    activeUri = fullPath;

    if(m_urlBuilder.get()) {
        porting::string fullUrl;
        porting::string redirectedUrl;
        porting::string tokenisedUrl;

        UrlBuilderStatus urlStatus = getRedirectedUrl(fullPath, relativePath, parentPath, true, fullUrl, redirectedUrl, tokenisedUrl);
        if(urlStatus == NotReady) {
            LOG_ERROR("UrlBuilder waiting for update");
            status = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
        } else if(urlStatus == StateChanged) {
            LOG_ERROR("UrlBuilder state changed before download attempt");
            status = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
        } else {

            updateDownloadState(DOWNLOADING_POINTER_FILE);

            if(DEPRECATED_ABR_IS_VALID_HTTP_HANDLE(m_httpHandle)) {
                LOG_MESSAGE("Starting download of " + tokenisedUrl);

                m_downloadCallback.setRequestTimeout(m_httpHandle, dowloadTimeoutMs);

                char* objectData = 0;
                unsigned long objectDataLength = 0;
                status = static_cast<DEPRECATED_ABR_DOWNLOAD_STATUS>(m_downloadCallback.downloadObject(m_httpHandle, tokenisedUrl.c_str(), &objectData, &objectDataLength));

                if (status == DEPRECATED_ABR_DOWNLOAD_COMPLETE && objectDataLength > 0) {
                    document.assign(objectData, objectData + objectDataLength);
                } else {
                    document.clear();
                }

                activeUri = redirectedUrl;
                unsigned int consecutiveRedirections = 0;

                while (status == DEPRECATED_ABR_DOWNLOAD_REDIRECTED && consecutiveRedirections <= m_maxConsecutiveRedirections) {
                    porting::string newLocation;
                    if(handleRedirectionResponse(activeUri, newLocation)) {
                        activeUri = newLocation; // saving this to use in the handleHttpErrorStatusCode call
                        m_urlBuilder->appendQueryString(newLocation, tokenisedUrl);
                        LOG_MESSAGE("Starting download of " + tokenisedUrl);
                        status = static_cast<DEPRECATED_ABR_DOWNLOAD_STATUS>(m_downloadCallback.downloadObject(m_httpHandle, tokenisedUrl.c_str(), &objectData, &objectDataLength));

                        if (status == DEPRECATED_ABR_DOWNLOAD_COMPLETE && objectDataLength > 0) {
                            document.assign(objectData, objectData + objectDataLength);
                        } else {
                            document.clear();
                        }
                        consecutiveRedirections++;
                    } else {
                        LOG_ERROR("Requested to redirect but failed to determine new location");
                        consecutiveRedirections = m_maxConsecutiveRedirections;
                        document.clear();
                    }
                }
                if (consecutiveRedirections >= m_maxConsecutiveRedirections) {
                    m_urlBuilder->handleHttpErrorStatusCode(fullUrl, 307);
                } else {
                    if (consecutiveRedirections > 0) {
                        // record final redirection location
                        m_urlBuilder->setRedirectionDetails(fullUrl, activeUri);
                    }
                }

                if (status == DEPRECATED_ABR_DOWNLOAD_SERVER_ERROR) {
                    m_urlBuilder->handleHttpErrorStatusCode(activeUri, 500);
                }

                if (status == DEPRECATED_ABR_DOWNLOAD_COMPLETE) {
                    m_downloadCallback.freeObjectData(objectData);
                }

                if (status == DEPRECATED_ABR_DOWNLOAD_TIMEOUT) {
                    m_downloadCallback.cancelDownload(m_httpHandle);
                }
            } else {
                document.clear();
                LOG_ERROR("An attempt to download was made but the application has provided an invalid HTTP client handle");
            }

            updateDownloadState(NOT_DOWNLOADING);
        }
    } else {
        LOG_ERROR("No UrlBuilder available for download");
        status = DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY;
    }

    return status;
}

void ContentDownloader::clearRedirectionDetails(const porting::string &fullUrl) {
    if(m_urlBuilder.get()) {
        porting::string url;
        if(m_urlBuilder->prependBaseUrl(fullUrl, url) != NotReady) {
            m_urlBuilder->setRedirectionDetails(url, "");
        }
    }
}

void ContentDownloader::setUrlBuilder(UrlBuilder* urlBuilder) {
    m_urlBuilder.reset(urlBuilder);
}

void ContentDownloader::resetUrlBuilder() {
    if(m_urlBuilder.get()) {
        m_urlBuilder->clearMap();
    }
}

}

