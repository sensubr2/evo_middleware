/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef HLSPROTOCOLSTATES_H
#define HLSPROTOCOLSTATES_H

#include "TimedWorkQueue.h"
#include "ProtocolCommon.h"

namespace abr {

    /// Helps detect if a reload is needed by storing the playlist information from the last load time.
    class PlaylistReloadState
    {
    private:
        /// True if we have completed a playlist transfer successfully at least once
        Primitive<bool> m_loadedOnce;
        /// True if we have started a playlist transfer at least once
        Primitive<bool> m_loadAttemptedOnce;
        /// Time we last completed a transfer, successful or not
        Primitive<AbsoluteTimeValue> m_lastTimeReloaded;
        /// Time we last found a new end point after a transfer
        Primitive<AbsoluteTimeValue> m_lastTimeModified;
        /// Time we started the latest playlist transfer
        Primitive<AbsoluteTimeValue> m_lastTimeLoadStarted;
        /// Time we started the last successful playlist transfer
        Primitive<AbsoluteTimeValue> m_lastTimeSuccessfulLoadStarted;
        /// Time that has elapsed since the last successful reload and the most recent reload
        Primitive<DurationMs> m_timeBetweenSuccessfulReloads;
        /// True if the last playlist transfer had a new end point
        Primitive<bool> m_lastReloadHadNewSegmentRange;
        /// Beginning of the range
        Primitive<unsigned long> m_rangeStart;
        /// End of the range
        Primitive<unsigned long> m_rangeEnd;
        /// Label we used for the last reload
        porting::string m_lastLoadedLabel;
        /// True if the last playlist transfer had a new label
        Primitive<bool> m_lastReloadChangedLabel;
        /// count consecutive failures to load
        Primitive<unsigned long> m_failCount;

    public:
        PlaylistReloadState() {}

        /**
        * Resets the reload information
        */
        void reset() {
            m_loadedOnce.initialise();
            m_loadAttemptedOnce.initialise();
            m_lastTimeReloaded.initialise();
            m_lastTimeModified.initialise();
            m_lastTimeLoadStarted.initialise();
            m_lastTimeSuccessfulLoadStarted.initialise();
            m_timeBetweenSuccessfulReloads.initialise();
            m_lastReloadHadNewSegmentRange.initialise();
            m_rangeStart.initialise();
            m_rangeEnd.initialise();
            m_lastLoadedLabel.clear();
            m_lastReloadChangedLabel.initialise();
            m_failCount.initialise();
        }

        /**
        * Stores the time the last transfer started
        * @param startTime is the transfer start time
        */
        void loadStarted(AbsoluteTimeValue startTime) {
            m_lastTimeLoadStarted = startTime;
            m_loadAttemptedOnce = true;
        }

        /**
        * Stores the last reload time after a reload
        * @param reloadTime is the last reload time
        * @param label is the label for the last reload
        */
        void reloaded(AbsoluteTimeValue reloadTime, const porting::string& label) {
            // record time since last load
            m_timeBetweenSuccessfulReloads = getTimeSinceLastSuccessfulLoadStarted(reloadTime);
            // update stats for this reload
            m_loadedOnce = true;
            m_lastTimeSuccessfulLoadStarted = m_lastTimeLoadStarted;
            m_lastTimeReloaded = reloadTime;
            m_lastReloadHadNewSegmentRange = false;
            m_lastReloadChangedLabel = false;
            if (m_lastLoadedLabel != label) {
                m_lastReloadChangedLabel = true;
                m_lastLoadedLabel = label;
            }
            m_failCount = 0;
        }

        /**
        * Stores the last reload time after a reload has failed
        * @param reloadTime is the last reload time
        */
        void reloadFailed(AbsoluteTimeValue reloadTime) {
            m_lastTimeReloaded = reloadTime;
            m_lastReloadHadNewSegmentRange = false;
            ++m_failCount;
        }

        /**
        * Updates the segment range
        * @param start is the first segment in the range
        * @param end is the last segment in the range
        */
        void updateSegmentRange(unsigned long start, unsigned long end) {
            if (m_rangeStart != start || m_rangeEnd != end) {
                m_lastReloadHadNewSegmentRange = true;
                m_rangeStart = start;
                m_rangeEnd = end;
                m_lastTimeModified = m_lastTimeReloaded;
            }
        }

