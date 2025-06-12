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
#ifndef BUFFERRECEIVER_H
#define BUFFERRECEIVER_H

#include "AbrCommon.h"
#include "AbrSessionType.h"
#include "AccessLockedResource.h"
#include "BandwidthPolicy.h"
#include "SegmentCount.h"
#include "ChunkPreprocessor.h"
#include "SegmentRange.h"
#include "ConsumerCallback.h"
#include "ContentDownloader.h"
#include "DeliveryQueue.h"
#include "SyncContext.h"
#include "SyncContextFactory.h"
#include "IndexReadingManager.h"
#include "InterruptibleSleep.h"
#include "PointerFileParser.h"
#include "Primitive.h"
#include "PublicationInterface.h"
#include "ScopedEventListenerRegistration.h"
#include "SeekResponse.h"
#include "SelectedStreamPublishingInterface.h"
#include "StaticPolicy.h"
#include "StatusChangePublisher.h"
#include "StreamStatistics.h"
#include "SystemCounter.h"
#include "ThreadObject.h"
#include "TrickModeConfiguration.h"
#include "ScopedEventListenerRegistration.h"
#include "PublicationInterface.h"
#include "AssetDetail.h"
#include "DashInitSegment.h"
#include "SeekRequest.h"
#include "UrlBuilder.h"
#include "SegmentParserBase.h"
#include "ByteRangeUri.h"

namespace legacy_abr {

/** Forward declaration of delivery mode.  Not used here, but reference held. */
class DeliveryMode;

/// Forward declaration of FileParserBase
class FileParserBase;

namespace deliverer {
class DeliveryClock;
}

namespace network_tests {
    class BufferReceiverInternalStateTest;
}

// Forward declaration, in case we are compiled with -DNeedFunctioPrototypes=1 set
DEPRECATED_ABR_STATUS makeEnumFromHttpCode(const int httpCode);

class BufferReceiver :
    public Allocatable, 
    public ScopedEventListenerRegistration<PublicationInterface, ScopedEventInheritanceTarget<PublicationInterface> >,
    private ThreadObject<BufferReceiver>,
    public ISelectedStreamPublishingInterface
 {
    friend class legacy_abr::network_tests::BufferReceiverInternalStateTest;
public:

    /**
     * Constructs a new buffer receiver.
     * @param session The ABR session associated with this downloader.
     * @param systemCounter The system counter instance to use.
     * @param callback The callback to notify of receiver events.
     * @param bandwidthPolicy The policy to use for bitrate selection.
     * @param contentDownloader The content downloader instance to use.
     * @param chunkPreprocessor The preprocessor to publish downlaoded chunks to.
     * @param deliveryQueue The delivery queue to publish received data to.
     * @param streamStatistics The publication point for receiver statistics.
     * @param deliveryClock The delivery clock being used.
     * @param streamReferencePoint The stream reference point to use for seek.
     * @param deliveryMode The currently configured delivery mode.
     * @param flushContextFactory A factory for creating sync contexts used to signal that flushing is completed.
     * @param abandonContextFactory A factory for creating sync contexts used to signal that abandoning of segments is completed.
     * @param sessionConfig The session configuration parameters
     * @param sleeper The InterruptibleSleep to be used
     * @param supportMultipleStreamDownloads True if downloads from multiple streams should be supported
     */
    BufferReceiver(
        DEPRECATED_ABR_SESSION session,
        BaseSystemCounter &systemCounter,
        ReceiverCallback &callback,
        BaseBandwidthPolicy &bandwidthPolicy,
        ContentDownloader &contentDownloader,
        BaseChunkPreprocessor &chunkPreprocessor,
        BaseDeliveryQueue &deliveryQueue,
        StreamStatistics &streamStatistics,
        deliverer::DeliveryClock &deliveryClock,
        const StreamReferencePoint &streamReferencePoint,
        DeliveryMode &deliveryMode,
        SyncContextFactory &flushContextFactory,
        SyncContextFactory &abandonContextFactory,
        const DEPRECATED_abr_session_config_t &sessionConfig,
        InterruptibleSleepBase& sleeper,
        bool supportMultipleStreamDownloads,
        ChunkSegmenterProvider &segmenterProvider);

    /**
     * Shuts down the receiver and joins the receiver thread.
     */
    virtual ~BufferReceiver();

    /**
     * Thread function.
     */
    void operator()();

    /**
     * Set the current channel URI and position.
     * @param path The URI for the channel.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     * @param sendFlush Flag to indicate if the asset change should flush the deliverer.
     * @param chunkDeliveryMode is NOT_DELIVER or DELIVER
     */
    void setChannel(const porting::string &path,const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, const bool sendFlush, const Chunk::ChunkDeliveryMode& chunkDeliveryMode = Chunk::DELIVER);

    /**
     * Seek to a given position in the stream.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     * @param sendFlush Flag to indicate if the seek should flush the deliverer.
     */
    void seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, const bool sendFlush, const trick_mode::TrickModeConfiguration &trickModeConfiguration);

