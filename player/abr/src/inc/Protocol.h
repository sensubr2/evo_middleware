/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "MemoryManagement.h"
#include "Uri.h"
#include "DeliveryMode.h"
#include "DeliveryQueue.h"
#include "DeliveryMode.h"
#include "SegmentParserBase.h"
#include "BandwidthPolicy.h"
#include "SyncContext.h"
#include "TrickModeConfiguration.h"
#include "IDocumentRequesterProgressNotificator.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "AsyncBridgeCallback.h"
#include "FragmentRequesterCallbacks.h"
#include "TransferContext.h"
#include "SeekPosition.h"
#include "UtcTimeBounds.h"


namespace abr {

    struct StateContext;
    struct EFragmentPieceReceived;
    struct PreprocessContext;

    enum StreamChanges{
        Subtitles_Changed = 0x1,
        Audio_Changed = 0x2,
    };

    enum TuneResult {
        TuneFailed,
        TuneWaitingForLicenseAcquisition,
        TuneStage1Complete,
        TuneComplete
    };

    /// state context object for Protocol
    struct ProtocolState
    {
    private:
        typedef enum { Tuning, Positioning, Streaming, Stopped } States;

        /// Current state of protocol, streaming or positioning, etc
        States m_currentState;
        /// Flag set to true if state machine doesn't want new download requests
        bool m_cancelling;
    public:

        ProtocolState() : m_currentState(Stopped), m_cancelling(false)
        {}

        void tune() {
            m_currentState = Tuning;
        }

        void position() {
            m_currentState = Positioning;
        }

        void stream() {
            m_currentState = Streaming;
        }

        void stop() {
            m_currentState = Stopped;
        }

        void cancelStarting() {
            m_cancelling = true;
        }

        void cancelComplete() {
            m_cancelling = false;
        }

        bool isTuning() const { return m_currentState == Tuning; }
        bool isPositioning() const { return m_currentState == Positioning; }
        bool isStreaming() const { return m_currentState == Streaming; }
        bool isStopped() const { return m_currentState == Stopped; }

        bool isCancelling() const { return m_cancelling; }
    };

    /**
     * The protocol instance is responsible for:
     * 1. Managing parsers for the ABR manifest formats
     * 2. Generating HTTP requests according to the ABR protocol
     * 3. Building an intermediate buffer of media data until enough is available to deliver downstream
     *
     * This class provides a common interface to ContentReceiver
     */
    class Protocol : public Allocatable
    {
    protected:
        const ABR_SESSION m_session;
        const ABR_SESSION_CONFIG& m_sessionConfig;

        BaseDeliveryQueue& m_deliveryQueue;
        ChunkSegmenterProvider& m_segmenterProvider;
        BaseBandwidthPolicy& m_bandwidthPolicy;

        Uri m_sourceUrl;
        Uri m_baseUrl;

        ProtocolState m_state;

        /// Async bridge callback object
        AsyncBridgeCallbacks& m_callbacks;

        /// A flag indicating that we need to refresh streams on next seek.
        Primitive<bool, false> m_refreshStreamsOnSeek;

        /// A flag indicating that we need to refresh subchannels on next seek.
        Primitive<bool, false> m_refreshSubchannelsOnSeek;