        /**
        * @param now Time point to measure against
        * @returns the amount of time that has passed since the last reload
        */
        DurationMs getTimeSinceLastReload(AbsoluteTimeValue now) const {
            return (m_loadedOnce) ? (now - m_lastTimeReloaded) : 0;
        }

        /**
        * @param now Time point to measure against
        * @returns the amount of time that has passed since the last reload modified the playlist
        */
        DurationMs getTimeSinceLastModified(AbsoluteTimeValue now) const {
            return (m_loadedOnce) ? (now - m_lastTimeModified) : 0;
        }

        /**
        * @param now Time point to measure against
        * @returns the amount of time that has passed since the last reload started
        */
        DurationMs getTimeSinceLastLoadStarted(AbsoluteTimeValue now) const {
            return (m_loadAttemptedOnce) ? (now - m_lastTimeLoadStarted) : 0;
        }

        /**
        * @param now Time point to measure against
        * @returns the amount of time that has passed since the last reload started
        */
        DurationMs getTimeSinceLastSuccessfulLoadStarted(AbsoluteTimeValue now) const {
            return (m_loadedOnce) ? (now - m_lastTimeSuccessfulLoadStarted) : 0;
        }

        /**
         *@returns the amount of time that passed between the last successful reload and the current reload (more meaningful just after a reload)
         */
        DurationMs getTimeBetweensSuccessfulLoads() const {
            return m_timeBetweenSuccessfulReloads;
        }

        /**
         * @return true if playlist is reloaded once.
         */
        bool loadedOnce() const {
            return m_loadedOnce;
        }

        /**
        * @return true if we've attempted to load the playlist once.
        */
        bool loadAttemptedOnce() const {
            return m_loadAttemptedOnce;
        }

        /**
        * @return last time playlist load started.
        */
        const AbsoluteTimeValue& getLastTimeLoadStarted() const {
            return m_lastTimeLoadStarted;
        }

        /**
        * @return last time playlist load started.
        */
        const AbsoluteTimeValue& getLastTimeSuccessfulLoadStarted() const {
            return m_lastTimeSuccessfulLoadStarted;
        }

        /**
        * @return last time playlist is reloaded.
        */
        const AbsoluteTimeValue& getLastTimeReloaded() const {
            return m_lastTimeReloaded;
        }

        /**
        * @return true if there was a new segment range
        * after last playlist reload.
        */
        bool lastReloadHadNewSegmentRange() const {
            return m_lastReloadHadNewSegmentRange;
        }

        /**
        * @return true if we used a different label for
        * the last playlist reload.
        */
        bool lastReloadChangedLabel() const {
            return m_lastReloadChangedLabel;
        }

        /**
        * @return start of range.
        */
        unsigned long getRangeStart() const {
            return m_rangeStart;
        }

        /**
        * @return end of range.
        */
        unsigned long getRangeEnd() const {
            return m_rangeEnd;
        }

        /**
         * @return failure count
         */
        unsigned long getFailCount() const {
            return m_failCount;
        }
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
        enum FlowState {
            INACTIVE_STREAM,    // not doing any downloads
            PLAYLIST_LOCATE_BY_TIME,    // Finds the next segment to download based on targetTimeFromPlaylistStart
            PLAYLIST_LOCATE_BY_SEQUENCE_ID, // Finds the next segment based on nextDownload.segmentId
            SWITCH_PLAYLIST,    // changing from one playlist to another, trys to locate same segment in new playlist
            NEXT_FRAGMENT,      // next segment is nextDownload.segmentId + 1
            END_OF_PLAYLIST,    // no more downloads are possible
        };

        class HlsSegmentDetails : public CommonSegmentDetails
        {;
        private:
            /// Expected PTS, based on previous download PTS and previous duration
            Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_targetSegmentPts;
            /// Actual PTS read from segment during download
            Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_actualSegmentPts;
            /// Program date time taken from the playlist and adapted for this segment
            UtcTimeInstant m_utcAsEpochMs;
        public:
            HlsSegmentDetails() {}

            /**
             * @param playlistLabel is the label of the playlist
             */
            HlsSegmentDetails(const porting::string& playlistLabel) : CommonSegmentDetails(playlistLabel) {}