    /**
     * Return the attained seek position relative to the requested position mode.
     * @param[out] boundaryClipping Enumeration value set to the boundary clipping flag done during the last seek.
     * @return The attained seek position.
     */
    int getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping) const;

    /** 
     * An enumation to control how the current position is retrieved.
     */
    enum getPositionBehaviour {
        WAIT_FOR_SEEK_COMPLETE,
        SKIP_IF_SEEKING,
        PROCESS_IF_SEEKING
    };
    /**
     * Get the current position in the stream.
     * @param positionMode The point in the stream the current position should be relative to.
     * @param behaviour WAIT_FOR_SEEK_COMPLETE will wait until a pending seek request is completed.
     *                  SKIP_IF_SEEKING will not process the position if a seek request is in process.
     *                  PROCESS_IF_SEEKING will process without waiting for a pending seek request to complete.
     * @return The current position in the stream relative to the given position mode.
     */
    int getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode, const getPositionBehaviour behaviour = WAIT_FOR_SEEK_COMPLETE) const;

    /**
     * Start the buffer receiver and begin delivering callbacks.
     */
    void start();

    /**
     * Stop the buffer receiver.
     */
    void shutdown();

    /**
     * A method that can be called from the host app to filter the test subchannels.
     * @param[in] refreshSubchans: A true/false value setting whether the host app wishes to refresh the subchannel list.
     */
    void setDoRefreshSubchans(const bool refreshSubchans);

    /**
     * Move the receiver thread to the waiting for channel change state.
     * @param[in] stopMode A bitfield indicating various options (search for ABR_STOP* in ABR.h)
     */
    SyncContext stop(const int stopMode);

    /**
     * An struct to hold the bounds of the navigation event.
     */
    struct UtcNavigationEventBounds{
        UtcTimeInstant m_start;
        UtcTimeInstant m_end;

        bool isValid(){
            return m_start.isValid() && m_end.isValid();
        }
    };

    /** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
     *
     * @param[in] start The start time beyond which seeking cannot occur.
     * @param[in] end The end time beyond which seeking cannot occur.
     */
    void setSeekBounds(const UtcTimeInstant begin, const UtcTimeInstant end);

    /** Seek to an absolute time.
     *
     * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
     * @param[in] seekTime The time to seek to.
     */
    void seekToDate(const UtcTimeInstant seekTime);

    /** Register a callback, to be called when a particular UTC time has been reached.
     *
     * @param[in] notificationTime The UTC time that the notification should be generated at.
     * @param[in] opaqueData The opaque data that shall be supplied to the callback.
    **/
    int registerUtcNotification(const UtcTimeInstant notificationTime, DEPRECATED_ABR_USER_DATA opaqueData );

    /** Un-register an existing callback from a session.
     *
     * @param[in] notificationHandle The notification handle to remove from the session.
     */
    void unregisterUtcNotification(const int notificationHandle);

    /// @see {ISelectedStreamPublishingInterface::passSelectedStreams}
    virtual void passSelectedStreams(porting::vector<ExtMediaStreamData>& extMediaData);
    
    /// @see {ISelectedStreamPublishingInterface::ptsOutOfSync}
    virtual bool ptsOutOfSync(const porting::string& labelledBitrate, const unsigned long segmentId, const DurationMs offByMs);
    
    /// @see {ISelectedStreamPublishingInterface::triggerStuckNotification}
    virtual void triggerStuckNotification();

    /// @see {ISelectedStreamPublishingInterface::syncedStreamPts}
    virtual void syncedStreamPts(const porting::string& labelledBitrate, const DurationMs offByMs, const DurationMs droppedDuration);

    /// @see {ISelectedStreamPublishingInterface::deliveredPTS}
    virtual void deliveredPTS(const porting::string& labelledBitrate, const legacy_iso13818_1::PCR& pts);

    /**
     *  Updates the BandwidthPolicy's target tuning time if it is set in t EXT-X-START tag.
    **/    
    void updateTargetTuningTime();

    /**
     * Sets the trick mode configuration locally.
     * @param trickModeConfiguration is the trick mode configuration.
     */
    void setTrickModeConfig(const trick_mode::TrickModeConfiguration& trickModeConfiguration);

    /**
     * Gets the trick mode configuration.
     * @param trickModeConfiguration is the trick mode configuration.
     * @return true if the trick mode is enabled. False otherwise.
     */
    bool getTrickModeConfig(trick_mode::TrickModeConfiguration& trickModeConfiguration);

    /**
     * Enable or disable the trick mode option in file parser according to BufferReceiver's trick speed option.
     */
    void setFileParserTrickModeConfig();

protected:

    /** Typedef for lockable asset detail auto pointer. */
    typedef AccessLockedResource<porting::auto_ptr<AssetDetail> > AssetDetailType;

    /** An enumeration to indicate a tuning result. */
    enum TuningResult {
        /** A segment was skipped in the stream. */
        TUNE_SKIPPED_SEGMENT,
        /** A full retune occurred. */
        TUNE_RETUNE,
        /** We are ahead of the live point published by the headend. */
        TUNE_AHEAD_OF_LIVE
    };

    /**
     * Access the ReceiverCallback member
     * @return The ReceiverCallback member
     */
    ReceiverCallback &getReceiverCallback() const;

    /**
     * Access the DelieveryQueue member
     * @return The DelieveryQueue member
     */
    const BaseDeliveryQueue &getDeliveryQueue() const;

    /**
     * Access the SeekPosition member
     * @return The SeekPosition member
     */
    int getSeekPosition() const;

    /**
     * Set the SeekPosition member
     * @param seekPosition The seek position to set to
     */
    void setSeekPosition(int seekPosition);

    /**
     * Access the AssetDetail member
     * @return The AssetDetail member
     */
    const AssetDetailType &getAssetDetail() const;

    /**
     * Access the FileParser member
     * @return The FileParser member
     */
    const porting::shared_ptr<FileParserBase> &getFileParser() const;

    /**
     * Access to m_segmentCount
     * @return m_segmentCount
     */
    const porting::shared_ptr<SegmentCount> &getSegmentCount() const;

    /**
     * Access to m_chunkPreprocessor
     * @return m_chunkPreprocessor
     */
    BaseChunkPreprocessor &getChunkPreprocessor() const;

    /**
     * Access to the SystemCounter
     * @return The system counter
     */
    BaseSystemCounter &getSystemCounter() const;

    /**
     * Return maximumMemoryPoolSize that was set in the session config
     * @return maximum memory pool size that was set in the session config
     */
    unsigned long getMaximumMemoryPoolSize() const;

    /**
     * Parse the pointer file.
     * @param[in] channelPath: A string containing the channel base.
     * @param[in] ptrFile: A string containing the path to the pointer file.
     * @param[in] binaryPtrFile: A string containing the path to the binary pointer file.
     * @param[out] result  Negative: segment loss, zero: retune, positive: no-op
     * @return The result code of the pointer file download.
     */
    virtual DEPRECATED_ABR_STATUS readPointerFile(const porting::string &channelPath,
                                       const porting::string &ptrFile,
                                       const porting::string &binaryPtrFile,
                                       TuningResult &result);

    /**
     * A callback to the host apps function that will filter the subchannels.
     */
    void refreshSubchannels();
    
    /**
     * Access to the current downloadable segment
     * @return a pointer to the current downloadable segment
     */
    porting::shared_ptr<DownloadableSegment> getCurrentSegment();
    
    /**
     * Access the bitrate multiplier
     * @return The bitrate multiplier in use
     */
    unsigned int getBitrateMultiplier();

    /**
     * Re-evaluate the bitrate choice
     * @param channelChanged A flag indicating if this choice is being driven by a channel change
     * @param abandonCurrentSegment A flag indicating if the current segment data should be abandoned
     */
    void makeBitrateDecision(const bool channelChanged, const bool abandonCurrentSegment);

    /**
     * @brief getFileParser allow that a derivated class can implemets its own fileparser provider
     * @param fileLocation
     * @param fileName
     * @param livePointGuardMs
     * @param ptsBurstAdaptationMs
     * @return return the especific file parser
     */
    virtual porting::shared_ptr<FileParserBase> getFileParser(const porting::string &fileLocation,
                                                            const porting::string &fileName,
                                                            unsigned long livePointGuardMs, const short ptsBurstAdaptationMs);

    /**
     * @brief getSubChannel
     * @return allow access to derived classes to m_subChannel
     */
    const SubChannel& getSubChannel();

    /**
     * @brief join, hook to call ThreadObject<BufferReceiver>::join, it will block the caller until
     * the bufferReceiver ends its execution.
     */
    void join();

