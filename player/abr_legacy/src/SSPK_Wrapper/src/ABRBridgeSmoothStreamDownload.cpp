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

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355)
#endif

#include "ABRBridgeSmoothStreamDownload.h"
#include "ABR_legacy.h"
#include "StreamDownloader.h"
#include "Chunk.h"


namespace legacy_abr {

extern AbrBridgeBase *CreateAbrBridgeSmoothStreamDownload(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config)
{
    return static_cast<AbrBridgeBase*>(new AbrBridgeSmoothStreamDownload(callbacks, config));
}


AbrBridgeSmoothStreamDownload::AbrBridgeSmoothStreamDownload(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config) :
    AbrBridgeSmoothStream(callbacks, config),
    m_contentDownloader(this, *this, m_systemCounter, config._maximumMemoryPoolSize, 0, m_timeoutPolicy, config._maxConsecutiveRedirections) {
    m_contentDownloader.setUrlBuilder(UrlBuilderFactory::CreateUrlBuilder(NULL));
};

AbrBridgeSmoothStreamDownload::~AbrBridgeSmoothStreamDownload() {
}

std::string AbrBridgeSmoothStreamDownload::getBaseUri() {
    return m_baseUri;
}

std::string AbrBridgeSmoothStreamDownload::getManifestUri() {
    return m_baseUri + "/" + m_manifestName;
}

DEPRECATED_ABR_DOWNLOAD_PROGRESS AbrBridgeSmoothStreamDownload::getDownloadProgress() {
    return m_downloadProgress;
}

void AbrBridgeSmoothStreamDownload::stop(const int stopMode) {

    // Signal to the worker thread that it should stop
    // There is no need to protect this flag since it is only written here
    m_stop = true;

    // Cancel any current download - this matches the behaviour of AbrBridgeNDS
    // when the BufferReceiver thread is shutdown
    m_contentDownloader.abort();

    AbrBridgeSmoothStream::stop(stopMode);
}

void AbrBridgeSmoothStreamDownload::start() {

    // Make sure our stop flag is initialised
    m_stop = false;

    // DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED status is expected from SSPK when the source URI is set,
    // and so this is the status we need to wait for to send the delivery mode change notification.
    porting::shared_ptr<WorkFunctor> deliveryModeChangeFunctor(new DoDeliveryModeChangeNotification(this, DEPRECATED_ABR_DELIVERY_MODE_DELIVERING, DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED));
    m_thread->post(deliveryModeChangeFunctor);

    // Kick off the download process on the worker thread
    porting::shared_ptr<WorkFunctor> doDownloadfunctor(new DoDownload(this));
    m_thread->post(doDownloadfunctor);
}

void AbrBridgeSmoothStreamDownload::doDownload() {

    LOG_MILESTONE("Starting download");

    //A little enum to define what callback should be made at the end of all this
    enum AppropriateCallback {
        NO_CALLBACK,
        END_OF_CONTENT,
        DOWNLOAD_FAILED
    } makeCallback(END_OF_CONTENT);

    // Record the start time of this session for download stats
    m_startTimeMs = m_systemCounter.get(true);

    // initialise my download progress structure
    memset(&m_downloadProgress, 0, sizeof(DEPRECATED_ABR_DOWNLOAD_PROGRESS));
    int64_t assetDurationMs = convertToMs(m_manifest->Duration());
    m_downloadProgress._totalDurationMs = assetDurationMs;

    // Get a vector of all selected streams
    std::vector< AutoRefPtr<IManifestStream> > streams;
    m_manifest->GetSelectedStreams( &streams );

    // Setup a list of StreamDownloaders to do the downloading for us
    std::list<StreamDownloader> streamDownloaders;
    for (std::vector< AutoRefPtr<IManifestStream> >::iterator itStream = streams.begin(); itStream != streams.end(); ++itStream) {

        std::string chunkClass = AbrBridgeSmoothStream::ms_CHUNK_CLASS_FRAGMENTS;
        while (!chunkClass.empty()) {

            // Create a StreamDownloader and seek to the correct download timepoint
            StreamDownloader streamDownloader(*this, *itStream, m_contentDownloader, chunkClass);
            streamDownloader.seekToTime(m_pendingSeekPositionMs);

            // Logging
            streamDownloader.logStreamDetails();

            // Add it to the list
            streamDownloaders.push_back(streamDownloader);

            // Initialise the downloadprogress structure with the object counts
            m_downloadProgress._totalObjectsCount += streamDownloader.getTotalObjectCount();
            m_downloadProgress._acquiredObjectsCount += streamDownloader.getTotalObjectsDownloaded();

            // If this is a video stream we need to create an additional StreamDownloader
            // to download any KeyFrame track that is available
            std::wstring type;
            (*itStream)->GetAttribute(L"Type", &type);
            if (chunkClass == AbrBridgeSmoothStream::ms_CHUNK_CLASS_FRAGMENTS && type == L"video") {
                chunkClass = AbrBridgeSmoothStream::ms_CHUNK_CLASS_KEYFRAMES;
            } else {
                chunkClass = "";
            }
        }
    }

    // Work out a value for my acquired duration
    double acquiredDuration = static_cast<double>(m_downloadProgress._totalDurationMs) *
                              static_cast<double>(m_downloadProgress._acquiredObjectsCount) /
                              static_cast<double>(m_downloadProgress._totalObjectsCount);
    m_acquiredDurationAtStartMs = static_cast<AbsoluteTimeValue>(acquiredDuration);

    // Initialise the downloadprogress structure with the acquired duration
    m_downloadProgress._acquiredDurationMs = m_acquiredDurationAtStartMs;

    // Keep downloading chunks until there are none left to do
    while (!streamDownloaders.empty()) {

        // Find the next stream to download (by time)
        std::list<StreamDownloader>::iterator iterStreamDownloader = streamDownloaders.begin();
        int64_t lowestTimeMs = porting::numeric_limits<int64_t>::max();
        for (std::list<StreamDownloader>::iterator iter = streamDownloaders.begin(); iter != streamDownloaders.end(); ++iter) {
            int64_t streamTimePointMs = iter->getTimePointMs();
            if (streamTimePointMs < lowestTimeMs) {
                iterStreamDownloader = iter;
                lowestTimeMs = streamTimePointMs;
            }
        }

        // Download the next chunk
        LOG_MESSAGE("Downloading next chunk from stream " + iterStreamDownloader->getStreamName());
        pkRESULT pkResult = pkS_OK;
        DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS persistResult = DEPRECATED_ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        bool success = iterStreamDownloader->downloadNextChunk(pkResult, persistResult);

        // If it downloaded successfully there may be more to come
        if (success) {

            // Update the download stats - we use the lowestTimeMs to ensure that the host app only
            // recognises the acquired duration for which we have all streams
            incrementDownloadProgress(lowestTimeMs);

            // MOve on to the next stream
            pkResult = iterStreamDownloader->moveNext();
            if (pkResult != pkS_OK) {
                success = false;
            }
         }

        // Diagnose any problems...
        if (!success) {

            // When there are no more chunks left in this stream then remove it
            if (pkResult == pkE_NO_MORE_ITEMS) {
                LOG_MILESTONE("Stream " + iterStreamDownloader->getStreamName() + " all downloaded");
                streamDownloaders.erase(iterStreamDownloader);
            } else {

                // For any other state we need to quit the download session
                // Log a cancelled session
                if (m_stop) {
                    LOG_ERROR("Download Session Cancelled.");
                    makeCallback = NO_CALLBACK;
                }

                // Otherwise log an error and flag to make a callback
                else {
                    LOG_ERROR("Stream " + iterStreamDownloader->getStreamName() + " Download failed! Cannot continue.");
                    makeCallback = DOWNLOAD_FAILED;
                }

                // Now clear off all the downloaders
                streamDownloaders.clear();
            }
        }
    }

    //Make the appropriate callback
    switch (makeCallback)
    {
        case NO_CALLBACK :
            break;
        case END_OF_CONTENT :
            handleEndOfData();
            break;
        case DOWNLOAD_FAILED:
            handleStatusNotification(DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION);
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}

void AbrBridgeSmoothStreamDownload::setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer) {

    // Store the base uri to the manifest
    m_baseUri = uri.substr(0, uri.rfind("/"));
    
    // Store the name of the manifest
    m_manifestName = uri.substr(uri.rfind("/") + 1); 

    // Call close on the transport in case we're moving to a new URL...
    m_smoothTransport->Close();
    // Complete any queued operations left over from the old transport
    m_thread->waitUntilDrained();

    // Attempt to read the manifest
    porting::vector<char> document;
    porting::string activeUri; // ignore the active uri for the stream statistics here, we're only interested in active sub channels for HLS right now
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadStatus = m_contentDownloader.readDocument(uri, m_manifestName, "", document, activeUri);

    // If the read was successful...
    if(downloadStatus == DEPRECATED_ABR_DOWNLOAD_COMPLETE) {

        // Persist it - raise a status notification if the persist fails (is this necessary?)
        DEPRECATED_ABR_PERSIST_FULL_MANIFEST_RETURNS persistStatus = persistFullManifest(&(document[0]), document.size(), uri.c_str());
        if (persistStatus == DEPRECATED_ABR_PERSIST_FULL_MANIFEST_SUCCESS) {
            LOG_LOW("Smooth streaming manifest persisted successfully.");
        } else {
            LOG_ERROR("Unable to persist smooth streaming manifest locally.");
            handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST);
        }

        legacy_abr::porting::mutex::scoped_lock l(f_mutexSetSource);
        fp_current_instance = this;

        // Now parse the manifest

        m_nextPosition = seekPosition;
        m_nextPositionMode = positionMode;
        m_smoothTransport->Open(uri, SSPK::SmoothTransportProtocol_Mbr, false);
        m_aSeekIsPending = false;
    }

