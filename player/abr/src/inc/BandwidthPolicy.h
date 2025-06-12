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
#ifndef BANDWIDTHPOLICY_H
#define BANDWIDTHPOLICY_H

#include "AbrCommon.h"
#include "BandwidthPolicyState.h"
#include "Primitive.h"
#include "TimeoutPolicy.h"
#include "StaticPolicy.h"
#include "SubChannel.h"
#include "ValueHistory.h"
#include "SystemCounter.h"
#include "PandaInterface.h"
#include "PCR.h"

namespace abr {

struct ConsumerStatusCallback;
class SegmentCount;
class BaseSystemCounter;

namespace deliverer {
class DeliveryClock;
}

class BaseBandwidthPolicy {
public:

    /**
     * @brief The NotifyStatsReportNeeded class
     * Functor to be used to notify that a session has been restored or observed bitrate has changed.
     */
    class NotifyStatsReportNeeded {
    public:
        virtual void operator()(const BitsPerSecond bitrate, const bool force = true) = 0;
        virtual ~NotifyStatsReportNeeded() {}
    };


    /**
     * If we get a duration from the pointer file, supplement the buffer so it can be used more accuratly for download logic.
     * @param[in] durationMs The duration to add to the pending buffer.
     */
    virtual void addPendingBufferContent(const DurationMs durationMs) = 0;

    /**
     * Handle notification that we are beginning download of the next chunk.
     */
    virtual void beginNextSegment() = 0;
    virtual DurationMs startingSegmentDownload() = 0;
    virtual void finishedSegmentDownload() = 0;
    virtual void notifyInternalSeek() = 0;

    /**
     * Calculate the estimated duration of a chunk in milliseconds based on its
     * bitrate and actual content length.
     * @param bitrateBitsPerSecond The bitrate of the content in bits per second.
     * @param contentLength The content length in bytes.
     */
    virtual DurationMs calculateDurationMs(const BitsPerSecond bitrateBitsPerSecond, const long contentLength) = 0;
    /**
     * Decrease the subchannel to the lowest.
     * Used for instances such as a timeout during VOD
     */
    virtual void dropToLowest() = 0;

    /**
     * Get the current duration of the buffer in milliseconds.
     */
    virtual DurationMs getBufferDuration() const = 0;

    /**
     * Set the accurate bitrate for the subchannel specified.
     * @param[in] theSubchannel The label of the subchannel to update.
     * @param[in] theObservedBitrate The observed bitrate of this subchannel.
     */
    virtual void setContentBitrate(const porting::string &theSubchannel, const BitsPerSecond theObservedBitrate) = 0;
    /**
     * Get the bitrate being experienced on a certain subchannel.
     * @param[in] labelledBitrate The labelled bitrate of the subchannel to check.
     * @return The bitrate for the subchannel we are checking.
     */
    virtual BitsPerSecond getContentBitrate(const porting::string &labelledBitrate) const = 0;

    /**
     * Return the estimated size of a chunk at the current bitrate.
     * @return The estimated size of a chunk at the current bitrate.
     */
    virtual unsigned long getCurrentBitrateEstimatedSegmentSizeBytes() const = 0;

    /**
     * Calculates the channel label of the channel to use for subsequent
     * downloads.
     * The following rules are applied in order to calculate the correct
     * channel to use:
     *  - Buffer is below minimum threshold: Reduce bitrate to minimum.
     *  - Buffer is below a lower bounds: Decrease bitrate.
     *  - A timeout occurred: Decrease bitrate.
     *  - The buffer is above an upper bounds: Increase bitrate.
     *  - The current bitrate is below the optimal bitrate: Increase bitrate.
     *  - The current bitrate is above the optimal bitrate: Decrease bitrate.
     * If none of the above rules are matched then the bitrate is left unchanged.
     * @param channelChanged A flag to indicate if the subchannel request follows a channel change.
     * @param segmentCount The segment counter used for deducing if we can download above the achievable bandwidth.
     * @param[out] targetInterRequestTime The minimum time between last download start and next download start
     * @return A string containing the sub-channel label.
     */
    virtual SubChannel getSubchannel(const bool channelChanged, const SegmentCount &segmentCount, DurationMs &targetInterRequestTime) = 0;

    /**
     * Returns true if the given bitrate is the lowest bitrate available.
     * @return True if bitrate is the lowest available bitrate.
     */
    virtual bool isLowestBitrate() const = 0;

    /**
     * Notify the bandwidth policy that a timeout occurred attempting to
     * download the last segment.
     */
    virtual void notifyTimeout() = 0;

    /**
     * Notify the bandwidth policy that the last segment download was cancelled by external factors
     * Act as if timeout was triggered internally to go to a lower bitrate
     */
    virtual void externallyTriggeredTimeout() = 0;

    /**
     * Returns true if we are currently on a valid subchannel.
     */
    virtual bool onValidSubchannel() const = 0;

