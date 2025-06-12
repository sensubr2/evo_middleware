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
#ifndef ABRBRIDGE_BASE_H
#define ABRBRIDGE_BASE_H

#include "AbrCommon.h"
#include "BufferDeliverer.h"
#include "BufferReceiver.h"
#include "ChunkPreprocessor.h"
#include "ConsumerCallback.h"
#include "ContentDownloader.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "DeliveryQueue.h"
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
class AbrBridgeBase :
    public ReceiverCallback,
    public HttpDownloadCallback,
    public SystemCounterCallback,
    public DelivererCallback,
    public PreprocessorCallback {
public:
    /**
     * Constructs a new ABR bridge.
     */
    AbrBridgeBase(const DEPRECATED_ABR_CALLBACKS &callbacks,
                  const DEPRECATED_ABR_SESSION_CONFIG &config);

    /**
     * Stop the ABR library.
     */
    virtual ~AbrBridgeBase();

    /**
     * Associate some data with this session.
     * @param userData The opaque pointer to assoicate with this session.
     */
    void SetUserData(DEPRECATED_ABR_USER_DATA userData);

    /**
     * Return the user data specified in the constructor or using SetUserData.
     * @return User provided data.
     */
    DEPRECATED_ABR_USER_DATA GetUserData();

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
    void setSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /**
     * Set the URI source of the next asset to play after the current one has
     * finished playback.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @param flushBuffer A flag to indicate if we should flush the ABR buffer or not.
     */
    virtual void setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer) = 0;

    /**
     * Gets information about the asset.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @return true for success, false for failure.
     */ 
    virtual bool querySourceUri(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) = 0;

    /**
     * Seek to a given position in the stream.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     */
    virtual void seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) = 0;

    /**
     * Get the achieved seek position from the last seek request.
     * This call will block until the seek request has completed.
     * @param[out] boundaryClipping Set to indicate if the seek request was
     *                              clipped to an asset boundary.
     * @return The attained seek position.
     */
    virtual int getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping) = 0;

    /**
     * Get the current position in the stream.
     * @param positionMode The point in the stream the current position should be relative to.
     * @return The current position in the stream relative to the given position mode.
     */
    virtual int getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode) = 0;

    /**
     * States whether the subchannels should be refreshed.
     */
    virtual void refreshSubchannels() = 0;

    /**
     * Used by the host app to signal that the current channels streams should be refreshed.
     */
    virtual void refreshStreams() = 0;

    /**
     * the callback to the host app, with the required data so that it can state which subchannals can be used.
     * @param[in] subchanCollection The collection containing all the subchannel details.
     * @param[in] subchanCollectionSize The number of subchannels contained in subchanCollection.
     * @param[in] chunkDurationMs The average duration of a chunk in milliseconds.
     */
    void refreshSubchannelsCallback(DEPRECATED_ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs);

    /**
     * the callback to the host app, with the required data so that it can state which streams can be used.
     * @param[in] streams The collection containing all the stream details.
     * @param[in] noOfStreams The number of streams contained in 'streams'.
     */
    virtual void refreshStreamsCallback(DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams) = 0;

    /**
     * Signals to the host app that there is now matching audio & video, and that it should start the decoders.
     * param[in] renderType The mode to initialise the decoders in.
     */
    virtual void renderData(const DEPRECATED_ABR_RENDER_TYPE renderType) = 0;

    /**
     * Callback to the application to notify it of review buffer expiration.
     * @param expiringInMs The number of milliseconds the review buffer is expiring in.
     */
    void handleReviewBufferExpiring(const unsigned long expiringInMs);

    /**
     * Callback to the application to find out which action to take on index
     * retrieval errors.
     * @param abrStatus A status describing the index retrieval error.
     */
    DEPRECATED_RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const DEPRECATED_ABR_STATUS abrStatus);

    /**
     * Callback to the application to find out which action to take on content
     * retrieval errors that would lead to playback stop.
     * @param abrStatus A status decribing the content retrieval error.
     */
    DEPRECATED_RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const DEPRECATED_ABR_STATUS abrStatus);

    /**
     * Callback to the application to notify it that the initial portion of a
     * stream after initial tune, channel change or seek is missing chunks.
     */
    void handleInitialContentUnavailable();

    /**
     * Callback to the application to notify it that the transition of a change
     * to the currently delivery mode has taken effect.
     * @param oldDeliveryMode The previous delivery mode.
     * @param newDeliveryMode The new delivery mode.
     */
    void handleDeliveryModeChangeCompleteNotification(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);

    /**
     * Callback to the application to notify it that the flush op has completed
     */
    virtual void handleFlushCompleteNotification();

    /**
     * Set the new target duration for tune time after a channel change.
     * @param[in] newTuneTime The new target tune time.
     */
    virtual void setNewTuneTime(const unsigned long newTuneTime) = 0;

    /**
     * Called by the host once a request to asynchronously pre-process a chunk is complete.
     * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK,
     *                   any other value indicates some kind of failure.
     * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
     * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
     */

    virtual void notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                     const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                     const unsigned long resultantDataLength) = 0;


        
    /**
     * Serialise the current state (observed transfer speeds etc.) of the session to allow it to be restored later.
     * @param[in] buffer Pointer to the buffer to serialise the session into.
     * @param[in,out] bufferLength Length of the buffer pointed to by buffer. On return it will hold the number of bytes actually written into the buffer.
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
     * @return ABR_SERIALISE_SESSION_FAILED in any other failure case (e.g. invalid session or buffer pointer).
    */
    virtual  DEPRECATED_ABR_SERIALISE_SESSION_RETURNS serialiseSession(char * buffer, int * bufferLength){
        return DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS;
    }

        
    /**
     * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
     * @param[in] buffer Pointer to the buffer to restore the session from.
     * @param[in,out] bufferLength Length of the buffer pointed to by buffer. 
     * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
     * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid session or buffer pointer).
    */
    virtual DEPRECATED_ABR_SERIALISE_SESSION_RETURNS restoreSession(char * buffer, int * bufferLength){
        return DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS;
    }
    

    /** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
     *
     * @param[in] session  The session to set the bounds on.
     * @param[in] start The start time beyond which seeking cannot occur.
     * @param[in] end The end time beyond which seeking cannot occur.
     * @pre The session must be in the stopped state.
     */
    virtual void setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end){

    }


    /** Seek to an absolute time.
     *
     * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
     * @param[in] session  The session to perform the seek on.
     * @param[in] seekTime The time to seek to, milliseconds since epoch ("1970-01-01T00:00.00:00Z").
     * @sa #AbrSeek
     */

    virtual void seekToDate(const abr_uint64_t seekTime){

    }

    /** Register a callback, to be called when a particular UTC time has been reached.
     *
     * @param[in] session The session to generate the notification on.
     * @param[in] notificationTime The UTC time that the notification should be generated at.
     * @param[in] opaqueData The opaque data that shall be supplied to the callback.
    **/

    virtual int registerUtcNotification(const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData ){
        return 0;

    }

    /** Un-register an existing callback from a session.
     *
     * @param[in] session The session remove the notification from.
     * @param[in] notificationHandle The notification handle to remove from the session.
     */

    virtual void unregisterUtcNotification(const int notificationHandle){

    }





    /**
     * Handle notification from decoder that it has underflowed.
     */
    virtual void handleDecoderUnderflow();

    /**
     * Get a copy of the session configuration data
     */
    DEPRECATED_ABR_SESSION_CONFIG getAbrSessionConfig(void);

    /**
     * Call the PreProcessAsync callback
     */
    int callPreProcessAsyncCb(const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo,
                              const unsigned char *const sourceData,
                              unsigned char *const intermediateBuffer,
                              unsigned char *const destinationBuffer,
                              const unsigned long dataLength,
                              DEPRECATED_ABR_PREPROCESS_RESULT *const result);

    /**
     * Set trick speed and direction
     * @param trickModeType The type of trickmode to do (smooth/i-frame)
     * @param trickModeSpeedDirection The playback speed
     * @return An enumeration indicating if the trick mode request was successful
     */
    virtual DEPRECATED_ABR_SET_TRICK_SPEED_RESULT setTrickSpeed(const enum DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) = 0;
    
    /**
     * Get the pts of the last displayed video frame 
     */
    DEPRECATED_ABR_PTS_90_KHZ getLastDisplayPts();

    /// The system counter instance - used in the base class for timeouts on callbacks.
    mutable SystemCounter m_systemCounter;

    template<typename CallbackInstanceType, typename Func>
    void execCallback(const char *const callbackName, const int maxDurationMs, Func f);

    template<typename CallbackInstanceType, typename Func, typename Arg1>
    void execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1);

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2>
    void execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2);

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3>
    void execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3);

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
    void execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4);

    template<typename CallbackInstanceType, typename Func, typename ReturnType>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6);

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7>
    ReturnType execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7);

    void handleEndOfData();
    void handleStatusNotification(const DEPRECATED_ABR_STATUS statusCode);