    // Otherwise log an error and send the appropriate status notification
    else {
        LOG_ERROR("Failed to download smooth streaming manifest. downloadStatus = " +
                  porting::lexical_cast<porting::string>(downloadStatus));
        handleStatusNotification(DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION);
    }
}

DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS AbrBridgeSmoothStreamDownload::persistSegment(
                                        const unsigned char *data,
                                        const unsigned long dataLength,
                                        const DEPRECATED_ABR_CHUNK_INFO *chunkInfo,
                                        DEPRECATED_ABR_SEGMENT_INFO *segmentInfo,
                                        DEPRECATED_ABR_DOWNLOAD_PROGRESS *downloadProgress) {

    return persistFullSegment(data,
                              dataLength,
                              chunkInfo,
                              segmentInfo,
                              downloadProgress);
}

void AbrBridgeSmoothStreamDownload::incrementDownloadProgress(unsigned int acquiredDurationMs) {

    // Another object has been acquired
    m_downloadProgress._acquiredObjectsCount++;

    // Work out the download progress stats:

    // Update the acquired duration
    m_downloadProgress._acquiredDurationMs = acquiredDurationMs;

    // Average acquisition rate
    AbsoluteTimeValue maxValue = porting::numeric_limits<AbsoluteTimeValue>::max();
    AbsoluteTimeValue timeNowMs = m_systemCounter.get(true);
    AbsoluteTimeValue sessionDurationMs = timeNowMs > m_startTimeMs ?
                                          timeNowMs - m_startTimeMs :
                                          maxValue - m_startTimeMs + timeNowMs + 1;

    AbsoluteTimeValue acquiredDurationThisSessionMs = m_downloadProgress._acquiredDurationMs -
                                                      m_acquiredDurationAtStartMs;

    m_downloadProgress._acquisitionRate = (acquiredDurationThisSessionMs * 1000) / sessionDurationMs;
}

int64_t AbrBridgeSmoothStreamDownload::getAssetDurationMs() {
    return convertToMs(m_manifest->Duration());
}

void AbrBridgeSmoothStreamDownload::DoDownload::operator()() {
    m_pBridge->doDownload();
}

bool AbrBridgeSmoothStreamDownload::shouldContinue() const {
    return !m_stop;
}

bool AbrBridgeSmoothStreamDownload::DownloadTimeoutPolicy::isTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const unsigned long expectedTransferSize, const DurationMs totalTimeout, const SegmentCount &) {
    bool shouldTimeout = false;
    // If we've been waiting 10 seconds then this connection is probably dead.
    if (elapsedTransferTime > ms_smoothStreamDownloadTimeoutMs) {
        shouldTimeout = true;
    }
    return shouldTimeout;
}


}	// namespace legacy_abr