            /**
             * @param playlistLabel is the label of the playlist
             * @param targetSegmentId is the ID of the segment to download
             */
            HlsSegmentDetails(const porting::string& playlistLabel, porting::uint64_t targetSegmentId) :
                CommonSegmentDetails(playlistLabel, targetSegmentId) {}

            /// Assignment operator overloading
            void operator=(const HlsSegmentDetails& other) {
                setLabel(other.getLabel());
                setTimeFromStartOfPlaylist(other.getTimeFromStartOfPlaylist());
                setDuration(other.getDuration());
                setUriDetails(other.getUriDetails());
                clonePreprocessInfo(other.getPreprocessInfo());
                setSegmentId(other.getSegmentId());
                m_targetSegmentPts = other.getTargetSegmentPts();
                m_actualSegmentPts = other.getActualSegmentPts();
                setCountOfRetries(other.getCountOfRetries());
                setDocRetries(other.getDocRetries());
                setSegmentType(other.getSegmentType());
                m_utcAsEpochMs = other.getUtcAsEpochMs();
            }

            /**
             * @return PTS of the target segment
             */
            const ABR_PTS_90_KHZ& getTargetSegmentPts() const {
                return m_targetSegmentPts;
            }

            /**
             * Sets the PTS of the segment to download
             * @param targetSegmentPts the PTS of the target segment
             */
            void setTargetSegmentPts(const ABR_PTS_90_KHZ& targetSegmentPts) {
                m_targetSegmentPts = targetSegmentPts;
            }

            /**
             * @return actual PTS of the segment
             */
            const ABR_PTS_90_KHZ& getActualSegmentPts() const {
                return m_actualSegmentPts;
            }

            /**
             * @param actualSegmentPts is the actual PTS of the segment
             */
            void setActualSegmentPts(const ABR_PTS_90_KHZ& actualSegmentPts) {
                m_actualSegmentPts = actualSegmentPts;
            }

            /**
             * @return the program date time for this segment
             */
            const UtcTimeInstant& getUtcAsEpochMs() const {
                return m_utcAsEpochMs;
            }

            /**
             * @param utcAsEpochMs is the program date time for this segment
             */
            void setUtcAsEpochMs(const UtcTimeInstant& utcAsEpochMs) {
                m_utcAsEpochMs = utcAsEpochMs;
            }
        };

    private:
        /// Current flow state of the protocol
        Primitive<FlowState, INACTIVE_STREAM> m_flowState;
        /// Type of the stream: VIDEO, AUDIO or SUBTITLE
        ABR_STREAM_TYPE m_streamType;

        /**
         * Playlist
         */
        /// Reload state of the playlist
        PlaylistReloadState m_playlistReloadState;
        /// Any pending reload task
        porting::shared_ptr<CancellableWorkFunctor> m_pendingReloadTask;
        /// True if the playlist is being transferred
        Primitive<bool> m_activePlaylistTransfer;
        /// True if the position is initialised
        Primitive<bool> m_initialisedPosition;
        /// Type of asset: LIVE, VOD or GROWING_VOD
        Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_LIVE> m_assetType;
        /// Duration of the target playlist
        Primitive<DurationMs> m_targetDuration;
        /// True when we timed out to use a different playlist (up or down)
        Primitive<bool> m_changingLabelSameFragment;
        /// True when we are looking for the segment after the current end segment
        Primitive<bool> m_waitingAtLivePoint;
        /// True when the last download we made was a playlist
        Primitive<bool> m_justGotPlaylist;
        /// Active label for downloads
        porting::string m_nextFragmentLabel;

        /**
         * Fragment
         */
        /// True if the fragment is being transferred
        Primitive<bool> m_activeFragmentTransfer;
        /// Time from the start of the playlist
        Primitive<DurationMs> m_targetTimeFromPlaylistStart;
        /// First segment we tried to download
        Primitive<porting::uint64_t, HlsSegmentDetails::INVALID_SEGMENT> m_firstSegmentId;
        /// Greater than zero if the last download did not complete successfully, counter for number of failures
        Primitive<unsigned int> m_fragmentTransferFailureCount;
        /// Delay before starting the next fragment transfer
        Primitive<DurationMs> m_fragmentDownloadDelay;
        /// Flag to indicate whether this segment has been queued for decryption
        Primitive<bool, false> m_decryptedSegment;
        /// The download that is currently active
        HlsSegmentDetails m_currentDownload;
        /// The target download, will be made the current download once found in playlist
        HlsSegmentDetails m_nextDownload;
        /// The first download is made since the last call to resetFirstSlotDownload() or reset()
        HlsSegmentDetails m_firstDownloadOfSlot;
        // Flag to tell if we have stored a value in m_firstDownloadOfSlot
        Primitive<bool> m_firstDownloadOfSlotSet;