protected:
    int preProcessChunk(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *const chunk, DEPRECATED_ABR_PREPROCESS_INFO *preProcessInfo);
    bool handleDelayStart(const DEPRECATED_ABR_CHUNK_INFO &chunkInfo);
    void handleStartOfData();
    void handleStartOfChunk(const DEPRECATED_ABR_CHUNK_INFO* chunkInfo);
    void handleData(const unsigned char *const ts, const unsigned long tsLength);
    void handleEndOfChunk();
    void handleStartOfAssetDownload(const DEPRECATED_ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0);
    void handleEndOfAssetDownload();
    void handleStatistics(DEPRECATED_ABR_FEEDBACK_DETAIL &feedback);
    void handleStreamingReady(const DEPRECATED_ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange);
    int preProcessAsync(const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                DEPRECATED_ABR_PREPROCESS_RESULT *const result);

    virtual void handleKeyUriChange(const char *const keyUri);
    virtual void handleAssetDetailChange(const DEPRECATED_ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0);

    void handleDemuxDataAvailable(const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount, const DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
    void handleH264Video(const DEPRECATED_ABR_PES *const pes, const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount);
    void handleTick(const DEPRECATED_ABR_PTS_90_KHZ tick);
    void handleAudio(const DEPRECATED_ABR_PES *const pes);
    void handleAllPes(const DEPRECATED_ABR_PES *const pes);

    /**
     * Downloader Callback to the host application to notify it of an MPD update
     * @param data string representation of the new DASH MPD document
     * @param length The length of data
     * @param manifestUrl The original url of the manifest
     * @return A flag indicating success
     */
    DEPRECATED_ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl);

    /**
     * Downloader Callback to establish the locality of an asset
     * @param url The url of the asset to be queried
     * @param[out] localThreshold Populated with the host applications local threshold value
     * @return A value indicating the locality of the url (localThreshold or lower indicates local)
     */
    int checkUrlProximity(const char *url, int *localThreshold);

    /**
     * Download callback to store a segment locally
     * @param[in] data The actual segment data
     * @param[in] dataLength The length of data
     * @param[in] chunkInfo A structure containing information about a chunk retrieved from a remote server
     * @param[in,out] segmentInfo A structure containing info about the segment. On return it contains info about the stored segment
     * @param[in] downloadProgress A structure containing information about the progression of the download
     * @return A value indicating success
     */
    DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength, const DEPRECATED_ABR_CHUNK_INFO *chunkInfo, DEPRECATED_ABR_SEGMENT_INFO *segmentInfo, DEPRECATED_ABR_DOWNLOAD_PROGRESS *downloadProgress);

    /**
     * Download callback to notify host app when the segment proximity has change
     * @param[in] oldProximity The previous proximity value
     * @param[in] newProximity The current proximity value
     * @return A value indicating whether playback should continue
     */
    DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity);

    DEPRECATED_ABR_HTTP_HANDLE createHttpContentDownload(const unsigned long maximumMemoryPoolSize);
    void destroyHttpContentDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle);
    void setRequestTimeout(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout);