    /**
     * It has been deemed that a subchannel should not be used. Remove it from the subchannel vector.
     * @param[in] subchanLabel the subchannel that should be removed.
     */
    virtual void removeSubchannel(const porting::string &subchanLabel) = 0;

   /**
     * Notifies the bandwidth policy of an actual observed duration of a chunk.
     * @param durationMs The duration of an observed chunk.
     */
    virtual void setObservedChunkDurationMs(const DurationMs durationMs) = 0;

    /**
     * Set the current buffer duration in milliseconds.
     * @param bufferDurationMs The new buffer duration.
     * @param pendingBufferDurationToRemoveMs The number of ms to remove from the pending buffer duration.
     */
    virtual void setBufferDurationMs(const DurationMs bufferDurationMs, const DurationMs pendingBufferDurationToRemoveMs = 0) = 0;

    /**
     * Reset the number of pending buffer duration ms bytes to process.
     */
    virtual void resetBufferDurationMs() = 0;
    /**
     * Set the live flag
     * @param isLive a flag indicating if the current asset is live
     */
    virtual void setIsLive(bool _isLive) = 0;

    virtual void setLiveTargetBuffer(DurationMs liveTargetBufferDuration) = 0;

    /**
     * Returns true if the event is live. False otherwise.
     * @return true if the event is live. False otherwise.
     */
    virtual bool isLive() = 0;

    /**
     * Configures the sub channels available with bitrate,horizontal resolution and vertical resolution.
     * @param channelBandwidths A vector of channel details.
     */
    virtual void setSubchannelBitrates(const porting::vector<ABR_SUBCHANNEL_DETAIL> &channelBandwidths, bool needsSeperateMetadata) = 0;

    /**
     * Sets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @param chunkDurationMs The estimated duration of a chunk in milliseconds.
     */
    virtual void setEstimatedSegmentDuration(const DurationMs chunkDurationMs) = 0;

    /**
     * Gets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @return the chunk duration in milliseconds.
     */
    virtual DurationMs getEstimatedSegmentDuration() const = 0;

    /**
     * Sets the next chunk duration in milliseconds which is used to calculate buffer thresholds.
     * If we belive the duration is accurate, the estimate of the duration based on content-length is disabled.
     * @param chunkDurationMs The best duration estimate for the next chunk in milliseconds.
     * @param estimateIsPrescribed Flag that is true if the duration estimate is accurate.
     */
    virtual void setSegmentDurationMs(const DurationMs chunkDurationMs, const bool estimateIsPrescribed)  = 0;
    /**
     * Set the observed bitrate of the last segment fetched.
     * @param bitrate The bitrate of the last segment fetched.
     * @param chunkDownloadMs The duration of the download for the last segment fetched
     * @param statusNotifier Used for providing feedback to host app when necessary.
     * @param latency The duration before the first byte arrived in this transfer. Defaults to zero.
     * @param finalUpdate True if this is the final update of this download.  Defaults to false.  Used to ensure very quick downloads are given fair weighting.
     */
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false) = 0;

    /**
     * @see {TimeoutPolicy::wasEarlyTimeout}.
     */
    virtual bool wasEarlyTimeout() const = 0;

    enum TimeoutReason {
        TIMEOUT_NONE,
        TIMEOUT_GO_TO_LOWER_BW,
        TIMEOUT_GO_TO_HIGHER_BW
    };

    /**
     * Retrieve the reason that the policy signalled that a chunk should timeout.
     */
    virtual TimeoutReason getTimeoutReason() = 0;

    /*
     * Calculates and returns the estimated download time of the next chunk at the lowest bitrate based on the observed transfer rate.
     */
    virtual DurationMs getLowestEstimatedDLTimeMs() = 0;

    /**
     * @brief setNotificator
     * @param notificator
     */
    void setNotificator(porting::shared_ptr<NotifyStatsReportNeeded> notificator) {
        m_notifyStatsReportNeeded = notificator;
    }

    /**
     * @returns the maximum length of time we could wait before downloading at the current bitrate without timing out
     */
    virtual DurationMs getMaximumDelayWithoutTimeout() = 0;

    virtual SubChannel dropDownOneBitrate() = 0;

    virtual void setChannelChangeTime() = 0;

    /**
     * Helper for code that needs to know if PANDA is being used
     * @returns true if the strategy is PANDA
     */
    virtual bool isStrategyPandaAlgorithm() const = 0;
    /**
     * Notifier from the deliverer to indicate whether we are in paced or unpaced mode
     * @param[in] isUnpaced True is we are unpaced
     */
    virtual void setIsUnpaced(bool isUnpaced) = 0;

    /**
     * Set the Audio Video PTS gap to calculate first burst.
     * @param[in] avGap the audio-video PTS gap in milliseconds.
     */
    virtual void setFlowTransitionPointFromAVGap(iso13818_1::PCR avGap) = 0 ;