        /// The last successful download, used to predict next download PTS value
        HlsSegmentDetails m_lastSuccessfulDownload;
        /// Save the last downloaded playlist uri for this stream. If the playlist was corrupted, this can be used to check how many times it was reloaded.
        porting::string m_lastDownloadedPlaylistUri;
        // We need to remember the status of our last fragment download so we can react appropriately
        Primitive<ABR_STATUS, ABR_STATUS_NOT_A_PROBLEM> m_fragmentDownloadStatusHolder;
        Primitive<int, 200> m_fragmentDownloadHttpStatusCode;
        Primitive<ABR_ASYNC_RESULT, ABR_ASYNC_RESULT_COMPLETE> m_fragmentDownloadHttpReason;
        Primitive<bool, false> m_cancellingToChangeTarget;
        // Flag to indicate that the last downloaded playlist goes backwards (based on the PROGRAM-DATE-TIME values)
        Primitive<bool, false> m_lastPlaylistGoesBackwards;
        // Counts the playlist reload retries for non NRT sessions in case the last downloaded playlist goes backwards.
        Primitive<unsigned int, 0> m_reloadRetryCountForNonNRT;
        // Tuning distance from the start of the playlist at the start of playback
        Primitive<DurationMs> m_durationFromStartAtStart;
        Primitive<bool, false> m_durationFromStartAtStartSet;

    public:

        PerTypeState() :
            m_currentDownload(HlsSegmentDetails()),
            m_nextDownload(HlsSegmentDetails()),
            m_firstDownloadOfSlot(HlsSegmentDetails()),
            m_lastSuccessfulDownload(HlsSegmentDetails()) {}

        /**
         * @param streamType is VIDEO, AUDIO or SUBTITLE
         */
        PerTypeState(const ABR_STREAM_TYPE streamType) :
            m_streamType(streamType),
            m_currentDownload(HlsSegmentDetails()),
            m_nextDownload(HlsSegmentDetails()),
            m_firstDownloadOfSlot(HlsSegmentDetails()),
            m_lastSuccessfulDownload(HlsSegmentDetails()) {}

        /**
         * @param nextFragmentLabel label of the next fragment to download
         * @param flowState current state of the protocol
         */
        void reset(const porting::string& nextFragmentLabel, const FlowState& flowState) {
            m_playlistReloadState.reset();
            m_flowState = flowState; // or live point for dynamic content?
            m_changingLabelSameFragment = false;
            m_waitingAtLivePoint = false;
            m_nextFragmentLabel = nextFragmentLabel;
            m_targetTimeFromPlaylistStart = -1;
            m_targetDuration.initialise();
            m_lastSuccessfulDownload = HlsSegmentDetails(nextFragmentLabel);
            m_currentDownload = HlsSegmentDetails(nextFragmentLabel);
            m_nextDownload = HlsSegmentDetails(nextFragmentLabel);
            m_firstDownloadOfSlot = HlsSegmentDetails(nextFragmentLabel);
            m_firstDownloadOfSlotSet = false;
            m_firstSegmentId = HlsSegmentDetails::INVALID_SEGMENT;
            m_fragmentTransferFailureCount = 0;
            m_lastDownloadedPlaylistUri = "";
            m_cancellingToChangeTarget = false;
            m_justGotPlaylist = false;
            m_lastPlaylistGoesBackwards = false;
            m_reloadRetryCountForNonNRT = 0;
            m_durationFromStartAtStart = 0;
        }