private:

    enum {
        LIVE_MAX_CHUNK_USAGE = 4,
    };

    /** An enumeration to indicate which expiry notifications have been sent to the client. */
    enum ReviewBufferExpiryNotificationState {
        /** No notification has been sent to the client indicating review buffer expiration. */
        NOT_NOTIFIED,
        /** Notification has been sent that the review buffer is close to expiration. */
        EXPIRING_NOTIFIED,
        /** Notification has been sent that the review buffer has expired. */
        EXPIRED_NOTIFIED
    };

    /** The function signature for a download response code action handler. */
    typedef bool (BufferReceiver::*ActionHandler)();
    
    /** Typedef of the map between type of errorHandling (Play from live or not), its status and its action handler. */
    typedef porting::map<bool, porting::map<DEPRECATED_ABR_DOWNLOAD_STATUS, ActionHandler> > HandlerMapType;

    /**
     * Retrieves the tune details set in the last AbrSetSourceURI call.
     * Clears the channel change flag.
     * Sets the needRetune flag.
     * @param[out] channelPath The base channel path.
     * @param[out] pointerPath The compiled path to the pointer file.
     * @param[out] binaryPointerPath The compiled path to the binary pointer file.
     * @return True if the channel change flag was set.
     */
    bool getAssetTuneDetails(porting::string& channelPath, porting::string &pointerPath, porting::string &binaryPointerPath);
    
    /**
     * Attempt to download and publish the next segment indicated by the segment count.
     * @param[in] channelPath The base channel path.
     * @param[in] pointerPath The compiled path to the pointer file.
     * @param[in] timeSinceLastSegmentReceived The time since the last segment was received.
     * @ return True if a chunk was successfully downloaded and published.
     */
    bool downloadNextSegment(const porting::string& channelPath, const porting::string &pointerPath, ElapsedSystemTimer& timeSinceLastSegmentReceived);

    /**
     * Block the calling thread until sufficient space is available or until we need to reload the manifest.
     * @param timeSinceLastSegmentReceived The number of milliseconds since the last segment was received.
     * @param minSegmentAvailability The minimum number of segments that must be available.
     * @param maxAllocatedDataSize The maximum number of bytes that may be allocated in current segments.
     * @param channelPath The base channel path.
     * @param pointerPath The compiled path to the pointer file.
     * @param estimatedSegmentSize The estimated size of the next segment we will download.
     * @return true if the download attempt can go ahead otherwise false
     */
    bool waitForBufferSpace(ElapsedSystemTimer &timeSinceLastSegmentReceived, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const porting::string& channelPath, const porting::string& pointerPath, const unsigned long estimatedSegmentSize);

    /**
     * Block the receiver until the channel has been changed by the client or
     * we are shutting down.
     */
    void waitOnChannelChange(const bool unblockOnSeek);

    /**
     * Publish a chunk to inform the ChunkPrepocessor that the BufferReceiver is stuck.
     */
    void publishBufferReceiverStuckChunk();

    /**
     * Publish a missing video segment to the delivery queue.
     * @param currentSegmentNumber The segment number of the missing segment.
     */
    void publishMissingVideoSegment(const unsigned long currentSegmentNumber);

    /**
     * Publish an abandon current segment chunk to the preprocessor.
     */
    void publishAbandonSegmentChunk();
    
    /**
     * Position the next segment of the buffer receiver to point to the requested
     * seek position.
     */
    void positionForSeekRequest();

    /**
     * Handle the response to a seek requet, including posting a flush chunk to 
     * the preprocessor if required and setting internal variables as appropriate.
     */
    void handleSeekResponse();

    /**
     * Append a / to the end of the provided path if it doesn't have one.
     * @param path The path to append a / to.
     */
    static void ensureTrailingSlash(porting::string &path);

    /**
     * Checks the state of the review buffer on the server and issues expiration notifications to the client.
     */
    void issueReviewBufferExpiryNotifications();

    /**
     * Create a new flush chunk with an associated flush context.
     * @param chunkType The type of the chunk.
     * @param chunkId The ID of the chunk to create.
     */
    porting::shared_ptr<Chunk> createFlushingChunk(const Chunk::ChunkType chunkType, const unsigned long chunkId);

    /**
     * Create a new sendInfo chunk with an associated information.
     * @param chunkDeliveryMode is DELIVER or not NOT_DELIVER.
     * @param triggerRefreshStreams Flag to ask for a refreshStreams callback when this chunk is processed
     */
    porting::shared_ptr<Chunk> createSendInfoChunk(const Chunk::ChunkDeliveryMode chunkDeliveryMode, const bool triggerRefreshStreams);

    /**
     * Handle download return value indicating a malformed URI.
     * @return false to indicate a content segment was not published.
     */
    bool handleMalformedURI();
    
    /**
     * Handle the download return value indicating that the object could not be found in a live session.
     * @return false to indicate a content segment was not published.
     */
    bool handleLiveObjectNotFound();

    /**
     * Handle download complete for both live and vod.
     * @return true to indicate a content segment was published.
     */
    bool handleDownloadComplete();

    /**
     * Handle download cancelled for both live and vod.
     * @return false to indicate a content segment was not published.
     */
    bool handleDownloadCancelled();

    /**
     * Handle insufficient buffer space for both live and vod.
     * @return false to indicate a content segment was not published.
     */
    bool handleInsufficientMemory();

    /**
     * Handle HTTP timeout for live.
     * @return false to indicate a content segment was not published.
     */
    bool handleLiveDownloadTimeout();

    /**
     * Handle network unavailable for live.
     * @return false to indicate a content segment was not published.
     */
    bool handleLiveNetworkUnavailable();

    /**
     * Handle all other error cases for live.
     * @return false to indicate a content segment was not published.
     */
    template<typename BackoffPolicy>
    bool handleLiveDownloadDefaultErrorHandler();

    /**
     * Handle HTTP 404 for vod.
     * @return false to indicate a content segment was not published.
     */
    bool handleVodDownloadObjectNotFound();

    /**
     * Handle download timeout for vod.
     * @return false to indicate a content segment was not published.
     */
    bool handleVodDownloadTimeout();

    /**
     * Handle network unavailable for vod.
     * @return false to indicate a content segment was not published.
     */
    bool handleVodNetworkUnavailable();

    /**
     * Common functionality for both timeout and network unavialable for vod.
     * @return false to indicate a content segment was not published.
     */
    template<typename AfterRetryPolicy>
    bool handleVodDownloadTimeoutOrNetworkUnavailable();

    /**
     * Handle all other error cases for live.
     * @return false to indicate a content segment was not published.
     */
    template<typename BackoffPolicy, int status>
    bool handleVodDownloadDefaultErrorHandler();

    /**
     * Return the delivery status to associate with the given segment ID.
     * @param segmentId The segment ID to get the delivery status for.
     * @return The delivery status to associate with the given segment ID.
     */
    Chunk::DeliveryStatus getSegmentDeliveryStatus(const unsigned long segmentId) const;

    /**
     * A function to determine if we can continue playing the asset given a specified segment url
     * @param segmentURL The URL of the next segment to be played
     * @return A flag indicating if we should continue playback
     */
    virtual bool testUrlProximityChange(const porting::string &segmentURL);

    /**
     * @see {PublicationInterface::handlePublicationOfChunk}
     */
    virtual void handlePublicationOfChunk(porting::shared_ptr<Chunk> chunk);
    
    /**
     * Method to override waiting for segment behaviour.
     * @param timeout The number of milliseconds to timeout, or 0 for no timeout.
     * @param minSegmentAvailability The minimum number of segments to be available before unblocking.
     * @param maxAllocatedDataSize The maximum amount of data that may be allocated.
     * @param estimatedSegmentSize Estimates size of the next segment
     * @param requiresAvailableSegment States whether we should take into account the number of segments in memory.
     * @param relayLock The lock to release (if any) when the segment count lock is acquired.
     * @return True if a segment is now available, false if interrupted or timeout.
     */
    virtual bool waitUntilSegmentAvailable(const DurationMs timeout, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const unsigned long estimatedSegmentSize, bool requiresAvailableSegment, porting::mutex::scoped_lock *const relayLock = 0) const;
    /**
     * Called at end of each segment.
     * This function populates the segment/chunk with all necessary details ahead of being passed to the deliverer.
     * @param[in] segmentDuration If non-zero, this is an accurate segment duration that will be used. If zero, this function will estimate the duration.
     */
    void handleFinalPieceOfSegment(const DurationMs segmentDuration);

    /**
     * Reload the manifest file (used during live and PDL playback)
     * @param[in] playlistUrl Playlist URL (relative and absolute pair).
     * @param[in] channelPath Base channel URL.
     * @param[in] parentPlaylist Playlist URL for parent playlist.
     * @param[in] label The label for the downloaded manifest type
     */
    void reloadManifest(const UriPair& playlistUrl, const porting::string& channelPath, const porting::string &parentPlaylist,const porting::string &label);

    /**
     * Ensure we have atleast one subchannel that meets the proximity limitations enforced by the host app.
     * @param[out] Set to the decryption key provided by the index file if the URI is regenerated.
     * @return true if we have found atleast one subchannel that can be used.
     */
    bool ensureUsableSubchannel(porting::shared_ptr<crypt::DecryptionKey> &decryptionKey);
    
    /**
     * Initializer for m_actionHandlerMap.
     * @return Initialization value for m_actionHandlerMap.
     */
    static porting::map<DEPRECATED_ABR_SESSION_TYPE, HandlerMapType> actionHandlerMapInitializer();
   
    /**
     * Return the segment index of the current "live point" - taking into account live point guard etc
     * @return The index of the segment at the current live point
     */
    unsigned int getLivePointSegmentIndex();

    /**
     * Provides a default response to a pending seek request to ensure that any calls to get the current position on the application thread are unblocked.
     */
    void handleNonSatisfiedSeekRequest();
    
    /**
     * Locate and return the DashInitSegment associated with an InitSegmentURI,
     *
     * If the initialization segment is already downloaded and cached than
     * retrieve the cached copy else (attempt) to download the init segment from
     * teh server, save it into cache, and *then* return the data.
     *
     * @param[in] initSegmentURI, the URL of the initialization segment
     * @param[in] manifestURI the URL of the parent DASH manifest
     * @param[in] initSegment,a reference to a shared_ptr of a char vector - a
     * repository for the init segment body.
     * @return[out] true if initSegment is valid, false otherwise.
     */
    bool returnDashInitSegment(
                     const porting::string &initSegmentURI,
                     const porting::string &manifestURI,
                     porting::shared_ptr<porting::vector<char> > &initSegment);

    /**
     *  load the new asset detail read from the file parser.
     */
    void reloadAssetDetailFromFileParser();

    /**
     * Set the largest segment size according to the largest bitrate selected.
     */
    void setLargestSegmentSize(const unsigned long largestBitrate);


    /**
     * @brief isPlayListDinamicallyUpdated
     * @return on protocol basis return if the play list has to be reloaded
     */

    bool isPlayListDynamicallyUpdating();

    /**
     * @brief isLastSegment
     * @return on protocol basis return if we have downloaded the last segment in the play list
     */
    bool isLastSegment();



    /**
     * Handles the download of the ext media data (after selected by the user.
     * @param[in] channelPath Base channel URL.
     * @param[in] parentPlaylist Playlist URL for parent playlist.
     * @return true if external media was downloaded
     */
    bool handleExtMediaSegmentsDownload(const porting::string& channelPath, const porting::string &parentPlaylist);
    
    /**
     * retreives streams from parser and passes to preprocessor.
     */
    void passAvailableStreams();

    /**
     * calculate an appropriate timeout for downloading the given segment.
     * @param[in] segmentLengthMs, the length of the segment in milliseconds
     * @param[in] segmentType segment type
     * @return[out] suggested timeout in milliseconds.
     */
    int getDownloadTimeout(DurationMs segmentLengthMs, DEPRECATED_ABR_STREAM_TYPE segmentType);

    /**
     * @brief prepareForShutDown, prepare the bufferReceiver for a controlled shutDown
     */
    virtual void prepareForShutDown();

    /**
     * @brief waitForShutDown stop the calling thread until the bufferRecevier thread si done.
     */
    virtual void waitForShutDown();



    /// A map that points a given session, asset type & status to it's action handler
    static Static<porting::map<DEPRECATED_ABR_SESSION_TYPE, HandlerMapType>, ABR_STATIC_POLICY> m_actionHandlerMap;
    
    /** The session handle for this ABR session. */
    DEPRECATED_ABR_SESSION m_session;
    /** instance of file parser to maintain and query MPD data */
    porting::shared_ptr<FileParserBase> m_fileParser;
    /** Asset detail query instance for querying duration, seek position, etc. */
    AssetDetailType m_assetDetail;
    /** Callback to notify for receiver status changes. */
    ReceiverCallback &m_receiverCallback;
    /** Publication point for stream statistics. */
    StreamStatistics &m_streamStatistics;
    /** Preprocessor for preparation of chunks ready for delivery. */
    BaseChunkPreprocessor &m_chunkPreprocessor;
    /** Delivery queue to publish to. */
    BaseDeliveryQueue &m_deliveryQueue;
    /** Downloader instance to use. */
    ContentDownloader& m_contentDownloader;
    /** Bandwidth policy instance to use for bitrate selection. */
    BaseBandwidthPolicy& m_bandwidthPolicy;
    /** The path portion of the currently selected asset. */
    porting::string m_channelPath;
    /** The requested seek position, in units documented in ABR.h. */
    porting::auto_ptr<SeekRequest::SeekPosition> m_seekPosition;
    /** The seek position mode, as defined in ABR.h */
    Primitive<DEPRECATED_ABR_POSITION_TYPE, DEPRECATED_ABR_POSITION_START_POINT> m_seekMode;
    /** The trick mode configuration requested. */
    trick_mode::TrickModeConfiguration m_trickModeConfiguration;
    /** A flag to indicate if the seek request has completed. */
    Primitive<bool, true> m_seekRequestComplete;
    /** A flag to indicate if a pending seek request should flush the deliverer. */
    Primitive<bool> m_seekShouldFlush;
    /** The attained seek position relative to the position mode requested. */
    SeekResponse m_seekResponse;
    /** Flag to indicated that the error has to be treated taking into account that we are playing from live point. */
    Primitive<bool> m_useLiveErrorHandling;
    /** Whether the asset is a restart event or not. */
    Primitive<bool> m_isRestart;
    /** Flag to indicate if we're shutting down. */
    volatile bool m_moribund;
    /** Flag to indicate if the asset to receive has been changed. */
    volatile bool m_channelWasChanged;
    /** Flush modes */
    enum FlushMode { FlushNothing, FlushContent, FlushAll };
    /** Indicates that another thread has requested that the receiver thread triggers a flush */
    volatile FlushMode m_flushMode;
    /** The last notified duration of the delivery queue contents. */
    int m_lastBufferDuration;
    /** A counter to keep track of the current review window on the CDN. */
    SegmentRange m_segmentRange;
    /** A counter to keep track of the current segment to request. */
    porting::shared_ptr<SegmentCount> m_segmentCount;
    /** A mutex to protect channel change. */
    porting::mutex m_channelChangeMutex;
    /** A condition to wait for channel change notificatioons. */
    porting::condition m_channelChangeCondition;
    /** A mutex to wait for for seek complete conditions. */
    mutable porting::mutex m_seekCompleteMutex;
    /** A condition to support waiting for seek completion. */
    mutable porting::condition m_seekCompleteCondition;
    /** A mutex to protect concurrent access to the segment counter. */
    mutable porting::mutex m_segmentCountMutex;
    /** A sleeper that can be interrupted. */
    InterruptibleSleepBase& m_sleeper;
    /** A publication point for changes the buffer empty status. */
    StatusChangePublisher m_bufferEmptyStatusPublisher;
    /** A publication point for changes to the read status of the pointer file. */
    StatusChangePublisher m_pointerFileReadStatusPublisher;
    /** The name of the pointer file to read. */
    porting::string m_pointerFilename;
    /** The filename portion of the complete binary pointer file url. */
    porting::string m_binaryPointerFilename;
    /** The system counter instance to use. */
    BaseSystemCounter &m_systemCounter;
    /** The segment number of the first segment to retrieve after tuning. */
    Primitive<unsigned long, static_cast<unsigned long>(-1)> m_firstTunedSegmentNumber;
    /** The currently tuned channel bitrate and path. */
    SubChannel m_subChannel;
    /** A flag to indicate if we are tuning. */
    Primitive<bool> m_isTuning;
    /** A flag to indicate if we have already failed to download the current segment. */
    Primitive<bool> m_segmentDownloadAlreadyTriedOnce;
    /** A flag to indicate if we need to retune on the next iteration (i.e. after missing segment found). */
    Primitive<bool> m_needRetune;
    /** A flag to indicate which buffer starvation notifications we have sent to the client. */
    Primitive<ReviewBufferExpiryNotificationState, NOT_NOTIFIED> m_reviewBufferStarvationNotificationState;
    /** The number of milliseconds of advance notice to raise the advance review buffer expiration notice. */
    const Primitive<unsigned long> m_reviewBufferExpirationNoticeMs;
    /** The bitrate multiplier value appropriate for the current MPD format **/
    Primitive<unsigned int, 1> m_bitrateMultiplier;

    /** Whether we should do a subchannel refresh on the next loop. */
    volatile bool m_doRefreshSubchans;

    static const char *const m_defaultPointerFilename;
    static const char *const m_restartPointerFilename;

    /** The number of guard segment to maintain from end point for a live asset. */
    static const int m_numGuardSegments;

    /// Specifies the value used for the initial proximity value (before any segments downloaded)
    static const int m_initialProximity;

    /** A single reference point in the stream. */
    const StreamReferencePoint &m_streamReferencePoint;
    /** The delivery mode (required by asset detail for virtual live point tracking). */
    DeliveryMode &m_deliveryMode;
    /** A reference to the delivery clock. */
    const deliverer::DeliveryClock &m_deliveryClock;
    /** A factory for generating flush contexts so we can distinguish between flushes when waiting for one to complete. */
    SyncContextFactory &m_flushContextFactory;
    /** The next flush context to use. */
    SyncContext m_nextFlushContext;
    /** A factory for generating abandon contexts. */
    SyncContextFactory &m_abandonContextFactory;
    /** The maximum size in bytes of the memory pool. Initially set by the host app, but overridden to the smallest sensible value if equal to zero. */
    unsigned long m_maximumMemoryPoolSize;
    /**  The maximum size in bytes of the memory pool that was set by the host app. Used to reset m_maximumMemoryPoolSize on channel change if overriden. */
    const unsigned long m_configuredMemoryPoolSize;
    /** When set to true, ABR will enable virtual live point tracking, distinguishing  between 'live' and review buffer mode. */
    const bool m_enableVirtualLivePoint;
    /** The time in milliseconds that has passed from the first segment played, to the current segment. */
    Primitive<DurationMs> m_progressSinceStartMs;
    /** After a seek taking place after the asset has finished, we can force the next segment to be set as the first, triggering handleStart callback. */
    Primitive<bool, false> m_forceIsFirst;
    /** The guard to apply to live tunes. */
    const DurationMs m_livePointGuardMs;
    /** The burst adaptation configured in milliseconds. */
    const short m_ptsBurstAdaptationMs;
    /** The number of milliseconds to backoff between content requests when the network is unavailable. */
    const DurationMs m_networkUnavailableBackoffMs;
    /** The type of the download session. */
    AbrSessionType m_sessionType;
    /// The proximity value of the last downloaded segment as specified by the host app
    Primitive<int> m_lastProximity;
    /// Retry policy to try at least once at the lowest bitrate.
    struct AfterRetryTryLowestBitrate;
    /// Retry policy to fail immediately.
    struct AfterRetryFailImmediately;
    /// The default backoff to apply in milliseconds to download failure
    /// retries.
    enum { defaultBackoffFixedDurationMs = 500 };
    /// The most recent downloaded segment URL
    porting::string m_lastSegmentURL;
    /// Holds a pointer to the current downloadable segment
    porting::shared_ptr<DownloadableSegment> m_currentSegment;
    /// If a live asset freezes because the manifest has not been updated and we have run out of segments to play
    /// then we need to wait for the manifest to update. The way we know it has changed is by keeping the url of the
    /// last known live-point to compare with the live-point of a reloaded manifest. That is what this is for!
    porting::string m_lastLivePointSegmentUrl;
    /// A flag indicating that we are waiting for a change in the lastLivePointSegmentUrl
    Primitive<bool, false> m_waitingForManifestChange;
    // counter for the downloaded bytes since last reset/randon access
    Primitive<unsigned long> m_acquiredByteCount;
    // Functor to be added to StreamStatistics for updates
    porting::shared_ptr<UpdaterFunctor> m_streamStatisticsUpdater;
    /// The segment ID of the most recently published missing chunk, used to avoid repeatedly publishing the same missing chunk
    unsigned long m_lastMissingChunk;
    /// The segment ID of the last segment we used to update the video/audio delta
    unsigned long m_lastSegmentNumberWithAudio;
    
    typedef porting::pair<unsigned long,unsigned long> SegmentRangePair;
    SegmentRangePair m_lastRange;

    struct ManifestReloadDetails {
        // Used to detect deleted subchannels that can be removed
        Primitive<bool, false> valid;
        // A flag indicating that the manifest changed last time we read it
        Primitive<bool, true> lastReloadModifiedSegmentRange;
        // The time (in ms) the manifest file was last reloaded
        Primitive<AbsoluteTimeValue, 0> lastReloadTime;
        // The time (in ms) the manifest file was last reloaded and found to be different
        Primitive<AbsoluteTimeValue, 0> lastModifiedReloadTime;
        // the first and the last segment it the manifest when it was reloaded
        SegmentRangePair            lastRange;
        // true if it is a subchannel manifest;
        Primitive<bool, true> isSubChannel;
        // segment counter - used to track the segment download. This is used for a non sub channel manifest only.
        porting::shared_ptr<SegmentCount> segmentCount;
        // The most recent downloaded segment URL from this manifest
        porting::string lastSegmentUrl;
        // Offset of subtitles to video, incremented by every video segment and decremented by every subtitle segment
        // To ensure subtitles and video advance at the same rate we try to keep this small and download subtitles whenever the video is ahead
        Primitive<DurationMs, 0> playbackPosition;
        // Timeline of known segments in the manifest, only used for non-sub-channel manifest only
        porting::shared_ptr<AssetTimeline> assetTimeline;

        legacy_iso13818_1::PCR lastPTS;
        Primitive<bool, false> reachedEnd;

        /**
         * Helper function to update this data after reloading a manifest
         *
         * @param[in] reloadTime The time when the manifest was reloaded.
         * @param[in] firstSegment The first segment in the manifest.
         * @param[in] lastSegment The last segment in the manifest.
         */
        void update(AbsoluteTimeValue reloadTime, SegmentRangePair currentRange, SegmentRangePair prevRange);
        // constructor
         ManifestReloadDetails();
    };
    /// Holds the manifest reload details for each subchannel
    porting::map<porting::string, ManifestReloadDetails> m_manifestReloadDetails;
    /// Holds the url of the last loaded manifest, to distinguish between reloads of the same manifest and loads of different bitrate manifests
    porting::string m_lastManifestLoaded;

    /**
     * wrapper around FileParserBase::isReloadRequired that uses the current manifest reload details
     * @param currentTime The current time in ms
     * @param channelPath Base channel URL.
     * @param labelledBitrate The current subchannel being used
     * @param allowUpdateNextReloadFactor Flag to show that m_nextReloadFactor can be updated in this call.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadNeeded(AbsoluteTimeValue currentTime, const porting::string& channelPath, const porting::string& labelledBitrate, bool allowUpdateNextReloadFactor);

    /**
     * wrapper around ManifestReloadDetails::lastReloadModifiedSegmentRange flag
     * @param labelledBitrate The current subchannel being used
     * @return A flag indicating whether the first or last segment in the manifest file was different when it was last reloaded
     */
    bool lastReloadModifiedSegmentRange(const porting::string& labelledBitrate) const;
    /**
     * resets manifest last segment positions so that next reload is seen as different, this is used to trigger retune to live point 
     * @param labelledBitrate The current subchannel being used
     */
    void markManifestReloadAsModified(const porting::string& labelledBitrate);
    /**
     * syncs m_manifestReloadDetails list of subchannels to this set of subchannels
     * @param [in] details current list of subchannels
     */
    void updateManifestReloadDetailsFromSubChannels(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& details);
    /// A timer to ensure we do not spam the logs while waiting for the manifest to change.
    ElapsedSystemTimer m_reloadLogTimer;

    /**
     * syncs m_manifestReloadDetails list of for this list of Ext Media streams
     * @param [in] details current list of stream datais
    */
    void updateManifestReloadDetailsFromExtMedia(const porting::vector<ExtMediaStreamData>& details) ;

    /**
     * Search for the label in the manifest reload details list, and create a new entry if it does not exist
     * @param [in] label the label of the manifest details
     * @return The new manifest details structure added (or the details taken from the list if it was already there)
    */
    ManifestReloadDetails & addNewManifestReloadDetails(const porting::string & label) ;

    /**
     * earse all invalid memeber from the manifest reload details map
    */
    void cleanupManifestReloadDetailsMap();

    /**
     * Invalidate all members of the manifest reload details map.
     * @param [in] subChannel if this parameter is set to true invalidate sub channels only. If it is set to false do not invalidate sub channels
    */
    void invalidateManifestReloadDetailsMap(bool subChannel);

    /**
     * Function to handle downloading segments from alternative audio renditions or subtitle segments
     * @param[in] streamId Stream/PES id for this stream
     * @param[in] streamType Stream type is audio or subtitles
     * @param[in] typeStr Helpful description for audio or subtitles logging
     * @param[in] channelPath Base channel URL.
     * @param[in] label Label of segment playlist
     * @param manifestDetails Details of playlist segment count and current position for this stream
     * @param[out] chunk New chunk with data from download
     * @param[out] segmentNumber Number of the segment we are trying to download
     */
    bool downloadExtMediaSegment(const uint16_t streamId,
                                 const DEPRECATED_ABR_STREAM_TYPE streamType,
                                 const porting::string& typeStr,
                                 const porting::string& channelPath,
                                 const porting::string& label,
                                 ManifestReloadDetails& manifestDetails,
                                 porting::shared_ptr<Chunk>& chunk,
                                 unsigned long& segmentNumber);

    /**
     * handles seek updates for the ext media data
     * in live, triggers the reload of subtitle manifests and reselection of subtitle position based on current video position
     * in vod, selects new subtitle position based on current video position
     */
    void extMediaSetSeekPosition();
    /**
     * handles set position for the ext media data, matching position on video playlist
     * @param label Label of ext media playlist
     * @param currentVideoSegmentId Current segment on video playlist
     * @param videoPositionFromStartOfPlaylist Distance of current segment from start on video playlist
     * @param segmentCount Segment count for ext media playlist
     */
    void extMediaSetPosition(const porting::string& label, unsigned long currentVideoSegmentId, DurationMs videoPositionFromStartOfPlaylist, DurationMs alreadyDownloadedVideoDuration, SegmentCount& segmentCount);

    /**
     * Adds video segment duration to current video/subtitle delta (playbackPosition)
     * If this advances the video ahead of the subtitles or audio position then a new download will be triggered
     * @param segmentDuration Duration of current video segment
     */
    void extMediaAddSegmentDurationToPosition(DurationMs segmentDuration);
    
    /**
     * @returns true if m_doStuckChunk is true, and also resets m_doStuckChunk to false
     */
    bool isStuckChunkNeeded();

    /**
     * Indicates if the current media playlist contains the EXT-X-I-FRAME-ONLY tag.
     * @param labelledBitrate is the current bitrate
     * @return true if the current media playlist contains the EXT-X-I-FRAME-ONLY tag. False otherwise.
     */
    bool currentMediaPlaylistIsIFrameOnly(const porting::string& labelledBitrate);

    /**
     * Indicates if there is at least one I-Frame media playlist available.
     * @return true if there is at least one I-Frame media playlist available. False otherwise.
     */
    bool isTrickModesAvailable();

    ///It makes me want to vomit that I am forced to use this but this particular bind isn't working outside of boost and I need to write a test quickly.
    friend class BrxFunctor;

    /// DashInitSegments are cached here if any, otherwise, this is empty for nonDash and selfInit Dash Segments.
    DashInitSegment m_dashInitSegment;

    /// Number of 404s experienced so far on the current segment.
    Primitive<int> m_noOfNotFoundRetries;

    /**
     * @brief m_isStopped
     * To now if the bufferreceiver is stopped
     */
    Primitive<bool, true> m_isStopped;

    /**
     * @brief m_utcNavigationEventBoundsMutex
     *
     */
    porting::mutex  m_utcNavigationEventBoundsMutex;
    /**
     * @brief m_utcNavigationEventBounds
     */
    UtcNavigationEventBounds m_utcNavigationEventBounds;
    /**
     * @brief m_fileBounds
     */
    UtcNavigationEventBounds m_fileBounds;

    /**
     * @brief checkUtcNavigationBounds
     * check validity of m_utcNavigationEventBounds against m_fileBounds
     */
    void checkUtcNavigationBounds();

    /// minimum number of milliseconds from last segment download start until this segment download starts
    Primitive<DurationMs> m_targetInterRequestTime;

    Primitive<bool> m_pandaEnabled;

    /// flag to start download of pointer file / main manifest again because UrlBuilder state has changed or is not ready
    Primitive<bool> m_needRefreshUrlBuilder;

    /// Persistent data assocaited with the SegmentParserBase class objects
    SegmentParserPersistContainer m_segmentParserPersistData;

    /// Largest expected segment size on current channel
    Primitive<unsigned long> m_largestSegmentInBytes;


    /** A mutex to handling the ext media data. */
    porting::mutex m_extMediaMutex;
    /**
     * If we are supporting ext media downloads, this condition variable allows us to wait for
     * the first chunk to be localised before we move on to the next download
     * This gives enough time to discover if we are going to make ext media downloads
     * ensuring we download the first audio segment after the first video segment
     * instead of downloading another video segment while preprocessing delivery is blocked
     * waiting for some audio segments to sync against
     */
    porting::condition m_extMediaFirstSegmentCondition;
    /// Set to true if we have successfully completed the first segment download, ie the next segment is the second segment
    Primitive<bool, false> m_firstSegment;
    /// The most recent "first PTS" value from a video segment delivered from the ChunkPreprocessor to the PacedDeliverer
    legacy_iso13818_1::PCR m_lastVideoPTS;
 
    /// list of ext media streams for download
     porting::vector <ExtMediaStreamData> m_extMediaStreams;
    
    /// should subtitles be downloaded
    Primitive<bool, false> m_isExtMediaDownloadEnabled;

    /// ChunkPreprocessor needs us to flush it to resync
    Primitive<bool, false> m_doStuckChunk;

    /// True if we should download multiple streams if present and selected, false if callbacks not available for this
    const bool m_supportMultipleStreamDownloads;

    /// The segmenter used in the deliverer
    ChunkSegmenterProvider &m_splitter;

    /// The chunk delivery mode (DELIVER or not NOT_DELIVER)
    Chunk::ChunkDeliveryMode m_chunkDeliveryMode;

    /// The initial tune time in milliseconds taken from configuration
    DurationMs m_configAfterChangeTuneTimeMs;

    /// Parameter to control if the ID3 Header will be stripped.
    /// It's taken from configuration.
    const bool m_ID3HeaderStripped;
    
    /// Parameter to control if QuerySourceUri downloads chunks and parses PSI before providing info.
    /// It's taken from configuration.
    const bool m_querySourceUriDontParsePsi;

    /// The default segment duration to use when the true duration is not yet known
    const unsigned long m_defaultSegmentDurationMs;

    // Mutex to protect the m_trickSpeedEnabled and m_trickSpeedConfiguration
    mutable porting::mutex m_trickSpeedMutex;

    /// Indicated if the trick modes are enabled
    Primitive<bool, false> m_trickSpeedEnabled;

    /// Indicate if there has been a error while downloading a playlist
    Primitive<bool, false> m_lastPlaylistDownloadFailed;
};


