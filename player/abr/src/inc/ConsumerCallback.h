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
#ifndef CONSUMERCALLBACK_H
#define CONSUMERCALLBACK_H

#include "ABR.h"

namespace abr {

/**
 * A callback interface for status changes in the consumer.
 */
struct ConsumerStatusCallback {
    /**
     * Report a status notification back to the client.
     * @param status The status to notify the client of.
     */
    virtual void handleStatusNotification(const ABR_STATUS status) = 0;
    
    /**
     * Notify the client of current ABR playback statistics.
     * @param feedback The current ABR playback statistics.
     */
    virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) = 0;

    /**
     * Downloader Callback to establish the locality of an asset
     * @param url The url of the asset to be queried
     * @param[out] localThreshold Populated with the host applications local threshold value
     * @return A value indicating the locality of the url (localThreshold or lower indicates local)
     */
    virtual int checkUrlProximity(const char *url, int *localThreshold) = 0;

    /**
     * Download callback to notify host app when the segment proximity has change
     * @param[in] oldProximity The previous proximity value
     * @param[in] newProximity The current proximity value
     * @return A value indicating whether playback should continue
     */
    virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) = 0;

    /**
     * Notification that will be raised as we transition from one state to another
     * @param[in] oldState The previous state of the bandwidth policy
     * @param[in] newState The new state of the bandwidth policy
     */
    virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) = 0;

protected:
    virtual ~ConsumerStatusCallback() {}
};

/**
 * Interface used for demultiplexed delivery out of the library.
 */
struct DemuxDelivererCallback {
    /**
     * Virtual destructor.
     */
    virtual ~DemuxDelivererCallback() {}

    /**
     * Handle a block of audio data (delimited by PES headers).
     * Depending on the encoding, this may relate to a single audio frame or to multiple.
     * @param[in] pes The PES data containing the audio.
     * @param[in] streamFlags A bitmask providing information about this chunk within the stream.
     */
    virtual void handleAudio(const ABR_PES *const pes, const unsigned int streamFlags) = 0;

    /**
     * Called once sufficient data is available for streaming to begin.
     * The host application can use the data provided to initialise its decoders.
     * @param[in] nals The NAL data associated with the first video frame. This shall contain parameter sets.
     * @param[in] nalCount The number of NALs in the first frame.
     * @param[in] audioSpecificConfig The audio initialisation data as parsed from the stream.
     */
    virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) = 0;
    /**
     * Handle a block of video data (delimited by PES headers, most likely one frame).
     * @param[in] pes The PES header associated with the video frame.
     * @param[in] nals The NALs data associated with the video frame.
     * @param[in] nalCount The number of nals in the frame.
     */
    virtual void handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) = 0;
    /**
     * Called periodically to update the timeline.
     * @param[in] tick The clock against which the A/V is paced.
     */
    virtual void handleTick(const ABR_PTS_90_KHZ tick) = 0;

    /**
     * Handle a block of audio or video data in PES format.
     * @param[in] pes The PES data containing the content.
     * @param[in] streamFlags A bitmask providing information about this chunk within the stream.
     */
    virtual void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) = 0;
};

/**
 * A callback interface for handling the delivery of data to the client.
 * (ConsumerStatusCallback is inherited virtually so that the same object can implement DelivererCallback and ReceiverCallback interfaces)
 */
struct DelivererCallback : public virtual ConsumerStatusCallback, public DemuxDelivererCallback {
    /**
     * Notify the client of start of playback.
     */
    virtual void handleStartOfData() = 0;

    /**
     * Notify the client of start of playback of a chunk.
     * @param segmentInfo The information associated with the segment. It may be NULL if the chunk is missing.
     */
    virtual void handleStartOfChunk(const ABR_CHUNK_INFO* segmentInfo) = 0;