        /**
         * @return loggable string for stream state
         */
        porting::string getFlowStateString() const {
            porting::string str;
            switch (m_flowState.value()) {
            case INACTIVE_STREAM:
                str = "INACTIVE_STREAM";
                break;
            case PLAYLIST_LOCATE_BY_TIME:
                str = "PLAYLIST_LOCATE_BY_TIME";
                break;
            case PLAYLIST_LOCATE_BY_SEQUENCE_ID:
                str = "PLAYLIST_LOCATE_BY_SEQUENCE_ID";
                break;
            case SWITCH_PLAYLIST:
                str = "SWITCH_PLAYLIST";
                break;
            case NEXT_FRAGMENT:
                str = "NEXT_FRAGMENT";
                break;
            case END_OF_PLAYLIST:
                str = "END_OF_PLAYLIST";
                break;
            default:
                str = porting::lexical_cast<porting::string>(m_flowState);
                break;
            };
            return str;
        }

        /**
         * @return the type of the stream: VIDEO, AUDIO or SUBTITLE
         */
        ABR_STREAM_TYPE getStreamType() const {
            return m_streamType;
        }

        /**
         * @return the state of the protocol for this stream type
         */
        FlowState getFlowState() const {
            return m_flowState;
        }

        /**
         * Sets the state of the protocol
         * @param flowState if the state of the protocol for this stream type
         */
        void setFlowState(const FlowState flowState) {
            m_flowState = flowState;
        }

        /**
         * @return true if the playlist is being transferred
         */
        bool isActivePlaylistTransfer() const {
            return m_activePlaylistTransfer;
        }

        /**
         * @param activePlaylistTransfer is true if the playlist is being transferred
         */
        void setActivePlaylistTransfer(const bool activePlaylistTransfer) {
            m_activePlaylistTransfer = activePlaylistTransfer;
        }

        /**
         * Check if there is currently a pending task
         * @return true if there is a pending task
         */
        bool hasPendingReloadTask() const {
            return m_pendingReloadTask.get() != NULL;
        }

        /**
         * Reset the current pending task
         * @returns true if there was a pending task that was cancelled
         */
        bool cancelPendingReloadTask() {
            bool cancelledQueuedTask = false;
            if (hasPendingReloadTask()) {
                cancelledQueuedTask = m_pendingReloadTask->cancel();
            }
            m_pendingReloadTask.reset();
            return cancelledQueuedTask;
        }

        // Called when the pending task has been actioned, and thus is no longer pending
        void pendingTaskActioned() {
            m_pendingReloadTask.reset();
        }

        /**
         * @param pendingReloadTask is the reload task that is pending
         */
        void setPendingReloadTask(porting::shared_ptr<CancellableWorkFunctor> pendingReloadTask) {
            m_pendingReloadTask = pendingReloadTask;
        }

        /**
         * @return true if a fragment is being transferred
         */
        bool isActiveFragmentTransfer() const {
            return m_activeFragmentTransfer;
        }

        bool isActiveTransfer() const {
            return isActiveFragmentTransfer() || isActivePlaylistTransfer();
        }
        /**
         * @param activeFragmentTransfer is true if the fragment is being transferred
         */
        void setActiveFragmentTransfer(const bool activeFragmentTransfer) {
            m_activeFragmentTransfer = activeFragmentTransfer;
        }

        /**
         * @return details of the last downloaded segment
         */
        HlsSegmentDetails& getLastSuccessfulDownload() {
            return m_lastSuccessfulDownload;
        }

        /**
         * @param segmentDetails is the last segment successfully downloaded
         */
        void setLastSuccessfulDownload(const HlsSegmentDetails& segmentDetails) {
            m_lastSuccessfulDownload = segmentDetails;
        }

        /**
         * @return the ID of the first segment
         */
        porting::uint64_t getFirstSegmentId() const {
            return m_firstSegmentId;
        }

        /**
         * @param firstSegmentId is the ID of the first segment
         */
        void setFirstSegmentId(porting::uint64_t firstSegmentId) {
            m_firstSegmentId = firstSegmentId;
        }

        /**
         * @return the reload state of the playlist
         */
        PlaylistReloadState& getPlaylistReloadState() {
            return m_playlistReloadState;
        }

        /**
         * @return the reload state of the playlist
         */
        const PlaylistReloadState& getPlaylistReloadState() const {
            return m_playlistReloadState;
        }

        /**
         * Resets the reload state of the playlist
         */
        void resetPlaylistReloadState() {
            m_playlistReloadState.reset();
        }

        /**
         * @return true if we retry to download the same fragment
         */
        bool changingLabelSameFragment() const {
            return m_changingLabelSameFragment;
        }

