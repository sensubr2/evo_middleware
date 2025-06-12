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
#include "PandaAlgorithm.h"

namespace legacy_abr{

struct ConsumerStatusCallback;
class SegmentCount;
class BaseSystemCounter;

namespace deliverer {
class DeliveryClock;
}

class BaseBandwidthPolicy {
public:

    /**
     * @brief The NotifyRestoreSession class
     *  functor to be used to notify that a session has been restored.
     */
    class NotifyRestoreSession {
    public:
        virtual void operator()(const BitsPerSecond bitrate) = 0;
        virtual ~NotifyRestoreSession() {}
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
    virtual void setIsLive(bool isLive) = 0;
    
    /**
     * Configures the sub channels available.
     * @param channelBandwidths A vector of channel details.
     * @param multiplier The multiplier to apply to the channel bandwidth labels
     *                  to derive the actual channel bandwidth.
     */
    virtual void setSubchannelBitrates(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &channelBandwidths, const int multiplier) = 0;

    /**
     * Sets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @param chunkDurationMs The estimated duration of a chunk in milliseconds.
     */
    virtual void setEstimatedSegmentDuration(const DurationMs chunkDurationMs) = 0;
    /**
     * Set the observed bitrate of the last segment fetched.
     * @param bitrate The bitrate of the last segment fetched.
     * @param chunkDownloadMs The duration of the download for the last segment fetched
     * @param statusNotifier Used for providing feedback to host app when necessary.
     */
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier) = 0;
   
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
    virtual DurationMs getLowestEstimatedDLTimeMs() const = 0;

    /**
     * Set the new target tune time on channel change.
     * param[in] newTuneTime The new target tune time.
     */
    virtual void setNewTuneTime(const DurationMs newTuneTime) = 0;

    /**
     * @brief setNotificator
     * @param notificator
     */
    void setNotificator(porting::shared_ptr<NotifyRestoreSession> notificator) {
        m_notifyRestoreSession = notificator;
    }

protected:
    ~BaseBandwidthPolicy() {
    }

    /**
     * @brief m_notifyRestoreSession
     */
    porting::shared_ptr<NotifyRestoreSession> m_notifyRestoreSession;
};

/**
 * A policy class for dynamically adapting the bitrate to use, based on current
 * buffer levels.
 */
class BandwidthPolicy : public BaseBandwidthPolicy, public TimeoutPolicy, public Allocatable, private porting::noncopyable {
    friend class BandwidthPolicyTest;
    friend class PandaBandwidthPolicyTest;
public:

    /** The smallest serialisation blob ever used by the library. The host must always provide at least this amount
    of memory if it wants to serialise or restore data.*/
    static const int MIN_SERIALIZATION_BUFF_SIZE = sizeof(abr_uint32_t)+sizeof(BitsPerSecond);

    /** A map between the actual bitrates and their subchannel labels. */
    typedef porting::vector<SubChannel> SubChannels;

    /**
     * Constructor.
     * @param systemCounter The system counter instance to use.
     * @param deliveryClock The delivery clock to extrapolate delivery state from.
     * @param afterChangeTuneTimeMs the maximum time the first chunk must be downloaded after a channel change.
     * @param ptsBurstAdaptationMs The burst adaptation applied by the deliverer.
     * @param demuxDeliveryMode flag indicating if we are using the access unit deliverer
     */
    BandwidthPolicy(BaseSystemCounter &systemCounter, 
        deliverer::DeliveryClock &deliveryClock, 
        const DEPRECATED_ABR_SESSION_CONFIG &config,
        bool demuxDeliveryMode);

    /**
     * Set the live flag
     * @param isLive a flag indicating if the current asset is live
     */
    void setIsLive(bool isLive);
    
    /**
     * Configures the sub channels available.
     * @param channelBandwidths A vector of channel details.
     * @param multiplier The multiplier to apply to the channel bandwidth labels
     *                  to derive the actual channel bandwidth.
     */
    void setSubchannelBitrates(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &channelBandwidths, const int multiplier);

    /**
     * Sets the chunk duration in milliseconds which is used to calculate
     * buffer thresholds.
     * @param chunkDurationMs The estimated duration of a chunk in milliseconds.
     */
    void setEstimatedSegmentDuration(const DurationMs chunkDurationMs);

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
     */
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier);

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

