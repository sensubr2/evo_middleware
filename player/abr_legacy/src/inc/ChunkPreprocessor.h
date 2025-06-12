/*
 * Copyright (c) 2013: NDS Limited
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
#ifndef CHUNKPREPROCESSOR_H
#define CHUNKPREPROCESSOR_H

#include "ChunkSegmenter.h"
#include "ConsumerCallback.h"
#include "DeliveryQueue.h"
#include "ExtMediaStreamData.h"
#include "IFrameTrickModeFilter.h"
#include "PortableObjects.h"
#include "PreprocessInfo.h"
#include "Primitive.h"
#include "SmoothTrickModeFilter.h"
#include "SelectedStreamPublishingInterface.h"
#include "StreamReferencePoint.h"
#include "ThreadObject.h"
#include "TrickModeConfiguration.h"
#include "TrickModeFilter.h"
#include "Uri.h"
#include "ExtMediaStreamData.h"

namespace legacy_abr {

/// Forward declaration of downloadable segment.
class DownloadableSegment;

class BaseChunkPreprocessor {
public:
    /**
     * Accept a chunk for preprocessing (adds it to the m_receivedData queue)
     */
    virtual void acceptChunk(porting::shared_ptr<Chunk> chunk) = 0;

    /**
     * Called from AbrBridge::notifyPreProcessingComplete
     * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK, any other value indicates some kind of failure.
     * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
     * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
     */
    virtual void notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result, const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo, const unsigned long resultantDataLength) = 0;

    /**
     * Called from the receiver thread to pass the data streams that are available from the master m3u8.
     * @param[in] extMediaData Container populated with entries for each stream.
     */
    virtual void acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData) = 0;

    /**
     * Used by the receiver to publish an interface, so that 2 way communication can be achieved.
     * @param[in] receiverInterface The interface the preprocesser can use to pass information to the receiver.
     */
    virtual void setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface) = 0;

    /**
     * Save chunk numbers of those external media chunks that could not be successfully donwloaded, so we do not try to download them again.
     * @param[in] label Label of the stream to which the chunk belongs.
     * @param[in] segmentNumber Segment number of the segment that could not be downloaded.
     */
    virtual void saveNotDownloadedChunk(const porting::string label, const unsigned long segmentNumber) = 0;

    /**
     * Check if this external media chunk has failed to download before.
     * @param[in] label Label of the stream to which the chunk belongs.
     * @param[in] segmentNumber Number of the segment to check.
     * @return True if this chunk has failed to download before.
     */
    virtual bool chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber) = 0;

    /**
     * Set m_streamSynchingRequired to true, so that the streams will be resynced.
     */
    virtual void setStreamSyncingRequired() = 0;

};

/**
 * Asynchronously preprocess chunks by decrypting and segmenting.
 */
class ChunkPreprocessor : public BaseChunkPreprocessor, private ThreadObject<ChunkPreprocessor> {
public:
    /**
     * Create a new chunk preprocessor which publishes to the given queue.
     * @param sessionConfig The current session config
     * @param deliveryQueue The delivery queue to publish to.
     * @param streamReferencePoint A reference point in the stream to use for PCR calculation.
     * @param preprocessorCallback The callback interface to use for pre-processing chunks.
     * @param isAPlaybackSession flag indicating that this is a playback session not download
     */
     ChunkPreprocessor(const DEPRECATED_ABR_SESSION_CONFIG &sessionConfig,
                       BaseDeliveryQueue & deliveryQueue,
                       StreamReferencePoint & streamReferencePoint,
                       PreprocessorCallback & preprocessorCallback,
                       const bool isAPlaybackSession);

    /**
     * Destructor which joins the preprocessor thread.
     */
    ~ChunkPreprocessor();

    /**
     * Shut down the chunk preprocessor, join the preprocessing thread.
     */
    void shutdown();

    /**
     * Accept a chunk for preprocessing (adds it to the m_receivedData queue)
     */
    void acceptChunk(porting::shared_ptr<Chunk> chunk);

    /**
     * Thread function.
     */
    void operator()();

