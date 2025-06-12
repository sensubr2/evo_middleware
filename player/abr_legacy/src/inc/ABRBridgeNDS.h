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
#ifndef ABRBRIDGE_NDS_H
#define ABRBRIDGE_NDS_H

#include "AbrCommon.h"
#include "ABRBridgeBase.h"
#include "BufferDeliverer.h"
#include "BufferReceiver.h"
#include "ChunkPreprocessor.h"
#include "ConsumerCallback.h"
#include "ContentDownloader.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "DeliveryQueue.h"
#include "EnableSupportedFormats.h"
#include "SyncContextFactory.h"
#include "SystemCounter.h"
#include "SystemCounterCallback.h"
#include "StreamStatistics.h"
#include "SoftwarePCR.h"
#include "StaticPolicy.h"
#include "UserCallLogger.h"

namespace legacy_abr {

/**
 * Provides a bridge between C++ callbacks and ABR C callback interface.
 * Instantiates the required receiver and deliverer instances based on
 * configuration.
 */

class AbrBridgeNDS :
    public Allocatable,
    public AbrBridgeBase,
    public ChunkSegmenterProvider {
    friend struct ChangeDeliveryState;
public:
    /**
     * Constructs a new ABR bridge.
     * @param callbacks The library callbacks to use.
     * @param config A structure containing the session configuration parameters
     */
    AbrBridgeNDS(
        const DEPRECATED_ABR_CALLBACKS &callbacks,
        const DEPRECATED_ABR_SESSION_CONFIG &config);

    /**
     * Stop the ABR library.
     */
    virtual ~AbrBridgeNDS();

    /**
     * Start delivery of content.
     */
    void start();

    /**
     * Stop delivery of content, but continue downloading and discarding
     * expired data.
     * @param stopMode A bitmask describing the stop mode type.
     */
    void stop(const int stopMode);

    /**
     * Pause delivery of content.
     * Does not discard expired data.
     */
    void pause();

    /**
     * Resume delivery of content from the point at which it was paused.
     */
    void resume();

    /**
     * Set the URI source of the next asset to play after the current one has 
     * finished playback.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @param flushBuffer A flag to indicate if we should flush the ABR buffer or not.
     */
    void setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer);

    /**
     * Gets information about the asset.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @return true because this API is supported in ABRBridgeNDS.
     */ 
    bool querySourceUri(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /**
     * Seek to a given position in the stream.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     */
    void seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /**
     * Get the achieved seek position from the last seek request.
     * This call will block until the seek request has completed.
     * @param[out] boundaryClipping Set to indicate if the seek request was
     *                              clipped to an asset boundary.
     * @return The attained seek position.
     */
    int getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping);

