/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef HLSPROTOCOL_H
#define HLSPROTOCOL_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "ContentCommonTypes.h"

#include "ProtocolCommon.h"
#include "StreamDataStreamDetailConversion.h"
#include "IFragmentRequester.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "AbrCommon.h"
#include "M3u8Timeline.h"
#include "SubChannel.h"
#include "AccessLockedResource.h"
#include "IDocumentRequester.h"
#include "FixedTimeoutModel.h"
#include "AdaptiveTimeoutModel.h"
#include "ContentEvents.h"
#include "PCR.h"
#include "SegmentCount.h"
#include "M3u8FileParser.h"
#include "DownloadableSegment.h"
#include "PositioningCalculator.h"
#include "SimpleTsDemux.h"
#include "DeliveryPosition.h"
#include "H264PictureFinder.h"
#include "AccessUnitDispatcher.h"
#include "AdtsFinder.h"
#include "PMT.h"
#include "InitSegment.h"
#include "HlsProtocolStates.h"
#include "UtcTimeBounds.h"

static const unsigned int encryptedBlockSize = 16;

typedef struct _ENCRYPTED_PORTION {
    unsigned char *_data; /** <address of start of data */
    unsigned long _dataLength; /** <amount of data in portion */
} ENCRYPTED_PORTION;


// We don't necessarily need to have this structs as pure C,
// but it currently makes sense to follow the ctructure of ABR_H264_NAL.
// We might want to change to vectors later.
typedef struct _ENCRYPTED_NAL {
    unsigned char _nalTypeByte; /** <The first byte of the NAL */
    ENCRYPTED_PORTION *_data; /** <Portions of TS that constitute the NAL */
    unsigned long _dataCount; /** <Number of portions */
    Primitive<bool, false> _decrypted;

    _ENCRYPTED_NAL(const _ENCRYPTED_NAL& rhs) {
        _nalTypeByte = rhs._nalTypeByte;
        _dataCount = rhs._dataCount;


        _data = new ENCRYPTED_PORTION[rhs._dataCount];
        for (unsigned int i = 0; i < rhs._dataCount; i++) {
            _data[i]._data = rhs._data[i]._data;
            _data[i]._dataLength = rhs._data[i]._dataLength;
        }
    }

    void populateNal(const ENCRYPTED_PORTION* portions, const unsigned int dataCount) {
        _dataCount = dataCount;
        delete [] _data;
        _data = new ENCRYPTED_PORTION[_dataCount];
        for (unsigned int i = 0; i < _dataCount; i++) {
            _data[i] = portions[i];
        }
    }

    _ENCRYPTED_NAL& operator=(const _ENCRYPTED_NAL& other) {
        if (&other != this) {
            _nalTypeByte = other._nalTypeByte;
            _dataCount = other._dataCount;
            delete [] _data;
            _data = new ENCRYPTED_PORTION[other._dataCount];
            for (unsigned int i = 0; i < other._dataCount; i++) {
                _data[i]._data = other._data[i]._data;
                _data[i]._dataLength = other._data[i]._dataLength;
            }
        }
        return *this;
    }

    _ENCRYPTED_NAL() {
        _nalTypeByte = 0;
        _dataCount = 0;
        _data = NULL;
    }

    _ENCRYPTED_NAL(ABR_H264_NAL& nal) {
        _nalTypeByte = nal._nalTypeByte;
        _dataCount = nal._dataCount;
        _data = new ENCRYPTED_PORTION[_dataCount];
        for (unsigned int i = 0; i < _dataCount; i++) {
            _data[i]._data = const_cast<unsigned char*>(nal._data[i]._data);
            _data[i]._dataLength = nal._data[i]._dataLength;
        }
    }

    ~_ENCRYPTED_NAL() {
        if (_data != NULL) {
            delete [] _data;
        }
    }
} ENCRYPTED_NAL;

typedef abr::porting::vector<ENCRYPTED_PORTION> encryptedPortions;

namespace abr {
    struct StateContext;

    /// Class to manage mapping target durations to fixed points at a regular cadence
    class ReloadFixedCadenceHelper
    {
        const AbsoluteTimeValue m_initialLoadTime;
        const DurationMs m_targetDuration;

        AbsoluteTimeValue getNextReloadTime(const AbsoluteTimeValue now, bool retry) const {
            const DurationMs duration = retry ? getRetryCadence() : getCadence();
            const DurationMs loadCount = ((now - m_initialLoadTime) / duration);
            const AbsoluteTimeValue nextCadenceLoadTime = m_initialLoadTime + (loadCount + 1) * duration;
            return nextCadenceLoadTime;
        }
    public:
        static const Primitive<DurationMs, 1000> GuardDuration;

        /**
         * @param initialLoadTime Reference Timestamp to base all reloads on
         * @param targetDuration Playlist reload rate from server
         */
        ReloadFixedCadenceHelper(const AbsoluteTimeValue initialLoadTime, const DurationMs targetDuration)
            : m_initialLoadTime(initialLoadTime)
            , m_targetDuration(targetDuration)
        {}

