/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef PROTOCOLCOMMON_H
#define PROTOCOLCOMMON_H

#include "Protocol.h"
#include "SyncStoreSlot.h"
#include "PositioningCalculator.h"

#include "DeliveryPosition.h"
#include "ContentStateContext.h"
#include "ChunkSendInfoHelper.h"

namespace abr {

    /** An enumeration to indicate which expiry notifications have been sent to the client. */
    enum ReviewBufferExpiryNotificationState {
        /** No notification has been sent to the client indicating review buffer expiration. */
        NOT_NOTIFIED,
        /** Notification has been sent that the review buffer is close to expiration. */
        EXPIRING_NOTIFIED,
        /** Notification has been sent that the review buffer has expired. */
        EXPIRED_NOTIFIED
    };

    enum RetuneType {
        RETUNE_TO_LIVE_POINT,            // if we need to re-tune after network resumes, we'll re-tune to the live point
        RETUNE_TO_START_OF_REVIEW_BUFFER // if we need to re-tune after network resumes, we'll re-tune to the start of the review buffer
    };


    /**
      * Implements helper functions for most Protocol functions
      * Useful base for classes that want to implement Protocol interface
      */
    class ProtocolCommon : public Protocol, public IPositioningCallbacks
    {
    private:
        // Progress notificators for fragment download
        porting::auto_ptr<IFragmentRequesterProgressNotificator> m_videoFragmentProgressNotificator;
        porting::auto_ptr<IFragmentRequesterProgressNotificator> m_audioFragmentProgressNotificator;
        porting::auto_ptr<IFragmentRequesterProgressNotificator> m_subtitleFragmentProgressNotificator;

        // Progress notificators for document download
        porting::auto_ptr<IDocumentRequesterProgressNotificator> m_videoDocumentProgressNotificator;
        porting::auto_ptr<IDocumentRequesterProgressNotificator> m_audioDocumentProgressNotificator;
        porting::auto_ptr<IDocumentRequesterProgressNotificator> m_subtitleDocumentProgressNotificator;

        /// A counter to keep track of the current segment to request
        porting::shared_ptr<SegmentCount> m_segmentCount;

        DeliveryPosition queryDelivererPosition();
        DeliveryPositionStorageInterface* m_deliveryPositionStorage;
    protected:

        enum PositionNumber {
            NO_POSITION_YET,
            FIRST_POSITION,
            SUBSEQUENT_POSITION
        };

        enum NextAction {
            NEXT_ACTION_DO_NOTHING,
            NEXT_ACTION_SEGMENT_DOWNLOAD,
            NEXT_ACTION_PLAYLIST_RELOAD,
            NEXT_ACTION_RETUNE,
            NEXT_ACTION_REACHED_END
        };

        porting::shared_ptr<SegmentCount> getSegmentCount() const { return m_segmentCount; }

        /**
         * starts the next delivery slot, triggers downloads for all active stream types that need new downloads
         */
        virtual void startSlot(const AbsoluteTimeValue currentTime) = 0;

        /**
         * Check if we are at end of VOD asset
         * @returns true if at end of VOD asset
         */
        virtual bool isEndSlot() = 0;

        /**
         * Post end of stream notification if at end of VOD asset
         */
        virtual void postEndOfStreamIfAtEnd() = 0;

        /// Handles seek/position modes and converts to position from start
        porting::shared_ptr<PositioningCalculator> m_positionCalc;

        /// Map from Stream Type to current label
        typedef porting::map<ABR_STREAM_TYPE, porting::string> ActiveMediaPlaylistsLabels;
        // The currently selected playlist labels for VIDEO, AUDIO and SUBTITLE media type
        ActiveMediaPlaylistsLabels m_currentPlaylists;

        /// The currently tuned channel bitrate and path
        SubChannel m_subChannel;

        /// The reported delivery position at the last flush call
        DeliveryPosition m_deliveryPositionAtLastFlush;