    /**
     * Allows the protocol to indicate to the bandwidth policy how many requests the next usable piece of data will be required to retrieve
     * For example, in dash trick modes, there will be 3 requests before an iframe is available to be played back.  We can use this information
     * to help us choose the correct bitrate, as each request will incur a request latency.
     */
    virtual void setExpectedRequests(int requestsPerSegment, ABR_TRICK_MODE_TYPE tmType) = 0;

    /* Notify the bandwidth policy the expected size of an index file for the current asset
     * @param[in] size The size to store
     */
    virtual void notifyIndexSize(int size) = 0;
    /* Notify the bandwidth policy the expected size of an init segment for the current asset
     * @param[in] size The size to store
     */
    virtual void notifyInitSize(int size) = 0;

    virtual void setFirstBitrateBad() = 0;
    virtual void setFirstBitrateOk() = 0;
    virtual porting::string getFirstSubchannelLabel() = 0;

    virtual DurationMs notifyDistanceFromLiveForValidation(DurationMs tuneDistanceFromLive) const = 0;
    /* Sets m_wasEarlyTimeout to false*/
    virtual void resetEarlyTimeout() = 0;


protected:
    virtual ~BaseBandwidthPolicy() {
    }

    /**
     * @brief m_publishStatsNotificator
     */
    porting::shared_ptr<NotifyStatsReportNeeded> m_notifyStatsReportNeeded;
};

/**
 * A policy class for dynamically adapting the bitrate to use, based on current
 * buffer levels.
 */
class BandwidthPolicy : public BaseBandwidthPolicy, public TimeoutPolicy, public Allocatable, private porting::noncopyable {
    friend class BandwidthPolicyTest;
    friend class PandaBandwidthPolicyTest;
    friend class HlsProtocolTest;
public:

    /** The smallest serialisation blob that can be used for HLS serialisation. The host must always provide at least this amount
    of memory if it wants to serialise or restore data.*/
    static const int MIN_SERIALIZATION_BUFF_SIZE = sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t) + sizeof(BitsPerSecond);

    /** A map between the actual bitrates and their subchannel labels. */
    typedef porting::vector<SubChannel> SubChannels;

    /*Gap between Audio and Video PTS required to calulate first burst time*/
    iso13818_1::PCR m_avGap;

    /**
     * Constructor.
     * @param systemCounter The system counter instance to use.
     * @param deliveryClock The delivery clock to extrapolate delivery state from.
     * @param config The session config.
     * @param callbacks The callbacks to the host application.
     */
    BandwidthPolicy(BaseSystemCounter &systemCounter,
        deliverer::DeliveryClock &deliveryClock,
        const ABR_SESSION_CONFIG &config,
        ConsumerStatusCallback& callbacks);

    /**
     * Destructor
     */
    virtual ~BandwidthPolicy();

    /**
     * Set the live flag
     * @param isLive a flag indicating if the current asset is live
     */
    void setIsLive(bool isLive);

    void setLiveTargetBuffer(DurationMs liveTargetBufferDuration);

    /**
     * Returns true if the event is live. False otherwise.
     * @return true if the event is live. False otherwise.
     */
    bool isLive();

    /**
     * Configures the sub channels available with bitrate,horizontal resolution and vertical resolution.
     * @param channelBandwidths A vector of channel details.
     */
    void setSubchannelBitrates(const porting::vector<ABR_SUBCHANNEL_DETAIL> &channelBandwidths, bool needsSeperateMetadata);

    /**
     * Sets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @param chunkDurationMs The estimated duration of a chunk in milliseconds.
     */
    void setEstimatedSegmentDuration(const DurationMs chunkDurationMs);

    /**
     * Gets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @return the chunk duration in milliseconds.
     */
    DurationMs getEstimatedSegmentDuration() const;

    /**
     * Sets the next chunk duration in milliseconds which is used to calculate buffer thresholds.
     * If we belive the duration is accurate, the estimate of the duration based on content-length is disabled.
     * @param chunkDurationMs The best duration estimate for the next chunk in milliseconds.
     * @param estimateIsPrescribed Flag that is true if the duration estimate is accurate.
     */
    void setSegmentDurationMs(const DurationMs chunkDurationMs, const bool estimateIsPrescribed);

    /**
     * Calculates the channel label of the channel to use for subsequent
     * downloads.
     * The following rules are applied in order to calculate the correct
     * channel to use:
     *  - Buffer is below minimum threshold: Reduce bitrate to minimum.
     *  - Buffer is below a lower bounds: Decrease bitrate.
     *  - A timeout occurred: Decrease bitrate.
     *  - The buffer is above an upper bounds: Increase bitrate.
     *  - The current bitrate is below the optimal bitrate: Increase bitrate.
     *  - The current bitrate is above the optimal bitrate: Decrease bitrate.
     * If none of the above rules are matched then the bitrate is left unchanged.
     * @param channelChanged A flag to indicate if the subchannel request follows a channel change.
     * @param segmentCount The segment counter used for deducing if we can download above the achievable bandwidth.
     * @return A string containing the sub-channel label.
     */
    SubChannel getSubchannel(const bool channelChanged, const SegmentCount &segmentCount, DurationMs &targetInterRequestTime);

    /**
     * Returns true if the given bitrate is the lowest bitrate available.
     * @return True if bitrate is the lowest available bitrate.
     */
    bool isLowestBitrate() const;

    /**
     * Set the observed bitrate of the last segment fetched.
     * @param bitrate The bitrate of the last segment fetched.
     * @param statusNotifier Used for providing feedback to host app when necessary.
     * @param latency The duration before the first byte arrived in this transfer. Defaults to zero.
     * @param finalUpdate True if this is the final update of this download.  Defaults to false.  Used to ensure very quick downloads are given fair weighting.
     */
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false);

    /**
     * Set the current buffer duration in milliseconds.
     * @param bufferDurationMs The new buffer duration.
     * @param pendingBufferDurationToRemoveMs The number of ms to remove from the pending buffer duration.
     */
    void setBufferDurationMs(const DurationMs bufferDurationMs, const DurationMs pendingBufferDurationToRemoveMs = 0);

    /**
     * Reset the number of pending buffer duration ms bytes to process.
     */
    void resetBufferDurationMs();

     /* Sets m_wasEarlyTimeout to false*/
    virtual void resetEarlyTimeout();

    /**
     * Notify the bandwidth policy that a timeout occurred attempting to
     * download the last segment.
     */
    void notifyTimeout();

    /**
     * Notify the bandwidth policy that the last segment download was cancelled by external factors
     * Act as if timeout was triggered internally to go to a lower bitrate
     */
    void externallyTriggeredTimeout();

   /**
     * Notifies the bandwidth policy of an actual observed duration of a chunk.
     * @param durationMs The duration of an observed chunk.
     */
    void setObservedChunkDurationMs(const DurationMs durationMs);

    /**
     * Determines the maximum time allowed to attempt the next download should be.
     * @return the download timeout in milliseconds.
     */
    virtual DurationMs getDownloadTimeout();

    /**
     * Returns the amount of time allowed to complete the download.
     * @return The amount of time allowed to complete the download.
     * @param elapsedDurationMs The elapsed duration in milliseconds since the start of the current download.
     */
    virtual DurationMs getUpdatedDownloadTimeout(const DurationMs elapsedDurationMs) const;

    /**
     * @see{TimeoutPolicy::isTimeoutRequired}.
     */
    virtual bool isTimeoutRequired(const unsigned long amountTransferred,
                                   const DurationMs elapsedTransferTime,
                                   const unsigned long contentLength,
                                   const DurationMs totalTimeout,
                                   const SegmentCount &segmentCount);

    /**
     * Provides a worst case buffer adjustment of the amount of data that may
     * delivered from the delivery buffer during first burst.
     * @return Maximum first burst amount in milliseconds.
     */
    DurationMs getFirstBurstGuardMs() const;

    /*
     * Return the current buffer duration in milliseconds.
     */
    virtual DurationMs getBufferDuration() const;

    /**
     * Decrease the subchannel to the lowest.
     * Used for instances such as a timeout during VOD
     */
    void dropToLowest();

    /**
     * Choose the first bitrate from the playlist (even if it is not the lowest).
     */
    void chooseFirstBitrate();

    /**
     * Return the estimated size of a chunk at the current bitrate.
     * @return The estimated size of a chunk at the current bitrate.
     */
    unsigned long getCurrentBitrateEstimatedSegmentSizeBytes() const;

    /**
     * @see {TimeoutPolicy::wasEarlyTimeout}.
     */
    virtual bool wasEarlyTimeout() const;


    DurationMs estimateChunkDownloadTimeMs(const BitsPerSecond subchannelRate, const DurationMs estimatedChunkDurationMs, const BitsPerSecond averageTransferRate);

    /**
     * If we get a duration from the pointer file, supplement the buffer so it can be used more accuratly for download logic.
     * @param[in] durationMs The duration to add to the pending buffer.
     */
    void addPendingBufferContent(const DurationMs durationMs);

    /**
     * Handle notification that we are beginning download of the next chunk.
     */
    void beginNextSegment();

    DurationMs startingSegmentDownload();
    void finishedSegmentDownload();

    /**
     * Calculate the estimated duration of a chunk in milliseconds based on its
     * bitrate and actual content length.
     * @param bitrateBitsPerSecond The bitrate of the content in bits per second.
     * @param contentLength The content length in bytes.
     */
    DurationMs calculateDurationMs(const BitsPerSecond bitrateBitsPerSecond, const long contentLength);

    /**
     * Returns true if we are currently on a valid subchannel.
     */
    bool onValidSubchannel() const;

    /**
     * Set the accurate bitrate for the subchannel specified.
     * @param[in] theSubchannel The label of the subchannel to update.
     * @param[in] theObservedBitrate The observed bitrate of this subchannel.
     */
    void setContentBitrate(const porting::string &theSubchannel, const BitsPerSecond theObservedBitrate);

    /**
     * Get the bitrate being experienced on a certain subchannel.
     * @param[in] labelledBitrate The labelled bitrate of the subchannel to check.
     * @return The bitrate for the subchannel we are checking.
     */
    BitsPerSecond getContentBitrate(const porting::string &labelledBitrate) const;

    /**
     * It has been deemed that a subchannel should not be used. Remove it from the subchannel vector.
     * @param[in] subchanLabel the subchannel that should be removed.
     */
    void removeSubchannel(const porting::string &subchanLabel);

    /**
     * Retrieve the reason that the policy signalled that a chunk should timeout.
     */
    TimeoutReason getTimeoutReason();

    /**
    * Serialise the current state (observed transfer speeds etc.) of the session to allow it to be restored later.
    * @param[in] buffer Pointer to the buffer to serialise the session into.
    * @param[in,out] bufferLength Length of the buffer pointed to by buffer. On return it will hold the number of bytes actually written into the buffer.
    * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
    * @return ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
    * @return ABR_SERIALISE_SESSION_FAILED in any other failure case (e.g. invalid buffer pointer or lenth).
    */
    ABR_SERIALISE_SESSION_RETURNS serializeSessionStatus(char* buffer, int * bufferLength);

    /**
    * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
    * @param[in] buffer Pointer to the buffer to restore the session from.
    * @param[in] bufferLength Length of the buffer pointed to by buffer.
    * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
    * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid buffer pointer or length).
    */
    ABR_SERIALISE_SESSION_RETURNS restoreSessionStatus(const char * buffer, const int * bufferLength);

    /*
     * Calculates and returns the estimated download time of the next chunk at the lowest bitrate based on the observed transfer rate.
     */
    DurationMs getLowestEstimatedDLTimeMs();

    DurationMs getMaximumDelayWithoutTimeout();

    /**
     * if not on the lowest representation, drop down one bitrate
     * @return the new subchannel
     */
    SubChannel dropDownOneBitrate();

    void setChannelChangeTime();

    /**
     * Helper for code that needs to know if PANDA is being used
     * @returns true if the strategy is PANDA
     */
    bool isStrategyPandaAlgorithm() const;

    /**
     * Notifier from the deliverer to indicate whether we are in paced or unpaced mode
     * @param[in] isUnpaced True is we are unpaced
     */
    void setIsUnpaced(bool isUnpaced);

    /**
     * Set the Audio Video PTS gap to calculate first burst.
     * @param[in] avGap the audio-video PTS gap in milliseconds.
     */
    void setFlowTransitionPointFromAVGap(iso13818_1::PCR avGap) ;

    /// See BaseBandwidthPolicy
    void setExpectedRequests(int requestsPerSegment, ABR_TRICK_MODE_TYPE tmType);
    void notifyIndexSize(int size);
    void notifyInitSize(int size);

    /**
     * If the first bitrate in the playlist timed out, mark it as bad,
     * so we do not use it again on channel change until it downloads OK.
     */
    void setFirstBitrateBad();

    /**
     * If the first bitrate downloaded OK, unmark it as bad,
     * so we can use it on channel change.
     */
    void setFirstBitrateOk();

    /**
     * Get label of the first subchannel in the playlist
     */
    porting::string getFirstSubchannelLabel();
    void notifyInternalSeek();

    /**
     * Notify the bandwidth policy that an underflow has occured
     */
    void notifyUnderflow();

    DurationMs notifyDistanceFromLiveForValidation(DurationMs tuneDistanceFromLive) const;