        /**
         * @returns Playlist Reload Cadence, based on target duration
         */
        DurationMs getCadence() const { return m_targetDuration; }

        /**
         * @returns Playlist Trasfer Retry Cadence, based on half target duration
         */
        DurationMs getRetryCadence() const { return m_targetDuration/2; }

        /**
         * @param lastLoadTime Timestamp of the last playlist load
         * @returns Timestamp of the next load attempt
         */
        AbsoluteTimeValue getNextReloadTime(const AbsoluteTimeValue lastLoadTime) const {
            return getNextReloadTime(lastLoadTime, false);
        }

        /**
         * @param lastLoadTime Timestamp of the last playlist load
         * @returns Timestamp of the next load attempt, for reloads after failure to get updated playlist
         */
        AbsoluteTimeValue getNextRetryTime(const AbsoluteTimeValue now) const {
            return getNextReloadTime(now, true);
        }

        /**
         * @param now Timestamp of 'now'
         * @returns Delay before next retry attempt
         */
        DurationMs getDelayBeforeRetry(const AbsoluteTimeValue now) {
            const AbsoluteTimeValue nextTime = getNextReloadTime(now, true);
            DurationMs delay = nextTime - now;
            if(delay < GuardDuration) {
                delay = GuardDuration;
            }
            return delay;
        }
    };

    /**
     * Handles all HLS specific processing, multiple playlists, etc
     * Created by ProtocolSelector based on M3U8 document type
     */
    class HlsProtocol : public ProtocolCommon
    {
        friend class HlsProtocolTest;
    public:
        /**
         * Creates a HlsProtocol
         * @see Protocol constructor
         * @param[in] requestUrl is the source url
         * @param[in] actualUrl is the last download location
         * @param[in] document is the master playlist
         * @param[in] fragmentRequester is the requester interface for downloading fragments
         * @param[in] documentRequester is the requester interface for downloading documents
         */
        HlsProtocol(ABR_SESSION session,
                    const ABR_SESSION_CONFIG& sessionConfig,
                    BaseDeliveryQueue &deliveryQueue,
                    ChunkSegmenterProvider &segmenterProvider,
                    BaseBandwidthPolicy& bandwidthPolicy,
                    const porting::string& requestUrl,
                    const porting::string& actualUrl,
                    const porting::vector<char>& document,
                    IFragmentRequester& fragmentRequester,
                    AsyncBridgeCallbacks& callbacks,
                    IDocumentRequester& documentRequester,
                    IDelayedEventQueue& eventQueue,
                    const porting::string& responseTime);

        ~HlsProtocol();

        /// @see {Protocol::deliveryModeChanged}
        virtual void deliveryModeChanged(const AbsoluteTimeValue currentTime, ABR_DELIVERY_MODE newDeliveryMode);

        /// @see {Protocol::beginTune}
        TuneResult beginTune(const AbsoluteTimeValue currentTime);

        /// @see {Protocol::completeTune}
        TuneResult completeTune(const AbsoluteTimeValue currentTime, bool queryOnly = false);

        /**
         * The position function
         * @see {Protocol::position}
         */
        virtual void position(const AbsoluteTimeValue currentTime,
                              SeekPosition seekPosition,
                              const trick_mode::TrickModeConfiguration& trickMode,
                              UtcTimeBounds& seekBounds,
                              bool skipFlush = false,
                              bool seekToDate = false);

        virtual bool positioningCanContinueAfterDocumentTransferError(const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType);

        /**
         * The stream function
         * @see {Protocol::stream}
         */
        virtual void stream(const AbsoluteTimeValue currentTime);

        /// @see {Protocol::startPendingSlot}
        virtual void startPendingSlot(const AbsoluteTimeValue currentTime);

        /// @see {Protocol::cancel}
        virtual void cancel(const porting::shared_ptr<StateContext>& ctx);


        /// @see {Protocol::getAttainedSeekPosition}
        virtual DurationMs getCurrentPosition(ABR_POSITION_TYPE mode);

        /// @see {Protocol::getIframeDetails}
        virtual void getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo);

        /// @see {Protocol::refreshSubchannels}
        bool refreshSubchannels();

        /// @see {Protocol::refreshStreams}
        int refreshStreams();

        /**
         * Finds out if all ext the media is syncronized
         * @return true if all the media is syncronized. False otherwise.
         * NOTE: CURRENTLY USED ONLY IN TESTS. Should we consider removing?
         */
        bool isAllExtMediaSynced();

        /**
         * Makes a bitrate decision using bandwidth policy
         * @param minimumGapBetweenSlots If not NULL, gets target Inter-request delay from PANDA algorithm
         * @returns true if the selected bitrate changed
         */
        bool makeBitrateDecision(DurationMs *minimumGapBetweenSlots = NULL);

        /**
         * Attempts to drop to a lower bitrate using bandwidth policy
         * @returns true if the selected bitrate changed
         */
        bool dropDownOneBitrate();

