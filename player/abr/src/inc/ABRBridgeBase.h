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

#ifndef ABRBRIDGEBASE_H
#define ABRBRIDGEBASE_H

#include "AbrCommon.h"
#include "UserCallLogger.h"
#include "ISessionData.h"

namespace abr {
    
/**
 * Provides a bridge between C++ and ABR C public interface.
 * Describes abstract interface to Host in C++ functions.
 */
class AbrBridgeBase : public ISessionData {
public:


    /**
     * Stop the ABR library.
     */
    virtual ~AbrBridgeBase(){}

    virtual ABR_SESSION getSession() const { return reinterpret_cast<ABR_SESSION>(const_cast<AbrBridgeBase*>(this)); }

    /**
     * Return the user data specified in the constructor or using SetUserData.
     * @return User provided data.
     */
    virtual ABR_USER_DATA getUserData() const = 0;

    /**
     * Get a copy of the session configuration data
     */
    virtual const ABR_SESSION_CONFIG * const getSessionConfig() const = 0;

    /**
     * Return the user requested private headers specified in the configuration of the ABR session.
     * @return Requested private headers
     */
    virtual porting::shared_ptr<porting::vector<porting::string> > getRequestedPrivateHeaders() const = 0;


    /**
     * Associate some data with this session.
     * @param userData The opaque pointer to assoicate with this session.
     */
    virtual void setUserData(ABR_USER_DATA userData) = 0;

    /**
     * Start delivery of content.
     */
    virtual void start() = 0;

    /**
     * Stop delivery of content, but continue downloading and discarding
     * expired data.
     * @param stopMode A bitmask describing the stop mode type.
     */
    virtual void stop(const int stopMode) = 0;

    /**
     * Pause delivery of content.
     * Does not discard expired data.
     */
    virtual void pause() = 0;

    /**
     * Resume delivery of content from the point at which it was paused.
     */
    virtual void resume() = 0;

    /**
     * Set the URI source of the asset.  Flushes the pipeline and begins
     * playback of the provided asset URI.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     */
    virtual void setSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode) = 0;

    /**
     * Set the URI source of the next asset to play after the current one has
     * finished playback.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @param flushBuffer A flag to indicate if we should flush the ABR buffer or not.
     */
    virtual void setNextSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode, bool flushBuffer) = 0;

    /**
     * Gets information about the asset.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @return true for success, false for failure.
     */
    virtual bool querySourceUri(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode) = 0;

    /**
     * Seek to a given position in the stream.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     */
    virtual void seek(const int seekPosition, const ABR_POSITION_TYPE positionMode) = 0;

    /**
     * Get the achieved seek position from the last seek request.
     * This call will block until the seek request has completed.
     * @param[out] boundaryClipping Set to indicate if the seek request was
     *                              clipped to an asset boundary.
     * @param[in] timeLimit is the meximum amount of time the query will block
     * @return The attained seek position.
     */
    virtual DurationMs getAttainedSeekPosition(ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping, const int timeLimit) = 0;

    /**
     * Get the URI's for the requested Iframe segments.
     * @param uriRequestInfo all the segment info needed to fetch the URI's
     */
    virtual void getIFrameDetails(ABR_URI_REQUEST_INFO* uriRequestInfo) = 0;
    /**
     * Get the current position in the stream.
     * @param positionMode The point in the stream the current position should be relative to.
     * @return The current position in the stream relative to the given position mode.
     */
    virtual DurationMs getCurrentPosition(const ABR_POSITION_TYPE positionMode) = 0;

    /**
     * States whether the subchannels should be refreshed.
     */
    virtual void refreshSubchannels() = 0;

    /**
     * Used by the host app to signal that the current channels streams should be refreshed.
     */
    virtual void refreshStreams() = 0;

    /**
     * the callback to the host app, with the required data so that it can state which subchannels can be used.
     * @param[in] subchanCollection The collection containing all the subchannel details.
     * @param[in] subchanCollectionSize The number of subchannels contained in subchanCollection.
     * @param[in] chunkDurationMs The average duration of a chunk in milliseconds.
     */
 //   virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs) = 0;

    /**
     * the callback to the host app, with the required data so that it can state which streams can be used.
     * @param[in] streams The collection containing all the stream details.
     * @param[in] noOfStreams The number of streams contained in 'streams'.
     */
 //   virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) = 0;

    /**
     * Signals to the host app that there is now matching audio & video, and that it should start the decoders.
     * param[in] renderType The mode to initialise the decoders in.
     */