        porting::auto_ptr<IFragmentRequesterProgressNotificator> getNewFragmentProgressNotificator(const ABR_STREAM_TYPE streamType);
        porting::auto_ptr<IDocumentRequesterProgressNotificator> getNewDocumentProgressNotificator(const ABR_STREAM_TYPE streamType);

        enum {
            LIVE_MAX_CHUNK_USAGE = 4,
        };

        /// Create buffers for audio and video decryption and calculate their sizes
        void createDecryptBuffers();

        // A pointer to the buffer to be used for decrypting the video stream
        unsigned char* m_videoDecryptBuffer;

        // A pointer to the buffer to be used for decrypting the audio stream
        unsigned char* m_audioDecryptBuffer;

        /**
         * The length of separate video decrypt buffer size if _drm_decrypt_video_buffer_len is valid and
         * should be lessthan _drm_decrypt_buffer_len
         */
        unsigned int m_decryptVideoBufferSize;

        // The length of separate audio decrypt buffer size if _drm_decrypt_video_buffer_len is valid and used
        unsigned int m_decryptAudioBufferSize;

        /// Total accumulated bytes successfully downloaded since the last seek
        Primitive<size_t> m_totalDownloadSize;

        /**
         * Handles triggering review buffer expiry notifications while paused
         * @param label Active playlist label for the stream
         * @param streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param targetSegmentId is the current segment we would get if we unpaused
         * @param fellOffPlaylist True if the segment we want is no longer in the current playlist
         */
        virtual void issueReviewBufferNotifications(const porting::string& label, ABR_STREAM_TYPE streamType, porting::uint64_t targetSegmentId, bool fellOffPlaylist) = 0;

        /// Flag tracking where we are with review buffer notifications
        Primitive<ReviewBufferExpiryNotificationState, NOT_NOTIFIED> m_reviewBufferStarvationNotificationState;

        /**
         * Check for incorrectly set bounds and issue notification
         * @param start  UTC start of review buffer
         * @param end    UTC end of review buffer
         */
        virtual void issueBoundsNotifications(const UtcTimeInstant& start, const UtcTimeInstant& end);

        /**
         * Sets the re-tune type in case we fall off the start of the review buffer
         * @param retuneType is either retune to the live point or the start of the review buffer
         */
        void setRetuneType(RetuneType retuneType);

        /**
         * Works out the re-tune type in case we fall off the start of the review buffer
         * @param[in] livePosition is the position of the live point
         */
        void setRetuneType(DurationMs livePosition);

        /**
         * Finds PTS value from data block
         * @param pool Type of transfer
         * @param dataBlock Buffer with data
         * @param dataLen Length of buffer
         * @param[out] firstPTS Value of ABR_CHUNK_INFO::_firstPts found by parser
         * @returns reference PTS value found in buffer
         */
        virtual iso13818_1::PCR getPtsValue(MemoryPoolType pool, const unsigned char* dataBlock, size_t dataLen, iso13818_1::PCR& firstPTS, porting::vector<ABR_STREAM_DETAIL> &streamDetails, const bool isVod);

        /// container for all segments that contain iframes we will want to dispatch in the future.
        porting::list<porting::shared_ptr<DownloadableSegment> > m_iframeHolder;

        /// timestamp of last iframe delivery
        Primitive<AbsoluteTimeValue, 0> m_iframeDeliveryMarker;

        /// prescribed by design document
        const DurationMs m_minDelayBetweenIframesMs;

        /// flag to indicate we must raise the end of stream in case we are in trick mode
        Primitive<bool> m_mustRaiseEnd;

        /// UTC seek bounds
        UtcTimeBounds m_seekBounds;

        /// The first delivered segment ID after re-sync delivery mode is set
        Primitive<long, -1> m_firstVideoSegmentDeliveredAfterResync;

        /// Shows if the last position was the first after the source uri was set or not
        Primitive<PositionNumber, NO_POSITION_YET> m_positionState;