protected:
    /**
     * Helper function to let tests check if PANDA is being used when tests expect it
     * @returns true if PANDA algorithm has been used for bandwidth selection
     */
    bool usedPandaAlgorithm() const;
private:

    /**
     * Make a bitrate decision using a maximum download duration 
     */
    void selectSubChannelUsingTarget(DurationMs timeForDownload);


    /*
     * return true if we should use the first bitrate listed by the playlist when asked.
     */
    bool canUseFirstBitrate();

    /**
     * Helper function to initialise m_pandaAlgorithm if it is configured
     * @param subchannels Reference to this BandwidthPolicy's channel list
     * @param bufferLevel Target/capped buffer level
     */
    void configureStrategy(const porting::vector<SubChannel>& subchannels, DurationMs bufferLevel);
    /*
     * A mutex for updating and reading the observerd bitrate of the content from a subchannel
     * covering the m_channelBandwidths member.
     */
    mutable porting::recursive_mutex m_observeredContentBitrateMutex;

    /// Member function signature for selecting current subchannel.
    typedef void (BandwidthPolicy::*SelectSubChannelHandler)(const SegmentCount &);
    /// Member function signature for deciding whether to timeout.
    typedef bool (BandwidthPolicy::*IsTimeoutRequiredHandler)(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const long contentLength, const DurationMs totalTimeout, const SegmentCount &segmentCount);

    /// @returns true if PANDA is enabled and we are in NORMAL_PLAYBACK state
    bool isPandaAlgorithmActive();

    /**
     * Returns true if the given bitrate is the highest bitrate available.
     * @return True if bitrate is the highest available bitrate.
     */
    bool isHighestBitrate() const;

    /*
     * Calculates and returns the estimated download time of the next chunk at the current bitrate based on the observed transfer rate.
     */
    DurationMs getCurrentEstimatedDLTimeMs(const BitsPerSecond averageTransferRate);
    /**
     * Gets the average bitrate from the observed transfer rates.
     * @return the average bitrate.
     */
    BitsPerSecond getAverageTransferRate() const;
    /**
     * Gets the bandwidth to use for downloading chunks under a specific time constraint.
     * @param[in] timeForDownload the time constraint
     * @param[in] averageTransferRate the average transfer rate
     */
    void getOptimumSubchannel(const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate);

    /**
     * Returns the estimated file size in bits of the current subchannels chunks.
     * @return The estimated file size in bits.
     */
    unsigned long getEstimatedFileSizeInBits() const;

    /**
     * Subchannel selection logic for in the preflight state
     */
    void preflightSelectSubchannel(const SegmentCount& segmentCount);
    /**
     * Subchannel selection logic for in the transition state
     */
    void transitionSelectSubchannel(const SegmentCount& segmentCount);
    /**
     * Select subchannel handler for normal playback state.
     */
    void bufferFillSelectSubChannel(const SegmentCount &segmentCount);

    /**
     * Select subchannel handler for lookahead state.
     * NOT YET IMPLEMENTED, PART OF US 3
     */
    void lookaheadSelectSubchannel(const SegmentCount& segmentCount);

    /**
     * Is timeout required handler for initial tune state.
     * @see {BandwidthPolicy::isTimeoutRequired}.
     */
    bool preflightIsTimeoutRequired(
        const unsigned long amountTransferred,
        const DurationMs elapsedTransferTime,
        const long contentLength,
        const DurationMs totalTimeout,
        const SegmentCount&);

    /**
     * Is timeout required handler which applies specific timeout restrictions.
     * @see {BandwidthPolicy::isTimeoutRequired}.
     * @param timeoutCheckLowerBitrate Should lower bitrates be checked for better suitability and timeouts issued.
     * @param timeoutAttemptHigherBitrate Should higher bitrates be checked for better suitability and timeouts issued.
     */
    template<bool timeoutCheckLowerBitrate, bool timeoutAttemptHigherBitrate>
    bool applyTimeoutPolicy(
            const unsigned long amountTransferred,
            const DurationMs elapsedTransferTime,
            const long contentLength,
            const DurationMs totalTimeout,
            const SegmentCount &segmentCount);

    /**
     * Returns whether we should timeout on an existing download in order to
     * restart a chunk download at a lower bitrate.
     * @param elapsedTransferTime The number of ms that have elapsed for this transfer.
     * @param totalTimeout The total timeout for the entire download.
     * @param estimatedTransferRate The estimated bitrate of the transfer.
     * @param estimatedTimeRemainingMs An estimate of the amount of time remaining before the download has completed.
     * @return True if a better subchannel should be used at a lower bitrate.
     */
    bool shouldTimeoutEarlyToAvoidStarvation(const DurationMs elapsedTransferTime, const DurationMs totalTimeout, const BitsPerSecond estimatedTransferRate, const DurationMs estimatedTimeRemainingMs);

    /**
     * @param estimatedTransferRate The estimated transfer rate of the download.
     * @return True if a better subchannel should be used at a higher bitrate.
     */
    bool shouldTimeoutEarlyToUseHigherSubchannel(const BitsPerSecond estimatedTransferRate, const SegmentCount &segmentCount);

    /**
     * sort the subchannels so that they are in order from the lowest labelled bitrate to the highest labelled bitrate.
     */
    void sortSubchannels();

    /**
     * A helper function to determine how much latency we are likely to incur until we have usable data.
     * This is just the average latency multiplied by the number of requests required.
     * @return The total latency expected during the downloading of the next segment.
     */
    DurationMs getExpectedLatencyImpact();

    /**
     * Check whether a transfer would complete quickly enough for a subsequent transfer to then complete at the
     * target bitrate.
     * @param[in] timeAllowedForDownloadMs The time (ms) allowed for the current transfer to complete in.
     * @param[in] timeEstimatedForDownloadMs The time (ms) estimated that the current transfer will complete in.
     * @param[in] targetBitrate The bitrate that the subsequent transfer must complete in.
     * @param[in] estimatedTransferRate The transfer rate that is currently being experienced.
     * @return true if the subsequent transfer could complete at the target bitrate.
     * @return false if the subsequent transfer could not complete at the target bitrate.
     */
    bool subchannelAcceptableForEstimatedTransferRate(const DurationMs timeAllowedForDownloadMs,
                                                      const DurationMs timeEstimatedForDownloadMs,
                                                      const BitsPerSecond targetBitrate,
                                                      const BitsPerSecond estimatedTransferRate);

    /**
     * Get the Audio Video PTS gap to calculate first burst.
     * @returns audio-video PTS gap in milliseconds.
     */
     iso13818_1::PCR getFlowTransitionPointFromAVGap() const;

    /* Estimate the time it would take to download x bytes given the current transfer rate
     * @param[in] byteCount The size of the file we want to download
     * @param[in] averageTransferRate The current average throughput
     * @return the total time including latency, that we would expect to take to fetch that amount of bytes
     */
    DurationMs getExpectedDownloadTimeForBytes(int byteCount, BitsPerSecond averageTransferRate);

    /**
     * Helper function to ensure shouldTimeoutEarlyToAvoidStarvation() and externallyTriggeredTimeout() act the same
     */
    void setTimeoutGoingLower();

    /** 
     * Check if state needs updated
     */
    void checkState();

    /**
     * Select the first representation above the provided lower bound
     * @param[in] lowerBound the lower bound
     */
    void selectFirstRepresentationAbove(const BitsPerSecond lowerBound);

    /** 
     * Do we have values for when to transition into and out of lookahead state
     * @return true if both values are larger than zero
     */
    bool lookaheadBoundariesSet();

    /**
     * Validate that the default tune distance for this channel is sufficient for the selection criteria provided
     * @param[in] tuneDistanceFromLive The distance from the server edge we have chosen for the current channel
     * @param[in] criteria The selection criteria we are going to check the tune distance against (either Tune, Seek or Underflow).
     */
    void validateScenario(DurationMs tuneDistanceFromLive, const ABR_SELECTION_CRITERIA* criteria) const;


    static porting::map<SelectionState, SelectSubChannelHandler> selectSubChannelHandlersInitializer();
    static porting::map<SelectionState, IsTimeoutRequiredHandler> isTimeoutRequiredHandlersInitializer();

    /// A map of handlers for selecting subchannels in each of the bandwidth
    /// policy states.
    static Static<porting::map<SelectionState, SelectSubChannelHandler>, ABR_STATIC_POLICY> m_selectSubChannelHandlers;
    /// A map of handlers for deciding whether to timeout for each of the
    /// bandwidth policy states.
    static Static<porting::map<SelectionState, IsTimeoutRequiredHandler>, ABR_STATIC_POLICY> m_isTimeoutRequiredHandlers;

    /// The system counter instance to use for querying the system clock.
    BaseSystemCounter &m_systemCounter;

    /// A reference to the delivery clock.
    deliverer::DeliveryClock &m_deliveryClock;

    const ABR_SESSION_CONFIG &m_sessionConfig;

    /// The current state of the bandwidth policy (inital tune/channel change/normal playback, etc).
    BandwidthPolicyState m_bandwidthPolicyState;

    /// Stores the strategy type.
    Primitive<ABR_STRATEGY_TYPE, ABR_STRATEGY_DEFAULT_ADAPTIVE> m_strategyType;

    /// A vector containing all the subChannels.
    SubChannels m_channelBandwidths;

    /// The first bitrate in the playlist
    porting::string m_firstSubchannelLabel;

    /// An iterator to an entry in m_channelBandwidths indicating the currently
    /// selected bitrate.
    SubChannels::iterator m_currentBandwidth;

    /// The last reported duration of the buffer data left in milliseconds.
    DurationMs m_bufferDurationMs;

    /// A flag to indicate if a timeout has been notified since the last
    /// getSubchannel call.
    Primitive<bool> m_timeoutOccurred;

    /// The list of the most recent observed bitrates reported.
    ValueHistory<BitsPerSecond, 10> m_observedThroughput;

    /// The list of the most recent observed latencies
    ValueHistory<DurationMs, 10> m_observedLatencies;

    /// The estimated duration of a chunk.
    Primitive<DurationMs> m_estimatedChunkDurationMs;

    /// The burst adaptation applied in milliseconds.
    const DurationMs m_ptsBurstAdaptationMs;

    /// The number of chunks since a channel was changed.
    Primitive<int> m_chunksSinceChannelChange;

    /// The time at channel change
    Primitive<AbsoluteTimeValue> m_timeAtChannelChange;

    /// Flag to indicate if the last notification sent was a bandwidth too low
    /// notification.
    Primitive<bool> m_bandwidthTooLowNotificationSent;

    /// The time we aim to use for out download timeout.
    /// This is the target download time, capped at the duration of 2 chunks.
    Primitive<DurationMs> m_targetDLTimeout;

    /// A mutex for access to m_observedChunkDurationsMs.
    mutable abr::porting::mutex m_observedChunkDurationsMutex;

    /// The most recently observed chunk lengths in milliseconds.
    ValueHistory<DurationMs, 10, 10> m_observedChunkDurationsMs;

    /// A more accurate duration for the next chunk to be downloaded.
    Primitive<DurationMs> m_moreAccurateDurationMs;

    /// The duration of chunks that have already been downloaded, but are not
    /// yet contributing to the buffer.
    Primitive<DurationMs> m_pendingBufferContentMs;

    /// A mutex to ensure only one thread is updating/reading the buffer at a
    /// time.
    mutable porting::mutex m_bufferDurationMutex;

    /// A mutex to ensure only one thread is updating/Reading the pending
    /// buffer at a time.
    mutable porting::mutex m_pendingBufferDurationMutex;

    enum DownloadTimeoutMode {
        /// The initial download timeout was calculated from the buffer duration.
        DOWNLOAD_TIMEOUT_FROM_CHUNK_DURATION,
        /// The initial download timeout was calculated from the chunk duration.
        DOWNLOAD_TIMEOUT_FROM_BUFFER_DURATION,
        /// Timeout should not happen: Used for download sessions.
        DOWNLOAD_TIMEOUT_SHOULD_NOT_HAPPEN
    };

    /// Which calculation method was initially used for download timeout calculation.
    Primitive<DownloadTimeoutMode> m_downloadTimeoutMode;

    /// The time at which the first valid delivery clock time was seen.
    mutable Primitive<AbsoluteTimeValue> m_firstValidDeliveryClockSeenTime;

    /// used in timeout logic. Stores the amount transfered so that this can be compared with the new amount transfered in the next call.
    Primitive<unsigned long, 0> m_amountTransfered;

    /// Flag indicating if the current asset is live (true) or vod (false)
    Primitive<bool> m_isLive;

    /// The reason that a timeout was signalled by the policy
    Primitive<TimeoutReason, TIMEOUT_NONE> m_timeoutReason;

    /// PANDA algorithm, used for bitrate selection if enabled
    porting::auto_ptr<PandaInterface> m_pandaAlgorithm;

    /// How long the last download took
    Primitive<DurationMs> m_observedChunkDownloadMs;

    /// How long to wait before starting the next download, measured from start of last download
    Primitive<DurationMs> m_targetInterRequestTime;

    /// Mutex to protect tune time
    mutable porting::mutex m_tuneTimeMutex;

    // A mutex to cover the m_bandwidthPolicyState and m_observedTransferRates members from simultaneous access
    // by BufferReceiver and the Main application (AbrSerialiseSession and AbrRestoreSession API functions) threads.
    mutable porting::recursive_mutex m_policyAndRatesMutex;

    /// Flag to say if m_estimatedChunkDurationMs is accurate enough to use as m_moreAccurateDurationMs directly.
    Primitive<bool> m_estimatedChunkDurationMsIsPrescribed;

    /// Timer to measure the time between calls to beginNextSegment
    ElapsedSystemTimer m_segmentTimer;

    /// Flag to indicate whether the client is currently in paced or unpaced delivery mode
    Primitive<bool, false> m_isUnpaced;

    /// The number of requests we expect to make per segement download
    Primitive<int, 1> m_expectedRequests;

    Primitive<ABR_TRICK_MODE_TYPE, ABR_TRICK_MODE_TYPE_NONE> m_trickModeType;

    struct metadataInfo
    {
        Primitive<int> _initSize;
        Primitive<int> _indexSize;
    } m_metadataInfo;

    Primitive<unsigned int, 0> m_consecutiveLowBitrates;
    unsigned int m_numConsecutiveLowBitratesToClearAvgBitrate;

    // A flag indicating that we timed out on the first bitrate in the playlist.
    // We should not switch to this bitrate on channel change before we see a successful download on this bitrate.
    Primitive<bool, false> m_firstBitrateIsBad;

    Primitive<DurationMs, 0> m_interRequestTime;

    Primitive<bool> m_internalSeek;

    // Selection criteria to use when making pre-flight decisions
    const ABR_SELECTION_CRITERIA* m_selectionCriteria;

    // Amount of segments needed before we can enter buffer fill mode.  Defaults to 3, as
    // this was the amount of segments we used to spend in initial tune.
    Primitive<int, 3> m_maxSegmentsToFinishTransition;
    Primitive<int> m_transitionedOnChunk;

    // The buffer level we will try to maintain
    // TODO for US 2.  Once large values are allowed need to make sure that a configured value 
    // close to the max doesn't mean we dont give downloads enough time
    Primitive<DurationMs, 0> m_targetBufferLevel;

    // Number of times the current segment's observed bandwidth has been measured.
    // Used to ensure that really high bitrates where the transfer happens quickly still affects the average sufficiently.
    Primitive<int> m_updatesOnCurrentSegment;
};

} // namespace abr

#endif