    /**
     * Notify the bandwidth policy that a timeout occurred attempting to
     * download the last segment.
     */
    void notifyTimeout();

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
    int getFirstBurstGuardMs() const;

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
     * Return the estimated size of a chunk at the current bitrate.
     * @return The estimated size of a chunk at the current bitrate.
     */
    unsigned long getCurrentBitrateEstimatedSegmentSizeBytes() const;

    /**
     * @see {TimeoutPolicy::wasEarlyTimeout}.
     */
    virtual bool wasEarlyTimeout() const;

    /**
     * @see {BaseBandwidthPolicy::newTuneTime}.
     */
    void setNewTuneTime(const DurationMs newTuneTime);

    /**
     * If we get a duration from the pointer file, supplement the buffer so it can be used more accuratly for download logic.
     * @param[in] durationMs The duration to add to the pending buffer.
     */
    void addPendingBufferContent(const DurationMs durationMs);

    /**
     * Handle notification that we are beginning download of the next chunk.
     */
    void beginNextSegment();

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
    DEPRECATED_ABR_SERIALISE_SESSION_RETURNS serializeSessionStatus(char* buffer, int * bufferLength);

    /**
    * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
    * @param[in] buffer Pointer to the buffer to restore the session from.
    * @param[in,out] bufferLength Length of the buffer pointed to by buffer. 
    * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
    * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid buffer pointer or lenth).
    */
    DEPRECATED_ABR_SERIALISE_SESSION_RETURNS restoreSessionStatus(char* const buffer, int * bufferLength);
    
    /*
     * Calculates and returns the estimated download time of the next chunk at the lowest bitrate based on the observed transfer rate.
     */
    DurationMs getLowestEstimatedDLTimeMs() const;

    /**
     * Returns the m_afterChangeTuneTimeMs.
     * @return the m_afterChangeTuneTimeMs.
     */
    DurationMs getAfterChangeTuneTimeMs() const;

protected:
    /**
     * Helper function to let tests check if PANDA is being used when tests expect it
     * @returns true if PANDA algorithm has been used for bandwidth selection
     */
    bool usedPandaAlgorithm() const  { return m_pandaEnabled && !m_panda.isInitialising(); }
private:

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
    DurationMs getCurrentEstimatedDLTimeMs(const BitsPerSecond averageTransferRate) const;
    /**
     * Gets the average bitrate from the observed bitrates.
     * @return the average bitrate.
     */
    BitsPerSecond getAverageTransferRate() const;
    /**
     * Gets the bandwidth to use for downloading chunks under a specific time constraint.
     * @param[in] timeForDownload: the time constraint
     */
    void getOptimumSubchannel(const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate, const bool isLastChunk);

    /**
     * Returns the estimated file size in bits of the current subchannels chunks.
     * @return The estimated file size in bits.
     */
    unsigned long getEstimatedFileSizeInBits() const;

    /**
     * Select subchannel handler for initial tune state.
     */
    void initialTuneSelectSubChannel(const SegmentCount &segmentCount);

    /**
     * Is timeout required handler for initial tune state.
     * @see {BandwidthPolicy::isTimeoutRequired}.
     */
    bool initialTuneIsTimeoutRequired(
        const unsigned long amountTransferred,
        const DurationMs elapsedTransferTime,
        const long contentLength,
        const DurationMs totalTimeout,
        const SegmentCount &);

    /**
     * Select subchannel handler for channel change state.
     */
    void channelChangeSelectSubChannel(const SegmentCount &segmentCount);

    /**
     * Select subchannel handler for channel change subsequent segment state.
     */
    void channelChangeSubsequentSegmentSelectSubChannel(const SegmentCount &segmentCount);

    /**
     * Select subchannel handler for normal playback state.
     */
    void normalPlaybackSelectSubChannel(const SegmentCount &segmentCount);

    /**
     * Select subchannel handler after initial tune (second segment).
     */
    void initialTuneSelectSubChannel2ndChunk(const SegmentCount &segmentCount);

    /**
     * Select subchannel handler after initial tune (third segment).
     */
    void initialTuneSelectSubChannel3rdChunk(const SegmentCount &segmentCount);

    /**
     * Select subchannel logic for normalPlaybackSelectSubChannel, initialTuneSelectSubChannel2ndChunk and initialTuneSelectSubChannel3rdChunk methods.
     */
    void selectSubChannelUsingCushion(const SegmentCount &segmentCount);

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

    static porting::map<BandwidthPolicyState::State, SelectSubChannelHandler> selectSubChannelHandlersInitializer();
    static porting::map<BandwidthPolicyState::State, IsTimeoutRequiredHandler> isTimeoutRequiredHandlersInitializer();