        /**
         * Checks if we should reload the playlist.
         * If the playlist has not been loaded yet then we must reload.
         * If playlist is dynamic and noFutureReloads is false then we must reload.
         * Otherwise we only reload if the playlist is dynamic and the required length of time between reloads has elapsed.
         *
         * @param currentTime Reference time 'now'
         * @param streamType Type of playlist being reloaded
         * @param retrying Flag to specify if we are retrying a request and need to use half target duration for the cadence
         * @param noFutureReloads Set to true if only immediate reloads should return true, otherwise delayed reloads will return true
         * @param[out] nextReloadTime Time to do the next reload
         * @param[out] timeSinceLastReload Elapsed time since the last load attempt, used to enforce minimum gap between reloads
         * @returns true if a reload is required
         */
        bool isPlaylistReloadNeeded(const AbsoluteTimeValue currentTime,
                                    ABR_STREAM_TYPE streamType,
                                    bool retrying,
                                    bool noFutureReloads,
                                    AbsoluteTimeValue& nextReloadTime,
                                    DurationMs& timeSinceLastReload);

        /**
         * @see {IPositioningCallbacks::canGetNext}
         */
        virtual bool canGetNext(ABR_STREAM_TYPE streamType);

        /**
         * @see {IPositioningCallbacks::canGetPrevious}
         */
        virtual bool canGetPrevious(ABR_STREAM_TYPE streamType);

        /// @see {Protocol::beginAddSubtitles}
        virtual bool beginAddSubtitles(bool subtitleTransferInProgress);
        /// @see {Protocol::finishAddSubtitles}
        virtual bool finishAddSubtitles(DurationMs subCatchup);

        virtual void deliver();

        virtual void preParseProcess(TransferContext& tc, PreprocessContext& newBlock);

        /// @see {Protocol::preParseProcessFinal}
        virtual void preParseProcessFinal(TransferContext& tc, const Fragment& fragment, const porting::shared_ptr<CsmLicense>& csmLicense);

        /// @see {Protocol::prepareDecryptBuffer}
        virtual void prepareDecryptBuffer(PreprocessContext& ppc);

        /// @see {Protocol::replaceBuffer}
        virtual void replaceBuffer(PreprocessContext& ppc);

        /**
         * Populate the intermediate buffer with the data that needs to be decrypted
         * @param[in] intermediateBuffer The buffer that we will pass to the host application for decryption
         * @param[in] bufLen Buffer length
         * @param[in] portions A pointer to a container to populate with data portions (video or audio)
         * @return Amount of bytes added
         */
        unsigned long assembleEncryptedBuffer(unsigned char* intermediateBuffer, const unsigned int bufLen, encryptedPortions* portions);

        /// @see {ProtocolCommon::documentTransferStarting}
        void documentTransferStarting(const AbsoluteTimeValue startTime, const ABR_STREAM_TYPE streamType);

        /// @see {ProtocolCommon::documentTransferComplete}
        void documentTransferComplete(const AbsoluteTimeValue completionTime,
            const porting::vector<char>& document,
            const ABR_STREAM_TYPE streamType,
            const porting::string& responseTime,
            const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders);

        /// @see {ProtocolCommon::documentTransferFailed}
        void documentTransferFailed(const AbsoluteTimeValue completionTime,
            const ABR_ASYNC_RESULT reason,
            const int statusCode,
            const ABR_STREAM_TYPE streamType);

