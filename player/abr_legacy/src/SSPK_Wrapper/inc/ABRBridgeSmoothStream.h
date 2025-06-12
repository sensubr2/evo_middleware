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
#ifndef ABRBRIDGE_SMOOTH_STREAM_H
#define ABRBRIDGE_SMOOTH_STREAM_H

#include <semaphore.h>

#include "pkPAL.h"
#include "pkSockets.h"
#include "pkExecutive.h"
#include "platPrivate.h"

#include "ISmoothTransport.h"

#include "AbrCommon.h"
#include "ABRBridgeBase.h"
#include "Primitive.h"
#include "SystemCounter.h"
#include "SystemCounterCallback.h"
#include "SoftwarePCR.h"
#include "UserCallLogger.h"
#include "WorkThread.h"

#include "HaltoABRBridge.h"


#define INVALID_STREAM_ID   0xFFFFFFFF

#define AES_BLOCK_SIZE (16U)

namespace legacy_abr {

/**
 * Structure to hold global data that needs to be shared between smooth streaming bridge classes
 */
class SmoothStreamFactory {
public:

    void Init();
    void Destroy();

    Primitive<int,0> m_refCount;
    porting::mutex m_lock;
};

/**
 * Provides a bridge between C++ callbacks and ABR C callback interface.
 * Instantiates the required receiver and deliverer instances based on
 * configuration.
 */
class AbrBridgeSmoothStream :
    public AbrBridgeBase,
    public SSPK::ISmoothTransportStatusSink,
    public SSPK::ISmoothTransportErrorSink,
    public SSPK::IManifestReadyCallback,
	public IStreamsSelectedCallback,
	public IFragmentCallback {

public:
    /**
     * Constructs a new ABR bridge.
     * @param callbacks The library callbacks to use.
     * @param config A structure containing the session configuration parameters
     */
    AbrBridgeSmoothStream(
        const DEPRECATED_ABR_CALLBACKS &callbacks,
        const DEPRECATED_ABR_SESSION_CONFIG &config,
        const std::string *id = NULL);

    /**
     * Stop the ABR library.
     */
    virtual ~AbrBridgeSmoothStream();
    
    void storeDRMObjectHandle(legacy_abr::porting::uint32_t objHandle);
    
    /**
     * A struct to provide a callback for DownloadFragmentAsync in the handleSubtitlePes method.
     */
    struct HandleSubtitlePesFragmentCallback : public IFragmentCallback {
        AutoRefPtr<IRefBuffer> m_apFragmentData;
        AbrBridgeSmoothStream* m_pAbrBridge;

        HandleSubtitlePesFragmentCallback(AbrBridgeSmoothStream* pAbrBridge) : m_pAbrBridge(pAbrBridge) {};

        HRESULT OnFragmentData(_In_ HRESULT hrResult,
                               _In_ CHUNK_INFO* pChunkInfo,
                               _In_opt_ IRefBuffer* pBuffer,
                               _In_ bool fFinalBuffer,
                               _In_ size_t cbTotalSize ) {
            if(pkSUCCEEDED(hrResult) && pBuffer != NULL) {
                m_apFragmentData.Set(pBuffer);

                DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
                portion._data = m_apFragmentData->Data();
                portion._dataLength = m_apFragmentData->Length();
                // how to handle case of cbTotalSize > pBuffer length?
                // not sure SSPK ever performs multi-part fragment downloads

                m_pes._data = &portion;

                porting::mutex::scoped_lock lock(m_pAbrBridge->m_handlePesExecCallbackMutex);

                m_pAbrBridge->execCallback<CallbackInstance>("handlePes", m_defaultCallbackReturnTimeExpectation, m_pAbrBridge->m_callbacks._smoothStreaming._handlePes, m_pAbrBridge, &m_pes);
            } else {
                LOG_WARNING("Invalid subtitle fragment data: hrResult=" + paramToStr(hrResult) + " pBuffer=" + paramToStr(pBuffer) + " m_pes=" + paramToStr(&m_pes));
            }
            return(S_OK);
        }

        void setPes(const DEPRECATED_ABR_PES* pes) {
            m_pes = *pes;
        }
    private:
        DEPRECATED_ABR_PES m_pes;
        porting::condition m_conditionVariable;
    };


    legacy_abr::porting::uint32_t retrieveDRMObjectHandle();

    /**
     * Get the next pending speed
     * @return The pending speed to be used on next play operation
     */
    int getPendingSpeed();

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
     * Seek to a given position in the stream.
     * This call does not do the actual seek (because that would cause immediate playback)
     * But sets up pending seek details that are acted upon once delivery is requested
     * via AbrStart or AbrResume.
     * @param seekPosition The seek position value for the relevant mode.
     * @param positionMode The position mode to use for intepreting the seek position.
     */
    void seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /**
     * Get the achieved seek position from the last seek request.
     * This method simply returns the "pending seek values" calculated during a call to seek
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
    int getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode) ;

    /**
     * States whether the subchannels should be refreshed.
     */
    void refreshSubchannels();

    /**
     * Used by the host app to signal that the current channels streams should be refreshed.
     */
    virtual void refreshStreams();

    /**
     * Set the new target duration for tune time after a channel change.
     * param[in] newTuneTime The new target tune time.
     */
    void setNewTuneTime(const unsigned long newTuneTime);

    /**
     * Set trick speed and direction
     * @param trickModeType The type of trickmode to do (smooth/i-frame)
     * @param trickModeSpeedDirection The playback speed
     * @return An enumeration indicating if the trick mode request was successful
     */
    virtual DEPRECATED_ABR_SET_TRICK_SPEED_RESULT setTrickSpeed(const enum DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection);

    /**
     * Enqueue the doHandleDecoderUnderflow to the worker thread.
     */
    virtual void handleDecoderUnderflow();

    virtual void StreamSelectedCallback(_In_ StreamSelectedEventArgs* pEventArgs);

    virtual pkRESULT OnFragmentData(_In_ pkRESULT hrResult,
                                    _In_ CHUNK_INFO* pChunkInfo,
                                    _In_opt_ IRefBuffer* pBuffer,
                                    _In_ bool fFinalBuffer,
                                    _In_ size_t cbTotalLength);

    /**
     * Free a PES buffer and, if appropriate, any associated memory for that buffer.
     * @param[in] pBuffer Structure indicating the PES buffer to free.
     */
    void freePesBuffer(PIPTV_HAL_BUFFER pBuffer);
    
    /**
     * Makes the callback to the host app.
     * @param[in] pts Pts for the pes.
     * @param[in] id Id for the pes.
     * @param[in] pBuffer Buffer that contains the data for the pes.
     */
    void handlePes(DEPRECATED_ABR_PTS_90_KHZ pts, porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer);


    /**
     * A function to convert from manifest timescale into ms
     * @param valueTimescale A time/duration value in manifest timescale units
     * @return The value converted to ms
     */
    int64_t convertToMs(int64_t valueTimescale) const;

    /// A couple of static strings used when building urls to distinguish
    /// between Fragments and KeyFrames
    static const std::string ms_CHUNK_CLASS_FRAGMENTS;
    static const std::string ms_CHUNK_CLASS_KEYFRAMES;

    /**
     * Signals to the host app that there is now matching audio & video, and that it should start the decoders.
     * param[in] renderType The mode to initialise the decoders in.
     */
   virtual void renderData(const DEPRECATED_ABR_RENDER_TYPE renderType);

   ///See ABRBridgeBase
   virtual void notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                            const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                            const unsigned long resultantDataLength);
   /// See ABRBridgeBase
   /*
    * @param[out] needToIncreaseBit Indicates that the 31st bit has changed from 1 to 0, so the 64-bit value also has to be adjusted.
    */
   DEPRECATED_ABR_PTS_90_KHZ getLastDisplayPts();

