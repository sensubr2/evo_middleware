/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef DASHPROTOCOL_H
#define DASHPROTOCOL_H

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "ContentCommonTypes.h"
#include "DownloadableSegment.h"
#include "ProtocolCommon.h"
#include "DashFileParser.h"
#include "InitSegment.h"
#include "ContentEvents.h"
#include "IDocumentRequester.h"
#include "IFragmentRequester.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "IsoBmffFragment.h"
#include "DeliveryPosition.h"
#include "WorkThreadUtils.h"
#include "ProtocolCommon.h"
#include "UtcTimeBounds.h"

namespace abr {
    struct StateContext;
    struct DashProtocolPRNState {
        static const DurationMs SLACK_TARGET_MIN = 1000;
        static const DurationMs SLACK_TARGET_RANGE = 1000;
        // This is the target from publish time the reload tries to
        // 'resync' within. Adding some randomness to avoid the STBs
        // having same phase. Its a per-sesssion updated value.
        DurationMs m_mpdRefreshSlackTargetMs;

        // Its a number I picked by 'randomly asking' my SO, I swear -
        // its in [1, ABR_RAND_MAX]
        DashProtocolPRNState() { m_state = 1; };

        // Generic ctor with integral seed
        DashProtocolPRNState(porting::abr_rand_int seed) { init(seed); }

        // Proper thing to do would be to have host give us a seed
        // perhaps from one of those stb, ca, sc ids/nums. Or pass us
        // a reference file to read and/or hash.
        DashProtocolPRNState(const ABR_SESSION session) { init(reinterpret_cast<long>(session) & 0x7FFFFFFF); }

    private:
        void init(porting::abr_rand_int seed);
        porting::abr_rand_int m_state;
    };

    template<typename T>
    struct ExponentialSequence {
        double m_init;
        double m_value;
        double m_base;
        double m_scale;

        ExponentialSequence(T init=T(1), double base=2.0, double scale=1.0) : m_init(init), m_base(base), m_scale(scale) { reset(); }
        T operator()() { T l_value = T(m_value*m_scale); m_value = m_value * m_base; return l_value; }
        void reset() { m_value = m_init; }
        T value() { return T(m_value); }
    };

    class DashProtocol : public ProtocolCommon
    {
        friend class DashProtocolTest;
    protected:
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

        /// @see {ProtocolCommon::requestUpdatesObservedTransferRate}
        bool requestUpdatesObservedTransferRate(const ABR_STREAM_TYPE streamType) const;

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

        /// @see {ProtocolCommon::issueReviewBufferNotifications}
        virtual void issueReviewBufferNotifications(const porting::string& label, ABR_STREAM_TYPE streamType, porting::uint64_t targetSegmentId, bool fellOffPlaylist);

        /// @see {ProtocolCommon::handleNextPiece}
        bool handleNextPiece(const AbsoluteTimeValue arrivedTime,
            const PreprocessInfo& preProcessingInfo,
            const Pts90KHzValue referencePts,
            const ABR_STREAM_TYPE streamType,
            const int preprocessResult);

        /// @see {ProtocolCommon::addStreamDetails}
        void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails);

        /// @see {ProtocolCommon::startSlot}
        void startSlot(const AbsoluteTimeValue currentTime);

        /// @see {ProtocolCommon::isEndSlot}
        bool isEndSlot();

        /// @see {ProtocolCommon::postEndOfStreamIfAtEnd}
        void postEndOfStreamIfAtEnd();

        /**
         * Get UTC time for manifest start
         * @return manifest start time, or indefinite if UTC time not available from manifest
         */
        UtcTimeInstant getManifestStart();

        /**
         * A helper function to populate structure ABR_DOWNLOADED_SEGMENT_STATUS
         * @param[in, out] downloadStatusInfo The structure to populate
         * @param[in] statusCode Http status code
         * @param[in] streamType Type of stream
         * @param[in] mediaSegment true for media segments, false for init segments
         */
        void populateDownloadedSegmentStatus(ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo, const int statusCode, const ABR_STREAM_TYPE streamType, int mediaSegment);

        /**
         * This function parses the URI for a time anchoring fragment. If found, the fragment 
         * will be parsed and a seek needs to be done to the specified time.

         * @param[in] requestUrl Url of mpd
         */
        void handleUriFragment(const porting::string& requestUrl );

    public:

        /**
         * Creates a DashProtocol
         * @see Protocol constructor
         * @param[in] requestUrl is the source url
         * @param[in] actualUrl is the last download location
         * @param[in] document is the MPD
         * @param[in] fragmentRequester is the requester interface for downloading fragments
         * @param[in] documentRequester is the requester interface for downloading documents
         */
        DashProtocol(ABR_SESSION session,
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

        ~DashProtocol();

        /// @see {Protocol::deliveryModeChanged}
        virtual void deliveryModeChanged(const AbsoluteTimeValue currentTime, ABR_DELIVERY_MODE newDeliveryMode);

        /// @see {Protocol::beginTune}
        virtual TuneResult beginTune(const AbsoluteTimeValue currentTime);

        /// @see {Protocol::completeTune}
        virtual TuneResult completeTune(const AbsoluteTimeValue currentTime, bool queryOnly = false);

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

        /// Quirks for use by setupStreams/setupSubchannels functions.
        /// Currently they carry mutually exclusive values.
        /// Update/upgrade to bit field style usage if/when necessary.
        enum SetupStreamSelectionQuirks {
            /// No quirks considered. For e.g. Call host _refresh* callbacks.
            NONE = 0,
            /// Skip call to host's _refresh* callback functions for selection
            /// of streams and subchannels and pick defaults instead. The defaults
            /// are meant only for setup of essential states.
            SKIP_REFRESH_CALLBACK = 1,
        };

        /** Worker for {Protocol::refreshStreams}.
         * The actual call to _refreshStreams() callback to host is is made only if the param quirks is set to
         * NONE. Used in case actual stream selection is redundant (like seeking directly non-first period).
         * When the paramter is set to SKIP_REFRESH_CALLBACK a default selection is made which is valid but to be ignored.
         *
         * @param quirks Indicate choice of quirk(s) to be applied. Currently only one available which is to skip call
         *               to host's _refreshStreams() callback.
         * @see {Protocol::refreshStreams}
         */
        int setupStreams(enum SetupStreamSelectionQuirks quirks);

        /** Worker for {Protocol::refreshSubchannels}.
         * The actual call to _refreshSubchannels() callback to host is is made only if the param quirks is set
         * to NONE. All subchannels are marked as 'preferred' in case the quirks param is set to SKIP_REFRESH_CALLBACK.
         *
         * @param quirks Indicate choice of quirk(s) to be applied. Currently only one is available, which is to skip
         *               call to host's _refreshSubchannels() callback.
         * @see {Protocol::refresuSubchannels}
         */
        bool setupSubchannels(enum SetupStreamSelectionQuirks quirks);

        /// @see {Protocol::beginAddSubtitles}
        virtual bool beginAddSubtitles(bool subtitleTransferInProgress);
        /// @see {Protocol::finishAddSubtitles}
        virtual bool finishAddSubtitles(DurationMs subCatchup);

        virtual void deliver();

        // Placeholder for progressive decryption
        virtual void preParseProcess(TransferContext& tc, PreprocessContext& newBlock);

        /// @see {Protocol::preParseProcessFinal}
        virtual void preParseProcessFinal(TransferContext& tc, const Fragment& fragment, const porting::shared_ptr<CsmLicense>& csmLicense);

        /// @see {Protocol::prepareDecryptBuffer}
        virtual void prepareDecryptBuffer(PreprocessContext& ppc);

        /// @see {Protocol::replaceBuffer}
        virtual void replaceBuffer(PreprocessContext& ppc);

        // See @Protocol::getDownloadPositionFromStart
        virtual DurationMs getDownloadPositionFromStart(MemoryPoolType pool);

        // see @protocol::dispatchFrame
        virtual void dispatchFrame(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime);
        /* @brief Gets the samples from the downloaded segment and creates the chunk with 1st I-frame,
         * after creation chunk will be published
         * @param[in] handle The download handle of the segment we wish to dispatch from
         * @param[in] arrivedTime The time this segment transfer completed.
         */
        void dispatchFrameUsingIframeStream(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime);

        enum DownloadMode {
            NORMAL_DOWNLOAD,
            PARTIAL_DOWNLOAD_FIRST_FRAGMENT,
            PARTIAL_DOWNLOAD_IN_PROGRESS,
            PARTIAL_DOWNLOAD_LAST_FRAGMENT
        };

        // see @protocol::findRetuneType
        void findRetuneType();


        /// Handle a reload of the master playlist
        void reloadMasterPlaylist(const AbsoluteTimeValue currentTime,
                                  const porting::string& requestUrl,
                                  const porting::string& actualUrl,
                                  const porting::vector<char>& document,
                                  const porting::string& responseTime) {
            LOG_WARNING("reloadMasterPlaylist called for DASH asset - not handled!");
        };

        // Should never be needed in dash as segs can be synced from mpd
        virtual bool canGetNext(ABR_STREAM_TYPE streamType) { return false; }
        virtual bool canGetPrevious(ABR_STREAM_TYPE streamType) { return false; }

    protected:
        porting::vector<ABR_HTTP_TRANSFER_PIECE> m_partialFragment;
    private:

        /**
         * Helper function to clear up a segment in the iframe queue that we no longer need
         */
        void doneWithSegment();

        /**
         * Updates and identifies if there is any period disparity in the segments selected
         * and updates video or the other stream type segment selection to avoid the disparity
         * @param[in, out] segmentNum references of segemnt numbers.
         * @param[in] streamType
         * @return Returs true if there is an update to the segment number.
         */
        bool nudgeSegmentIdOnSkewAtPeriodBoundary(unsigned long (&segmentNum)[ABR_STREAM_TYPE_MAX], ABR_STREAM_TYPE streamType);

        /**
        * if video segments are more than the subtitle/audio segements
        * it returns the difference in milliseconds of the
        * presentation times of video segment at videoIndex and
        * segment of 'streamType' at index.
        */
        DurationMs  getOffsetFromVideo(ABR_STREAM_TYPE streamType, unsigned long index, unsigned long videoIndex);

        /**
         * Prepares the delivery queue when the streaming delivery starts - resets queue for new deliveries
         */
        void initialiseDelivery();

        /**
         * Updates bandwidth policy with the pending buffer content.
         * @param[in] segmentDuration is the current downloadable segment's duration.
         */
        void addPendingBufferContent(const DurationMs segmentDuration);

        /**
         * Makes a bitrate decision using bandwidth policy
         * @param minimumGapBetweenSlots If not NULL, gets target Inter-request delay from PANDA algorithm
         * @returns true if the selected bitrate changed
         */
        bool makeBitrateDecision(DurationMs *minimumGapBetweenSlots = NULL);

        /**
         * Iterates the subchannels from file parser to find the last one we tried
         * to download and sets its canBeSelected field to CURRENT_SUBCHANNEL.
         * @param subchannelDetails are the subchannels taken from file parser that
         *        will be passed to refreshSubChannels callback.
         */
        void setLastSubchannelTriedToDownload(porting::vector<ABR_SUBCHANNEL_DETAIL>& subchannelDetails);

        /**
         * Determine the time until the manifest should be reloaded
         * @param now   current time
         * @return time until reload required. Returns 0 if immediate reload required
         */
        DurationMs timeToManifestReload(const AbsoluteTimeValue now);

        /**
         * Moves next segment either to the start of the range or to the live point
         * after falling off the start of the current playlist.
         * @param[in out] nextSegment is the segment to move
         * @param[in] segmentAtStartOfRange is the beginning of the review buffer
         * @param[in] streamType is VIDEO, AUDIO or SUBTITLE
         */
        void moveSegmentAfterFallingOffStartOfRange(porting::uint64_t& nextSegment, unsigned long segmentAtStartOfRange, ABR_STREAM_TYPE streamType);

        /**
         * Moves next segment to the live point after falling off the live point.
         * @param[in out] nextSegment is the segment to move
         * @param[in] streamType is VIDEO, AUDIO or SUBTITLE
         */
        void moveSegmentAfterFallingOffLivePoint(porting::uint64_t& nextSegment, ABR_STREAM_TYPE streamType);

        /**
         * @brief Enables Iframe adaptation based trick speed. Checks whether
         * the current period has IFrame based adaptaion set available. If yes
         * then updates applicable label for refresh channel to consider, if no
         * then disables adaptation based trick speed.
         * @param[in out] segmentNum is used to generate Stream label.
         */
        void checkTrickModeParameters(unsigned long &segmentNum);

        /**
         * Provided a 'next' segment id and period ids for the current and next periods. Check with host
         * if we should skip before returning nextPossibleSegmentId or an appropriate new segmentId. Upon
         * receipt of an indication to skip DashFileParser::getSegmentIndexSkippingPeriods() is used to
         * find the segment Id to use by skipping. The host is called again with this segment-id and period
         * to see if this period should further be skipped. The is repeated till host indicates that period
         * should not be skipped or if the new segment lands outside the assets valid segment range.
         *
         * @param[in] streamType stream type to find the current label.
         * @param[in] nextPossibleSegmentId The next segment if no skip action is to be done.
         * @param[in] trickSpeedDirection positive indicates 'forward' and negative being 'reverse'.
         * @param[in] currentApplicablePeriod Period ID of current segment.
         * @param[in] periodIdForNextsegment Period ID of next segment (nextPossibleSegmentId).
         *
         * @returns a porting::pair made of the target segment ID after any skipping and a boolean indicating if any
         * skipping has happened (true, indicates atleast one skip).
         */
        porting::pair<porting::uint64_t, bool> advanceSegmentId(ABR_STREAM_TYPE streamType,
                                                                porting::uint64_t nextPossibleSegmentId,
                                                                int trickSpeedDirection,
                                                                porting::string& currentApplicablePeriod,
                                                                porting::string& periodIdForNextSegment);
        /**
         * @brief Checks whether the next possible segment belongs to the current period
         * or adjacent one. Depending upon the representation and its timeline new next segment
         * number is calculated.
         * @param[in] streamType should always be VIDEO
         * @param[in out] nextSegment is the current segment number. After next possible segment is checked, updated value goes out.
         * @param[in] trickSpeedDirection either forward or rewind.
         * @param[in out] currentApplicablePeriod this function receives and updates the value during a period jump.
         */
        void checkNextSegment(ABR_STREAM_TYPE streamType, porting::uint64_t &nextSegment, int trickSpeedDirection, porting::string& currentApplicablePeriod);

        // Interface requesters
        IFragmentRequester& m_fragmentRequester;
        IDocumentRequester& m_documentRequester;
        IDelayedEventQueue& m_eventQueue;

        trick_mode::TrickModeConfiguration m_trickModeConfig;
        Primitive<uint64_t, 200> m_mdatOffset;

        // Tracking container to show what IDRs are present in the current segment
        porting::vector<iso14496_12::IDRFrameEntry> m_iFrameEntries;


        Primitive<DownloadMode, NORMAL_DOWNLOAD> m_downloadMode;

        // Current Delivery Mode
        ABR_DELIVERY_MODE m_currentDeliveryMode;

        // The M3u8 file parser
        porting::auto_ptr<dash::DashFileParser> m_fileParser;

        Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_VOD> m_assetType;
        // This is the duration of the entire asset. For live this means from the start time
        Primitive<DurationMs> m_assetDuration;
        // either asset duration or sliding window size
        Primitive<DurationMs> m_reviewBufferDepth;
        Primitive<AbsoluteTimeValue> m_manifestDownloadStartTime;
        Primitive<AbsoluteTimeValue> m_manifestLastReloadTime;

        /// If a streamtype is found in the set it means one download
        /// has been done since a new playlist appeared.
        porting::set<ABR_STREAM_TYPE> m_downloadAfterFreshPlaylist;

        /// Task for an active deferred event for downloading, needed to allow the event to be cancelled
        /// Task is used to insert a pause in downloads when the buffer level is healthy
        OnlyOneWorkItem m_pendingNetworkOffPeriod;

        /**
         * Counter of the amount of data delivered since the start of delivery
         * @see DownloadableSegment::setProgressSinceStartMs()
         * @see ABR_CHUNK_INFO::_msFromStart
         */
        Primitive<DurationMs> m_progressSinceDeliveryStartMs;

        /// InitSegments are cached here if any, otherwise, this is empty for non Dash, non Hls and selfInit Dash Segments.
        InitSegment m_initSegmentCache;
        ///Set this variable in case of subtitle only flush
        Primitive<bool, false> m_flushOnlySubtitle;

        static const porting::uint64_t INVALID_SEGMENT = (porting::uint64_t(0) - 1);
        /// First segment we tried to download
        Primitive<porting::uint64_t, INVALID_SEGMENT> firstSegmentId;
        /// True if the last download did not complete successfully
        Primitive<bool> lastFragmentTransferFailed;
        /// True if we are in ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC mode and the playlist has been reloaded
        Primitive<bool, false> m_playlistReloadedWhileInResyncMode;
        /// This variable indicates the label that refresh subchannel need to consider to get subchannel details
        //  This is to ensure that refresh subchannel API gathers right subchannel details from right period.
        //  seek. This is really not a good solution, but then again refreshsubchannel prototype
        //  change is problematic.
        porting::string m_applicableLabelForRefreshSubchannelToConsider;

        /**
         * If we need to download Index data, then we need to stop the current activity,
         * download the index, and then continue once the segment details are available
         * This is similar to the playlist downloads in HLS, but only needed in sub-segment VOD
         */
        enum NextTaskAfterIndexDownload {
            NoTask,
            PositionPhase2,
            StartSlot,
        };

        /**
         * Stores state that relates to the downloads for the same state
         * eg. all ABR_STREAM_VIDEO downloads or all ABR_STREAM_AUDIO downloads
         * This is used to find the next segment to download when playlists are reloaded
         * or for video bitrate changes
         */
        class PerTypeState : public CommonPerTypeState
        {
        public:
            class DashSegmentDetails : public CommonSegmentDetails
            {
            private:
                /// IDR Frame index
                Primitive<int32_t, -1> m_iFrameIndex;
                /// Flag to indicate whether this segment has been queued for decryption
                Primitive<bool, false> m_decryptedSegment;

            public:
                DashSegmentDetails() {}

                /**
                 * @param playlistLabel is the label of the playlist for this segment
                 */
                DashSegmentDetails(const porting::string& playlistLabel) :
                    CommonSegmentDetails(playlistLabel) {}

                /**
                 * @param playlistLabel is the label of the playlist for this segment
                 * @param targetSegmentId is the ID of the segment to download
                 */
                DashSegmentDetails(const porting::string& playlistLabel, porting::uint64_t targetSegmentId) :
                    CommonSegmentDetails(playlistLabel, targetSegmentId) {}

                /// Assignment operator overloading
                void operator=(const DashSegmentDetails& other) {
                    setLabel(other.getLabel());
                    setTimeFromStartOfPlaylist(other.getTimeFromStartOfPlaylist());
                    setDuration(other.getDuration());
                    setCountOfRetries(other.getCountOfRetries());
                    setDocRetries(other.getDocRetries());
                    setUriDetails(other.getUriDetails());
                    clonePreprocessInfo(other.getPreprocessInfo());
                    setSegmentId(other.getSegmentId());
                    setSegmentType(other.getSegmentType());
                    // not overwritting iframe setting!
                    // calling code overwrites DashSegmentDetails with fresh version and expects IFrameIndex to survive that
                    // Probably accidental, code should have saved original IFrameIndex value before resetting the DashSegmentDetails?
                    // Not clear if startNextFragmentDownload() is the only one that should preserve the IFrameIndex value or if it
                    // should also survive index and init segment downloads, it probably shouldn't survive seek requests.
                    //setIFrameIndex(other.getIFrameIndex());
                    setDecryptedSegment(other.isDecryptedSegment());
                    isPhantom(other.isPhantom());
                }

                /**
                 * @return the I-Frame Index
                 */
                int32_t getIFrameIndex() const {
                    return m_iFrameIndex;
                }

                /**
                 * @param iframeIndex is the I-Frame index
                 */
                void setIFrameIndex(const int32_t iframeIndex) {
                    m_iFrameIndex = iframeIndex;
                }

                /**
                 * @return true if the segment is decrypted
                 */
                bool isDecryptedSegment() const {
                    return m_decryptedSegment;
                }

                /**
                 * @param decryptedSegment is true of the segment is decrypted
                 */
                void setDecryptedSegment(const bool decryptedSegment) {
                    m_decryptedSegment = decryptedSegment;
                }

                /**
                 * Format a unique ID string for the segment, based on the
                 * segment ID, representation, adaptation set and key ID.
                 */
                void formatUniqueIDString();
            };
        private:
            /// The download that is currently active
            DashSegmentDetails m_currentDownload;
            /// The target download, will be made the current download once found in playlist
            DashSegmentDetails m_nextDownload;
            /// Pointer to persistent data of the segment parser
            porting::shared_ptr<SegmentParserPersistContainer> m_segmentParserPersistData;
            /// Pointer to the decrypted segment
            porting::shared_ptr<DownloadableSegment> m_downloadableSegmentDecrypt;
            /// Pointer to persistent data of the decrypted segment parser
            porting::shared_ptr<SegmentParserPersistContainer> m_segmentParserDecryptPersistData;
            /// The ID of this stream
            Primitive<int> m_streamId;
            /// Next task after index download
            Primitive<NextTaskAfterIndexDownload, NoTask> m_nextTask;
            /// Next download task
            porting::shared_ptr<CancellableWorkFunctor> m_nextDownloadTask;
            Primitive<bool, false> m_downloadInProgress;
            Primitive<bool, false> m_cancellingToChangeTarget;
        public:
            PerTypeState() {
                m_segmentParserPersistData.reset(new SegmentParserPersistContainer);
                m_segmentParserDecryptPersistData.reset(new SegmentParserPersistContainer);
            }

            ~PerTypeState() {
            }

            /**
             * @return the persistent data of the segment parser
             */
            const porting::shared_ptr<SegmentParserPersistContainer> getSegmentParserPersistData() const {
                return m_segmentParserPersistData;
            }

            /**
             * @return the persistent data of the segment parser
             */
            porting::shared_ptr<SegmentParserPersistContainer> getSegmentParserPersistData() {
                return m_segmentParserPersistData;
            }

            /**
             * @return the decrypted segment to download
             */
            const porting::shared_ptr<DownloadableSegment> getDownloadableSegmentDecrypt() const {
                return m_downloadableSegmentDecrypt;
            }

            /**
             * @return the decrypted segment to download
             */
            porting::shared_ptr<DownloadableSegment> getDownloadableSegmentDecrypt() {
                return m_downloadableSegmentDecrypt;
            }

            /**
             * Resets the decrypted downloadable segment. Takes ownership of the passed in pointer.
             * @param downloadableSegment is the new segment to use for
             */
            void resetDownloadableSegmentDecrypt(DownloadableSegment* downloadableSegment) {
                m_downloadableSegmentDecrypt.reset(downloadableSegment);
            }

            /**
             * @return the persistent data of the decrypted segment parser
             */
            const porting::shared_ptr<SegmentParserPersistContainer> getSegmentParserDecryptPersistData() const {
                return m_segmentParserDecryptPersistData;
            }

            /**
             * @return the persistent data of the decrypted segment parser
             */
            porting::shared_ptr<SegmentParserPersistContainer> getSegmentParserDecryptPersistData() {
                return m_segmentParserDecryptPersistData;
            }

            /**
             * @return the stream ID
             */
            int getStreamId() const {
                return m_streamId;
            }

            /**
             * @param streamId is the ID of this stream
             */
            void setStreamId(const int streamId) {
                m_streamId = streamId;
            }

            /**
             * @return the next task after index download
             */
            const NextTaskAfterIndexDownload& getNextTask() const {
                return m_nextTask;
            }

            /**
             * @param nextTask is the task after index download
             */
            void setNextTask(const NextTaskAfterIndexDownload& nextTask) {
                m_nextTask = nextTask;
            }

            /**
             * @return the next download task
             */
            const porting::shared_ptr<CancellableWorkFunctor> getNextDownloadTask() const {
                return m_nextDownloadTask;
            }

            /**
             * @return the next download task
             */
            porting::shared_ptr<CancellableWorkFunctor> getNextDownloadTask() {
                return m_nextDownloadTask;
            }

            /**
             * @param nextDownloadTask is the next download task
             */
            void setNextDownloadTask(const porting::shared_ptr<CancellableWorkFunctor> nextDownloadTask) {
                m_nextDownloadTask = nextDownloadTask;
            }

            /**
             * @return the details of the currently downloaded segment
             */
            DashSegmentDetails& getCurrentDownload() {
                return m_currentDownload;
            }

            /**
             * @return the details of the currently downloaded segment
             */
            const DashSegmentDetails& getCurrentDownload() const {
                return m_currentDownload;
            }

            /**
             * @return the details of the next segment to download
             */
            DashSegmentDetails& getNextDownload() {
                return m_nextDownload;
            }

            /**
             * @return the details of the next segment to download
             */
            const DashSegmentDetails& getNextDownload() const {
                return m_nextDownload;
            }

            /**
             * @param segmentDetails are the details of the currently downloaded segment
             */
            void setCurrentDownload(const DashSegmentDetails& segmentDetails) {
                m_currentDownload = segmentDetails;
            }

            /**
             * @param segmentDetails are the details of the next segment to download
             */
            void setNextDownload(const DashSegmentDetails& segmentDetails) {
                m_nextDownload = segmentDetails;
            }

            bool getDownloadInProgress() {
                return m_downloadInProgress;
            }
            void setDownloadInProgress(bool downloadInProgress = true) {
                m_downloadInProgress = downloadInProgress;
            }

            bool isCancellingToChangeTarget() {
                return m_cancellingToChangeTarget;
            }
            void setCancellingToChangeTarget(bool cancelling = true) {
                m_cancellingToChangeTarget = cancelling;
            }
        };

        /// Map of stream type to the download state held for each stream type
        porting::map<ABR_STREAM_TYPE, PerTypeState > m_streamState;

        /// Timestamp when we last started a delivery slot
        Primitive<AbsoluteTimeValue> m_timeAtStartOfSlot;

        /// stream details retrieved from second-chance stream parser after preprocess callback fails to provide a value
        /// is set by addStreamDetails() function, shouldn't get set for DASH content
        porting::vector<ABR_STREAM_DETAIL> m_parsedStreamDetails;
        /// stream details from refreshStreams callback, needs to be passed to splitter via SegmentParser
        /// Ensures splitter uses same pid values as refresh streams callback did
        porting::vector<ABR_STREAM_DETAIL> m_refreshStreamsDetails;
        /// flag to track if we have provided the stream details to splitter via SegmentParser yet
        Primitive<bool, false> m_streamDetailsProvidedToSegmentParser;

        /**
         * Determine the next segment that should be downloaded - will iterate over multiple variants of the same stream
         * type if selected.
         * @param[in] streamType The type of stream we are querying
         * @param[in] streamLabel The label of the stream we are querying
         * @param[both] nextSegment, [in] the currentSegment [out] the next segment to retrieve
         */
        void determineNextSegment(ABR_STREAM_TYPE streamType, porting::string& streamLabel, porting::uint64_t &nextSegment);

        /**
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[out] segmentId is the next segment to download
         * @returns true for LIVE asset; a flag indicating if the next call to findNextFragmentToDownload will succeed for the current playlist for VOD asset.
         */
        bool hasNextFragmentToDownload(ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId);

        /**
         * Looks at the information we currently have about the next slot, checks if we need to reload the MPD
         * @returns true if the next slot can not be filled with the segments we currently see in our MPD
         */
        bool canNextSlotBeCompletedWithCurrentManifest();

        /**
         * Finds the next segment, or indicates that we need to reload the MPD (if dynamic MPD)
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[out] segmentId The id of the next segment to download
         * @returns true if next segment is not present in the current MPD
         */
        bool needReloadToGetNextFragment(ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId);

        /**
         * Starts the next download - if index or init segment is needed, triggers that download instead.
         * @param[in] streamType is the type of the media playlist (VIDEO, AUDIO or SUBTITLE)
         * @param[in] currentTime A timestamp
         * @param[in] segmentId The id of the next segment to download
         * @param[in] requestDelay The delay (defaults to zero) before making the next request.
         * @returns true if the download started, false if we are at the end of the MPD
         */
        bool startNextFragmentDownload(ABR_STREAM_TYPE streamType, AbsoluteTimeValue currentTime, porting::uint64_t segmentNum, DurationMs requestDelay = 0);

        /**
         * Notification that the next fragment transfer is starting. Used to signal to BandwidthPolicy
         * the start of transfer for VIDEO media segments so that the PANDA algorithm can track inter-request
         * time accurately.
         * @param[in] arrivedTime A timestamp
         * @param[in] streamType The sttream type that the transfer is starting on.
         */
        void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime, const ABR_STREAM_TYPE streamType);