        /// We can either be retuned to live point or the start of the review buffer
        Primitive<RetuneType, RETUNE_TO_START_OF_REVIEW_BUFFER> m_retuneType;

        /// Requested delay to insert after downloads from PANDA
        Primitive<DurationMs> m_delayAfterDownload;

        /// The most recent position of the Deliverer that the protocol is aware of.
        /// It is used for the position calculation in case the Deliverer has just flushed.
        DeliveryPosition m_lastDelivererPosition;

        /// Toggle the value of m_refreshStreamsOnSeek
        virtual void setRefreshStreamsOnSeek(bool refresh = true);

        /// Toggle the value of m_refreshSubchannelsOnSeek
        virtual void setRefreshSubchannelsOnSeek(bool refresh = true);

        /// Sets the time since flush of the deliverer's cached position to 0.
        /// Called when a seek is complete.
        void resetTimeSinceFlushOfCachedPosition();

        /// Our current most recent trick mode request configuration
        trick_mode::TrickModeConfiguration m_currentTrickModeState;

        /// To store different downloads for delivery of all downloads together
        SyncStoreSlot m_slot;

        /// @returns true if current Trick Mode State is enabled (not NONE)
        bool isTrickModeActive() const;

    public:
        /**
         * Constructor
         * @param deliveryQueue Queue to deliver output to
         * @param segmenterProvider For Segmenting chunks
         * @param bandwidthPolicy Bandwidth policy for rate decisions
         * @param requestUrl Url provided by AbrSetSourceUri
         * @param actualUrl Url used for download after any redirection
         */
        ProtocolCommon(ABR_SESSION session, const ABR_SESSION_CONFIG& sessionConfig, BaseDeliveryQueue &deliveryQueue, ChunkSegmenterProvider &segmenterProvider, BaseBandwidthPolicy& bandwidthPolicy, const porting::string& requestUrl, const porting::string& actualUrl, AsyncBridgeCallbacks& callbacks);

        ~ProtocolCommon();

        IDocumentRequesterProgressNotificator* getDocumentProgressNotifier(const ABR_STREAM_TYPE streamType);
        IFragmentRequesterProgressNotificator* getFragmentProgressNotifier(const ABR_STREAM_TYPE streamType);

        // IFragmentRequesterProgressNotificator helpers (public for unit tests)

        virtual bool requestUpdatesObservedTransferRate(const ABR_STREAM_TYPE streamType) const { return (streamType == ABR_STREAM_VIDEO); }
        virtual DurationMs requestFixedTimeoutDuration(const ABR_STREAM_TYPE streamType) const { return 30 * MILLISECONDS_IN_SECOND; }

        virtual void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime, const ABR_STREAM_TYPE streamType) {
            if (streamType == ABR_STREAM_VIDEO) {
                m_delayAfterDownload = m_bandwidthPolicy.startingSegmentDownload();
            }
        }

        virtual bool canGetNext(ABR_STREAM_TYPE streamType) = 0;
        virtual bool canGetPrevious(ABR_STREAM_TYPE streamType) = 0;

        /**
         * Called when a block is successfully downloaded and preprocessed
         * @param[in] arrivedTime is the arival time
         * @param[in] preProcessingInfo is the chunk IV information needed for delivery
         * @param[in] referencePts is the pts of the downloaded block
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] preprocessResult is the result of the preprocess callback
         * @return true if the transfer should continue. False otherwise.
         */
        virtual bool handleNextPiece(const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo, const Pts90KHzValue referencePts, const ABR_STREAM_TYPE streamType, const int preprocessResult) = 0;