   /** protect concurrent access to m_pendOnPreProcessChunkCondition */
   porting::mutex m_pendOnPreProcessChunkMutex;
   porting::condition m_pendOnPreProcessChunkCondition;

   /**
    * Add a decrypt request Transfers source data to a local buffer to decrypt it in place before transferring the results back to the source buffer*/
   int addDecryptRequest(unsigned char * IV, unsigned char *source_buffer, size_t source_buffer_size);

   /** Gets the value of m_playreadyCustomData */
   porting::string getPlayreadyCustomData(void);

    /**
     * Make a handle streaming ready callback
     */
   void doHandleStreamingReady();

    /**
     * Handle encrypted PES data from the SSPK.
     * The bridge needs to ensure that the asynchronous preprocessing call has completed
     * before data can be passed to the decoders.
     *
     * @param[in] pes Structure containing the PES data to be decoded.
     * @param[in] isEncrypted flag to indicate whether the data is encrypted or not.
     */
    void handleEncryptedPes(DEPRECATED_ABR_PTS_90_KHZ pts, porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer, unsigned char isEncrypted);

    bool copyBufferList(bool isVideo, PIPTV_HAL_BUFFER pInBufList, PIPTV_HAL_BUFFER * pOutBufList);

    /// The pending delivery mode, in case we need to query it from a callback from the SSPK before it has actually been updated.
    Primitive<DEPRECATED_ABR_DELIVERY_MODE, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING> m_pendingDeliveryMode;