    /**
     * Get the current position in the stream.
     * @param positionMode The point in the stream the current position should be relative to.
     * @return The current position in the stream relative to the given position mode.
     */
    int getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode);

	/**
     * States whether the subchannels should be refreshed.
     */
    void refreshSubchannels();

    /**
     * Used by the host app to signal that the current streams should be refreshed.
     */
    virtual void refreshStreams();

    /**
     * the callback to the host app, with the required deta so that it can state which streams can be used.
     * @param[in] streams The collection containing all the stream details.
     * @param[in] noOfStreams The number of streams contained in 'streams'.
     */
    void refreshStreamsCallback(DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams);

    /**
     * Set the new target duration for tune time after a channel change.
     * @param[in] newTuneTime The new target tune time.
     */
    void setNewTuneTime(const unsigned long newTuneTime);

    /**
     * Called by the host once a request to asynchronously pre-process a chunk is complete.
     * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK,
     *                   any other value indicates some kind of failure.
     * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
     * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
     */

    void notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                             const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                             const unsigned long resultantDataLength);


    /**
     * Serialise the current state (observed transfer speeds etc.) of the session to allow it to be restored later.
     * @param[in] buffer Pointer to the buffer to serialise the session into.
     * @param[in,out] bufferLength Length of the buffer pointed to by buffer. On return it will hold the number of bytes actually written into the buffer.
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
     * @return ABR_SERIALISE_SESSION_FAILED in any other failure case (e.g. invalid session or buffer pointer).
    */
    virtual  DEPRECATED_ABR_SERIALISE_SESSION_RETURNS serialiseSession(char * buffer, int * bufferLength);

        
    /**
     * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
     * @param[in] buffer Pointer to the buffer to restore the session from.
     * @param[in,out] bufferLength Length of the buffer pointed to by buffer. 
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid session or buffer pointer).
    */
    virtual DEPRECATED_ABR_SERIALISE_SESSION_RETURNS restoreSession(char * buffer, int * bufferLength);
    


    /**
     * Set trick speed and direction
     * @param trickModeType The type of trickmode to do (smooth/i-frame)
     * @param trickModeSpeedDirection The playback speed
     * @return An enumeration indicating if the trick mode request was successful
     */
    virtual DEPRECATED_ABR_SET_TRICK_SPEED_RESULT setTrickSpeed(const DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection);
    
    /**
     * Signals to the host app that there is now matching audio & video, and that it should start the decoders.
     * param[in] renderType The mode to initialise the decoders in.
	 */
    virtual void renderData(const DEPRECATED_ABR_RENDER_TYPE renderType);

    /**
     * Handle notification from decoder that it has underflowed.
     */
    virtual void handleDecoderUnderflow();


    /** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
     *
     * @param[in] start The start time beyond which seeking cannot occur.
     * @param[in] end The end time beyond which seeking cannot occur.
     * @pre The session must be in the stopped state.
     */
    void setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end);


    /** Seek to an absolute time.
     *
     * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
     * @param[in] seekTime The time to seek to.
     * @sa #AbrSeek
     */

    void seekToDate(const abr_uint64_t seekTime);

    /** Register a callback, to be called when a particular UTC time has been reached.
     *
     * @param[in] notificationTime The UTC time that the notification should be generated at.
     * @param[in] opaqueData The opaque data that shall be supplied to the callback.
    **/

    int registerUtcNotification(const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData );

    /** Un-register an existing callback from a session.
     *
     * @param[in] notificationHandle The notification handle to remove from the session.
     */

    void unregisterUtcNotification(const int notificationHandle);

    virtual ChunkSegmenter &getSplitter();

private:

    /**
     * A method called during construction to initialise the receiver depending on the session type.
     * @param[in] callbacks The library callbacks to use
     * @param[in] config A structure containing session configuration parameters. 
     */
    void initialiseReceiver(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config);

    /**
     * A method called during construction to initialise the deliverer, depending on the session type.
     * @param[in] callbacks The library callbacks to use
     * @param[in] config A structure containing the session configuration parameters
     */
    void initialiseDeliverer(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config);

    /// The delivery mode for this session.
    DeliveryMode m_deliveryMode;

    /// The clock that will be used for pacing delivery.
    deliverer::DeliveryClock m_deliveryClock;

    /// The stream statistics publication point for this session.
    StreamStatistics m_streamStatistics;

    /// The bandwidth policy for this session.
    BandwidthPolicy m_bandwidthPolicy;

    /// The content downloader to use for downloading content for this session.
    ContentDownloader m_contentDownloader;

    /// The delivery queue between the receiver and deliverer for this session.
    DeliveryQueue m_deliveryQueue;

    /// Stores reference point information.
    StreamReferencePoint m_streamReferencePoint;

    /// Decrypt and segment chunks.
    ChunkPreprocessor m_chunkPreprocessor;

    /// The context factory to use for notifying that flushing is now complete.
    SyncContextFactory m_flushContextFactory;

    /// The context factory to use for notifying that abandoning segments is now complete.
    SyncContextFactory m_abandonContextFactory;

    /// The buffer receiver instance to use for this session.
    porting::auto_ptr<BufferReceiver> m_bufferReceiver;

    /// The most recently set download timeout.
    Primitive<DurationMs> m_mostRecentlySetTimeoutMs;

    /// The currently configured trick mode configuration.
    trick_mode::TrickModeConfiguration m_trickModeConfiguration;

    /// An auto pointer to the deliverer implementation.
    /// Ensure that deliverer is destroyed first so that the TS is released back to the receiver.
    porting::auto_ptr<legacy_abr::deliverer::BufferDeliverer> m_bufferDeliverer;

    /// Enable registration of supported formats.
    static Static<EnableSupportedFormats,ABR_STATIC_POLICY> m_enableSupportedFormats;

    /** A sleeper that can be interrupted. */
    InterruptibleSleep m_sleeper;
};

} // namespace legacy_abr

#endif