    /// A map of handlers for selecting subchannels in each of the bandwidth 
    /// policy states.
    static Static<porting::map<BandwidthPolicyState::State, SelectSubChannelHandler>, ABR_STATIC_POLICY> m_selectSubChannelHandlers;
    /// A map of handlers for deciding whether to timeout for each of the
    /// bandwidth policy states.
    static Static<porting::map<BandwidthPolicyState::State, IsTimeoutRequiredHandler>, ABR_STATIC_POLICY> m_isTimeoutRequiredHandlers;

    /// The system counter instance to use for querying the system clock.
    BaseSystemCounter &m_systemCounter;

    /// A reference to the delivery clock.
    deliverer::DeliveryClock &m_deliveryClock;

    /// Stores the session type.
    Primitive<DEPRECATED_ABR_SESSION_TYPE, DEPRECATED_ABR_SESSION_TYPE_PLAYBACK> m_sessionType;

    /// A vector containing all the subChannels.
    SubChannels m_channelBandwidths;

    /// An iterator to an entry in m_channelBandwidths indicating the currently
    /// selected bitrate.
    SubChannels::const_iterator m_currentBandwidth;

    /// The last reported duration of the buffer data left in milliseconds.
    DurationMs m_bufferDurationMs;

    /// A flag to indicate if a timeout has been notified since the last
    /// getSubchannel call.
    Primitive<bool> m_timeoutOccurred;

    /// The list of the most recent observed bitrates reported.
    ValueHistory<BitsPerSecond, 10> m_observedTransferRates;

    /// The estimated duration of a chunk.
    Primitive<DurationMs> m_estimatedChunkDurationMs;

    /// The time you have to get the first chunk after a channel change.
    DurationMs m_afterChangeTuneTimeMs;

    /// The burst adaptation applied in milliseconds.
    const DurationMs m_ptsBurstAdaptationMs;

    /// The number of chunks since a channel was changed.
    Primitive<unsigned long> m_chunksSinceChannelChange;
    
    /// The time at channel change
    Primitive<AbsoluteTimeValue> m_timeAtChannelChange;

    /// Flag to indicate if the last notification sent was a bandwidth too low
    /// notification.
    Primitive<bool> m_bandwidthTooLowNotificationSent;

    /// Used to calculate how long we have to download chunks after the first one
    /// after a channel change.
    Primitive<AbsoluteTimeValue> m_channelChangeDeadline;

    /// The time we aim to use for out download timeout.
    /// This is the target download time, capped at the duration of 2 chunks.
    Primitive<DurationMs> m_targetDLTimeout;

    /// A mutex for access to m_observedChunkDurationsMs.
    mutable legacy_abr::porting::mutex m_observedChunkDurationsMutex;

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

    /// A Cushion in the buffer, so that erroneous decisions, or sudden bandwidth drops are not harmful.
    Primitive<DurationMs> m_bufferCushion;

    /// The current state of the bandwidth policy (inital tune/channel change/normal playback, etc).
    BandwidthPolicyState m_bandwidthPolicyState;

    /// A bool to maintain whether we are in demux delivery mode, so we can adjust our channel tuning logic accordingly.
    Primitive<bool> m_demuxDeliveryMode;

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
    mutable Primitive<unsigned long> m_firstValidDeliveryClockSeenTime;
    
	/// used in timeout logic. Stores the amount transfered so that this can be compared with the new amount transfered in the next call.
    Primitive<unsigned long, 0> m_amountTransfered;
    
    /// Flag indicating if the current asset is live (true) or vod (false)
    Primitive<bool> m_isLive;

    /// The reason that a timeout was signalled by the policy
    Primitive<TimeoutReason, TIMEOUT_NONE> m_timeoutReason;

    /// PANDA algorithm, used for bitrate selection if enabled
    PandaAlgorithm m_panda;
    Primitive<bool> m_pandaEnabled;
    
    /// How long the last download took
    Primitive<DurationMs> m_observedChunkDownloadMs;
    /// How long to wait before starting the next download, measured from start of last download
    Primitive<DurationMs> m_targetInterRequestTime;

    /// Mutex to protect tune time
    mutable porting::mutex m_tuneTimeMutex;

    // A mutex to cover the m_bandwidthPolicyState and m_observedTransferRates members from simultaneous access
    // by BufferReceiver and the Main application (AbrSerialiseSession and AbrRestoreSession API functions) threads.
    mutable porting::recursive_mutex m_policyAndRatesMutex;

};

} // namespace legacy_abr

#endif