    /// The current delivery mode
    Primitive<DEPRECATED_ABR_DELIVERY_MODE, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING> m_deliveryMode;

    /// Used to ensure we dont spam MS with time requests.
    ElapsedSystemTimer m_timer;

    /**
     * Gets information about the asset.
     * @param uri The URI of the new asset to play back.
     * @param seekPosition The position to seek to.
     * @param positionMode The anchor the position is relative to.
     * @return false because AbrQuerySourceUri is not supported in HSS.
     */
    bool querySourceUri(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /// Flag to indicate that stream selection (via the StreamSelectedCallback called by the SSPK) is done.
    Primitive<bool, false> m_streamsSelected;

    /**
     * Reset the SSPK connection.
     *
     * This will involve getting the current position, Re-opening the SSPK session so that it fetches the manifest again,
     * then seeking to that position and starting playback. During this process we will suppress triggering callbacks for
     * subchannel refresh etc. and will use the previously configured values.
     */
    void doResetConnection();

protected:

    /// An auto pointer to our thread.
    porting::auto_ptr<WorkThread<porting::shared_ptr<WorkFunctor> > > m_thread;

    /// The smooth transport instance that has been created for the session.
    SSPK::ISmoothTransport* m_smoothTransport;

    /// Manifest for the URI currently being processed.
    IManifest* m_manifest;

    /* Nested functor class to implement AbrBridgeSmoothstream WorkFunctors */
    class WorkFunctorSmoothStream : public WorkFunctor {
    public:

        /* Constructor */
        WorkFunctorSmoothStream(AbrBridgeSmoothStream *pAbrBridge) : m_pAbrBridge(pAbrBridge) {}

    protected:

        /*
         * Access to the AbrBridgeSmoothStream member
         * @return A pointer to the AbrBridgeSmoothStream member
         */
        AbrBridgeSmoothStream *getAbrBridge() { return m_pAbrBridge; }

    private:

        /// The AbrBridgeSMoothStream instance
        AbrBridgeSmoothStream * const m_pAbrBridge;
    };

    /* Nested functor class executed by the bridge's thread to trigger a delivery mode change notification. */
    class DoDeliveryModeChangeNotification : public WorkFunctorSmoothStream, public Allocatable {
    public:
        /* Constructor. */
        DoDeliveryModeChangeNotification(AbrBridgeSmoothStream *pAbrBridge, const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState) :
            WorkFunctorSmoothStream(pAbrBridge),
            m_newDeliveryMode(newDeliveryMode),
            m_tunerState(tunerState) {};

        /* Function call operator. */
        void operator()() {
            getAbrBridge()->changeDeliveryMode(m_newDeliveryMode, m_tunerState);
        }
    private:
        /// The delivery mode to change to
        DEPRECATED_ABR_DELIVERY_MODE m_newDeliveryMode;
        DEPRECATED_ABR_STATUS        m_tunerState;
    };

    /**
     * Change the current delivery mode and notify the host app
     * @param newDeliverymode The new delivery mode
     */
    void changeDeliveryMode(const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState);

    /**
     *  Three variables for storing the details of a pending seek:
     *  The SSPK Seek function seeks to the specified position and begins playback immediately. We do not want
     *  to do this, so when AbrSeek is called these details are calculated and stored in the variables below,
     *  but the actual SSPK seek is not called until delivery is requested via Abrstart or AbrResume
     */

    /// A flag indicating that a seek request has been made and is pending
    Primitive<bool, false> m_aSeekIsPending;

    /// The pending "seek to" position (after boundary clipping and relative to the beginning of the asset)
    Primitive<int64_t, 0> m_pendingSeekPositionMs;

    /// Any boundary clipping that was made as a result of the seek request
    Primitive<DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING, DEPRECATED_ABR_SEEK_NOT_CLIPPED> m_pendingSeekBoundaryClipping;

    Primitive<bool, false> m_endOfDataSeen;

    /// Flag indicating that we are retrying a connection following an HTTP failure.
    Primitive<bool, false> m_inConnectionRetry;

    /// Flag to indicate if playback is required following a network connection recovery
    Primitive<bool, false> m_playOnNetworkRecovery;

    /// Next position in the stream to seek to
    unsigned long m_nextPosition;

    /// The position mode to use with m_nextPosition
    DEPRECATED_ABR_POSITION_TYPE m_nextPositionMode;

private:

	Primitive<legacy_abr::porting::uint32_t, 0> m_objectHandle;
    
    /** 
     * Mutex for _handlePes execCallback
     */
    porting::mutex m_handlePesExecCallbackMutex;

    /** 
     * ID of the selected subtitle stream. 
     */
    Primitive<int, INVALID_STREAM_ID> m_selectedSubtitleId;

    /** 
     * Selected subtitle stream.
     */
    AutoRefPtr<IManifestStream> m_selectedSubtitleStream;

    /** 
     * PES for all subtitle chunks. 
     */
    legacy_abr::porting::vector<_DEPRECATED_ABR_PES> m_subtitlePes;

    /** 
     * Variable to save the last processed subtitle PES pts.
     */
    DEPRECATED_ABR_PTS_90_KHZ m_lastProcessedSubtitlePesPts;

    /** 
     * Iterator to travel through a vector of subtitle PES. Used by handlePes method to determine when the next PES should be processed. 
     */
    legacy_abr::porting::vector<_DEPRECATED_ABR_PES>::iterator m_subtitleIterator;

    /**
     * The last time when statistics were sent.
     */
    time_t m_lastHandleStatisticsTime;

    /** 
     * The current bitrate reported by SSPK in StatusCallback.
     */
    int m_currentBitrate;

    /**
     * Send statistics with the current bitrate to the client.
     */
    void doHandleStatistics();

    /** 
     * Setting the m_selectedSubtitleStream variable.
     * @param[in] stream Value for the m_selectedSubtitleStream variable.
     */
    void setSelectedSubtitleStream(AutoRefPtr<IManifestStream>& stream);

    /**
     * Method to determine which subtitle fragment (if any) should be downloaded next, based on 
     * the current PTS.
     * The fragment to be downloaded is tracked within member m_subtitleIterator.
     * @param[in] currentPositionPts The PTS to check against to determine the fragment to download.
     * @return \li true if the fragment should be downloaded.
     *         \li false if no fragment was determined for download.
     */
    bool evaluateSubtitlePosition(DEPRECATED_ABR_PTS_90_KHZ currentPositionPts);
    
    /** 
     * Find an appropriate subtitle PES for the current position and pass it to the handlePes method.
     * @param[in] currentPositionPTS The current video PTS to use to check whether subtitles need to be delivered.
     */
    void handleSubtitlePes(DEPRECATED_ABR_PTS_90_KHZ currentPositionPTS);

    /** 
     * Create PES for chunks in m_selectedSubtitleStream and add them to the m_subtitlePes vector.
     */
    void collectSubtitlePes();

    /* Nested functor class executed by the bridge's thread to trigger a stream refresh. */
    class DoStreamRefresh : public WorkFunctorSmoothStream {
    public:
        /* Constructor. */
        DoStreamRefresh(AbrBridgeSmoothStream *pAbrBridge) : WorkFunctorSmoothStream(pAbrBridge) {};

        /* Function call operator. */
        void operator()();
    };

    /* Nested functor class executed by the bridge's thread to trigger a subchannel refresh. */
    class DoSubchannelRefresh : public WorkFunctorSmoothStream {
    public:
        /* Constructor. */
        DoSubchannelRefresh(AbrBridgeSmoothStream * pAbrBridge) : WorkFunctorSmoothStream(pAbrBridge) {};

        /* Function call operator. */
        void operator()();
    };

    /* Nested functor class. Executed by the bridge's thread following a manifest
     * ready notification. */
    class HandleManifestReady : public WorkFunctorSmoothStream {
    public:
        /* Constructor. */
        HandleManifestReady(AbrBridgeSmoothStream * pAbrBridge) : WorkFunctorSmoothStream(pAbrBridge) {};

        /* Function call operator. */
        void operator()();
    };

    /* Nested functor class. Executed by the bridge's thread to make a streaming-ready callback */
    class DoStreamingReady : public WorkFunctorSmoothStream {
    public:
        /* Constructor. */
        DoStreamingReady(AbrBridgeSmoothStream *pAbrBridge) : WorkFunctorSmoothStream(pAbrBridge) {};

        /* Function call operator. */
        void operator()();
    };

    /* Nested functor class executed by the bridge's thread to process async stop. */
    class DoAsyncStop : public WorkFunctorSmoothStream {
    public:
        /* Constructor. */
        DoAsyncStop(AbrBridgeSmoothStream *pAbrBridge) : WorkFunctorSmoothStream(pAbrBridge) {};

        /* Function call operator. */
        void operator()();
    };

    /* Nested functor class executed by the bridge's thread to process sending a render data callback. */
    class DoRenderData : public WorkFunctorSmoothStream, public Allocatable {
    public:
        /* Constructor. */
        DoRenderData(AbrBridgeSmoothStream *pAbrBridge, const DEPRECATED_ABR_RENDER_TYPE renderType) :
            WorkFunctorSmoothStream(pAbrBridge),
            m_renderType(renderType) {};

        /* Function call operator. */
        void operator()();

    private:
        /// Struct that holds the information necessary to do the preprocessing
        DEPRECATED_ABR_RENDER_TYPE m_renderType;
    };

    class ResetConnection : public WorkFunctorSmoothStream, public Allocatable {
    public:
        /* Constructor. */
        ResetConnection(AbrBridgeSmoothStream *pAbrBridge) :
            WorkFunctorSmoothStream(pAbrBridge) {}

        /* Function call operator. */
        void operator()();
    };

    class DoPlay : public WorkFunctorSmoothStream,  public Allocatable {
    public:
        /* Constructor. */
        DoPlay(AbrBridgeSmoothStream* pAbrBridge) : 
            WorkFunctorSmoothStream(pAbrBridge) {}

        /* Function call operator. */
        void operator()() {
            getAbrBridge()->doPlay();
        }
    };

    class PauseFunctor : public WorkFunctorSmoothStream,  public Allocatable {
    public:
        /* Constructor. */
        PauseFunctor(AbrBridgeSmoothStream *pAbrBridge, const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState) :
            WorkFunctorSmoothStream(pAbrBridge),
            m_newDeliveryMode(newDeliveryMode),
            m_tunerState(tunerState) {};

        /* Function call operator. */
        void operator()() {
            getAbrBridge()->doPause(m_newDeliveryMode, m_tunerState);
        }
    private:
        /* The delivery mode to change to */
        DEPRECATED_ABR_DELIVERY_MODE m_newDeliveryMode;
        DEPRECATED_ABR_STATUS        m_tunerState;
    };

    class HandleDecoderUnderflowFunctor : public WorkFunctorSmoothStream,  public Allocatable {
    public:
        /* Constructor. */
        HandleDecoderUnderflowFunctor(AbrBridgeSmoothStream* pAbrBridge) :
            WorkFunctorSmoothStream(pAbrBridge) {}

        /* Function call operator. */
        void operator()() {
            getAbrBridge()->doHandleDecoderUnderflow();
        }
    };

    // Simple struct to manage allocating data for decode from a circular buffer (without wrapped allocations)
    class CircularBuffer {
    public:
        void init(AbrBridgeSmoothStream *pAbrBridge,
                  char * pBuffer,
                  int bufferSize);

        unsigned int getContiguousBlock(unsigned int desiredSize);

        void * alloc(int size);
        void free(void * buffer, int size);

        unsigned int getNumAllocations();

    private:
        char * m_buffer;
        int m_bufferSize;
        char * m_bufferEnd;
        char * m_writePoint;
        char * m_readPoint;
        porting::vector<porting::pair<char *, int> > m_allocations;
        porting::mutex m_mutexAllocations;
        porting::condition m_conditionAllocations;
        AbrBridgeSmoothStream * m_pAbrBridge;

    };

	/**
     * Get the codecs being used by this channel.
     * @param[out] streamStracks The current channels streams.
     * @param[out] streamCodecs The codecs used on these tracks.
	 */
    void getCodecs(DEPRECATED_ABR_STREAM_TYPE type, legacy_abr::porting::vector<AutoRefPtr<IManifestTrack> >& streamTracks, legacy_abr::porting::vector<unsigned int>& streamCodecs);


	/**
     * the callback to the host app, with the required deta so that it can state which streams can be used.
     * @param[in] streams The collection containing all the stream details.
     * @param[in] noOfStreams The number of streams contained in 'streams'.
	 */
    void refreshStreamsCallback(DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams);

    /**
     * Do the asynchronous stop process
     */
    void doAsyncStop();

    ///Triggers from SSPK
    void ManifestReadyCallback(_In_ IManifest* pManifest, pkRESULT result);
    void ErrorCallback(SSPK::SmoothTransportError& error);
    void StatusCallback(SSPK::SmoothTransportStatus& status);

    void doSubchannelRefresh();

    /// Pends on #ABR_ASYNC_PREPROCESS_CHUNK callback and logs any resulting error statuses
    int processNextDataBlock (unsigned char *decrypt_ptr, size_t decrypt_block_size, const DEPRECATED_ABR_PREPROCESS_INFO *preProcessInfo);

    /// Sends any decrypted PES packets that have been received on to the client.
    void sendDecryptedPes();

    /**
     * Preprocess a block of data (in the context of the bridge worker thread).
     * @param[in] preProcessBlockInfo The block to be pre-processed.
     */
    void doPreProcess();

    /**
     * Handle the completion of a preprocessing operation for a block of data.
     * @param[in] resultantDataLength The length of data coming out of the preprocess operation.
     */
    void donePreProcess(unsigned long resultantDataLength);

    /**
     * Starts playback - invoking any pending seek request and at the correct pending speed
     */
    void doPlay();

    /**
     * Pauses playback
     * @param newDeliveryMode the new delivery mode to set
     * @param tunerState the tuner state
     */
    void doPause(const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState);

    /**
     * Handle notification from decoder that it has underflowed.
     */
    void doHandleDecoderUnderflow();

    /**
     * Handle the Manifest ready callback
     */
    void doHandleManifestReady();

    /**
     * Set a flag to indicate we are waiting for the SSPK to change state
     */
    void setWaitingForStateChange();

    /**
     * Helper function to create and populate a buffer list entry.
     * Used when copying data from the SSPK buffer context to the ABR memory context 
     * so that data can be passed for decrypt etc.
     * @param[in] copyFromEntry - the buffer entry to copy from for the new entry.
     * @param[in] bufferList - the buffer list to add the new entry to.
     * @param[in] pBuffer - the memory allocated to the new buffer entry.
     * @param[in] pDataStart - the address in the allocated memory where data will be written to.
     * @param[in] bufferSize - the size of the memory region allocated to the new buffer entry.
     * @param[in] dataSize - the amount of data that will be written to the new buffer entry.
     * @return \ptrue if the buffer entry was successfully created.
     *         \pfalse in case of failure.
     */
    bool createAndFillBufferListEntry(PIPTV_HAL_BUFFER copyFromEntry,
                                      PIPTV_HAL_BUFFER * bufferList,
                                      unsigned char * pBuffer,
                                      unsigned char * pDataStart,
                                      porting::uint32_t bufferSize,
                                      porting::uint32_t dataSize);

    /**
     * Helper function to wait for the tuner state to change.
     * @param[in] tunerState - the tuner state to wait for.
     */
    void waitForTunerStateChange(const DEPRECATED_ABR_STATUS& tunerState);

    /// The default tolerance for callbacks to return in before complaining.
    static const int m_defaultCallbackReturnTimeExpectation;

    /// The speed value for normal playback
    static const int m_normalPlaybackSpeed = 1000;

    /// The user data associated to this session.
    DEPRECATED_ABR_USER_DATA m_userData;

    /// URI for the current asset.
    porting::string m_uri;

    /// The current session type
    enum DEPRECATED_ABR_SESSION_TYPE m_session_type;

    /// The streamId and the encoding format of the selected audio stream.
    typedef legacy_abr::porting::pair<uint32_t, uint32_t> AudioDetails;
    AudioDetails m_audioSelected;

    /// The streamId and the encoding format of the selected video stream.
    typedef legacy_abr::porting::pair<uint32_t, uint32_t> VideoDetails;
    VideoDetails m_videoSelected;

    /// The current status
    DEPRECATED_ABR_STATUS m_abrStatus;

    /// The speed to be used next time AbrStart is called
    int m_pendingSpeed;

    /// Mutex and associated condition to wait for SSPK tuner state to change (used in transitions)
    legacy_abr::porting::mutex m_mutexTunerStateChange;
    legacy_abr::porting::condition m_conditionTunerStateChange;

    /// Custom data used in calls to the PPK
    porting::string m_playreadyCustomData;

    /// predicate to synchronise asynchronous preprocessing requests
    Primitive<bool, false> m_preProcessingPending;

    /// Struct that holds information necessary to asynchronously preprocess a block with PlayReady.
    struct preProcessBlockInfo {
        unsigned char * m_decryptPtr; /// Pointer to the decrypt buffer in which to do the decrypt
        unsigned char * m_srcPtr; /// Pointer to the data to decrypt
        Primitive<size_t, 0> m_decryptBlockSize; /// The number of bytes to decrypt (may include padding)
        porting::shared_ptr<DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION> m_destPayload; /// The payload that the data should end up in.
        unsigned char m_IV[16]; /// 16 byte IV for the block;
    } ;

    /// Local storage of a blocks that are waiting to be decrypted.
    porting::list<preProcessBlockInfo> m_preProcessBlockInfoList;

    /// Structure that copies data of blocks to be decrypted.
    struct decryptBlock {
        DEPRECATED_ABR_PTS_90_KHZ m_pts;
        porting::uint16_t m_id;
        PIPTV_HAL_BUFFER m_theBuffer;
        unsigned char m_encryptionFlags;
    };

    /// Local storage of a decrypted PES structure for writing to the decoders
    porting::list<decryptBlock> m_decryptedBlocks;

    /// Local storage of pointers to decrypted data for writing to the decoders
    porting::list<DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION> m_decryptedPortions;

    /// A circular buffer to copy data to be decrypted / decoded into.
    CircularBuffer m_circularBuffer;

    /// Amount of offset to add to PlayReady encrypted data to ensure it is correctly decrypted
    /// when using block aligned transfers to hardware.
    Primitive<unsigned int> m_videoDataOffset;

    /// Amount of offset to add to PlayReady encrypted data to ensure it is correctly decrypted
    /// when using block aligned transfers to hardware.
    Primitive<unsigned int> m_audioDataOffset;

    /// To be called by DownloadFragmentAsync in the handleSubtitlePes method when the chunk information becomes available.
    HandleSubtitlePesFragmentCallback m_handleSubtitlePesFragmentCallback;

    /// End time of the asset: updated by the SSPK via status updates.
    /// Used for position calculations.
    Primitive<int64_t, 0> m_assetEndTimeMs;
    
    /** 
     * Boolean that shows that a subtitle stream is present in the asset. 
     */
    Primitive<bool, false> m_subtitleStreamPresent;

    typedef enum _underflowState {
        UNDERFLOW_STATE_NONE,
        UNDERFLOW_STATE_SIGNALLED,
        UNDERFLOW_STATE_RENDERING_STOPPED,
    } UNDERFLOW_STATE;
    /// Boolean to flag that a decoder underflow is being tracked.
    Primitive<UNDERFLOW_STATE, UNDERFLOW_STATE_NONE> m_decoderUnderflowState;

    /// The PTS at which to signal that a decoder underflow has been recovered.
    Primitive<DEPRECATED_ABR_PTS_90_KHZ,DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED> m_underflowRecoveryPts;

    /// Mutex and associated condition to wait for renderData callback to be made - used in underflow handling
    legacy_abr::porting::mutex m_mutexRenderDataExecCallback;
    legacy_abr::porting::condition m_conditionRenderDataExecCallback;
    DEPRECATED_ABR_RENDER_TYPE m_currentRenderType;

    /// Vector of selected sub-channels
    legacy_abr::porting::vector< DEPRECATED_ABR_SUBCHANNEL_DETAIL > m_subChannelDetails;

    /// Flag to indicate we are waiting for the SSPK to change state.
    Primitive<bool, false> m_waitingTunerStateChange;

    /// Mutext and associated condition to wait for stream selection to be completed - used to avoid race when
    /// selecting subtitle streams.
    legacy_abr::porting::mutex m_mutexStreamSelection;
    legacy_abr::porting::condition m_conditionStreamSelection;

    /// The last retrieved current position in ms
    int64_t m_lastCurrentPositionMs;

    /// Shows if a Play, Pause or Stop transition is happening now
    Primitive<bool, false> m_transitionHappensNow;

    // Mutex to protect the m_transitionHappensNow member
    legacy_abr::porting::mutex m_currentPositionMutex;

    friend class SSPKWrapperTest;
    friend class SSPKExceptionsTest;
}; // class AbrBridgeSmoothStream

    /** Convert a wstring to a regular one. */
    legacy_abr::porting::string wstringToString(const std::wstring & ws);

/// Pointer to the current instance of the smooth streaming bridge - set to allow SSPK wrapper methods to
// identify the bridge that created them
extern AbrBridgeSmoothStream * fp_current_instance;

/// Mutex to control access to opening SSPK sessions (used during AbrSetNextSource)
extern legacy_abr::porting::mutex f_mutexSetSource;


} // namespace legacy_abr



#include "ABRBridgeInline.h"
#include "ABRBridgeSmoothStreamInline.h"
#endif