        /**
         * Called when a fragment transfer is completed.
         * @param[in] arrivedTime is the arival time
         * @param[in] handle is the http handle
         * @param[in] fragment is the downloaded fragment
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] transferRate the overall measured download rate
         * @param[in] xBitrate the bitrate from the http header X-Bitrate
         * @param[in] padding is the length of the padding data at front and rear
         * @param[in] ivOverride The iv to use instead of that in the manifest
         * @param[in] httpDiscontinuityRaised Flag to indicate that we must mark the next segment as following a discontinuity
         */
        virtual void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const ABR_STREAM_TYPE streamType, const BitsPerSecond transferRate, const BitsPerSecond xBitrate, const Padding& padding, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised = false) = 0;

        /**
         * Called when a fragment transfer is failed.
         * @param[in] completionTime is the arival time
         * @param[in] handle is the http handle
         * @param[in] reason is the reason of the transfer failure
         * @param[in] statusCode is the http status code for the failure
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         */
        virtual void fragmentTransferFailed(const AbsoluteTimeValue completionTime, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType, bool fragmentSizeIssue = false) = 0;

        /**
         * Called when a change in the stream details listed in the PMT is detected
         * Used to update the RefreshStreams callback information
         * @param[in] streamDetails The new stream details
         */
        virtual void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) = 0;

        // IDocumentRequesterProgressNotificator helpers (public for unit tests)

        /**
         * Called when a media playlist is about to start downloading
         * @param[in] startTime is the arrived time
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         */
        virtual void documentTransferStarting(const AbsoluteTimeValue startTime, const ABR_STREAM_TYPE streamType) = 0;

        /**
         * Called when a media playlist is successfully downloaded
         * @param[in] completionTime is the arrived time
         * @param[in] document is the media playlist that was successfully downloaded
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         */
        virtual void documentTransferComplete(const AbsoluteTimeValue completionTime, const porting::vector<char>& document, const ABR_STREAM_TYPE streamType, const porting::string& responseTime, const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) = 0;

        /**
         * Called when a media playlist download fails
         * @param[in] completionTime is the arrived time
         * @param[in] reason is the reason of the transfer failure
         * @param[in] statusCode is the http status code for the failure
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         */
        virtual void documentTransferFailed(const AbsoluteTimeValue completionTime, const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType) = 0;

        virtual bool positioningCanContinueAfterDocumentTransferError(const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType) {
            return false;
        }

        /// @see {Protocol::getAttainedSeekPosition}
        virtual DurationMs getAttainedSeekPosition(ABR_POSITION_TYPE& mode, ABR_SEEK_BOUNDARY_CLIPPING& clipping);

        /// @see {Protocol::seekComplete}
        virtual void seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition);

        /// @see {Protocol::flush}
        virtual void flush(SyncContext context, const trick_mode::TrickModeConfiguration &tmc = trick_mode::TrickModeConfiguration(), bool assetChange = false, bool subtitleFlush = false);

        /**
         * Sends a CsmLicense to the deliverer, to be sent with the next startOfChunk callback
         * Since this is called when a transfer is complete or failed, the next slot that is delivered will make use of the license.
         * @param[in] completionTime is the arrived time
         * @param[in] streamType is the stream type (VIDEO, AUDIO or SUBTITLE)
         * @param[in] csmLicense is the license data
         */
        void handleCsmLicence(const AbsoluteTimeValue completionTime, const ABR_STREAM_TYPE streamType, const porting::shared_ptr<CsmLicense>& csmLicense);

        /**
         * @return the minimum delay between iframes
         */
        virtual DurationMs minTimeBetweenIframes() const;
    protected:
        /**
         * Ask the Deliverer where it has got to in its delivery
         * Blocks until Deliverer can process the request
         * @param[in] inPositioningState true if the protocol's state is Positioning and it needs to take the last
         *            valid delivery position into account. This is used in case there was a flush before this point
         *            and the deliverer position is reset.
         * @returns the position data the Deliverer knows about
         */
        virtual DeliveryPosition getDelivererPosition(const bool inPositioningState = false);
    };

    /**
     * Class for storing information related to the protocol state
     */
    class CommonPerTypeState {
    public:

        /**
         * Class for tracking new download attempts in the protocols
         */
        class CommonSegmentDetails
        {
        public:
            static const porting::uint64_t INVALID_SEGMENT = (porting::uint64_t(0) - 1);

            /// Segment type covering both HLS and DASH protocols
            enum SegmentType {
                IndexSegment, // Only for DASH
                InitSegment,  // HLS and DASH
                MediaSegment  // HLS and DASH
            };
        private:
            /// Segment type
            Primitive<SegmentType, MediaSegment> m_segmentType;
            /// Playlist label for this download
            porting::string m_label;
            /// Time from the start of the playlist this segment details came from, used to find the same segment in another playlist (VOD)
            Primitive<DurationMs, 0> m_timeFromStartOfPlaylist;
            /// Segment duration
            Primitive<DurationMs, 0> m_duration;
            /// Uri to download from
            ByteRangeUri m_uriDetails;
            /// Preprocess info to use
            PreprocessInfo m_preprocessInfo;
            /// Segment ID
            Primitive<porting::uint64_t, INVALID_SEGMENT> m_segmentId;
            // A number of retries for this segment
            Primitive<unsigned int, 0> m_countOfRetries;
            // A number of retries for the current playlist
            Primitive<unsigned int, 0> m_docRetries;
            // Entry created to deal with missing references in DASH
            Primitive<bool, false> m_isPhantom;

        public:
            CommonSegmentDetails() {}

            /**
             * @param playlistLabel is the label of the playlist
             */
            CommonSegmentDetails(const porting::string& playlistLabel) :
                m_label(playlistLabel) {}
            /**
             * @param playlistLabel is the label of the playlista
             * @param targetSegmentId is the ID of the segment to download
             */
            CommonSegmentDetails(const porting::string& playlistLabel, porting::uint64_t targetSegmentId) :
                m_label(playlistLabel),
                m_segmentId(targetSegmentId) {}

            /**
             * @param other is the segment details to copy
             */
            void operator=(const CommonSegmentDetails& other) {
                m_segmentType = other.getSegmentType();
                m_label = other.getLabel();
                m_timeFromStartOfPlaylist = other.getTimeFromStartOfPlaylist();
                m_duration = other.getDuration();
                m_uriDetails = other.getUriDetails();
                m_preprocessInfo.clone(other.getPreprocessInfo());
                m_segmentId = other.getSegmentId();
                m_countOfRetries = other.getCountOfRetries();
                m_isPhantom = other.isPhantom();
            }

            /**
             * @return the type of the segment IndexSegment, InitSegment or MediaSegment
             */
            const SegmentType& getSegmentType() const {
                return m_segmentType;
            }

            /**
             * Sets the type of the segment
             * @param segmentType type of the segment IndexSegment, InitSegment or MediaSegment
             */
            void setSegmentType(const SegmentType& segmentType) {
                m_segmentType = segmentType;
            }

            /**
             * @return the label of the segment
             */
            const porting::string& getLabel() const {
                return m_label;
            }

            /**
             * Sets the label of the segment
             * @param label the label of the segment
             */
            void setLabel(const porting::string& label) {
                m_label = label;
            }

            /**
             * @return time from the start of the playlist
             */
            const DurationMs& getTimeFromStartOfPlaylist() const {
                return m_timeFromStartOfPlaylist;
            }

            /**
             * Sets the time from the start of the playlist
             * @param timeFromStartOfPlaylist is the time from the start of the playlist
             */
            void setTimeFromStartOfPlaylist(const DurationMs& timeFromStartOfPlaylist) {
                m_timeFromStartOfPlaylist = timeFromStartOfPlaylist;
            }

            /**
             * @return the duration of the segment in ms
             */
            const DurationMs& getDuration() const {
                return m_duration;
            }

            /**
             * Sets the duration of the segment
             * @param duration is the duration of the segment
             */
            void setDuration(const DurationMs& duration) {
                m_duration = duration;
            }

            /**
             * @return the uri details of the segment
             */
            const ByteRangeUri& getUriDetails() const {
                return m_uriDetails;
            }
            /**
            * @return the uri details of the segment
            */
            ByteRangeUri& getUriDetails() {
                return m_uriDetails;
            }

            bool isPhantom() const {
                return m_isPhantom;
            }

            void isPhantom(bool _isPhantom) {
                m_isPhantom = _isPhantom;
            }

            /**
             * Sets the uriDetails of the segment
             * @param uriDetails is the uri of the segment
             */
            void setUriDetails(const ByteRangeUri& uriDetails) {
                m_uriDetails = uriDetails;
            }

            /**
             * @return the preprocess info of the segment
             */
            const PreprocessInfo& getPreprocessInfo() const {
                return m_preprocessInfo;
            }

            /**
            * @return the preprocess info of the segment
            */
            PreprocessInfo& getPreprocessInfo() {
                return m_preprocessInfo;
            }

            /**
             * Sets the stream id of the preprocess info
             * @param id is the stream id of the preprocess info
             */
            void setPreprocessInfoStreamID(const int id) {
                m_preprocessInfo.setStreamID(id);
            }

            /**
             * Sets the preprocess info of the segment
             * @param preprocessInfo is the preprocess information
             */
            void clonePreprocessInfo(const PreprocessInfo& preprocessInfo) {
                m_preprocessInfo.clone(preprocessInfo);
            }

            /**
             * Clears the preprocess info of the segment
             */
            void clearPreprocessInfo() {
                m_preprocessInfo.clear();
            }

            /**
             * @return the segment ID
             */
            const porting::uint64_t& getSegmentId() const {
                return m_segmentId;
            }

            /**
             * @return the segment ID
             */
            porting::uint64_t& getSegmentId() {
                return m_segmentId;
            }

            /**
             * Sets the segment ID
             * @param segmentId is the ID of the segment
             */
            void setSegmentId(porting::uint64_t segmentId) {
                m_segmentId = segmentId;
            }

            /**
             * Increases the count of retries for this segment by one
             */
            void increaseCountOfRetries() {
                m_countOfRetries++;
            }

            /**
             * @return the count of retries for this segment
             */
            const unsigned int &getCountOfRetries() const {
                return m_countOfRetries;
            }

            /**
             * Sets the count of retries for this segment
             * @param newCount the number of retries to set
             */
            void setCountOfRetries(unsigned int newCount) {
                m_countOfRetries = newCount;
            }

            unsigned int getDocRetries() const {
                return m_docRetries;
            }

            void setDocRetries(unsigned int newVal) {
                m_docRetries = newVal;
            }

            /**
             * Restores count of retries if this is the same segment as the given one
             * @param other segment to restore count of retries from
             */
            void restoreCountOfRetries(const CommonSegmentDetails& other) {
                m_countOfRetries = (0 == getUriDetails().getAbsoluteUri().toString().compare(other.getUriDetails().getAbsoluteUri().toString())) ? other.getCountOfRetries() : 0;
            }
        };

    protected:
        /// The segment to download
        porting::shared_ptr<DownloadableSegment> m_downloadableSegment;

        /// True if this is not an iframe delivery
        Primitive<bool, true> m_isFirstIframe;

    public:
        /**
         * @return the downloadable segment
         */
        const porting::shared_ptr<DownloadableSegment> getDownloadableSegment() const {
            return m_downloadableSegment;
        }

        /**
         * @return the downloadable segment
         */
        porting::shared_ptr<DownloadableSegment> getDownloadableSegment() {
            return m_downloadableSegment;
        }

        /**
         * Resets the downloadable segment. Takes ownership of the passed in pointer.
         * @param downloadableSegment is the new segment to use for
         */
        void resetDownloadableSegment(DownloadableSegment* downloadableSegment) {
            m_downloadableSegment.reset(downloadableSegment);
        }

        bool isFirstIframe() const {
            return m_isFirstIframe;
        }
        void setFirstIframe(const bool firstIframe) {
            m_isFirstIframe = firstIframe;
        }
    };

} // namespace abr

#endif // PROTOCOLCOMMON_H