#ifdef ABR_BYTE_RANGE_SUPPORTED
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t* byteRangeOffset, const abr_uint64_t* byteRangeLength);
#else
    DEPRECATED_ABR_DOWNLOAD_STATUS downloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData);
#endif
    void freeCyclicObjectData(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);    
    DEPRECATED_ABR_DOWNLOAD_STATUS continueDownloadCyclicObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *objectData, DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize);
    int getPendingDownloadCyclicObjectSize(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, DEPRECATED_ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
    int downloadObject(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength);
    void freeObjectData(char* objectData);
    void cancelDownload(DEPRECATED_ABR_HTTP_HANDLE downloadHandle);
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    DEPRECATED_ABR_HEADER_PARSE_STATUS getResponseHeader(DEPRECATED_ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue);
#endif
    /// The default tolerance for callbacks to return in before complaining.
    static const int m_defaultCallbackReturnTimeExpectation;

    /// Session configuration parameters
    DEPRECATED_ABR_SESSION_CONFIG m_sessionConfig;

    /// The callbacks configured for this session.
    DEPRECATED_ABR_CALLBACKS m_callbacks;

    /// The user data associated to this session.
    DEPRECATED_ABR_USER_DATA m_userData;
};

/**
 * Create and return a new AbrBridgeSmoothStream instance
 * @param callbacks The library callbacks to use.
 * @param config A structure containing the session configuration parameters
 * @return a new AbrBridgeSmoothStream instance
 */