        /**
         * @param bChangingLabelSameFragment is true if we retry to
         *        download the same fragment
         */
        void setChangingLabelSameFragment(const bool bChangingLabelSameFragment) {
            m_changingLabelSameFragment = bChangingLabelSameFragment;
        }

        /**
         * @return the label of the next fragment to download
         */
        const porting::string& getNextFragmentLabel() const {
            return m_nextFragmentLabel;
        }

        /**
         * @param nextFragmentLabel is the label of the next fragment to download
         */
        void setNextFragmentLabel(const porting::string& nextFragmentLabel) {
            m_nextFragmentLabel = nextFragmentLabel;
        }

        /**
         * @return the duration of the target playlist
         */
        DurationMs getTargetDuration() const {
            return m_targetDuration;
        }

        /**
         * @param targetDuration is the duration of the target playlist
         */
        void setTargetDuration(const DurationMs targetDuration) {
            m_targetDuration = targetDuration;
        }

        /**
         * @return true if the position is initialised
         */
        bool isInitialisedPosition() const {
            return m_initialisedPosition;
        }

        /**
         * @param initialisedPosition true if the position is initialised
         */
        void setInitialisedPosition(const bool initialisedPosition) {
            m_initialisedPosition = initialisedPosition;
        }

        /**
         * @return the time from the start of the playlist
         *         for the target segment
         */
        DurationMs getTargetTimeFromPlaylistStart() const {
            return m_targetTimeFromPlaylistStart;
        }

        /**
         * @param targetTimeFromPlaylistStart is the time from the
         *        start of the playlist for the target segment
         */
        void setTargetTimeFromPlaylistStart(const DurationMs& targetTimeFromPlaylistStart) {
            m_targetTimeFromPlaylistStart = targetTimeFromPlaylistStart;
        }

        /**
         * @return the download delay for the current fragment
         */
        DurationMs getFragmentDownloadDelay() const {
            return m_fragmentDownloadDelay;
        }

        /**
         * @param fragmentDownloadDelay is the download delay for the current fragment
         */
        void setFragmentDownloadDelay(DurationMs fragmentDownloadDelay) {
            m_fragmentDownloadDelay = fragmentDownloadDelay;
        }

        /**
         * @param assetType is LIVE, VOD or GROWING_VOD
         */
        void setAssetType(const ABR_ASSET_TYPE assetType) {
            m_assetType = assetType;
        }

        /**
         * @return LIVE , VOD or GROWING_VOD
         */
        ABR_ASSET_TYPE getAssetType() const {
            return m_assetType;
        }

        /**
         * @return the number of fragments that failed to be downloaded
         */
        unsigned int getFragmentTransferFailureCount() const {
            return m_fragmentTransferFailureCount;
        }

        /**
         * @param fragmentTransferFailureCount is the number of fragments
         *        that failed to be downloaded
         */
        void setFragmentTransferFailureCount(unsigned int fragmentTransferFailureCount) {
            m_fragmentTransferFailureCount = fragmentTransferFailureCount;
        }

        /**
         * @return true if we're waiting at the live point
         */
        bool waitingAtLivePoint() const {
            return m_waitingAtLivePoint;
        }

        /**
         * @param bWaitingAtLivePoint is true if we're waiting at the live point
         */
        void setWaitingAtLivePoint(const bool bWaitingAtLivePoint) {
            m_waitingAtLivePoint = bWaitingAtLivePoint;
        }

        /**
         * @return true if we just got a playlist
         */
        bool justGotPlaylist() const {
            return m_justGotPlaylist;
        }

        /**
         * @param bJustGotPlaylist is true if we just got a playlist
         */
        void setJustGotPlaylist(const bool bJustGotPlaylist) {
            m_justGotPlaylist = bJustGotPlaylist;
        }

        /**
         * @return true if the segment is decrypted
         */
        bool getDecryptedSegment() const {
            return m_decryptedSegment;
        }

        /**
         * @param decryptedSegment is true if the segment is decrypted
         */
        void setDecryptedSegment(const bool decryptedSegment) {
            m_decryptedSegment = decryptedSegment;
        }

        /**
         * @return the details of the segment that is being downloaded
         */
        HlsSegmentDetails& getCurrentDownload() {
            return m_currentDownload;
        }