    /**
     * Deliver some data to the client.
     * @param ts A pointer to the start of the buffer to deliver.
     * @param tsLength The number of bytes within the buffer to deliver.
     * @param streamFlags A bitmask providing information about this chunk within the stream.
     */
    virtual void handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags) = 0;

    /**
     * Render a frame in I-frame trick mode playback.
     * @param renderType The decoder control instruction.
     */
    virtual void renderData(const ABR_RENDER_TYPE renderData) = 0;

    /**
     * Notify the client of end of playback of the current chunk.
     */
    virtual void handleEndOfChunk() = 0;

    /**
     * Notify the client of the end of data delivery for the current stream.
     */
    virtual void handleEndOfData() = 0;

    /**
     * Notify the client that we are ready to stream.
     * @param chunkInfo The information associated with the first segment to be delivered.
     * @param followingFlush Indicates if the streaming ready was raised following a flush.
     * @param followingEcmPsiChange Indicates if the streaming ready is being reraised because of ECM/PSI change.
     */
    virtual void handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) = 0;

    /**
     * Notify the client that the initial content in the stream is unavailable.
     */
    virtual void handleInitialContentUnavailable() = 0;

    /**
     * Notify the client that a request to change the delivery mode has taken effect.
     * @param oldDeliveryMode The last delivery mode.
     * @param newDeliveryMode The new delivery mode.
     */
    virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) = 0;

    /**
     * Notify the client that a flush request has completed.
     */
    virtual void handleFlushCompleteNotification() = 0;
    /**
     * @return true if delay start callback is available, else false (no action was taken).
     */
    virtual bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) = 0;
    
    virtual void handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) = 0;
protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~DelivererCallback() {}
};

/**
 * A callback interface for handling preprocessing of downloaded chunks.
 */
struct PreprocessorCallback {

    /**
     * Asynchronously preprocess some data.
     * @see {ABR_ASYNC_PREPROCESS_CHUNK}.
     */
    virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result) = 0;

    /**
     * Handle a key change in the application.
     * @see {ABR_HANDLE_KEY_URI_CHANGE}.
     */
    virtual void handleKeyUriChange(const char *const keyUri) = 0;

    /**
     * Notify the application of available streams and allow filtering.
     * @see {ABR_REFRESH_STREAMS}.
     */
    virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) = 0;

    /**
     * Notify the application of available license metadata from manifest.
     * @see {ABR_LICENSE_ACQUISITION}.
     */
    virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) = 0;

    /**
     * Notify host that seek is complete and provide the last seek position
     */
    virtual void seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const DurationMs lastSeekPosition) = 0;

protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~PreprocessorCallback() {}
};

/**
 * A callback interface for requesting download events from the client.
 */
struct HttpDownloadCallback {

    /**
     * @see {AbrFreeCyclicObjectData}.
     */
    virtual void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) = 0;
protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~HttpDownloadCallback() {}
};



/**
 * A callback interface for handling events generated by the receiver.
 * (ConsumerStatusCallback is inherited virtually so that the same object can implement DelivererCallback and ReceiverCallback interfaces)
 */
struct ReceiverCallback : public virtual ConsumerStatusCallback {
    /**
     * @see {ABR_START_OF_ASSET_DOWNLOAD}.
     */
    virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) = 0;
    /**
     * @see {ABR_END_OF_ASSET_DOWNLOAD}.
     */
    virtual void handleEndOfAssetDownload() = 0;
    /**
     * @see {ABR_REFRESH_SUBCHANNELS}.
     */
    virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) = 0;
    /**
     * @see {ABR_REVIEW_BUFFER_EXPIRING}.
     */
    virtual void handleReviewBufferExpiring(const DurationMs expiringInMs) = 0;
    /**
     * @see {ABR_RETRIEVAL_ERROR}.
     */
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) = 0;
    /**
     * @see {ABR_RETRIEVAL_ERROR}.
     */
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) = 0;
    /**
     * @see {ABR_RETRIEVAL_ERROR_EX}.
     */
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) = 0;
    /**
     * @see {ABR_INDEXING_RETRIEVAL_ERROR_EX}.
     */
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo) = 0;
    /**
     * @see {ABR_START_OF_ASSET_DOWNLOAD}.
     */
    virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo) = 0;
    /**
     * @see {ABR_HANDLE_PERIOD_TRANSITION}. Bundles the previous and next period ID into ABR_PERIOD_TRANSITION_INFO
     * along with the stream type for which this call is being made and returns the handling indicator.
     */
    virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) = 0;

    /**
     * @see {ABR_SEGMENT_URI_DETAILS}.
     */
     virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList) = 0;
protected:
    /**
     * Prohibit deletion of interface instance from base class.
     */
    virtual ~ReceiverCallback() {}
};

} // namespace abr

#endif