//    virtual void renderData(const ABR_RENDER_TYPE renderType) = 0;

    /**
     * Callback to the application to notify it of review buffer expiration.
     * @param expiringInMs The number of milliseconds the review buffer is expiring in.
     */
    virtual void handleReviewBufferExpiring(const DurationMs expiringInMs) = 0;

    /**
     * Callback to the application to find out which action to take on index
     * retrieval errors.
     * @param abrStatus A status describing the index retrieval error.
     */
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) = 0;

    /**
     * Callback to the application to find out which action to take on content
     * retrieval errors that would lead to playback stop.
     * @param abrStatus A status describing the content retrieval error.
     */
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) = 0;

    /**
     * Callback to the application to find out which action to take on content retrieval errors.
     * @param abrStatus A status decribing the content retrieval error.
     * @param downloadStatusInfo A structure for reporting segment download details.
     */
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) = 0;

    /**
     * Callback detailing the reason for a failed manifest/playlist download, which returns the action we should take.
     * @param abrStatus A status decribing the content retrieval error.
     * @param downloadedPlaylistInfo A structure for reporting manifest/playlist download details.
     */
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadedPlaylistInfo) = 0;

    /**
     * Callback to the application to notify it that the initial portion of a
     * stream after initial tune, channel change or seek is missing chunks.
     */
    virtual void handleInitialContentUnavailable() = 0;

    /**
     * Callback to the application to notify it that the transition of a change
     * to the currently delivery mode has taken effect.
     * @param oldDeliveryMode The previous delivery mode.
     * @param newDeliveryMode The new delivery mode.
     */
    virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) = 0;

    /**
     * Callback to the application to notify it that the flush op has completed
     */
    virtual void handleFlushCompleteNotification() = 0;

    /**
     * Called by the host once a request to asynchronously pre-process a chunk is complete.
     * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK,
     *                   any other value indicates some kind of failure.
     * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
     * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
     */

    virtual void notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result,
                                     const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                     const unsigned long resultantDataLength) = 0;



    /**
     * Serialise the current state (observed transfer speeds etc.) of the session to allow it to be restored later.
     * @param[in] buffer Pointer to the buffer to serialise the session into.
     * @param[in,out] bufferLength Length of the buffer pointed to by buffer. On return it will hold the number of bytes actually written into the buffer.
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
     * @return ABR_SERIALISE_SESSION_FAILED in any other failure case (e.g. invalid session or buffer pointer).
    */
    virtual  ABR_SERIALISE_SESSION_RETURNS serialiseSession(char * buffer, int * bufferLength) = 0;


    /**
     * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
     * @param[in] buffer Pointer to the buffer to restore the session from.
     * @param[in] bufferLength Length of the buffer pointed to by buffer.
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid session or buffer pointer).
    */
    virtual ABR_SERIALISE_SESSION_RETURNS restoreSession(const char * buffer, const int * bufferLength) = 0;


    /** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
     *
     * @param[in] session  The session to set the bounds on.
     * @param[in] start The start time beyond which seeking cannot occur.
     * @param[in] end The end time beyond which seeking cannot occur.
     * @pre The session must be in the stopped state.
     */
    virtual void setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end) = 0;


    /** Seek to an absolute time.
     *
     * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
     * @param[in] session  The session to perform the seek on.
     * @param[in] seekTime The time to seek to, milliseconds since epoch ("1970-01-01T00:00.00:00Z").
     * @sa #AbrSeek
     */

    virtual void seekToDate(const abr_uint64_t seekTime) = 0;

    /**
     * Signal when to begin elapsed playback counter
     */
    virtual void handleDecoderStart() = 0;

    /**
     * Handle notification from decoder that it has underflowed.
     */
    virtual void handleDecoderUnderflow() = 0;
    
    /**
     * Set trick speed and direction
     * @param trickModeType The type of trickmode to do (smooth/i-frame)
     * @param trickModeSpeedDirection The playback speed
     * @return An enumeration indicating if the trick mode request was successful
     */
    virtual ABR_SET_TRICK_SPEED_RESULT setTrickSpeed(const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) = 0;

    /**
     * Get the pts of the last displayed video frame
     * @param[out] lastDisplayPts is the pts to return
     * @return true if the getLastDisplayPts callback exists.
     */
    virtual bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) = 0;

    virtual void handleEndOfData() = 0;

    virtual void handleStatusNotification(const ABR_STATUS statusCode) = 0;

    virtual void notifyFlushChunkTokensExpired(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) = 0;

    virtual void notifyLicenseAcquisitionComplete(const ABR_LICENSE_ACQUISITION_RESULT result) = 0;
};

}



#endif // ABRBRIDGEBASE_H