AbrBridgeBase *CreateAbrBridgeSmoothStream(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config);

/**
 * Create and return a new AbrBridgeSmoothStreamDownload instance
 * @param callbacks The library callbacks to use.
 * @param config A structure containing the session configuration parameters
 * @return a new AbrBridgeSmoothStreamDownload instance
 */
AbrBridgeBase *CreateAbrBridgeSmoothStreamDownload(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config);

} // namespace legacy_abr

#ifdef ABR_ENABLE_LOGGING

template<>
inline legacy_abr::porting::string paramToStr<DEPRECATED_ABR_STATUS>(DEPRECATED_ABR_STATUS v) {
    switch (v) {
        case (DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_NOT_A_PROBLEM") ; break;
        case (DEPRECATED_ABR_STATUS_BANDWIDTH_TOO_LOW) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_BANDWIDTH_TOO_LOW") ; break;
        case (DEPRECATED_ABR_STATUS_BANDWIDTH_OK) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_BANDWIDTH_OK") ; break;
        case (DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT") ; break;
        case (DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION") ; break;
        case (DEPRECATED_ABR_STATUS_POINTER_NOT_FOUND) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_POINTER_NOT_FOUND") ; break;
        case (DEPRECATED_ABR_STATUS_MALFORMED_URI) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_MALFORMED_URI") ; break;
        case (DEPRECATED_ABR_STATUS_BUFFER_IS_EMPTY) : return legacy_abr::porting::string("ABR_STATUS_BUFFER_IS_EMPTY") ; break;
        case (DEPRECATED_ABR_STATUS_BUFFER_HAS_DATA) : return legacy_abr::porting::string("ABR_STATUS_BUFFER_HAS_DATA") ; break;
        case (DEPRECATED_ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE") ; break;
        case (DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED") ; break;
        case (DEPRECATED_ABR_STATUS_BANDWIDTH_STARVATION) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_BANDWIDTH_STARVATION") ; break;
        case (DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_COMPLETE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_COMPLETE") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT") ; break;
        case (DEPRECATED_ABR_STATUS_OBJECT_NOT_AVAILABLE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_OBJECT_NOT_AVAILABLE") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE") ; break;
        case (DEPRECATED_ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT") ; break;
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR") ; break;

        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA") ; break;
        case (DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED) : return legacy_abr::porting::string("DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED") ; break;
#endif
        default : return legacy_abr::porting::string(""); break;
    }
}

#endif // ABR_ENABLE_LOGGING


#include "ABRBridgeInline.h"

#endif