        void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime, const ABR_STREAM_TYPE streamType);

        /// @see {ProtocolCommon::fragmentTransferComplete}
        void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
            const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment,
            const ABR_STREAM_TYPE streamType,
            const BitsPerSecond transferRate,
            const BitsPerSecond xBitrate,
            const Padding& padding,
            crypt::InitializationVector ivOverride,
            bool httpDiscontinuityRaised = false);

        /// @see {ProtocolCommon::fragmentTransferFailed}
        void fragmentTransferFailed(const AbsoluteTimeValue completionTime, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType, bool fragmentSizeIssue = false);

        /// @see {ProtocolCommon::handleNextPiece}
        bool handleNextPiece(const AbsoluteTimeValue arrivedTime,
            const PreprocessInfo& preProcessingInfo,
            const Pts90KHzValue referencePts,
            const ABR_STREAM_TYPE streamType,
            const int preprocessResult);

        /// @see {ProtocolCommon::addStreamDetails}
        void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails);

        /* find out skip position while I-frame Trick Play*/
        int getIframeSkipPositionWhileTrickPlay();

        // See @Protocol::getDownloadPositionFromStart
        virtual DurationMs getDownloadPositionFromStart(MemoryPoolType pool);

        /**
         * Remove emulation prevention byte from the NAL.
         * @param[in] nal NAL to process
         * @param[in] buffer Buffer to use for byte shifting
         * @param[in] bufLen Buffer length
         */
        void removeEmulationPreventionByte(ENCRYPTED_NAL* nal, unsigned char* buffer, const unsigned int bufLen);

        // see @protocol::dispatchFrame
        virtual void dispatchFrame(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime);

        /**
         * If parsing of a playlist was not successful, this method will reload it once.
         * If parsing was still unsuccessful, it will ask the host if we should continue reloading the playlist.
         * @param[in] completionTime The arival time
         * @param[in] streamType The stream type (VIDEO, AUDIO or SUBTITLE)
         */
        void documentParsingFailed(const AbsoluteTimeValue completionTime, const ABR_STREAM_TYPE streamType);

        // see @protocol::findRetuneType
        void findRetuneType();

        /// Handle a reload of the master playlist
        void reloadMasterPlaylist(const AbsoluteTimeValue currentTime,
                                  const porting::string& requestUrl,
                                  const porting::string& actualUrl,
                                  const porting::vector<char>& document,
                                  const porting::string& responseTime);

        /**
         * If the time of the last segment in the last downloaded playlist is before
         * the time of the last downloaded segment, then the host is notified via the
         * handleContentRetrievalError(Ex) callback. Based on the host's retry decision
         * the playlists reloads continue or not.
         * @param[in] streamType The stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] label is the label of the playlist
         */
        void notifyHostIfPlaylistGoesBackwards(const ABR_STREAM_TYPE streamType, const porting::string& label);

        /**
         * Finds PTS value from data block
         * @param pool Type of transfer
         * @param dataBlock Buffer with data
         * @param dataLen Length of buffer
         * @param[out] firstPTS Value of ABR_CHUNK_INFO::_firstPts found by parser
         * @returns reference PTS value found in buffer
         */
        iso13818_1::PCR getPtsValue(MemoryPoolType pool, const unsigned char* dataBlock, size_t dataLen, iso13818_1::PCR& firstPTS, porting::vector<ABR_STREAM_DETAIL> &streamDetails, const bool isVod);

    private:
        // A structure to store text values from date ranges. It will be populated during playlist parsing.
        porting::shared_ptr<m3u8::DateRanges> m_dateRanges;

        // A vector of all encrypted nals that were discovered since last preParseProcessFinal call
        porting::vector<ENCRYPTED_NAL> m_encryptedNals;

        // A vector of data blocks of encrypted video data. The data will be rewritten with clear content after decryption. Used for Sample Encryption.
        encryptedPortions m_encryptedPortionsVideo;

        // A vector of data blocks of encrypted audio data. The data will be rewritten with clear content after decryption. Used for Sample Encryption.
        encryptedPortions m_encryptedPortionsAudio;

        // An instance of simple demux, used for dividing data into NALs
        porting::auto_ptr<iso13818_1::SimpleTsDemux> m_demux;

        // An instance of PictureFinder, used with m_demux
        iso14996_10::H264PictureFinder m_picFinder;

        // An instance of AdtsFinder, used with m_demux
        abr::demux::AdtsFinder m_pesFinder;

        // A vector of preprocess contexts, one per NAL.
        porting::vector<PreprocessContext> m_nalPreprocessContexts;

        /**
         * A method that populates m_encryptedNals vector
         * @param[in] piece Data, that will be divided into encrypted NALs
         */
        void extractEncryptedNals(const ABR_HTTP_TRANSFER_PIECE& piece);

        /**
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @returns true if the next call to findNextFragmentToDownload will succeed for the current playlist
         */
        bool hasNextFragmentToDownload(ABR_STREAM_TYPE streamType);

        /**
         * Starts a document transfer
         * @param[in] currentTime is used to decide if the playlist must be reloaded or not
         * @param[in] label is the required media playlist
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         */
        void beginDocumentTransfer(const AbsoluteTimeValue currentTime, const porting::string& label, const ABR_STREAM_TYPE streamType);

        /**
         * Triggers playlist reload, if a reload if needed.
         * @param[in] currentTime Current time. It is used to decide if the playlist must be reloaded or not
         * @param[in] label The required media playlist
         * @param[in] streamType The type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[in] reloadRequested A flag indicating that reload is required as soon as possible
         * @param[in] changingVariant A flag indicating that we have just changed variant and should ignore the minimum reload gap
         * @param[in/out] nextReloadTime Time when the playlist should be reloaded next
         * @param[in] timeSinceLastReload A length of time that has passed since last reload
         * @param[in] reloadAfterCorruptedPlaylist A flag indicating that this reload was requested as previously downloaded document is corrupted. False by default.
         * @param[out] hasReloadStarted A pointer to boolean, NULL by default. If provided, the boolean will be set to true, if playlist download will start, and to false otherwise.
         */
        void reloadPlaylistIfNeeded(const AbsoluteTimeValue currentTime,
                                    const porting::string& label,
                                    const ABR_STREAM_TYPE streamType,
                                    const bool reloadRequested,
                                    const bool changingVariant,
                                    AbsoluteTimeValue nextReloadTime,
                                    DurationMs timeSinceLastReload,
                                    bool reloadAfterCorruptedPlaylist = false,
                                    bool *hasReloadStarted = NULL);

        /**
         * Triggers playlist reload without checking if it is required. Do not call it directly!
         * This method is called from reloadPlaylistIfNeeded that does all the checks first.
         * @param[in] currentTime Current time.
         * @param[in] label The required media playlist
         * @param[in] streamType The type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[in] nextReloadTime Time when the playlist should be reloaded next
         * @param[in] reloadWillStartImmediately A flag indicating that reload should start immediately.
         * @param[in] source Uri pair - absolute and relative URLs of the playlist.
         */
        void forceReloadPlaylist(const AbsoluteTimeValue currentTime,
                                 const porting::string& label,
                                 const ABR_STREAM_TYPE streamType,
                                 AbsoluteTimeValue nextReloadTime,
                                 bool reloadWillStartImmediately,
                                 UriPair *source);

        /**
         * Starts a fragment transfer
         * @param[in] fragmentUrl is the required fragment
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[in] preprocessInfo is the preprocess information
         * @param[in] fragmentNumber is the media sequence number of the fragment to download
         * @param[in] fragmentDuration is the duration of the fragment to download
         * @param[in] utcAsEpochMs is the program date time for this segment
         * @param[in] delayBeforeTransfer is the delay added to transfer time
         * @param[in] initSegment is the initialization segment if EXT-X-MAP was present
         */
        void beginFragmentTransfer(const ByteRangeUri& fragmentUrl,
                                    const Uri& parentPlaylist,
                                    const ABR_STREAM_TYPE streamType,
                                    const PreprocessInfo& preprocessInfo,
                                    const unsigned long fragmentNumber,
                                    const DurationMs fragmentDuration,
                                    const UtcTimeInstant& utcAsEpochMs,
                                    const DurationMs delayBeforeTransfer,
                                    porting::shared_ptr<porting::vector<char> > initSegment);

        /// @see {ProtocolCommon::startSlot}
        void startSlot(const AbsoluteTimeValue currentTime);

        /// @see {ProtocolCommon::isEndSlot}
        bool isEndSlot();

        /// @see {ProtocolCommon::postEndOfStreamIfAtEnd}
        void postEndOfStreamIfAtEnd();

        /**
         * A helper function to mark a state as being at the end of the playlist
         * After this has been called for all active streams, postEndOfStreamIfAtEnd() will be ready to send an EndOfStream
         * @param[in] state State
         */
        void handleStreamReachingEnd(PerTypeState& state);

        /*
         * Prepares the delivery queue when the streaming delivery starts - resets queue for new deliveries
         */
        void initialiseDelivery();

        /**
         * Gets the urls of the currently selected media playlists
         * @param[out] playlists is a map of the selected media playlists
         */
        void getPlaylistsUrls(m3u8::MediaPlaylistsUris& playlists);

        /**
         * @param streamType Type of active fragment download to get path for
         * @returns pretty string for logging, based on url and byte-range
         */
        porting::string getSegmentPath(ABR_STREAM_TYPE streamType);

        /**
         * Generates the uri of a fragment based on a position in the media playlist
         * @param[in out] segment is the segment details to use and populate
         * @param[in] streamType is VIDEO, AUDIO or SUBTITLES
         * @param[out] fragmentPosition is the position of the fragment in the playlist
         * @param[out] nextFragmentUri Uri of the next fragment to download
         * @param[out] mediaInitSectionUri Uri of the next fragment's initialization section to download
         */
        void generateURI(PerTypeState::HlsSegmentDetails& segment,
                         const ABR_STREAM_TYPE streamType,
                         m3u8::CurrentPosition& fragmentPosition,
                         ByteRangeUri& nextFragmentUri,
                         ByteRangeUri& mediaInitSectionUri);

        /**
         * A key URI that begins with "81" has an odd polarity
         * A key URI that begins with "80" has an even polarity
         * @return true if the URI appears to have an odd polarity
         */
        bool isUriKeyOdd(Uri uriKey) const;

        /**
         * Handles download complete and start of next download for Streaming mode
         * @param[in] arrivedTime is the arrival time
         * @param[in] handle is the http handle
         * @param[in] fragment is the downloaded fragment
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         */
        void streamingFragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
                                            const HttpHandleWrapper::Ptr& handle,
                                            const Fragment& fragment,
                                            const ABR_STREAM_TYPE streamType);

        /**
         * Stores fragment in current delivery slot
         * @param[in] handle is the http handle
         * @param[in] fragment is the downloaded fragment
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] completionTime is the fragment transfer completion time
         * @returns true if there is room for another download in the slot for this stream type
         */
        bool storeInDeliverySlot(const HttpHandleWrapper::Ptr& handle,
                                    const Fragment& fragment,
                                    const ABR_STREAM_TYPE streamType,
                                    const AbsoluteTimeValue completionTime);
        /**
         * Triggers next downloads for positioning if not synced yet
         * @param arrivedTime Timestamp of the time of arrival
         * @param retryRequested A flag indicating that this download is triggered as a result of retry request from the handleContentRetrievalErrorEx callback. False by default.
         */
        void startNextPositioningDownloads(const AbsoluteTimeValue arrivedTime, const bool retryRequested = false);

        /**
         * Checks if the playlist is dynamically updated (for LIVE or growing VOD events).
         * @return true if the playlist is dynamically updated.
         */
        virtual bool isDynamicallyUpdating() const;

        /**
         * Updates bandwidth policy with the pending buffer content.
         * @param[in] segmentDuration is the current downloadable segment's duration.
         */
        void addPendingBufferContent(const DurationMs segmentDuration);

        /**
         * Handles seek request for initial tune, after parsing master playlist
         * @param[in] seekPosition Target seek position, in given mode
         * @param[in] skipFlush True if the deliverer should not be flushed
         * @param[in] tmc Trick mode configuration describing the speed and output format that should be used after this point.
         */
        void initialiseTunePosition(SeekPosition seekPosition, bool skipFlush, const trick_mode::TrickModeConfiguration &tmc);

        /**
         * Handles seek request during playback, tries to minimise playlist reloads
         * @param[in] seekPosition Target seek position, in given mode
         * @param[in] skipFlush True if the deliverer should not be flushed
         * @param[in] tmc Trick mode configuration describing the speed and output format that should be used after this point.
         */
        void initialiseSeekPosition(SeekPosition seekPosition, bool skipFlush, const trick_mode::TrickModeConfiguration &tmc);

        /**
         * Handles common setup for seek requests
         * Called at the end of initialiseTunePosition() and initialiseSeekPosition()
         */
        void initialiseForPositioning();

        /**
         * @returns true if all active playlists are available and positioning can move straight to segment downloads
         */
        bool hasAllPlaylists(const AbsoluteTimeValue currentTime);

        /**
         * Starts downloading all active playlists, unless the reload timer says they don't need a reload
         * @returns true if at least one playlist download was started
         */
        bool startPlaylistDownloadsForActiveStreams(const AbsoluteTimeValue currentTime);

        /**
         * Starts downloading target fragments for all active playlists, called once seek position has been calculated
         * The seek position is calculated from the video playlist, so if it needs to be downloaded it will delay fragment downloads
         * @returns true if at least one fragment download was started
         */
        bool startFragmentDownloadsForActiveStreams(const AbsoluteTimeValue currentTime);

        /**
         * Reads the video playlist duration and calculates the seek position with the PositionCalculator.
         * Called once the video playlist is updated during positioning
         */
        void updateDurationAndCalculateSeekPosition();

        /**
         * Check if the internal delivery mode needs to be updated to match the last external mode change notification
         * After calling this, m_activeDeliveryMode may have changed.
         * Changing to paused mode can be deferred if the buffer is too low
         * @param force Set to true to unconditionally move to the pending mode
         */
        void checkDeliveryMode(bool force = false);

        /**
         * Trims data received to the correct size for preprocessing
         * @param[in] context The context containing the data we are currently trimming.
         * @param[in] trimSize The amount to remove from the currently queued data portion
         * @return A new Preprocess context containing the remaining data after the trim.
         */
        PreprocessContext trimForPreprocess(TransferContext& context, int trimSize);

        /*
         * find audio video PTS gap from fragment data received,
         * required for first burst time calculation
         * @param[in] fragment data,2 entries possible if circular buffer
         */
        iso13818_1::PCR findFlowTransitionPoint(const Fragment& fragment);

        /**
         * Iterates the subchannels from file parser to find the last one we tried
         * to download and sets its canBeSelected field to CURRENT_SUBCHANNEL.
         * @param subchannelDetails are the subchannels taken from file parser that
         *        will be passed to refreshSubChannels callback.
         */
        void setLastSubchannelTriedToDownload(porting::vector<ABR_SUBCHANNEL_DETAIL>& subchannelDetails);

        // Interface requesters
        IFragmentRequester& m_fragmentRequester;
        IDocumentRequester& m_documentRequester;
        IDelayedEventQueue& m_eventQueue;

        // The M3u8 file parser
        porting::auto_ptr<m3u8::M3u8FileParser> m_fileParser;

        Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_VOD> m_assetType;
        Primitive<DurationMs> m_assetDuration;

        // The M3u8Timeline that contains time information for all the media playlists
        m3u8::M3u8Timeline m_M3u8Timeline;

        // The label of the most recently parsed video playlist
        porting::string m_currentLoadedVideoPlaylist;

        /// Used to store a vector of streams after the call refreshStreams is made
        porting::vector<ExtMediaStreamData> m_refreshedStreams;

        /// Task for an active deferred event for downloading, needed to allow the event to be cancelled
        /// Task is used to insert a pause in downloads when the buffer level is healthy
        porting::shared_ptr<CancellableWorkFunctor> m_pendingNetworkOffPeriod;

        /// HlsInitSegments are cached here if any, otherwise, this is empty.
        InitSegment m_initSegmentCache;

        // Functions that operate on PerTypeState

        /**
         * Initialises the state for start of playback, clearing any previous state
         * @param state State to initialise
         * @param label Playlist label for the stream
         */
        void activateStream(PerTypeState& state, const porting::string& label);

        /**
         * Resets the state, clearing any previous state
         * @param state State to reset
         */
        void deactivateStream(PerTypeState& state);

        /**
         * One-time only initialisation for the playback position, uses position calculator to get seek position
         * @param state State to initialise
         */
        void initialiseVodPositionForStream(PerTypeState& state);

        /**
         * One-time only initialisation for the playback position
         * @param state State to initialise
         */
        void initialiseLivePositionForStream(PerTypeState& state);

        /**
         * Checks actual PTS against expected value based on previous transfer, aborts transfer if they don't match and there is a better match in the playlist
         * Called from handleNextPiece
         * @param state State to update
         * @param actualPts PTS value provided by preprocessing callback
         * @returns false if transfer should be cancelled
         */
        bool gotSegmentPts(PerTypeState& state, ABR_PTS_90_KHZ actualPts);

        /**
         * Updates state with new playlist information. Called when the document transfer is complete.
         * This will either download the next segment, or reload the playlist or if paused start a new slot.
         * @param state State to update
         * @param loadTime Time the playlist transfer completed
         * @param label Active playlist label for the stream
         * @param start First sequence id in the playlist
         * @param end Last sequence id in the playlist
         */
        void gotPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, unsigned long start, unsigned long end);
        void afterSeekAlreadyHadPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, unsigned long start, unsigned long end);

        /// @see {ProtocolCommon::issueReviewBufferNotifications}
        virtual void issueReviewBufferNotifications(const porting::string& label, ABR_STREAM_TYPE streamType, porting::uint64_t targetSegmentId, bool fellOffPlaylist);

        /**
         * Starts the next download after getting a playlist
         * This will either download the next segment, or reload the playlist (if at live point)
         * @param state State to use
         * @param loadTime Time the playlist transfer completed
         * @param label Active playlist label for the stream
         * @param triggerSegmentDownload True if we can get a segment
         */
        void startNextDownloadAfterPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, bool triggerSegmentDownload);

        /**
         * Finds next segment to transfer, or requests playlist transfer
         * @param state State to update
         * @param loadTime Current time
         * @param label Active playlist label for the stream
         * @param retryRequested Method called as a result of retry request from the handleContentRetrievalErrorEx callback. The delay will be adjusted to target duration. False by default.
         * @returns true if a new download was started and state.currentDownload has been updated with the new details
         */
        bool setupNextDownload(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, const bool retryRequested = false);

        /**
         * Finds next segment to transfer, or requests playlist transfer
         * @param[in] state State
         * @param[out] nextAction leads to segment download, playlist reload, retune or reached end status.
         * @param[out] retuneMode can be either ABR_POSITION_REVIEW_BUFFER_START or ABR_POSITION_START_POINT
         * @returns PerTypeState::INVALID_SEGMENT or a valid sequence id for the current active playlist
         */
        porting::uint64_t findNextSegmentToDownload(const PerTypeState& state, NextAction& nextAction, ABR_POSITION_TYPE& retuneMode);

        /**
         * Starts a new playlist transfer
         * @param[in] state State
         * @param[in] now Current time
         * @param[in] wasWaitingAtLivePoint True if we can't find a segment because we are at the live point
         * @param[in] reloadRequest True if isReloadRequired said we should reload
         * @param[in] changedVariant True if we have just switched bitrates
         * @param[in] nextReloadTime Time of the next reload, provided by isReloadRequired, used for deferred reloads
         * @param[in] timeSinceLastReload Time since the last reload
         */
        void doPlaylistReload(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest, const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload);

        /**
         * Starts a new segment transfer, if no uri is available a playlist reload is forced (unlikely)
         * @param[in] state State
         * @param[in] now Current time
         * @param[in] wasWaitingAtLivePoint True if we can't find a segment because we are at the live point
         * @param[in] reloadRequest True if isReloadRequired said we should reload
         * @param[in] changedVariant True if we have just switched bitrates
         * @param[in] nextReloadTime Time of the next reload, provided by isReloadRequired, used for deferred reloads
         * @param[in] timeSinceLastReload Time since the last reload
         * @returns true if a new download was started and state.currentDownload has been updated with the new details
         */
        bool doNextDownload(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest, const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload);

        /**
         * Called to start the transfer for the provided segment details
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] segmentDetails contains the uri and other details to perform the transfer
         * @param[in] delayBeforeTransfer Number of milliseconds to defer the transfer for
         * @param[in] initSegment is the initialization segment if EXT-X-MAP was present
         */
        void beginSegmentTransfer(ABR_STREAM_TYPE streamType, PerTypeState::HlsSegmentDetails& segmentDetails,
                                  const DurationMs delayBeforeTransfer, porting::shared_ptr<porting::vector<char> > initSegment);

        /**
         * Called after a download failed and we are moving on to the next segment, allows delivery slot to move on
         */
        bool finishedWithFailedSegment(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest, const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload);

        /// Map of stream type to the download state held for each stream type
        porting::map<ABR_STREAM_TYPE, PerTypeState > m_streamState;

        /**
         * Starts a new download for the given stream type, based on timeline direction (NEXT/PREVIOUS
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] currentTime Timestamp when the download starts
         * @param targetPosition is the position to start downloading from
         * @param retryRequested A flag indicating that this download is triggered as a result of retry request from the handleContentRetrievalErrorEx callback. False by default.
         * @returns true if a new download was started and state.currentDownload has been updated with the new details
         */
        bool startNextFragmentDownload(ABR_STREAM_TYPE streamType, AbsoluteTimeValue currentTime, DurationMs targetPosition = m3u8::INVALID_POSITION, bool retryRequested = false);

        /// Triggers Positioning complete event
        void finishedPositioning();

        /// Check whether we should be using a targetPTS for the next segment
        bool shouldUseTargetPts(PerTypeState &state);

        /// Timestamp when we last started a delivery slot
        Primitive<AbsoluteTimeValue> m_timeAtStartOfSlot;

        /// The position of the Deliverer at the start of the most recent position() call
        DeliveryPosition m_deliveryPositionForLastSeek;

        /**
         * Counter of the amount of data delivered since the start of delivery
         * @see DownloadableSegment::setProgressSinceStartMs()
         * @see ABR_CHUNK_INFO::_msFromStart
         */
        Primitive<DurationMs> m_progressSinceDeliveryStartMs;

        /// Time when we first tuned to this channel
        Primitive<AbsoluteTimeValue> m_initialTuneTime;

        /// latest value seen by DeliveryModeChangeListener callback (not thread-safe)
        ABR_DELIVERY_MODE m_pendingDeliveryMode;
        /// active delivery mode used by protocol, only updated by an explicit call to checkDeliveryMode()
        Primitive<ABR_DELIVERY_MODE> m_activeDeliveryMode;

        /// Indicates whether we should automatically start a new slot after reloading the playlist
        Primitive<bool> m_afterPlaylistReloadStartSlot;

        /// Indicates if we are processing the first segment after enabling trickmode
        Primitive<bool> m_isFirstSegmentAfterTrickModeEnabled;

        /// Flag to store whether the streams were changed since the last Position call.
        Primitive<bool> m_streamsChanged;

        porting::vector<ABR_STREAM_DETAIL> m_parsedStreamDetails;
        SegmentParserPersistContainer m_segmentParserPersistData;

        Primitive <unsigned int> m_maxIframetoDeliver;

        // If set, this is an IV we have received via HTTP header, and must be used from here on
        crypt::InitializationVector m_ivOverride;

        // Record the bitrate of the last video segment we tried to download
        // in order to use it in the refreshSubchannels callback.
        Primitive<BitsPerSecond> m_bitrateOfLastVideoSegmentTriedToDownload;

        /// True if we are in ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC mode and the playlist has been reloaded
        Primitive<bool, false> m_playlistReloadedWhileInResyncMode;

        /// True in live, if the last reloaded playlist did not contain the segment we needed
        Primitive<bool, false> m_fallenOffPlaylist;

        // The last retry action for a segment given to us by the host
        RETRIEVAL_ERROR_ACTION m_lastSegmentRetryInstruction;

        // A flag indicating that we are currently at VLP position
        Primitive<bool> m_isAtVLP;

        // Current seek target. If a new relative seek arrives before this target is achieved, we can combine the two.
        DurationMs m_targetSeekPosition;

        ///Set this variable in case of subtitle only flush
        Primitive<bool, false> m_flushOnlySubtitle;

        // Flag to indicate if we cancelled a video reload task to initiate subtitle catchup
        Primitive<bool, false> m_cancelledVideoReloadTask;

        /**
         * A helper function to populate structure ABR_DOWNLOADED_SEGMENT_STATUS
         * @param[in, out] downloadStatusInfo The structure to populate
         * @param[in] statusCode Http status code
         * @param[in] streamType Type of stream
         */
        void populateDownloadedSegmentStatus(ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo, const int statusCode, const ABR_STREAM_TYPE streamType);

        /**
         * A helper function to populate structure ABR_DOWNLOADED_INDEXING_STATUS
         * @param[in, out] downloadStatus The structure to populate
         * @param[in] statusCode Http status code
         * @param[in] streamType Type of stream
         * @param[in] httpClientResponse Http response received
         * @param[in] lastDownloadedSegmentPDT Program date time of the last downloaded segment
         * @param[in] currentPlaylistPDTRangeStart Program date time of the first segment in the playlist
         * @param[in] currentPlaylistPDTRangeEnd Program date time of the last segment in the playlist
         * @param[in] lastSequenceNumberStart Sequence number of the first segment in the last playlist
         * @param[in] lastSequenceNumberEnd Sequence number of the end segment in the last playlist
         * @param[in] currentSequenceNumberStart Sequence number of the first segment in the current playlist
         */
        void populateDownloadStatus(porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS>& downloadStatus,
                                    const int statusCode,
                                    const ABR_STREAM_TYPE streamType,
                                    const int httpClientResponse,
                                    const UtcTimeInstant& lastDownloadedSegmentPDT,
                                    const UtcTimeInstant& currentPlaylistPDTRangeStart,
                                    const UtcTimeInstant& currentPlaylistPDTRangeEnd,
                                    const unsigned int lastSequenceNumberStart,
                                    const unsigned int lastSequenceNumberEnd,
                                    const unsigned int currentSequenceNumberStart);

    };
}

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // HLSPROTOCOL_H