        /**
         * @return the details of the segment that is being downloaded
         */
        const HlsSegmentDetails& getCurrentDownload() const {
            return m_currentDownload;
        }

        /**
         * Initialises/resets the first download in slot status
         * Next call to setCurrentDownload() will also save details as first download for this slot
         */
        void resetFirstSlotDownload() {
            if(m_firstDownloadOfSlotSet) {
                m_firstDownloadOfSlot = HlsSegmentDetails();
            }
            m_firstDownloadOfSlotSet = false;
        }

        /**
         * @return the details of the segment that was first passed to setCurrentDownload() after the most recent resetFirstSlotDownload() call
         */
        const HlsSegmentDetails& getFirstDownloadOfSlot() const {
            return m_firstDownloadOfSlot;
        }

        /**
         * @return the details of the next segment to be downloaded
         */
        HlsSegmentDetails& getNextDownload() {
            return m_nextDownload;
        }

        /**
         * @return the details of the next segment to be downloaded
         */
        const HlsSegmentDetails& getNextDownload() const {
            return m_nextDownload;
        }


        /**
         * @param segmentDetails is the segment that is being downloaded
         */
        void setCurrentDownload(const HlsSegmentDetails& segmentDetails) {
            m_currentDownload = segmentDetails;
            if (!m_firstDownloadOfSlotSet) {
                m_firstDownloadOfSlot = m_currentDownload;
                m_firstDownloadOfSlotSet = true;
            }
        }

        /**
         * @param segmentDetails is the next segment to be downloaded
         */
        void setNextDownload(const HlsSegmentDetails& segmentDetails) {
            m_nextDownload = segmentDetails;
        }

        /**
         * @return the uri of the last playlist we downloaded
         */
        const porting::string& getLastDownloadedPlaylistUri() const {
            return m_lastDownloadedPlaylistUri;
        }

        /**
         * @param lastDownloadedPlaylistUri uri of the last playlist we downloaded
         */
        void setLastDownloadedPlaylistUri(const porting::string& lastDownloadedPlaylistUri) {
            m_lastDownloadedPlaylistUri = lastDownloadedPlaylistUri;
        }

        void setLastFragmentDownloadStatus(ABR_STATUS status, int statusCode, ABR_ASYNC_RESULT reason) {
            m_fragmentDownloadStatusHolder = status;
            m_fragmentDownloadHttpStatusCode = statusCode;
            m_fragmentDownloadHttpReason = reason;
        }

        ABR_STATUS getLastFragmentDownloadStatus() {
            return m_fragmentDownloadStatusHolder;
        }

        int getLastFragmentDownloadHttpStatusCode() {
            return m_fragmentDownloadHttpStatusCode;
        }

        ABR_ASYNC_RESULT getLastFragmentDownloadHttpReason() {
            return m_fragmentDownloadHttpReason;
        }

        bool isCancellingToChangeTarget() {
            return m_cancellingToChangeTarget;
        }

        void setCancellingToChangeTarget(bool cancelling = true) {
            m_cancellingToChangeTarget = cancelling;
        }

        bool lastPlaylistGoesBackwards() const {
            return m_lastPlaylistGoesBackwards;
        }

        unsigned int getReloadRetryCountForNonNRT() const {
            return m_reloadRetryCountForNonNRT;
        }

        void setLastPlaylistGoesBackwards(const bool bLastPlaylistGoesBackwards) {
            m_lastPlaylistGoesBackwards = bLastPlaylistGoesBackwards;
        }

        void setReloadRetryCountForNonNRT(const unsigned int reloadRetryCountForNonNRT) {
            m_reloadRetryCountForNonNRT = reloadRetryCountForNonNRT;
        }

        bool durationFromStartBeenSet() const {
            return m_durationFromStartAtStartSet;
        }
        DurationMs getDurationFromStartAtStart() const {
            return m_durationFromStartAtStart;
        }

        void setDurationFromStartAtStart(const DurationMs fromStart) {
            m_durationFromStartAtStartSet = true;
            m_durationFromStartAtStart = fromStart;
        }
        void unsetDurationFromStartAtStart() {
            m_durationFromStartAtStartSet = false;
            m_durationFromStartAtStart = 0;
        }
    };

}

#endif // HLSPROTOCOLSTATES_H