        /// A flag indicating that we are doing positioning as a result of a seekToDate request
        Primitive<bool> m_seekToDate;
    public:
        /**
         * Constructor
         * @param deliveryQueue Queue to deliver output to
         * @param segmenterProvider For Segmenting chunks
         * @param bandwidthPolicy Bandwidth policy for rate decisions
         * @param requestUrl Url provided by AbrSetSourceUri
         * @param actualUrl Url used for download after any redirection
         */
        Protocol(ABR_SESSION session, const ABR_SESSION_CONFIG& sessionConfig, BaseDeliveryQueue &deliveryQueue, ChunkSegmenterProvider &segmenterProvider, BaseBandwidthPolicy& bandwidthPolicy, const porting::string& requestUrl, const porting::string& actualUrl, AsyncBridgeCallbacks& callbacks)
            : m_session(session)
            , m_sessionConfig(sessionConfig)
            , m_deliveryQueue(deliveryQueue)
            , m_segmenterProvider(segmenterProvider)
            , m_bandwidthPolicy(bandwidthPolicy)
            , m_sourceUrl(requestUrl)
            , m_baseUrl(actualUrl)
            , m_callbacks(callbacks)
        {
            // This will be set to non-zero value when the session is constructed
            // catch test code that bypasses the session creation and creates a protocol directly
            // I don't think this will happen because the test code should
            // use ConfigStruct which initialises the value correctly
            LOG_ASSERT(m_sessionConfig._defaultSegmentDurationMs > 0, "defaultSegmentDurationMs must be > 0");
        }

        virtual ~Protocol() {
        }

        /**
         * Begin the tune process to the new playback URL.
         * @param currentTime Timestamp to treat as 'now' for this call
         * @returns TuneStage1Complete if this part of the tune is successful. This part covers the parsing of the manifest, and if necessary triggering a LA request
         * @returns TuneWaitingForLicenseAcquisition if we need to wait for a AbrNotifyLicenseAcquisitionComplete notification
         * @returns TuneFailed if we were unable to parse the manifest
         */
         virtual TuneResult beginTune(const AbsoluteTimeValue currentTime) = 0;

         /**
          * Complete the tune process that has already been done.  This is triggered by either the LA request completing, or the determination that one is not required,
          * and results in the initial filtering of subchannels and streams
          * @param currentTime Timestamp to treat as 'now' for this call
          * @param queryOnly indicates if the tune sequence is result of AbrQuerySourceUri call.
          * @returns TuneComplete if we successfully found subchannels, and the host application has decided to make at least one available to be used
          * @returns TuneFailed if we find that (either due to the manifest being empty or the host application rejecting all options) we have no playable subchannels
          */
         virtual TuneResult completeTune(const AbsoluteTimeValue currentTime, bool queryOnly=false) = 0;

         /**
         * Choose the position to start downloading from and synchronise between separate audio and video streams
         * @param currentTime Timestamp to treat as 'now' for this call
         * @param seekPosition Position to start from
         * @param trickMode The details of the desired trick mode state
         * @param seekBounds UTC limits on seek operation
         * @param skipFlush Inhibit flush of old content before positioning
         * @param seekToDate A flag indicating that the positioning is happening as a result of a seekToDate request. Such requests should not be clipped to the VLP.
         */
        virtual void position(const AbsoluteTimeValue currentTime,
                              SeekPosition seekPosition,
                              const trick_mode::TrickModeConfiguration& trickMode,
                              UtcTimeBounds& seekBounds,
                              bool skipFlush = false,
                              bool seekToDate = false) = 0;

        virtual bool positioningCanContinueAfterDocumentTransferError(const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType) = 0;

        /**
         * Continues downloading and delivering segments until end of stream is reached
         * @param currentTime Timestamp to treat as 'now' for this call
         */
        virtual void stream(const AbsoluteTimeValue currentTime) = 0;

        /**
         * Stops current downloads and prevents further downloads, drops any undelivered data
         * tune or position call is needed to restart downloads
         * @param ctx The StateContext to use to get the video memory pool http handle
         */
        virtual void cancel(const porting::shared_ptr<StateContext>& ctx) = 0;

        /**
         * Signals to the deliverer to drop its data
         * @param tmc trick mode details are passed to the deliverer via a flush chunk. Defaults to an empty structure.
         * @param context SyncContext allowing caller to wait until flush completes
         * @param assetChange Set to true to tell the deliverer to reset all state for a new asset, resets per-asset statistics
         */
        virtual void flush(SyncContext context, const trick_mode::TrickModeConfiguration &tmc = trick_mode::TrickModeConfiguration(), bool assetChange = false, bool subtitleFlush = false) = 0;

