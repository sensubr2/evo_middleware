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

#ifndef ABRBRIDGESMOOTHSTREAMDOWNLOAD_H_
#define ABRBRIDGESMOOTHSTREAMDOWNLOAD_H_

#include "ABRBridgeSmoothStream.h"
#include "ContentDownloader.h"

namespace legacy_abr {

class AbrBridgeSmoothStreamDownload : public AbrBridgeSmoothStream {

public:

    /**
     * Constructs a new ABR bridge.
     * @param callbacks The library callbacks to use.
     * @param config A structure containing the session configuration parameters
     */
    AbrBridgeSmoothStreamDownload(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config);

    /**
     * Stop the ABR library.
     */
    virtual ~AbrBridgeSmoothStreamDownload();

    /**
     * Accessor - return the base uri of the manifest
     * @return The base uri of the manifest
     */
    std::string getBaseUri();
    
    /**
     * Concatenate forward slash and m_manifestName to m_baseUri to get the full manifest uri.
     * @return The manifest uri
     */
    std::string getManifestUri();

    /**
     * Return a copy of the download progress stats
     * @return A copy of the download progress stats
     */
    DEPRECATED_ABR_DOWNLOAD_PROGRESS getDownloadProgress();

    /**
     * Stop the download session
     * @param stopMode A bitmask describing the stop mode type.
     */
    virtual void stop(const int stopMode);

    /**
     * Called to trigger the download process
     */
    virtual void start();

    /**
     * The actual download function to run on the worker thread
     */
    void doDownload();

    /**
     * Set the URI source of the next asset to play after the current one has
     * finished playback.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @param flushBuffer A flag to indicate if we should flush the ABR buffer or not.
     */
    virtual void setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer);

    /**
     * Call-forward to allow StreamDownload class access to persistfUllSegment API
     * @param[in] data The actual segment data
     * @param[in] dataLength The length of data
     * @param[in] chunkInfo A structure containing information about a chunk retrieved from a remote server
     * @param[in,out] segmentInfo A structure containing info about the segment. On return it contains info about the stored segment
     * @param[in] downloadProgress A structure containing information about the progression of the download
     * @return A value indicating success
     */
    DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS persistSegment(const unsigned char *data, const unsigned long dataLength, const DEPRECATED_ABR_CHUNK_INFO *chunkInfo, DEPRECATED_ABR_SEGMENT_INFO *segmentInfo, DEPRECATED_ABR_DOWNLOAD_PROGRESS *downloadProgress);

    /**
     * Increment my internal download progress structure
     * @param acquiredDurationMs The currently acquired duration (across all streams) in ms
     */
    void incrementDownloadProgress(unsigned int acquiredDurationMs);

    /**
     * Return the total duration of the asset
     * @return The total duration of the asset
     */
    int64_t getAssetDurationMs();

    /**
     * Query the stop flag to see if we should continue with the download
     * @return A flag indicating that it is ok to continue
     */
    bool shouldContinue() const;

private:

    /* Nested functor class executed by the bridge's thread to trigger the downlload process. */
    class DoDownload : public WorkFunctor {
    public:
        /* Constructor. */
        DoDownload(AbrBridgeSmoothStreamDownload * pBridge) : m_pBridge(pBridge) {};

        /* Function call operator. */
        void operator()();
    private:
        AbrBridgeSmoothStreamDownload *m_pBridge;
    };

    /**
	 * A minimal timeout policy class for use with content downloader
	 */
	class DownloadTimeoutPolicy : public TimeoutPolicy {
	private:
        // 10 second timeout - 5 * chunk duration
        static const int ms_smoothStreamDownloadTimeoutMs = 10000;
    public:
        /* Constructor */
        DownloadTimeoutPolicy() {};
        /* Check whether a timeout is needed for this download - will trigger a timeout if no content has been transferred */
	    bool isTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const unsigned long expectedTransferSize, const DurationMs totalTimeout, const SegmentCount &);
        /* Other stuff */
	    virtual DurationMs getDownloadTimeout() { return ms_smoothStreamDownloadTimeoutMs; }
	    virtual DurationMs getUpdatedDownloadTimeout(const DurationMs) const { return ms_smoothStreamDownloadTimeoutMs; }
	    virtual void setWasEarlyTimeout() {}
	    virtual bool wasEarlyTimeout() const { return false; }
	    virtual DurationMs getBufferDuration() const { return 0; }
        virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier) {}
	};

    /// The base uri of the manifest
    std::string m_baseUri;
    
    /// The manifest filename
    std::string m_manifestName;

    /// Minimal timeout policy to enable use of content downlaoder
    DownloadTimeoutPolicy m_timeoutPolicy;

    /// The content downloader to use for downloading content for this session.
    ContentDownloader m_contentDownloader;

    /// The download progress stats
    DEPRECATED_ABR_DOWNLOAD_PROGRESS m_downloadProgress;

    /// A record of the start time of the session
    Primitive<AbsoluteTimeValue> m_startTimeMs;

    /// The duration of the asset acquired at the beginning of the session
    Primitive<AbsoluteTimeValue> m_acquiredDurationAtStartMs;

    /// A flag to indicate that we should stop
    Primitive<bool, false> m_stop;
};



} // namespace legacy_abr

#endif /*ABRBRIDGESMOOTHSTREAMDOWNLOAD_H_*/