/**
 * Make a call to the host to refresh the subchannel filtering.
 * To have any hope of unit testing this function in BufferReceiver, this is the core capability extracted out into a helper function.
 * @param[in] segmentDuration Estimated or actual target segment duration for this channel
 * @param[in/out] subchannels Vector of subchannel details that will be selected or disabled
 * @param reloadFunc Function that updates subchanel manifest reload timers
 * @param receiverCallback Callback function that performs subchannel filtering
 * @param bandwidthPolicy BandwidthPolicy object
 * @param bitrateMultiplier Multiplier used when providing subchannels to BandwidthPolicy object
 * @returns true if all of the disabled rates form the highest available bitrates, refreshSubchannels() can then try again with a smaller segment duration
 */
template<typename F>
bool triggerSubchannelRefreshCallback(
    const DurationMs segmentDuration, 
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subchannels, 
    F reloadFunc, 
    ReceiverCallback &receiverCallback,
    BaseBandwidthPolicy &bandwidthPolicy,
    const int bitrateMultiplier)
{
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::iterator iter = subchannels.begin();
    for( ; iter != subchannels.end(); ++iter) {
        iter->_canBeSelected = DEPRECATED_USE_SUBCHANNEL;
    }
    // make sure reload behaviour tracks the right subchannels
    reloadFunc(subchannels);

    // make the callback
    {
        // Is this really necessary?
        // using a copy to ensure integrity after callback.
        porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subchanDetails = subchannels;
        DEPRECATED_ABR_SUBCHANNEL_DETAIL* subchanDetail = NULL;
        if(!subchanDetails.empty()) {
            subchanDetail = &subchanDetails[0];
        }
        receiverCallback.refreshSubchannelsCallback(subchanDetail, subchanDetails.size(), segmentDuration);
        // copy _canBeSelected from temporary copy to main array of subchannels
        iter = subchannels.begin();
        porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::iterator iterTemp = subchanDetails.begin();
        for( ; iterTemp != subchanDetails.end(); ++iter, ++iterTemp) {
            iter->_canBeSelected = iterTemp->_canBeSelected;
        }
    }

    // Tell bandwidth policy about selected subchannels
    bandwidthPolicy.setSubchannelBitrates(subchannels, bitrateMultiplier); 

    // Find the highest enabled bitrate and the lowest disabled bitrate, without assuming the subchannel vector is sorted
    unsigned long minDisabledBitrate = porting::numeric_limits<unsigned long>::max();
    unsigned long maxEnabledBitrate = 0;
    bool subchannelDisabled = false;

    for(iter = subchannels.begin(); iter != subchannels.end(); ++iter) {
        if(iter->_canBeSelected == DEPRECATED_USE_SUBCHANNEL) {
            if(iter->_bitrate > maxEnabledBitrate) {
                maxEnabledBitrate = iter->_bitrate;
            }
        } else {
            subchannelDisabled = true;
            if(iter->_bitrate < minDisabledBitrate) {
                minDisabledBitrate = iter->_bitrate;
            }
        }
    }
    // If something was disabled and the highest enabled bitrate is less than the lowest disabled bitrate
    // then all the top rates have been disabled and we will try again
    return subchannelDisabled && (maxEnabledBitrate < minDisabledBitrate);
}

} // namespace abr

#endif