        /**
         * Calculates where the last position call resolved to
         * @param[out] mode The mode used for the last position call
         * @param[out] clipping Describes how the position was clipped by boundaries
         * @return position of the first segment in milliseconds
         */
        virtual DurationMs getAttainedSeekPosition(ABR_POSITION_TYPE& mode, ABR_SEEK_BOUNDARY_CLIPPING& clipping) = 0;

        /**
        * Query URI's for the requested segment's, either a range or a list. Response to this query will be through _handleSegmentUriDetails callback.
        * @param[in] uriRequestInfo List or range of segments for which URI's are being queried.
        */
        virtual void getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo) = 0;

        /**
         * Calls seekComplete callback when positioning is done
         * @param[in] clipping Describes how the position was clipped by boundaries
         * @param[in] attainedSeekPosition position of the first segment in milliseconds
         */
        virtual void seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition) = 0;

        /**
         * Calculates where the current playback is, asks deliverer for its position
         * @param mode The mode used to calculate the position
         * @return position of the currently delivered segment in milliseconds
         */
        virtual DurationMs getCurrentPosition(ABR_POSITION_TYPE mode) = 0;

        /**
         * A callback to the host apps function that will filter the subchannels.
         * @return true if at least one subchannel is selected by host. False otherwise.
         */
        virtual bool refreshSubchannels() = 0;

        /**
         * A callback to the host apps function that will refresh the streams.
         * @return a bitmask showing whether the desired audio or subtitles have been changed.
         */
        virtual int refreshStreams() = 0;

        /*
         * Starts a pending download slot.
         * @param currentTime Timestamp to treat as 'now' for this call
         */
        virtual void startPendingSlot(const AbsoluteTimeValue currentTime) = 0;

        /**
         * Gets the document progress notifier for the given stream type
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @return the document progress notifier for the given stream type
         */
        virtual IDocumentRequesterProgressNotificator* getDocumentProgressNotifier(const ABR_STREAM_TYPE streamType) = 0;

        /**
         * Gets the fragment progress notifier for the given stream type
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @return the fragment progress notifier for the given stream type
         */
        virtual IFragmentRequesterProgressNotificator* getFragmentProgressNotifier(const ABR_STREAM_TYPE streamType) = 0;

        /**
         * Gets the bandwidth policy member
         * @return the bandwidth policy member
         */
        BaseBandwidthPolicy& getBandwidthPolicy() const {
            return m_bandwidthPolicy;
        }

        /**
         * Informs the protocol of a change in delivery mode, PAUSED is the only mode that should affect the protocol behaviour
         * @param currentTime Timestamp to treat as 'now' for this call
         * @param newDeliveryMode The delivery mode to use
         */
        virtual void deliveryModeChanged(const AbsoluteTimeValue currentTime, ABR_DELIVERY_MODE newDeliveryMode) = 0;

        /**
         * If this returns false, then active transfer needs to stop before finishAddSubtitles can be called
         * Once the transfer stops, the call to finishAddSubtitles will be triggered
         * @param subtitleTransferInProgress True if there is currently an active transfer for subtitles (note, does not count cases where beginTransfer has been queued but not yet executed)
         * @return true if finishAddSubtitles can be called now
         */
        virtual bool beginAddSubtitles(bool subtitleTransferInProgress) = 0;
        /**
         * Triggers the protocol specific code for adding subtitles to playback when playback is already in progress.
         * @param subCatchup the duration of subtitles we wish to deliver from behind the current download sync point.
         * @return true if the next action should be as-if a network off-period event was generated to trigger next download steps
         */
        virtual bool finishAddSubtitles(DurationMs subCatchup) = 0;

        /**
         * @return true if we are currently streaming
         */
        bool isStreaming() { return m_state.isStreaming(); }

        /**
         * Initialises for delivery, informs the bandwidth policy to begin processing for next segment and delivers the current slot.
         */
        virtual void deliver() = 0;

        /**
         * Called before preprocessing can start, block should be added to TransferContext queue of preprocess blocks
         * @TODO_TechDebt: move to IFragmentRequesterProgressNotificator interface?
         */
        virtual void preParseProcess(TransferContext& tc, PreprocessContext& newBlock) = 0;

        /**
         * Called once download completes, no more preParseProcess calls will arrive for this transfer
         * @param tc context of the active download
         * @param fragment All of the segment data
         * @param csmLicense License provided by CSM for this download - to be passed into the preprocess callback
         * @TODO_TechDebt: move to IFragmentRequesterProgressNotificator interface?
         */
        virtual void preParseProcessFinal(TransferContext& tc, const Fragment& fragment, const porting::shared_ptr<CsmLicense>& csmLicense) = 0;

        /**
         * Prepares a buffer for the sample covered by a specific preprocess context
         * @param pcc The preprocess context describing the sample.
         */
        virtual void prepareDecryptBuffer(PreprocessContext& ppc) = 0;

        /**
         * Overwrites the encrypted sample data with the now decrypted/localised data from the ppc buffer.
         * @param ppc The preprocess context describing the sample.
         */
        virtual void replaceBuffer(PreprocessContext& ppc) = 0;

        /**
         * Return how far the current download is from the start of the asset
         * @param[in] pool The memory pool type of the stream we are enquiring about
         * @return the distance in milliseconds between the start of the currently downloading segment, and the start of the asset
         */
        virtual DurationMs getDownloadPositionFromStart(MemoryPoolType pool) = 0;

        /**
         * See if a frame should be dispatched, and if required schedule another dispatchFrame event
         * @param[in] handle The download handle of the segment we wish to dispatch from
         * @param[in] arrivedTime The time this segment transfer completed.
         */
        virtual void dispatchFrame(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime) = 0;

        /**
         * @return the minimum delay between iframes
         */
        virtual DurationMs minTimeBetweenIframes() const = 0;

        /**
         * Every protocol finds the re-tune type and sets it
         */
        virtual void findRetuneType() = 0;

        /**
         * We need to refresh streams on next seek
         */
        virtual void setRefreshStreamsOnSeek(bool refresh = true) = 0;

        /**
         * We need to refresh subchannels on next seek
         */
        virtual void setRefreshSubchannelsOnSeek(bool refresh = true) = 0;

        /**
         * Reload the master playlist
         * @param[in] requestUrl
         * @param[in] actualUrl
         * @param[in] document The downloaded document that contains the master playlist
         * @param[in/out] responseTime
         */
        virtual void reloadMasterPlaylist(const AbsoluteTimeValue currentTime, const porting::string& requestUrl, const porting::string& actualUrl, const porting::vector<char>& document,
                                  const porting::string& responseTime) = 0;

        /**
         * @return true if the content is live or growing Vod. False for Vod.
         */
        virtual bool isDynamicallyUpdating() const = 0;

        porting::string getSourceUri() {
            return m_baseUrl.toString();
        }

        Uri getBaseUri() {
            return m_baseUrl;
        }

        /**
         * Finds PTS value from data block
         * @param pool Type of transfer
         * @param dataBlock Buffer with data
         * @param dataLen Length of buffer
         * @param[out] firstPTS Value of ABR_CHUNK_INFO::_firstPts found by parser
         * @returns reference PTS value found in buffer
         */
        virtual iso13818_1::PCR getPtsValue(MemoryPoolType pool, const unsigned char* dataBlock, size_t dataLen, iso13818_1::PCR& firstPTS, porting::vector<ABR_STREAM_DETAIL> &streamDetails, const bool isVod) = 0;


    };

} // namespace abr

#endif // PROTOCOL_H