        /**
         * Get the next byte range to download. Designed to be used during trick mode
         * @param[in] iFrameIndex The index of the IDR frame you are downloading next
         * @param[in] sameSegment Whether we have data from this segment already
         * @return A Byterange object containing the offset and size of the potion to download next
         */
        ByteRange getNextTMDownloadPortion(const int32_t iFrameIndex, const bool sameSegment);

        /**
         * Handles Init segments
         * @param[in] streamLabel is the representation identifier
         * @param[in] fragmentNumber The segment id
         * @param[out] initSegment A cached init segment, if available
         * @returns true if we need to download an init segment
         */
        bool needInitSegmentDownload(const porting::string &streamLabel,
                                        const unsigned long fragmentNumber,
                                        const AbsoluteTimeValue currentTime,
                                        porting::shared_ptr<porting::vector<char> >& initSegment);

        /**
         * Stores fragment in current delivery slot
         * @param[in] handle is the http handle
         * @param[in] fragment is the downloaded fragment
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] completionTime is the fragment transfer completion time
         * @param[in] missingData A flag indicating if this is missing data. False by deafult.
         * @param[in] nextSegmentFromDifferentPeriod A flag indicating if the next download of the stream type was
         * determined to be from a different period.
         * @returns true if there is room for another download in the slot for this stream type
         */
        bool storeInDeliverySlot(const HttpHandleWrapper::Ptr& handle,
                                    const Fragment& fragment,
                                    const ABR_STREAM_TYPE streamType,
                                    const AbsoluteTimeValue completionTime,
                                    const bool missingData = false,
                                    const bool nextSegmentFromDifferentPeriod = false);