    /**
     * Called from AbrBridge::notifyPreProcessingComplete
     * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK, any other value indicates some kind of failure.
     * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
     * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
     */
    void notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result, const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo, const unsigned long resultantDataLength);


    // See BaseChunkPreprocessor
    void acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData);
    // See BaseChunkPreprocessor
    void setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface);

    // See BaseChunkPreprocessor
    void saveNotDownloadedChunk(const porting::string label, const unsigned long segmentNumber);

    // See BaseChunkPreprocessor
    bool chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber);

    // See BaseChunkPreprocessor
    void setStreamSyncingRequired();

    /**
     * A method that can be called from the host app to filter the streams.
     * @param[in] refreshStreams A true/false value setting whether the host app wishes to refresh the stream list.
     */
    void setDoRefreshStreams(const bool refreshStreams);

private:
    
    /**
     * Process the received data queue - adds received chunks to the relevant processing queue
     */
    void processReceivedData();
    
    /**
     * Process all pending data (waiting in the raw, decrypted and segmentable queues)
     */
    void processPendingData();
    
    /**
     * Process the raw data queue
     */
    void processRawData();
    
    /**
     * Decrypt what we can of the raw data
     * @param startChunk The first chunk in the raw data queue 
     * @param stopChunk The last chunk in the raw data queue to be decrypted
     * @param countDecryptableChunks The number of chunks to be decrypted
     * @return True if decryption occurred.
     */
    bool decryptRawSegmentData(porting::shared_ptr<Chunk> startChunk,
                                              porting::shared_ptr<Chunk> stopChunk,
                                              unsigned int countDecryptableChunks);
    
    /**
     * Invokes the actual preprocessing callback on a chunk
     * @param chunk The chunk to be preprocessed and decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @return A flag indicating if the preprocessing was successful
     */
    bool preprocess(Chunk &chunk, const bool isStartOfSegment);
    
    /**
     * Parse a segment prior to delivery
     * @param chunk This is a chunk that holds a FULL SEGMENT to be parsed
     */
    void parseFullSegment(Chunk &chunk);

    /**
     * Try the asynchronous decryption callback on a chunk
     * @param chunk The chunk to be decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @param preProcessInfo the preprocess info for the chunk
     * @param success a flag to indicate success of the decryption
     * @return The actual status code from the callback
     */
    DEPRECATED_ABR_PREPROCESS_RESULT callPreProcessAsync(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success);
    
    /**
     * Try the synchronous decryption callback on a chunk
     * @param chunk The chunk to be decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @param preProcessInfo the preprocess info for the chunk
     * @param success a flag to indicate success of the decryption
     */
    void callPreProcessChunk(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success);
    
    /**
     * Invokes the actual preprocessing callback on an audio chunk
     * @param chunk The chunk to be preprocessed and decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @return A flag indicating if the preprocessing was successful
     */
    bool preprocessAudio(Chunk &chunk, const bool isStartOfSegment);
    
    /**
     * Try the asynchronous decryption callback on an audio chunk, decryption routine is expected to calculate the DEPRECATED_ABR_PREPROCESS_INFO::referencePts for the chunk
     * @param chunk The chunk to be decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @param preProcessInfo the preprocess info for the chunk
     * @param success a flag to indicate success of the decryption
     * @return The actual status code from the callback
     */
    DEPRECATED_ABR_PREPROCESS_RESULT callPreProcessAudioAsync(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success);
    
    /**
     * Try the synchronous decryption callback on an audio chunk, decryption routine is expected to calculate the DEPRECATED_ABR_PREPROCESS_INFO::referencePts for the chunk
     * @param chunk The chunk to be decrypted
     * @param isStartOfSegment A flag indicating that we're preprocessing a new segment
     * @param preProcessInfo the preprocess info for the chunk
     * @param success a flag to indicate success of the decryption
     */
    void callPreProcessAudioChunk(Chunk &chunk, const bool isStartOfSegment, DEPRECATED_ABR_PREPROCESS_INFO &preProcessInfo, bool &success);

    /**
     * Return a flag indicating if there is data waiting to be processed
     * @return a flag indicating if there is data waiting to be processed
     */
    bool dataIsPending();

    /// @returns true if one of the external streams has queued data for delivery
    bool externalStreamsHaveData();
    
    /**
     * Handle a preprocessing returncode of PREPROCESSING_FAILED
     * @param chunk The chunk the preprocessing was attempted on
     * @return A flag indicating if the pre-processing can be considered successful
     */
    bool handlePreprocessingFailed(Chunk &chunk);
    
    /**
     * Handle a preprocessing returncode of PREPROCESSING_FAILED
     * @param chunk The chunk the preprocessing was attempted on
     * @param isStartOfSegment True if the chunk is start of segment
     * @param preProcessInfo The chunk will be updated with this info 
     * @return A flag indicating if the pre-processing can be considered successful
     */
    bool handlePreprocessingNotDone(Chunk &chunk, const bool isStartOfSegment, const PreprocessInfo& preProcessInfo);
    
    /**
     * If the provided downloadable segment has a different decryption key URI
     * to the previously presented URI, then raise it to the application and
     * take a record of the URI as the most recently raised decryption URI.
     * @param downloadableSegment The next downloadableSegment presented to the application.
     */
    void raiseDecryptUrlChangeIfRequired(const porting::shared_ptr<DownloadableSegment> &downloadableSegment);
    
    /// static const for the decrypt block size of 16 
    static const unsigned int m_cipherBlockLength = 16;
    
    /**
     * Configure a trick mode filter and add it to the list of trick mode filters.
     * @param[out] T The type of the trick mode filter.
     * @param[in] filter The filter to configure.
     * @param[out] configureDeliverer Cleared if the trick mode filter requires no downstream trick mode configuration.
     * @param[in] trickModeSpeedDirection The speed and direction of the trick mode request.
     */
    template<typename T>
    void addFilter(T &filter, bool &configureDeliverer, const trick_mode::TrickModeConfiguration &trickModeConfiguration);

    /**
     * Configure the filters to use during preprocessing to support trick mode.
     * @param trickModeType The type of trick mode.
     * @param trickModeSpeedDirection The speed and direction of the trick mode.
     * @return True if the trick mode filters should be used to configure the deliverer.
     */
    bool setTrickModeFilters(const trick_mode::TrickModeConfiguration &trickModeConfiguration);

    /**
     * Return the trick mode configuration.
     * Queries the first trick mode filter for the current configuration.
     * @return Returns the trick mode configuration.
     */
    trick_mode::TrickModeConfiguration getTrickModeConfiguration() const;

    /**
     * A key URI that begins with "81" has an odd polarity
     * A key URI that begins with "80" has an even polarity
     * @return true if the URI appears to have an odd polarity
     */
    bool isUriKeyOdd(Uri key) const;

    /**
     * Add the streams from the master playlist to the stream collection.
     * @param streamCollection The stream collection to add to.
     */
    void addMasterStreams(porting::vector<DEPRECATED_ABR_STREAM_DETAIL> &streamCollection);

    /**
     ***** Make sure you have the m_streamContainerMutex before calling *****
     * Updates the selection choices from the master m3u8 streams. Also removes them from the container.
     * @param allStreams The container we parse and change.
     */
    void updateStreamSelection(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>& allstreams);

    /**
     * Checks for external stream synchronisation and only publishes this chunk if everything is synced, otherwise we must wait for more data
     * @param chunk The video chunk to try to publish
     * @returns true if publication was successful.
     */
    bool attemptChunkPublication(porting::shared_ptr<Chunk> chunk);

    /// Lists of shared_ptrs containing auto_ptrs might seem odd, but...
    /// 1) there's no release() method on boost::shared_ptr
    /// 2) we must publish it as a shared_ptr since the non-boost version is
    ///    not thread safe.
    /// 3) We cannot safely put auto_ptrs into a stl container.
    
    /// A typedef for the data on all queues
    typedef porting::list<porting::shared_ptr<Chunk> > QueuedDataType;
    
    /// The configuration of this session provided at session creation time.
    const DEPRECATED_ABR_SESSION_CONFIG &m_sessionConfig;
    
    /// The delivery queue to deliver to.
    BaseDeliveryQueue &m_deliveryQueue;

    /// The place to publish tuning detail to.
    StreamReferencePoint &m_streamReferencePoint;

    /// Callback interface for decryption.
    PreprocessorCallback &m_callback;

    /// A mutex to protect the received data queue
    porting::mutex m_receivedDataMutex;

    /// A condition to indicate a chunk has been received
    porting::condition m_chunkReceivedCondition;

    /// A mutex to protect the stream container
    porting::mutex m_streamContainerMutex;

    /// the bitrate of the previous chunk to be processed.
    porting::string m_lastBitrate;

    /// A flag to indicate if we're shutting down.
    volatile bool m_moribund;

    /// A flag to indicate whether this is a playback session. Alternative is download session.
    Primitive<bool, false> m_isPlaybackSession;

    /// The list of chunks that constitute the data received from the receiver thread
    QueuedDataType m_receivedData;
    
    /// The list of chunks that constitute the current raw data
    QueuedDataType m_rawData;
    
    /// The list of chunks that constitute the current decrypted data
    QueuedDataType m_decryptedData;
    
    /// The list of chunks that can be segmented and delivered
    QueuedDataType m_segmentableData;

    struct StreamContent {
        uint16_t streamId;              ///< Id of the audio or subtitle stream
        DEPRECATED_ABR_STREAM_TYPE streamType;     ///< type of the stream, subtitle or audio 
        QueuedDataType streamData;      ///< list of localised chunks for this stream
        legacy_iso13818_1::PCR streamVideoPcr; ///< correction to apply to pcr/pts values to match video clock (same for all streams?)
    };

    /// Vector of lists of chunks for different audio/subtitle streams, must be synchronised relative to m_segmentableData list
    porting::vector<StreamContent> m_externalStreams;

    /// Stores whether the last chunk was missing.
    Primitive<bool, false> m_lastChunkWasMissing;
    
    /// A store for the current ecm polarity
    Primitive<char> m_ecmPolarity;
    
    /// A store for the last cipher block
    porting::vector<unsigned char> m_lastCipherBlock;
    
    /// A store for the last preprocess info
    PreprocessInfo m_lastPreProcessInfo;

    /// A store for the last preprocess info
    PreprocessInfo m_lastAudioPreProcessInfo;
    
    /// A flag indicating that there is new data in the raw data list ready for decryption
    Primitive<bool> m_processRawData;

    /// The last decryption key URI raised to the application.
    Uri m_lastRaisedDecryptKeyUri;
    
    /// A mutex and condition to enable us to wait for the async preprocess to complete
    porting::mutex m_mutexPreprocessing;
    porting::condition m_conditionPreprocessing;
    
    /// A value that can be set when async preprocessing completes
    Primitive<DEPRECATED_ABR_PREPROCESS_RESULT> m_asyncPreprocessResult;
    
    /// The resulting preprocessInfo from async preprocessing
    PreprocessInfo m_asyncPreprocessResultInfo;

    /// The resulting decrypted payload length from async preprocessing
    Primitive<unsigned long> m_asyncPreprocessDataLength;

    /// container for the streams from the master playlist. Populated from the receiver
    porting::vector<ExtMediaStreamData> m_extMediaData;

    /// Interface to pass desired streams back to the receiver class.
    ISelectedStreamPublishingInterface* m_receiverInterface;

    /// Used to indicate whether we must wait and sync streams before we publish any content to the delivery queue.
    Primitive<bool, false> m_streamSyncingRequired;

    /// Used to indicate that we have segmented the current chunk but need to wait for a new subtitle/audio segment before continuing
    Primitive<bool, false> m_segmentableDataAwaitingPublication;

    /// A mutex to protect m_notDownloadedChunks
    porting::mutex m_notDownloadedChunksMutex;

    /// Container for storing segment numbers for those segments that have failed to download for specific media streams.
    typedef porting::pair<porting::string, porting::vector<unsigned long> > NotDownloadedChunksForStream;

    /// Container for storing segment numbers for those segments that have failed to download for all media streams.
    porting::vector<NotDownloadedChunksForStream> m_notDownloadedChunks;

    /// Whether we should do a stream refresh on the next loop.
    volatile bool m_doRefreshStreams;

    /// The number of the incoming audio or subtitle chunks that have not preprocessed yet.
    Primitive<unsigned int,0> m_pendingAudioOrSubtitleChunks;

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
    /// A typedef for the container for trick mode filters.
    typedef porting::vector<trick_mode::TrickModeFilter*> TrickModeFilterCollection;

    /// Container for the configured trick mode filters.
    TrickModeFilterCollection m_enabledTrickModeFilters;

    /// The iframe trick mode filter to use.
    trick_mode::IFrameTrickModeFilter m_iFrameTrickModeFilter;
    /// The smooth trick mode filter to use.
    trick_mode::SmoothTrickModeFilter m_smoothTrickModeFilter;
#endif 
};

}

#endif
