/*
 * Copyright (c) 2019 Synamedia. All rights reserved
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Synamedia and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Synamedia. Use of this material without an express
 * license from Synamedia shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef SYNCSTORESLOT_H
#define SYNCSTORESLOT_H

#include "DownloadableSegment.h"
#include "CommonSlot.h"
#include "DeliveryQueue.h"

#include "AsyncBridgeCallback.h"

namespace abr {

    /**
    * Interface to all feedback on the state of the stream during positioning
    */
    struct IPositioningCallbacks
    {
        virtual ~IPositioningCallbacks() {}

        /**
         * Called when SyncStoreSlot is about to cancel a download and ask for the next segment
         * @param streamType the type of the download being checked
         * @returns false if the next segment is definitely not available eg at end of playlist
         */
        virtual bool canGetNext(ABR_STREAM_TYPE streamType) = 0;

        /**
         * Called when SyncStoreSlot is about to cancel a download and ask for the previous segment
         * @param streamType the type of the download being checked
         * @returns false if the previous segment is definitely not available eg at start of sliding window
         */
        virtual bool canGetPrevious(ABR_STREAM_TYPE streamType) = 0;
    };

    struct StreamSlotState {
        porting::list<SlotEntry> entries;
        Primitive<bool> isEnabled;
        Primitive<DurationNanos> hangover;
        /// The first known PTS in entries
        Pts90KHzValue startingPTS;
        /// flag for stopping transfer if synchronisation mismatch is detected
        Primitive<bool> cancelRequested;
        /// flag set once the download is completed
        Primitive<bool> downloadComplete;
        /// flag set to true while the download is active
        Primitive<bool> downloadInProgress;
        /// counter for attempts in this slot, to detect loops
        Primitive<int, 1> attemptNumber;
        /// total amount delivered of this stream (used for calculating distance from original start when we need to generate PTS's)
        Primitive<DurationNanos> totalDelivered;
        /// A rough estimate of the PTS we expect to see the stream start with on the next slot
        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> estdNextPts;
        /// The duration of the fragment being downloaded once it is complete.
        Primitive<DurationNanos, 0> pendingFragmentDuration;

        DurationNanos getHangoverNanos() {
            return hangover;
        }
        void setHangoverMs(DurationMs duration) {
            hangover = DurationHelpers::Ms(duration);
        }
        void setHangoverNanos(DurationNanos duration) {
            hangover = duration;
        }
    };

    typedef porting::map<ABR_STREAM_TYPE, StreamSlotState> SlotMap;

    /// Collection of audio, video and subtitle segments that make up one fully sync'ed slot ready for delivery
    class LinkedSlots : public Allocatable
    {
    public:
        // map of slot lists
        SlotMap slots;

        DurationNanos getTargetDuration() {
            return targetDuration;
        }

        void setTargetDuration(DurationNanos durNanos) {
            targetDuration = durNanos;
        }

        /// True if the current slots have been passed to delivery queue and should not be freed here
        Primitive<bool> delivered;

        LinkedSlots(DurationMs duration) : 
            slots(
                porting::map_list_of<ABR_STREAM_TYPE, StreamSlotState>
                (ABR_STREAM_VIDEO, StreamSlotState())
                (ABR_STREAM_AUDIO, StreamSlotState())
                (ABR_STREAM_SUBTITLE, StreamSlotState()).convert_to_container<SlotMap>())
        {
            targetDuration = DurationHelpers::Ms(duration);
        }
    private:
        /// This is the duration of the video entry, can't deliver slot until we have video and enough audio/subtitles to match
        DurationNanos targetDuration;
    };



    /**
     * slot controller, informs protocol when slot is full and can be delivered
     * downloads are split into slots so that all the audio, video and subtitle data for a time period can be passed to the deliverer in one group
     *
     * Implements handling of varying segment sizes,
     * EG. Subtitles having larger segment sizes than video, "hangover" for subtitles after first delivery means they are not needed until extra data runs out
     * 10s video, 30s subtitles will only download subtitles every 3rd video segment
     *
     * Implements handling of offset start points,
     * EG. Audio segments starting 2 seconds before video segments, first slot gets 2 audio segments to ensure all video is covered, then continues one-to-one
     *
     */
    class SyncStoreSlot
    {
        friend class DashProtocolTest;
        IPositioningCallbacks& m_callbacks;

        enum SYNC_OPTIONS {
            DISABLED,
            NOT_SYNCED,
            NEED_PTS,
            SYNCED,
            TRY_PREVIOUS,
            TRY_NEXT
        };
    public:

        // Constructor
        SyncStoreSlot(IPositioningCallbacks &callbacks);

        // Destructor
        ~SyncStoreSlot();

        //
        // STATE CHANGING FUNCTIONS
        //

        /// Clears any stored/undelivered data
        void flush();

        /**
         * Called to initialise streaming, first time the delivery starts
         * @param videoDuration Duration of the first video segment
         * @param audioEnabled True if a separate audio stream is being downloaded
         * @param audioOffset Offset of the first audio segment compared to the first video segment
         * @param subtitlesEnabled True if a separate WebVTT subtitle stream is being downloaded
         * @param subtitlesOffset Offset of the first subtitle segment compared to the first video segment
         */
        void initialise(DurationMs videoDuration, 
                        bool audioEnabled, 
                        DurationMs audioOffset, 
                        bool subtitlesEnabled, 
                        DurationMs subtitlesOffset);

        /**
         * Called to start the next delivery slot
         * @param videoDuration Duration of the first video segment
         * @param ignoreHangover Whether to ignore any audio or subtitle hangover or not.
         *  Setting this to true will mean that each slot will start over with no hangover so
         *  is useful for NRTRECORDING if multiple streams are being jammed into the same slot
         * @param prospectiveVideoPeriodId Used in DASH, this is the period id of the upcoming
         *  video download - used primarily to clear audio and subtitle hangover values. This
         *  is in addition to effect of param named doesSegmentPertainToNextPeriod in
         *  SyncStoreSlot::addToSlot() which might not be able to convey accurate information in
         *  case of some kinds of live manifests.
         */
        void nextSlot(DurationMs videoDuration, bool ignoreHangover = false, const porting::string& prospectiveVideoPeriodId = "");

        /**
         * Called to pass ownership of downloaded segment data to the slot
         * @param pool Type of download
         * @param duration Length of the segment
         * @param downloadableSegment Segment metadata
         * @param streamType Type of slot (same as pool?)
         * @param handle Http handle for deleting fragment data once it has been delivered
         * @param fragment Fragment data for this segment
         * @param doesSegmentPertainToNextPeriod Does next fragment for this stream type pertain to next period.
         * @returns true if the slot is now full
         */
        bool addToSlot(MemoryPoolType pool, 
                        DurationMs duration, 
                        const porting::shared_ptr<DownloadableSegment>& downloadableSegment, 
                        const ABR_STREAM_TYPE streamType, 
                        const HttpHandleWrapper::Ptr& handle, 
                        const Fragment& fragment,
                        bool doesSegmentPertainToNextPeriod = false);

        /* Called to pass ownership of downloaded segment data to the slot
         * Called only for audio segments, and when duration is more accurate than what can
         * be defined in milliseconds
         * @param duration Length of the segment in nanoseconds
         * @param downloadableSegment Segment metadata
         * @param handle Http handle for deleting fragment data once it has been delivered
         * @param fragment Fragment data for this segment
         * @param doesSegmentPertainToNextPeriod Does next fragment for this stream type pertain to next period.
         * @returns true if the slot is now full
         */
        bool addAudioWithNanoSecPrecision(DurationNanos durationNanos,
            const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
            const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment,
            bool doesSegmentPertainToNextPeriod = false);

        /**
         * Called to add a missing segment to the slot
         * @param streamType Type of slot (same as pool?)
         * @param duration Length of the segment
         * @param downloadableSegment Segment metadata
         * @param doesSegmentPertainToNextPeriod Does next fragment for this stream type pertain to next period.
         * @returns true if the slot is now full
         */
        bool addMissingSegmentToSlot(const ABR_STREAM_TYPE streamType, DurationMs duration,
                                    const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
                                    bool doesSegmentPertainToNextPeriod = false);

        /**
         * Converts all data in slot into chunks for deliverer
         * @param deliveryQueue Queue to deliver chunks to
         * @param msSinceDeliveryStarted Count of ms since delivery started, used to configure setProgressSinceStartMs for each segment
         */
        void deliverSlot(BaseDeliveryQueue &deliveryQueue, const DurationMs msSinceDeliveryStarted);

        /**
         * Marks slot as finished due to end of stream
         * @param streamType Type of stream/slot
         */
        void reachedEnd(const ABR_STREAM_TYPE streamType);

        /**
         * Toggles subtitles on and off.
         * @param enabled Shows the newly intended state of subtitle playback.
         * @param subCatchup If subtitles are required, this shows how much subtitles (in ms) we would like to catch up on.
         * @returns the previous subtitle hangover value if subtitles were enabled
         */
        DurationMs toggleSubtitlesSet(bool enabled, DurationMs subCatchup);
        
        /**
         * @param extraHangover Amount of subtitle hangover adjustment to apply after discovering how the target position differs from the actual position
        * eg if subtitle duration is much larger than video segment duration then we want to take the earlier segment start time into account
        */
        void addSubtitlesHangover(DurationMs extraHangover);

        /**
         * Sets the delivery slot to live or not
         * @param isLive true if the protocol is for a live event. False otherwise.
         */
        void setLive(const bool isLive);

        /**
         * Add pts to the desired slot entry
         * @param streamType Type of the slot we want to set the PTS of
         * @param pts The PTS value to set to
         * @param positioning True if the libary is still in the positioning state
         *          - if true, triggers thorough sync logic
         *          - defaults to true
         * @param afterDiscontinuity is this segment after a discontinuity
         *          - if true, no sync logic should be used
         *          - defaults to false
         */
        void addPts(ABR_STREAM_TYPE streamType, Pts90KHzValue pts, bool positioning = true, bool afterDiscontinuity = false);

        /// Clears all data stored in slots
        void freeSlots();


        //
        // STATE CHECKING FUNCTIONS
        //

        /**
         * @returns true if we have downloaded enough video data, and don't need to download any more before delivering this slot
         */
        bool videoSlotFull() const;

        /**
         * @returns true if we have downloaded enough audio data, and don't need to download any more before delivering this slot
         */
        bool audioSlotFull() const;

        /**
         * @returns true if we have downloaded enough subtitle data, and don't need to download any more before delivering this slot
         */
        bool subtitleSlotFull() const;

        /**
         * @returns true if the slot is full
         */
        bool slotFull();

        /**
         * @returns true if there is no video, audio or subtitles in the slot
         */
        bool slotIsEmpty();

        /**
         * Helper to calculate the time duration stored in a list of slots with some hangover
         * @param slots List of slots
         * @param previousHangover How much extra data was delivered in the previous slot
         * @returns total duration
         */
        static DurationNanos accumulateSlotDuration(const StreamSlotState& slotState, bool includeHangover = true);

        /**
         * Calculate the slack used by slotDurationCloseEnough
         */
        static DurationNanos slotDurationSlack(DurationNanos targetDuration);

        /**
         * Helper that returns true once the slot duration is close enough to the target duration to move on to the next slot
         * By allowing some slack, support for streams that are nearly (but not exactly) the same segment duration is enhanced
         * There is still an assumption that over the long term the stream durations will be the same,
         * but a few ms lost or gained due to different sampling frequencies is ignored.
         * @param duration Current duration
         * @param targetDuration Duration needed to say the slot is full
         * @returns true if (duration + slack) >= targetDuration, current slack is 50ms
         */
        static bool slotDurationCloseEnough(DurationNanos duration, DurationNanos targetDuration);

        /**
         * @returns true if this is the first slot after calling newSlot
         */
        bool isFirstSlot() const;

        /**
         * @param streamType Type of stream/slot
         * @returns true if there is room to start a new download for this slot
         */
        bool canStartDownload(const ABR_STREAM_TYPE streamType) const;

        /**
         * @returns true if the end of stream has been reached for all stream types
         */
        bool isAtEnd();

        /**
         * @returns true if the end of stream has been reached for streamType
         */
        bool isStreamAtEnd(ABR_STREAM_TYPE streamType);

        /**
         * Creates chunks for deliverer to mark the end of stream
         * @param deliveryQueue Queue to deliver chunks to
         */
        void deliverEnd(BaseDeliveryQueue &deliveryQueue);

        /**
         * Gets the duration of the delivery slot, can be 0 if no video data has arrived
         * @return the duration of the delivery slot
         */
        DurationMs getDuration() const;

        /**
         * Gets the target duration of the delivery slot, this is the duration of the video segment, known before the download starts
         * @return the target duration of the delivery slot
         */
        DurationMs getTargetDurationMs() const;

        /**
         * Has the current delivery slot already been delivered?
         * @return whether it has been delivered yet.
         */
        bool hasBeenDelivered() const;

        /**
         * This function answers the question: 
         *   if the next slot is N ms long, how much audio and video data do I need to fill the slot
         * Call this after delivering a slot, but before starting the next slot.
         * @param streamType Type of stream/slot
         * @param estimatedSlotDuration Size of the next slot
         * @returns amount of data needed for the given stream type, taking into account hangover, etc
         */
        DurationMs howMuchDataNeededToFillSlot(const ABR_STREAM_TYPE streamType, const  DurationMs estimatedSlotDuration) const;

        /**
         * Query whether we have delivered video yet (i.e. whether have issued handleStartOfData)
         * @return True is we have already marked a downloadable segment containing video as the first
         */
        bool haveDeliveredVideo() const;

        /**
         * Notify that we are delivering an Iframe and that this will trigger the handleStartOfData
         */
        void notifyIframeDelivery();

        /**
         * Checks if there is a missing video or audio segment in the slot
         * @return true if there is a missing segment in the slot. False otherwise.
         */
        bool missingSegmentExistsInSlot();

        /**
         * @return the video segment Id of the slot
         */
        unsigned long getVideoSegmentId();

        /**
         * @returns true if toggleSubtitlesSet() has been called to enable downloads after delivering this slot
         * If we have already delivered, then we need to fetch a bunch of subtitle segments without other
         * side-effects like pending video data being added to the bandwidth policy.
         * This flag lets other parts of the system understand the current state.
         */
        bool inSubtitlesCatchup() const;
        
        /**
         * @returns true if toggleSubtitlesSet() has been called to enable downloads
         * Unlike inSubtitlesCatchup(), this always returns true until addSubtitlesHangover() is called
         */
        bool needExtraSubtitlesHangover() const;

        /**
         * disables the slot of a stream
         */
        void disableSlot(ABR_STREAM_TYPE streamType);
        
        /**
         * Forces the sync of a stream
         */
        void forceSync(ABR_STREAM_TYPE streamType);

        /**
         * Get the attempt count for a specific stream
         */
        int getAttemptCount(ABR_STREAM_TYPE streamType);
        
        /**
         * Check whether we should continue the download for a specific stream
         */
        bool continueTransfer(ABR_STREAM_TYPE streamType);

        /**
         * Call during positioning on completion of a download
         * @param[in] streamType the stream type of the download that completed
         * @param[in] downloadableSegment associated with this download
         * @param[in] handle the download handle for this download
         * @param[in] fragment the underlying data fragment for this download.
         * @param doesSegmentPertainToNextPeriod Does next fragment for this stream type pertain to next period.
         * @return true if more downloads need to be started to finish the slot.
         */
        bool completedDownload(ABR_STREAM_TYPE streamType,
            const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
            const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment,
            bool doesSegmentPertainToNextPeriod = false);

        /**
         * Mark a download as failed
         * @param[in] streamType the stream that failed
         * @return whether to start a new download
         */
        bool failedDownload(ABR_STREAM_TYPE streamType);

        /**
         * @param streamType type of stream
         * @param[out] duration Duration of the last downloaded segment (set by updateDuration)
         * @returns PTS value reported by preprocess callback
         */
        iso13818_1::PCR getPtsAndDuration(ABR_STREAM_TYPE streamType, DurationMs &duration);

        /**
         * @param streamType type of stream
         * @returns true if there is an active download in progress for this stream type
         */
        bool downloadInProgress(ABR_STREAM_TYPE streamType);

        /**
         * @param streamType type of stream
         * @returns true if the slot has not had a successful download yet
         */
        bool downloadNeeded(ABR_STREAM_TYPE streamType);

        /**
         * @returns true if createDeliverySlot should be called
         */
        bool finishedPositioning();

        /**
         * @returns true if positioning is done
         * NOTE: This is also only used via tests :(
         */
        bool synchronised() const;

        /**
         * Initialises a stream slot for positioning
         * @param streamType type of stream to set duration for
         * @param duration Duration of the incomming segment for the slot
         */
        void updateDuration(ABR_STREAM_TYPE streamType, DurationMs duration);

        /// Failure count tracking
        void incrementFailureCount(ABR_STREAM_TYPE streamType);
        int getFailureCount(ABR_STREAM_TYPE streamType);
        void resetFailureCount(ABR_STREAM_TYPE streamType);

        /**
         * Clear the slot of a stream
         * @param[in] the slot to clear
         */
        void resetSlot(ABR_STREAM_TYPE streamType);

        /**
         * calls reset on all slots
         */
        void reset();

        /**
         * Configures the slot to expect content from a particular stream
         * @param[in] streamType the stream to enable
         */
        void enableSlot(ABR_STREAM_TYPE streamType);

        /** Set the enabled status directly from the provided boolean
         */
        void setIsEnabled(ABR_STREAM_TYPE streamType, bool isStreamEnabled);

        /**
         * Get the total amount in ms delivered on this stream
         * @param[in] which stream
         * @return the time in millseconds
         */
        DurationMs getTotalDelivered(ABR_STREAM_TYPE streamType);

        /**
         * Get the pts we expect to see for the next slot of the desired stream
         * @param[in] the stream we are interested in
         * @return the pts
         */
        ABR_PTS_90_KHZ getEstimatedNextPts(ABR_STREAM_TYPE streamType);

        /**
         * Checks slot is enabled or not for particular stream
         * @param[in] streamType the stream type to check
         * @return true if slot for streamType is enabled
         */
        bool isEnabled(const ABR_STREAM_TYPE streamType);

        porting::map<ABR_STREAM_TYPE, Padding> padding;
private:
    /**
     * check if ther is missing data
     * @param[in] type the stream type to check
     * @return true if slot contains missing data of stream type
     */
    bool hasMissingData(ABR_STREAM_TYPE type);


    /**
     * Check if we have enough content to match the video in this slot
     * @param[in] streamType which stream we are checking
     * @param[in] how much we have of that stream currently
     */
    bool needMoreToMatchVideo(ABR_STREAM_TYPE streamType, const DurationNanos streamDuration) const;

    /**
     * Get the next hangover for a stream
     * @param[in] streamType which stream we are checking
     * the hangover
     */
    DurationNanos getNextHangover(ABR_STREAM_TYPE streamType);

    /** 
     * Checks if the video and stream type provided both have pts values
     * @param[in] streamType which stream we are checking
     */
    bool canCompareToVideoPts(ABR_STREAM_TYPE streamType) const;
    /** 
     * Calculate a rought end of segment PTS using the duration
     * @param[in] streamType which stream we are checking
     */
    iso13818_1::PCR getEndPts(ABR_STREAM_TYPE streamType) const;

    /**
     * During streaming validates the pts we recieved with the one we expected
     * @param[in] streamType which stream we are checking
     * @param[in] pts The pts we are validating
     */
    void validateIncomingPts(ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ pts);

    void afterAddPts();
    bool afterCompletedDownload();

    /**
    * @returns true if every active stream type has provided PTS values and we are now synced
    */
    bool allSynced();

    SYNC_OPTIONS slotSyncedWithVideo(ABR_STREAM_TYPE streamType);


    /**
     * @returns true if every active stream type has finished downloading
     */
    bool allDownloadsCompleted();

    /**
     * @returns true if every active stream type has downloaded enough to provide a PTS value
     */
    bool allDownloadsProvidedPts();

    /**
     * Called if not synchronised after every active stream type has provided PTS values and allSynced() returned false
     */
    void ifNotSynced();

    // Flag to indicate if we have synced before
    Primitive<bool> syncFinished;
    // Flag to indicate whether we have raised end of stream yet
    Primitive<bool> finishReported;
    // the slot containing all the data and stream specific details
    porting::auto_ptr<LinkedSlots> slot;

    // Flag to indicate if this is the first delivery segment
    Primitive<bool> firstSegment;
    // Flag to ingicate if we have delivered video before
    Primitive<bool> deliveredFirstVideoSegment;
    // Flag to ingicate if we have delivered audio before
    Primitive<bool> deliveredFirstAudioSegment;
    // Flag to ingicate if we have delivered subtitles before
    Primitive<bool> deliveredFirstSubtitleSegment;
    // Flag to indicate whether we are in a state of subtitle catchup, overriding the normal slot filling process
    Primitive<bool> subtitleCatchupOverride;
    // Flag to used in conjunction with above if if we need to add extra hangover data to the slot
    Primitive<bool> subtitleCatchupNeedExtraHangoverAdded;
    // The currently known delta between the streams
    iso13818_1::PCR m_delta;
    // Flag to indicate if the channel we are watching is currently live
    Primitive<bool, false> m_isLive;



    };

} // namespace abr

#endif // DELIVERYSLOT_H