        /**
         * Handles download complete and start of next download for Streaming mode
         * @param[in] arrivedTime is the arrival time
         * @param[in] handle is the http handle
         * @param[in] fragment is the downloaded fragment
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] missingData A flag indicating if this is missing data. False by default.
         */
        void streamingFragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
            const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment,
            const ABR_STREAM_TYPE streamType,
            const bool missingData = false);

        /// Helper to get the logging string for the current segment
        porting::string getSegmentPath(ABR_STREAM_TYPE streamType);

        /**
         * Populate the intermediate buffer with the data that needs to be decrypted
         * @param[in] intermediateBuffer The buffer we will pass to the host application for decryption
         * @param[in] bufLen Buffer length
         * @param[in] sample Sample data
         * @return Amount of bytes added
         */
        unsigned long assembleEncryptedBuffer(unsigned char* intermediateBuffer, unsigned long bufLen, const iso14496_12::SampleEntry& sample);

        /**
         * Take the decrypted data from the intermediate buffer and copy it back to the correct location
         * @param[in] intermediateBuffer The buffer we will pass to the host application for decryption
         * @param[in] bufLen Buffer length
         * @param[in] sample Sample data
         * @return Amount of bytes added
         */
        unsigned long reassembleDecryptedStream(unsigned char* intermediateBuffer, unsigned long bufLen, const iso14496_12::SampleEntry& sample);

        /**
         * @returns true if this is not a VOD asset
         */
        virtual bool isDynamicallyUpdating() const;

        /**
         * Function used by startOrDelaySlot to run through the criteria for delaying slot (network off time and
         * manifest reloads).
         *
         * @param now Current time
         * @param manifestDownloadfailed flag indicating manifest failure as trigger (same as param of startOrDelaySlot with same name).
         * @param bufferLevel Current buffer level
         * @param bufferLimit Generic buffer limit value to use for delay and manifest reload decisions (arrived at by startOrDelaySlot, typically)
         * @param timeSinceLastSlotDelivery Time elapsed since the last slot delivery, also used for delaying slot.
         * @returns true indicating that a delay has been introduced either via manifest reload or network off
         *        time. While false can be used to further schedule a new slot.
         */
        bool scheduleMpdReloadOrNetworkOffTime(const AbsoluteTimeValue now, bool manifestDownloadFailed,
                                               const DurationMs bufferLevel, const DurationMs bufferLimit,
                                               const DurationMs timeSinceLastSlotDelivery);

        /**
         * Starts the next slot
         * If we need to reload the MPD before starting the next slot, then the reload happens first
         * If we are delaying the next slot then this checks the MPD reload will be due during the network off period.
         * @param now Current time
         * @param manifestDownloadFailed Flag to indicate we are starting after a failed manifest download and should not reload immediately
         */
        void startOrDelaySlot(const AbsoluteTimeValue now, bool manifestDownloadFailed = false);

        /**
         * Triggers an MPD download, immediately or at some point in the future
         * @param now Current time
         * @param delay Amount to wait before reloading the MPD
         */
        void reloadPlaylist(const AbsoluteTimeValue now, const DurationMs delay = 0);

        /**
         * @returns true if we have all index segments for the currently active bitrates
         * If this returns false, then we need to start some index segment downloads
         */
        bool hasNecessaryIndexSegments();

        /**
         * Starts index segment downloads
         * @param task Activity to return to once hasNecessaryIndexSegments() returns true
         */
        void startNecessaryIndexSegmentDownloads(NextTaskAfterIndexDownload task);

        /**
         * Second half of position() function, once index segments are downloaded (if necessary)
         * @param now Current time
         */
        void positionPhase2(const AbsoluteTimeValue now);

        /**
         * Second half of startSlot() function, once index segments are downloaded (if necessary)
         * @param now Current time
         */
        void startSlotPhase2(const AbsoluteTimeValue now);

        bool triggerLicenseAcquisition();

        /**
         * Form up a unique ID string for a segment, such that it can be passed to the HTTP implementation
         * to track the segment irrespective of server redirections.
         */
        porting::string formatUniqueIdString(DurationMs segmentPosition, porting::string streamLabel, unsigned long segmentId, porting::string keyFileName);

        /**
          * @brief Checks if the periods associated with two segments are different or not for a particular streamtype.
          *
          * The segment IDs used for check for difference in period association are passed as parameters segmentId and
          * nextSegmentId. If the defaults are used or INVALID_SEGMENT is passed the segment IDs used for the check
          * are decided as follows:
          *
          * - Playback or smooth trickmode: segmentId is set to the ID of next download. nextSegmentId is set to one following
          *   or preceeding segmentId (passed as parameter or set as mentioned)
          *
          * - I-Frame trick mode, segmentId is set to the segment at the tip of i-frame holder. nextSegmentId is set to
          *   the id of the segment in the following segment in iframe holder (if it has sufficient segments) or that of
          *   the next download.
          *
          * If the playlist for the stream type is empty false is returned.
          *
          * @param streamType     Type of stream to consider for the provided segment numbers.
          * @param segmentId      First segmentId to consider for comparison of periods.
          * @param nextSegmentId  segmentId to consider as 'next' for the check for period difference.
          */
        bool isTheNextSegmentFromDifferentPeriod(ABR_STREAM_TYPE streamType, uint64_t segmentId = INVALID_SEGMENT, uint64_t nextSegmentId = INVALID_SEGMENT);

        /* All iframes are not deliverd in high trick speeds if (speed > segmentDuraion*2)
        *  So download only required number of Iframes which will be delivered.
        * @param availableSampleSize - index of last downloaded index picture
        * @param iframesIndex - iframe index to be downloaded.
        * @param iframesPerSegmentMax[in/out] - Max number of Iframes to be downloaded from this segment.
        */
        void GetMaxIframesPerSegmentInTrickMode(int availableSampleSize ,int &iframesIndex,int &iframesPerSegmentMax);

        /** This is just to wrap a repeated sequence of calls appearing when the setting up downloads in certain cases.
         * of existing state. Another one accepting the values explcitly.
         * @param streamType The stream type to start the download for.
         * @param timeFromStartOfPlaylist Offset from the start of playlist for the picking the segment in certain cases.
         * @param segmentId Segmentid to use for the (next) download.
         */
        void setupDownload(ABR_STREAM_TYPE streamType, const DurationMs& timeFromStartOfPlaylist, porting::uint64_t segmentId = INVALID_SEGMENT);

        /** This is just to wrap a repeated sequence of calls appearing when the setting up downloads in certain cases.
         * @param streamType The stream type to start the download for.
         * @param state Existing PerTypeState to use for the segmentid from.
         */
        void setupDownload(ABR_STREAM_TYPE streamType, DashProtocol::PerTypeState &state);

        /** This will return the bufferlevel lowmark to trigger the out of turn manifest reload.
         * @param timeUntilNextReload calculated time to start manifest re-load.
         */
        DurationMs getMPDOotReloadBufferLevelLowMark(DurationMs timeUntilNextReload);

        /// State for positionPhase2()
        SeekPosition m_seekPosition;
        Primitive<DurationMs> m_seekPositionFromStartOfPlaylist;

        Primitive<DurationMs> m_minGapBetweenSlots;
        /// Task for delayed reload of the MPD
        OnlyOneWorkItem m_pendingReloadTask;
        // The amount of data we have skipped between iframes
        Primitive<DurationMs, 0> m_dataSkippedMs;
        // The offset of the last iframe we sent
        Primitive<uint64_t, 0> m_iframeOffset;
        // A flag indicating that we requested a manifest reload while in trickmode playback
        Primitive<bool, false> m_reloadingInTrickmode;

        // A flag indicating if we have queued an MPD reload, or started an MPD download - set when an MPD download is queued
        Primitive<bool, false> m_reloadInProgress;
        // A flag indicating if we have started an MPD download - set when an MPD download starts
        Primitive<bool, false> m_reloadDownloadActive;

        // Record the bitrate of the last video segment we tried to download
        // in order to use it in the refreshSubchannels callback.
        Primitive<BitsPerSecond> m_bitrateOfLastVideoSegmentTriedToDownload;

        // Vector of the selected audio streams - will be one entry long for playback but
        // could be larger for recording.
        porting::vector<porting::string> m_selectedAudioStreams;
        // Vector of the selected subtitle streams - will be one entry long for playback but
        // could be larger for recording.
        porting::vector<porting::string> m_selectedSubtitleStreams;

        //Period to which current downloaded segments pertain to
        porting::string m_currentApplicablePeriod;
        //So this is segment Id for which we have detected period Id change.
        unsigned long m_SegmentIdForWhichRefreshStreamIsBeingTriggered;
        //Time offset of the last delivered IDR picture from start of
        //relevant segment. This is calculated by sample_offset_of_IDR_from_start_of_segment
        //* (segment_duration/total_number_of_samples_in_segment).
        Primitive<DurationMs, 0> m_SampleOffsetOfLastDeliveredIDR;
        //contains the time untill last delivered segment
        Primitive<DurationMs, 0> m_timeFromStartOfBuffer;

        //contains list of mapped Segment Id to a multiple of timeInterval.
        porting::vector<ABR_IFRAME_SEGMENT_INFO> m_iframeSegmentList;

        // Time since epoch in ms of the segment whose id buffer
        // manager had indicated as 'being shown' now.
        Primitive<DurationMs, 0> m_epochPositionTimeBase;

        // Position since start of chunk being shown now. Used in
        // conjunction with m_epochPositionTimeBase to report
        // position since epoch.
        Primitive<DurationMs, 0> m_epochPositionOffset;

        // Map of stream type to the downloadstartTime
        porting::map<ABR_STREAM_TYPE, DurationMs> m_streamDownloadStartTime;

        // Class wrapping pseuod random values - as of writing this used for spreading
        // closeness to publish time which reloads attempt to 'sync' to.
        DashProtocolPRNState m_prnState;

        // Sequence of times (currently 2^[0..]) for backing off the short out-of-turn manifest reloads.
        ExponentialSequence<int> m_ootMpdReloadDelay;

        // Cache the current video segment range. The range is driven by the current video label and playlist reload.
        // Note: Most of the time reps have similar duration values, so segment indices will also follow same trend.
        // So It does not necessarily follow subchannel changes.
        dash::DashSegmentRange m_currentVideoRange;
    };

} // namespace abr

#endif // ABR_ENABLE_DASH_MPD_SUPPORT

#endif // DASHPROTOCOL_H
