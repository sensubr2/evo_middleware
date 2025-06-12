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
#include "AbrCommon.h"
#include "ABRBridgeNDS.h"

#include "BandwidthPolicy.h"
#include "Casts.h"
#include "ConsumerCallback.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"

#define VIASAT_MNT_ABR 1

#if VIASAT_MNT_ABR
static unsigned int gViasatBandwidthEnabled = 1;
static unsigned int gViasatBandwidthIncrement = 1;
#define ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH (m_channelBandwidths.begin()+(gViasatBandwidthIncrement&gViasatBandwidthEnabled&!m_channelBandwidths.empty()))
#else
#define ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH (m_channelBandwidths.begin())
#endif

static unsigned int secsToMillsecs = 1000;

namespace legacy_abr {

enum {
    TIMEOUT_DIVISOR = 5,  /* Our download timeout is split into 5 smaller timeout durations. */
};

enum {
    MILLISECONDS_IN_SECONDS = 1000
};

/**
 * Use 64 bit maths for multiplying two values together and then dividing by a third.
 * The return type is the same as the type of A.
 * @return  a * b / c
 */
template<typename A, typename B, typename C>
A multiplyThenDivide64Bit(const A a, const B b, const C c) {
    return static_cast<A>(static_cast<typename TypeSelect<IsSigned<A>::VALUE, porting::int64_t, porting::uint64_t>::Type>(a) * b / c);
}

Static<porting::map<BandwidthPolicyState::State, BandwidthPolicy::SelectSubChannelHandler>, ABR_STATIC_POLICY> BandwidthPolicy::m_selectSubChannelHandlers(&BandwidthPolicy::selectSubChannelHandlersInitializer);

Static<porting::map<BandwidthPolicyState::State, BandwidthPolicy::IsTimeoutRequiredHandler>, ABR_STATIC_POLICY> BandwidthPolicy::m_isTimeoutRequiredHandlers(&BandwidthPolicy::isTimeoutRequiredHandlersInitializer);

static const DurationMs defaultSegmentDurationMs = 2000;

porting::map<BandwidthPolicyState::State, BandwidthPolicy::SelectSubChannelHandler> BandwidthPolicy::selectSubChannelHandlersInitializer() {
    return porting::map_list_of<BandwidthPolicyState::State, BandwidthPolicy::SelectSubChannelHandler>
        (BandwidthPolicyState::INITIAL_TUNE, &BandwidthPolicy::initialTuneSelectSubChannel)
        (BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, &BandwidthPolicy::initialTuneSelectSubChannel2ndChunk)
        (BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK, &BandwidthPolicy::initialTuneSelectSubChannel3rdChunk)
        (BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK, &BandwidthPolicy::channelChangeSelectSubChannel)
        (BandwidthPolicyState::CHANNEL_CHANGE_SUBSEQUENT_CHUNKS, &BandwidthPolicy::channelChangeSubsequentSegmentSelectSubChannel)
        (BandwidthPolicyState::NORMAL_PLAYBACK, &BandwidthPolicy::normalPlaybackSelectSubChannel);
}

porting::map<BandwidthPolicyState::State, BandwidthPolicy::IsTimeoutRequiredHandler> BandwidthPolicy::isTimeoutRequiredHandlersInitializer() {
    return porting::map_list_of<BandwidthPolicyState::State, BandwidthPolicy::IsTimeoutRequiredHandler>
        (BandwidthPolicyState::INITIAL_TUNE, &BandwidthPolicy::initialTuneIsTimeoutRequired)
        (BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, true>)) // same as for NORMAL_PLAYBACK
        (BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, true>)) // same as for NORMAL_PLAYBACK
        (BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, false>))
        (BandwidthPolicyState::CHANNEL_CHANGE_SUBSEQUENT_CHUNKS, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, false>))
        (BandwidthPolicyState::NORMAL_PLAYBACK, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, true>));
}

BandwidthPolicy::BandwidthPolicy(BaseSystemCounter &systemCounter, 
                                 deliverer::DeliveryClock &deliveryClock, 
                                 const DEPRECATED_ABR_SESSION_CONFIG &config,
                                 bool demuxDeliveryMode) :
    m_systemCounter(systemCounter),
    m_deliveryClock(deliveryClock),
    m_sessionType(config._sessionType),
    m_bufferDurationMs(0),
    m_afterChangeTuneTimeMs(config._afterChangeTuneTimeMs),
    m_ptsBurstAdaptationMs(config._ptsBurstAdaptationMs),
    m_observedChunkDurationsMs(defaultSegmentDurationMs),
    m_demuxDeliveryMode(demuxDeliveryMode),
    m_panda(config._panda, m_channelBandwidths),
    m_pandaEnabled((config._panda._flags & 1) == DEPRECATED_ABR_SESSION_CONFIG::PANDA::ENABLED) {
    m_currentBandwidth = ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH;
    setEstimatedSegmentDuration(defaultSegmentDurationMs);
	
#if VIASAT_MNT_ABR
	m_timeoutOccurred = false;
#endif
}

void BandwidthPolicy::setIsLive(bool isLive) {
    m_isLive = isLive;
}

void BandwidthPolicy::setEstimatedSegmentDuration(const DurationMs chunkDurationMs) {
    using namespace legacy_abr::porting;
    m_estimatedChunkDurationMs = chunkDurationMs;

    // Buffer cushion is a chunk.
    m_bufferCushion = m_estimatedChunkDurationMs;

    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    m_observedChunkDurationsMs.clear(chunkDurationMs);
}

void BandwidthPolicy::setObservedChunkDurationMs(const DurationMs durationMs) {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    m_observedChunkDurationsMs.add(durationMs);
    LOG_LOW("Average observed chunk duration currently " + porting::lexical_cast<porting::string>(m_observedChunkDurationsMs.getAverage()));
}

unsigned long BandwidthPolicy::getCurrentBitrateEstimatedSegmentSizeBytes() const {
    const unsigned long bitsInByte = 8;
    BitsPerSecond observedBitrate = getContentBitrate(m_currentBandwidth->getLabelledBitrate());
    return static_cast<unsigned long>(multiplyThenDivide64Bit(observedBitrate, m_estimatedChunkDurationMs, bitsInByte * secsToMillsecs));
}

bool BandwidthPolicy::wasEarlyTimeout() const {
    return m_wasEarlyTimeout;
}

static DurationMs estimateChunkDownloadTimeMs(const BitsPerSecond subchannelRate, const DurationMs estimatedChunkDurationMs, const BitsPerSecond averageTransferRate) {
    return saturating_cast<DurationMs>(
        multiplyThenDivide64Bit(static_cast<porting::int64_t>(estimatedChunkDurationMs), subchannelRate, averageTransferRate <= 0 ? 1 : averageTransferRate));
}

DurationMs BandwidthPolicy::getCurrentEstimatedDLTimeMs(const BitsPerSecond averageTransferRate) const {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    const DurationMs chunkDurationToUse = m_wasEarlyTimeout ? static_cast<DurationMs>(m_moreAccurateDurationMs) : m_observedChunkDurationsMs.getAverage();

    return estimateChunkDownloadTimeMs(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), chunkDurationToUse, averageTransferRate);
}

DurationMs BandwidthPolicy::getLowestEstimatedDLTimeMs() const {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    const DurationMs chunkDurationToUse = m_wasEarlyTimeout ? static_cast<DurationMs>(m_moreAccurateDurationMs) : m_observedChunkDurationsMs.getAverage();

    return estimateChunkDownloadTimeMs(getContentBitrate(ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH->getLabelledBitrate()), chunkDurationToUse, getAverageTransferRate());
}

bool BandwidthPolicy::subchannelAcceptableForEstimatedTransferRate(const DurationMs timeAllowedForDownloadMs, 
                                                                   const DurationMs timeEstimatedForDownloadMs,
                                                                   const BitsPerSecond targetBitrate,
                                                                   const BitsPerSecond estimatedTransferRate) {
    bool isAcceptable = false;
    // If we can make a transfer at this sub-channel and still have enough left in the buffer that we won't
    // have to drop down below our starting bitrate on the next transfer, we can allow the transfer.
    if (timeAllowedForDownloadMs >= timeEstimatedForDownloadMs) {
        // Crystal ball gazing - the next transfer will probably have a download time of 
        //  "timeAllowedForDownload" + "chunkDuration" - "timeEstimatedForDownload".
        // I.e. the current buffer level plus the increase (or decrease) in buffer level from the difference 
        // between the chunk duration and  the time taken to download the chunk. 
        // If this is lower than time estimated to transfer at the starting bitrate then we shouldn't go up.
        DurationMs nextTransferAllowedTimeMs = timeAllowedForDownloadMs + m_estimatedChunkDurationMs - timeEstimatedForDownloadMs;
        // Assume the next transfer will have the same transfer rate as the current one.
        isAcceptable = (nextTransferAllowedTimeMs >= estimateChunkDownloadTimeMs(targetBitrate, m_estimatedChunkDurationMs, estimatedTransferRate));
    }
    return isAcceptable;
}

bool BandwidthPolicy::isPandaAlgorithmActive() {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    return m_pandaEnabled && (static_cast<BandwidthPolicyState::State>(m_bandwidthPolicyState) == BandwidthPolicyState::NORMAL_PLAYBACK);
}

void BandwidthPolicy::getOptimumSubchannel(const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate, const bool isLastChunk) {

    
    if(isPandaAlgorithmActive()         // is PANDA configured and we are in normal playback?
       && !m_wasEarlyTimeout            // PANDA doesn't understand early timeout and supplies same subchannel, use original algorithm 
       && !m_channelBandwidths.empty()) // If there are no channels configured, don't bother with PANDA
    {     
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

        SubchannelLabelAndInterRequestDelay next = m_panda.getNextBitrateAndDelay(
                getContentBitrate(m_currentBandwidth->getLabelledBitrate()), 
                m_observedChunkDurationsMs.mostRecent(), 
                m_observedTransferRates.mostRecent(), 
                m_bufferDurationMs, 
                m_observedChunkDownloadMs);

        m_targetInterRequestTime = next.second;
        SubChannels::const_iterator s = ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH;
        while(s != m_channelBandwidths.end()) {
            if(s->getLabelledBitrate() == next.first) {
                m_currentBandwidth = s;
                break;
            }
            ++s;
        }
        LOG_MILESTONE(legacy_abr::porting::string("PANDA Choosing BR labelled ") + 
                      m_currentBandwidth->getLabelledBitrate() + " with delay: " + 
                      legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(m_targetInterRequestTime) + "ms");

    } else if (timeForDownloadMs <= 0) {
        // Time for download can be negative if our system time has moved ahead of the channel change deadline
        dropToLowest();
        LOG_MILESTONE("Choosing lowest BR as time for DL = " + porting::lexical_cast<porting::string>(timeForDownloadMs));

    } else {
        bool optimumFound = false;
        porting::vector<SubChannel>::const_iterator previousBandwidth = m_currentBandwidth;
        m_currentBandwidth = m_channelBandwidths.end();

        while (!optimumFound && m_currentBandwidth != ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH) {
            --m_currentBandwidth;
            const DurationMs avgTimeMs = getCurrentEstimatedDLTimeMs(averageTransferRate);
            LOG_MESSAGE("Current bandwidth being tested: " + 
                porting::lexical_cast<porting::string>(getContentBitrate(m_currentBandwidth->getLabelledBitrate())) + 
                ", labeled BR: " + m_currentBandwidth->getLabelledBitrate() +
                ", observed BR: " + porting::lexical_cast<porting::string>(averageTransferRate) + 
                ", expected DL time: " + porting::lexical_cast<porting::string>(avgTimeMs) + 
                ", time allowed for this DL: " + 
                ((timeForDownloadMs>0)? porting::lexical_cast<porting::string>(timeForDownloadMs): "Restored BR!" ));

            if ((m_currentBandwidth > previousBandwidth) ?
                subchannelAcceptableForEstimatedTransferRate(timeForDownloadMs, avgTimeMs, getContentBitrate(previousBandwidth->getLabelledBitrate()), averageTransferRate) : 
                (avgTimeMs <= timeForDownloadMs)) 
            {
                LOG_MILESTONE("Choosing BR labelled " + m_currentBandwidth->getLabelledBitrate() +
                              ", actual BR is " + 
                              porting::lexical_cast<porting::string>(getContentBitrate(m_currentBandwidth->getLabelledBitrate())));
                optimumFound = true;
            }
        }
		
#if VIASAT_MNT_ABR
	if (optimumFound && m_currentBandwidth != m_channelBandwidths.begin()) {
		gViasatBandwidthIncrement = 1;
	}
	else {
		gViasatBandwidthIncrement = 0;
	}
#endif
		
    }
}

SubChannel BandwidthPolicy::getSubchannel(const bool channelChanged, const SegmentCount &segmentCount, DurationMs &targetInterRequestTime) {
    // reset target delay between requests
    m_targetInterRequestTime = 0;
    // I know we aren't changing the observed content bitrate container in here, but since we are using the copy constructor, we want to make sure it is stable.
    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);

    m_targetDLTimeout = 0;
    porting::recursive_mutex::scoped_lock lock1(m_policyAndRatesMutex);
    if ( channelChanged  && m_bandwidthPolicyState != BandwidthPolicyState::INITIAL_TUNE) {
        m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK);
        m_chunksSinceChannelChange = 0;
        m_timeAtChannelChange = m_systemCounter.get();
    }
  
    (this->*(static_cast<porting::map<BandwidthPolicyState::State, SelectSubChannelHandler> &>(m_selectSubChannelHandlers)[m_bandwidthPolicyState]))(segmentCount);
    
    // SelectSubChannelHandler should have updated the target delay between requests
    // Copy the value into this function's out parameter so the caller can use it
    targetInterRequestTime = m_targetInterRequestTime;

    m_timeoutOccurred = false;
    m_wasEarlyTimeout = false;
    m_timeoutReason = TIMEOUT_NONE;
    return m_currentBandwidth == m_channelBandwidths.end() ? SubChannel() : *m_currentBandwidth;
}

BitsPerSecond BandwidthPolicy::getAverageTransferRate() const {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    return m_observedTransferRates.getAverage();
}

void BandwidthPolicy::setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier) {

    m_observedChunkDownloadMs = chunkDownloadMs;
    const int thirdDivisor = 3;
    const BitsPerSecond avg = getAverageTransferRate();
    if(bitrate > 0) {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

        if(avg - bitrate > bitrate / thirdDivisor) // if there is a significant drop in bitrate, clear observed bitrates.
        {
            LOG_MESSAGE("Average Bitrate was " + porting::lexical_cast<porting::string>(avg) + " but actual bitrate is " + porting::lexical_cast<porting::string>(bitrate) + " so clearing observed bitrates.")
            m_observedTransferRates.clear();
        }

        if (m_observedTransferRates.add(bitrate) && statusNotifier != 0) {
            if (m_observedTransferRates.getAverage() < getContentBitrate(ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH->getLabelledBitrate())) {
                if (!m_bandwidthTooLowNotificationSent) {
                    statusNotifier->handleStatusNotification(DEPRECATED_ABR_STATUS_BANDWIDTH_TOO_LOW);
                    m_bandwidthTooLowNotificationSent = true;
                }
            } else if (m_bandwidthTooLowNotificationSent) {
                statusNotifier->handleStatusNotification(DEPRECATED_ABR_STATUS_BANDWIDTH_OK);
                m_bandwidthTooLowNotificationSent = false;
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }
        }
        
        LOG_MESSAGE(" Observed Transfer Rate = " + porting::lexical_cast<porting::string>(bitrate) +
                " Average bitrate now = " + porting::lexical_cast<porting::string>(m_observedTransferRates.getAverage()));
    } else {
        LOG_MESSAGE("Not adding bitrate, as it is not a valid value.");
    }
}

void BandwidthPolicy::setBufferDurationMs(const DurationMs bufferDurationMs, const DurationMs pendingBufferDurationToRemoveMs) {
    
    porting::mutex::scoped_lock lock(m_bufferDurationMutex);
    if (pendingBufferDurationToRemoveMs) {
        if (m_pendingBufferContentMs >= pendingBufferDurationToRemoveMs) {
            m_pendingBufferContentMs -= pendingBufferDurationToRemoveMs;
        } else {
            LOG_WARNING(
                "Pending buffer content contains less than reduction amount (" +
                porting::lexical_cast<porting::string>(m_pendingBufferContentMs) +
                "ms-" +
                porting::lexical_cast<porting::string>(pendingBufferDurationToRemoveMs) +
                "ms).  After flush?");
            m_pendingBufferContentMs = 0;
        }
        LOG_LOW("Removing " + porting::lexical_cast<porting::string>(pendingBufferDurationToRemoveMs) + "ms of pending buffer content.");
    }

    m_bufferDurationMs = bufferDurationMs;
}

void BandwidthPolicy::resetBufferDurationMs() {
    porting::mutex::scoped_lock lock(m_bufferDurationMutex);
    LOG_LOW("Resetting buffer content ms to 0.");
    m_pendingBufferContentMs = 0;
    m_bufferDurationMs = 0;
}

void BandwidthPolicy::notifyTimeout() {
    m_timeoutOccurred = true;
	
#if VIASAT_MNT_ABR
	gViasatBandwidthIncrement = 0;
#endif	
}

bool BandwidthPolicy::isLowestBitrate() const {
    return m_channelBandwidths.empty() ? true : m_currentBandwidth->getLabelledBitrate() == ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH->getLabelledBitrate();
}

bool BandwidthPolicy::isHighestBitrate() const {
    return m_channelBandwidths.empty() ? true : m_currentBandwidth->getLabelledBitrate() == m_channelBandwidths.rbegin()->getLabelledBitrate();
}

DurationMs BandwidthPolicy::getBufferDuration() const {
    porting::mutex::scoped_lock lock(m_pendingBufferDurationMutex);
    porting::mutex::scoped_lock lock2(m_bufferDurationMutex);

    const AbsoluteTimeValue t = m_systemCounter.get();

    int decoderContentAdjustmentFactor = 0;

    if (!m_firstValidDeliveryClockSeenTime) {
        m_firstValidDeliveryClockSeenTime = t;
    }
    const unsigned long tDelta = t - m_firstValidDeliveryClockSeenTime;

    enum {
        RETURN_BORROWED_TIME_RATE = 30 // every 30 ms we will be returning 1 ms of time "borrowed" from the decoder
    };

    if ((m_ptsBurstAdaptationMs > 0) && (tDelta <= static_cast<unsigned long>(RETURN_BORROWED_TIME_RATE * m_ptsBurstAdaptationMs))) {
        decoderContentAdjustmentFactor = m_ptsBurstAdaptationMs - (static_cast<int>(tDelta) / RETURN_BORROWED_TIME_RATE);
        LOG_LOW(
            "Using decoder buffer factor of " +
            porting::lexical_cast<porting::string>(decoderContentAdjustmentFactor) +
            "ms.  Time delta since adjustment period began is " +
            porting::lexical_cast<porting::string>(tDelta) +
            "ms, estimated chunk duration is " +
            porting::lexical_cast<porting::string>(m_estimatedChunkDurationMs) +
            "ms.");
    }

    LOG_LOW(
        "Buffer level (ms) (" +
        porting::lexical_cast<porting::string>(m_bufferDurationMs) +
        "+pending " + 
        porting::lexical_cast<porting::string>(m_pendingBufferContentMs) +
        "+decoder " + 
        porting::lexical_cast<porting::string>(decoderContentAdjustmentFactor) +
        "): " +
        porting::lexical_cast<porting::string>(m_bufferDurationMs + m_pendingBufferContentMs));

    return m_bufferDurationMs + m_pendingBufferContentMs + decoderContentAdjustmentFactor;
}

DurationMs BandwidthPolicy::getDownloadTimeout() {
    DurationMs downloadTimeout = m_estimatedChunkDurationMs * 2;
    DurationMs currentBufferDuration = getBufferDuration();

    if(m_sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        downloadTimeout = m_estimatedChunkDurationMs * TIMEOUT_DIVISOR; // this will mean we will re-evaluate the timeout after every chunk duration.
        m_downloadTimeoutMode = DOWNLOAD_TIMEOUT_SHOULD_NOT_HAPPEN;
        LOG_MESSAGE("In download session so using large timeout (5x chunkDuration)");
    } else {
        if (currentBufferDuration > 0) {
            downloadTimeout = getBufferDuration();
            m_downloadTimeoutMode = DOWNLOAD_TIMEOUT_FROM_BUFFER_DURATION;
        } else {
            m_downloadTimeoutMode = DOWNLOAD_TIMEOUT_FROM_CHUNK_DURATION;
        }
        LOG_MESSAGE("TARGET DL Timeout: " + porting::lexical_cast<porting::string>(m_targetDLTimeout) +
                    "ms, DL calculated to be: " + porting::lexical_cast<porting::string>(downloadTimeout) +
                    (downloadTimeout < m_targetDLTimeout ? "ms, using target time" : "ms, using calculated time"));
    }

   downloadTimeout = porting::max<DurationMs>(downloadTimeout, m_targetDLTimeout);
   return downloadTimeout;
}

DurationMs BandwidthPolicy::getUpdatedDownloadTimeout(const DurationMs elapsedDurationMs) const {
    DurationMs downloadTimeout = 0;
    switch (static_cast<DownloadTimeoutMode>(m_downloadTimeoutMode)) {
        case DOWNLOAD_TIMEOUT_FROM_CHUNK_DURATION:
            downloadTimeout = (m_estimatedChunkDurationMs * 2) - elapsedDurationMs;
            LOG_MESSAGE(
                "Updated target duration from chunk duration is " +
                porting::lexical_cast<porting::string>(downloadTimeout) +
                "ms (" +
                porting::lexical_cast<porting::string>(elapsedDurationMs) +
                "ms elapsed).");
            break;
        case DOWNLOAD_TIMEOUT_FROM_BUFFER_DURATION:
            downloadTimeout = getBufferDuration();
            LOG_MESSAGE(
                "updated target duration from buffer duration is " +
                porting::lexical_cast<porting::string>(downloadTimeout) +
                "ms (" +
                porting::lexical_cast<porting::string>(elapsedDurationMs) +
                "ms elapsed).");
            break;
        case DOWNLOAD_TIMEOUT_SHOULD_NOT_HAPPEN:
            downloadTimeout = m_estimatedChunkDurationMs * TIMEOUT_DIVISOR; // this will mean we will re-evaluate the timeout after every chunk duration.
            LOG_MESSAGE("timeout will remain at 5 chunks as we are in a download session");
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    downloadTimeout = porting::max(downloadTimeout, static_cast<DurationMs>(m_targetDLTimeout));
    return downloadTimeout;
}

void BandwidthPolicy::dropToLowest() {
    m_currentBandwidth = ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH;
}

bool BandwidthPolicy::isTimeoutRequired(const unsigned long amountTransferred, 
                                        const DurationMs elapsedTransferTime, 
                                        const unsigned long contentLength, 
                                        const DurationMs totalTimeout, 
                                        const SegmentCount &segmentCount) {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    bool ret  =
        (this->*(static_cast<porting::map<BandwidthPolicyState::State, IsTimeoutRequiredHandler> &>(m_isTimeoutRequiredHandlers)[m_bandwidthPolicyState]))
            (amountTransferred, elapsedTransferTime, contentLength, totalTimeout, segmentCount);
    return ret;
}

void BandwidthPolicy::setNewTuneTime(const DurationMs newTuneTime) {
    porting::mutex::scoped_lock lock(m_tuneTimeMutex);
    m_afterChangeTuneTimeMs = newTuneTime;
    LOG_MESSAGE("BandwidthPolicy's tune time is now " + porting::lexical_cast<porting::string>(m_afterChangeTuneTimeMs));
}

unsigned long BandwidthPolicy::getEstimatedFileSizeInBits() const {
    return static_cast<unsigned long>(multiplyThenDivide64Bit(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), m_estimatedChunkDurationMs, secsToMillsecs));
}

void BandwidthPolicy::addPendingBufferContent(const DurationMs durationMs) {
    porting::mutex::scoped_lock lock(m_pendingBufferDurationMutex);
    m_pendingBufferContentMs += durationMs;
    LOG_LOW("Adding pending buffer content.  Buffer level (ms): " + porting::lexical_cast<porting::string>(m_bufferDurationMs + m_pendingBufferContentMs));
}

void BandwidthPolicy::beginNextSegment() {
    ++m_chunksSinceChannelChange;
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

    switch (static_cast<BandwidthPolicyState::State>(m_bandwidthPolicyState)) {
        case BandwidthPolicyState::INITIAL_TUNE:
            m_panda.reset();
            m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK);
            break;
        case BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK:
            m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK);
            break;
        case BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK:
            m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::NORMAL_PLAYBACK);
            break;
        case BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK:
            if (getAfterChangeTuneTimeMs() == DEPRECATED_ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE) {
                m_panda.reset();
                // The bandwidth policy is configured to use the lowest bitrate but the state machine
                // was stuck in channel change mode. To deal with the mismatch, switch into initial
                // tuning mode and then move to 2nd chunk initial tune (because that's probably the best
                // fit for this configuration mismatch) as the first chunk is already downloaded.
                m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::INITIAL_TUNE);
                m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK);
            } else {
                m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::CHANNEL_CHANGE_SUBSEQUENT_CHUNKS);
            }
            break;
        case BandwidthPolicyState::CHANNEL_CHANGE_SUBSEQUENT_CHUNKS:
            if (m_chunksSinceChannelChange >= BandwidthPolicyState::CHUNKS_AFTER_CHANNEL_CHANGE_UNTIL_NORMAL_PLAYBACK) {
                m_panda.reset();
                m_bandwidthPolicyState.transitionTo(BandwidthPolicyState::NORMAL_PLAYBACK);
            }
            break;
        case BandwidthPolicyState::NORMAL_PLAYBACK:
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}

void BandwidthPolicy::initialTuneSelectSubChannel(const SegmentCount &segmentCount) {
    // In initial tune state the transfer rates history should be empty.
    if(!m_observedTransferRates.empty()) {
        LOG_WARNING("Not empty transfer rates history in INITIAL TUNE state");
    }
    dropToLowest();
}

bool BandwidthPolicy::initialTuneIsTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const long contentLength, const DurationMs totalTimeout, const SegmentCount &) {
    bool timeoutRequired = false;
    
    // Dont timeout when in VOD and lowest subchannel
    const bool vodAndLowestBR = !m_isLive && isLowestBitrate();
    if (!vodAndLowestBR) {
        // have we used up our allocated transfer time?
        if(elapsedTransferTime >= totalTimeout) {
            timeoutRequired = true;
        }
    }
    return timeoutRequired;
}

void BandwidthPolicy::channelChangeSelectSubChannel(const SegmentCount &segmentCount) {
    DurationMs afterChangeTuneTimeMs = getAfterChangeTuneTimeMs();

    // Work out a channel-change-logic deadline. We need it in both cases. 
    m_channelChangeDeadline = m_systemCounter.get() + (BandwidthPolicyState::CHUNKS_AFTER_CHANNEL_CHANGE_UNTIL_NORMAL_PLAYBACK * m_estimatedChunkDurationMs) - m_bufferCushion;

    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

    // We may have been told to use the lowest bitrate after channel change (from config)
    if (afterChangeTuneTimeMs == DEPRECATED_ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE) {
        LOG_LOW("Selecting lowest bitrate due to the selected configuration option.");
        dropToLowest();
    } else if (m_observedTransferRates.empty()) {
        // We may have set an actual channel change target (from config)
        LOG_LOW("Selecting lowest bitrate because we have no observed bitrates.");
        dropToLowest();
    } else {
        // Channel change logic. If we have a bitrate history, try to get the most suitable subchannel, otherwise, start at the lowest.
        LOG_LOW("Selecting optimum bitrate based on observed bitrates and channel change target.");
                
        // Calculate how much of our channel-change-tune-time is left for download and make our bitrate decision
        DurationMs channelChangeTimeRemainingMs = afterChangeTuneTimeMs - (m_systemCounter.get() - m_timeAtChannelChange);
        getOptimumSubchannel(channelChangeTimeRemainingMs, getAverageTransferRate(), false /* Never the last chunk in the buffer. */);
    }
}

void BandwidthPolicy::channelChangeSubsequentSegmentSelectSubChannel(const SegmentCount &segmentCount) {
    DurationMs afterChangeTuneTimeMs = getAfterChangeTuneTimeMs();

    // Use adjustment duration to determine the target time for downloading the next chunk (in ms).
    if(getBufferDuration() == 0){
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
        if (m_timeoutOccurred) {
            LOG_WARNING("Observed bitrates are unreliable, and led to timeout, clearing");
            m_observedTransferRates.clear();
        }
        if (m_observedTransferRates.empty()){
            LOG_LOW("Selecting lowest bitrate because we have no observed bitrates.");
            dropToLowest();
        } else {
            LOG_LOW("Previous chunk not segmented yet (buffer is empty), using tune time for this chunk too.");
            getOptimumSubchannel(afterChangeTuneTimeMs, getAverageTransferRate(), segmentCount.getSegmentAvailability() <= 1);
            m_targetDLTimeout = m_estimatedChunkDurationMs;
        }
    }else{
        LOG_LOW("Selecting optimum bitrate based on observed bitrates and remaining buffer fill time.");
        DurationMs timeForNextChunkDownloadMs = 
            (m_channelChangeDeadline - m_systemCounter.get()) / (BandwidthPolicyState::CHUNKS_AFTER_CHANNEL_CHANGE_UNTIL_NORMAL_PLAYBACK - m_chunksSinceChannelChange);
        if (m_demuxDeliveryMode) {
            /* In demux delivery mode, we must throw away content up to the point where the first video frame is seen.
             This means that we can no longer presume that if we downloaded a 10 second chunk, we have atleast ten seconds 
             until the next chunk is needed (sometimes its needed straight away!) To avoid running empty during channel change logic,
             we should assume an A/V gap of up to a chunks duration is present. */
            timeForNextChunkDownloadMs =  porting::max(timeForNextChunkDownloadMs - m_estimatedChunkDurationMs, afterChangeTuneTimeMs);
        }
        getOptimumSubchannel(timeForNextChunkDownloadMs, getAverageTransferRate(), segmentCount.getSegmentAvailability() <= 1);
        m_targetDLTimeout = timeForNextChunkDownloadMs;
    }
}

int BandwidthPolicy::getFirstBurstGuardMs() const {
    int firstBurstGuardMs = 0;
    if (!m_deliveryClock.isValid()) {
        // Assume PCR/PTS of half a chunk.
        firstBurstGuardMs = porting::max(m_ptsBurstAdaptationMs, m_estimatedChunkDurationMs / 2);
        m_firstValidDeliveryClockSeenTime = 0;
    }

    return firstBurstGuardMs;
}

void BandwidthPolicy::normalPlaybackSelectSubChannel(const SegmentCount &segmentCount) {
    m_bufferCushion = m_estimatedChunkDurationMs;
    selectSubChannelUsingCushion(segmentCount);
}

void BandwidthPolicy::initialTuneSelectSubChannel2ndChunk(const SegmentCount &segmentCount) {
    m_bufferCushion = m_estimatedChunkDurationMs / 3;
    selectSubChannelUsingCushion(segmentCount);
}

void BandwidthPolicy::initialTuneSelectSubChannel3rdChunk(const SegmentCount &segmentCount) {
    m_bufferCushion = (m_estimatedChunkDurationMs / 3) * 2;
    selectSubChannelUsingCushion(segmentCount);
}

void BandwidthPolicy::selectSubChannelUsingCushion(const SegmentCount &segmentCount) {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

    if (m_timeoutOccurred) {
        if(m_observedTransferRates.empty()){
            LOG_WARNING("Observed transfer rates are empty so using lowest bitrate.");
            dropToLowest();
        } else {
            // Use only the most recent observed bitrate as long as it is smaller than the average transfer rate.
            getOptimumSubchannel(getBufferDuration() - m_bufferCushion - getFirstBurstGuardMs(), porting::min(m_observedTransferRates.mostRecent(), getAverageTransferRate()), segmentCount.getSegmentAvailability() <= 1);
        }
    } else {
        getOptimumSubchannel(getBufferDuration() - m_bufferCushion - getFirstBurstGuardMs(), getAverageTransferRate(), segmentCount.getSegmentAvailability() <= 1);
    }
}

template<bool timeoutCheckLowerBitrate, bool timeoutAttemptHigherBitrate>
bool BandwidthPolicy::applyTimeoutPolicy(
        const unsigned long amountTransferred,
        const DurationMs elapsedTransferTime,
        const long contentLength,
        const DurationMs totalTimeout,
        const SegmentCount &segmentCount) {

    // We must timeout if the max time has elapsed and this is a live asset
    bool timeoutRequired = (elapsedTransferTime >= totalTimeout) && m_isLive;

    if (timeoutRequired) {
        m_timeoutReason = TIMEOUT_GO_TO_LOWER_BW;
    }

    // Do not re-evaluate the decision if it was forced on us by a client configuration option.
    bool mustContinueDownload;
    {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
        mustContinueDownload = m_bandwidthPolicyState == BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK &&
                                             getAfterChangeTuneTimeMs() == DEPRECATED_ABR_AFTER_CHANGE_TUNE_TIME_USE_PREVIOUS_BITRATE;
    }
    if(!mustContinueDownload) {

        if (!timeoutRequired && contentLength) {

            // Our calculations relate to how much content remains to be downloaded
            porting::int64_t remainingContent = contentLength - amountTransferred;
            porting::int64_t estimatedTimeRemainingMs = 0;

            BitsPerSecond estimatedTransferRate = getAverageTransferRate();
            if (estimatedTransferRate) {
                estimatedTimeRemainingMs = remainingContent * BITS_IN_BYTE * MILLISECONDS_IN_SECONDS / estimatedTransferRate;
                LOG_LOW("Evaluating early timeout from content length: average rate is " +
                    porting::lexical_cast<porting::string>(estimatedTransferRate) + "b/s, ETA of chunk is " + 
                    porting::lexical_cast<porting::string>(estimatedTimeRemainingMs) + "ms, time until buffer is empty is " + 
                porting::lexical_cast<porting::string>(getBufferDuration()));
            } else {
                // Assume a pessimistic 1bps since we have no average bitrate.
                estimatedTimeRemainingMs = remainingContent * BITS_IN_BYTE * MILLISECONDS_IN_SECONDS;
            }

            m_moreAccurateDurationMs = calculateDurationMs(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), contentLength);

            timeoutRequired =
                (timeoutCheckLowerBitrate && shouldTimeoutEarlyToAvoidStarvation(elapsedTransferTime, totalTimeout, estimatedTransferRate, saturating_cast<DurationMs>(estimatedTimeRemainingMs ))) ||
                (timeoutAttemptHigherBitrate && shouldTimeoutEarlyToUseHigherSubchannel(estimatedTransferRate, segmentCount));
        }
    }
    
    return timeoutRequired;
}

DurationMs BandwidthPolicy::calculateDurationMs(const BitsPerSecond bitrateBitsPerSecond, const long contentLength) {
    DurationMs durationMs = m_estimatedChunkDurationMs;
    if (contentLength <= 0) {
        LOG_LOW("Content-length is unknown.  Using estimated chunk duration for bitrate calculations.");
    } else if (bitrateBitsPerSecond == 0) {
        LOG_LOW(
            "Bitrate of subchannel is zero (" +
            porting::lexical_cast<porting::string>(bitrateBitsPerSecond) +
            ").  Using estimated chunk duration for bitrate calculations.");
    } else {
        durationMs = multiplyThenDivide64Bit(contentLength * BITS_IN_BYTE, secsToMillsecs, bitrateBitsPerSecond);
        LOG_LOW(
            "Content-length was " + porting::lexical_cast<porting::string>(contentLength) +
            ".  Calculated more accurate chunk duration of " + porting::lexical_cast<porting::string>(durationMs) +
            "ms for bitrate " + porting::lexical_cast<porting::string>(bitrateBitsPerSecond));
    }
    return durationMs;
}

bool BandwidthPolicy::shouldTimeoutEarlyToAvoidStarvation(const DurationMs elapsedTransferTime, const DurationMs totalTimeout, const BitsPerSecond estimatedTransferRate, const DurationMs estimatedTimeRemainingMs) {
    bool timeoutRequired = false;
    
    DurationMs timeWeNeedToCompleteByMs;
    {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
        timeWeNeedToCompleteByMs = (m_bandwidthPolicyState == BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK) ? 
                                              getAfterChangeTuneTimeMs() - elapsedTransferTime : getBufferDuration();
    }

    // If we are going to underflow...
    if (estimatedTimeRemainingMs > timeWeNeedToCompleteByMs) {
        // If we are not already on the lowest subchannel
        // And we know that a lower subchannel can complete in time
        if (!isLowestBitrate() &&
            estimateChunkDownloadTimeMs(getContentBitrate(ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate) < estimatedTimeRemainingMs) {

            LOG_MESSAGE("Triggering timeout as another subchannel can complete in time, but the current one can not.  "+
                 porting::lexical_cast<porting::string>(estimateChunkDownloadTimeMs(getContentBitrate(ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate))+
                 " --- " +  porting::lexical_cast<porting::string>(estimatedTimeRemainingMs) );
            timeoutRequired = true;
            m_wasEarlyTimeout = true;

        } else if (timeWeNeedToCompleteByMs <= 0 && elapsedTransferTime >= totalTimeout && m_isLive) {
            timeoutRequired = true;
            LOG_MESSAGE("Total timeout elapsed. Triggering timeout.");
        } else {
            LOG_WARNING("Might time out but no other subchannel is suitable, so may as well continue");
        }
    }

    if (timeoutRequired) {
        m_timeoutReason = TIMEOUT_GO_TO_LOWER_BW;
        // reset PANDA algorithm so we get back to good state faster
        m_panda.reset();
    }
    return timeoutRequired;
}

bool BandwidthPolicy::shouldTimeoutEarlyToUseHigherSubchannel(const BitsPerSecond estimatedTransferRate, const SegmentCount &segmentCount) {
    bool timeoutRequired = false;
    if(!isPandaAlgorithmActive()) {
        // Only consider increasing the bitrate if we're not already at the highest
        // bitrate and we have enough buffer space.
        if (!isHighestBitrate() && segmentCount.getSegmentAvailability() <= 1) {
            // we are already at a subchannel that will complete in time... but can we do better?
            SubChannels::const_iterator subchan = m_currentBandwidth;
            BitsPerSecond preChoiceBps = getContentBitrate(m_currentBandwidth->getLabelledBitrate());
            ++subchan;

            DurationMs estChDlTimeMs = estimateChunkDownloadTimeMs(getContentBitrate(subchan->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate);
            DurationMs buffDuration = getBufferDuration();
            if (subchannelAcceptableForEstimatedTransferRate(buffDuration - m_bufferCushion - getFirstBurstGuardMs(), estChDlTimeMs, preChoiceBps, estimatedTransferRate)) {
                //we should timeout early and try for a higher subchannel.
                LOG_MESSAGE("Triggering timeout as there is sufficient time to go up a subchannel.");
                timeoutRequired = true;
                m_wasEarlyTimeout = true;
            }
        }
    } else {
        // PANDA bitrate selection doesn't understand early timeout and so would pick the same subchannel again
        // If PANDA is being used, let it handle bitrate decisions
    }

    if (timeoutRequired) {
        m_timeoutReason = TIMEOUT_GO_TO_HIGHER_BW;
    }
    return timeoutRequired;
}

BandwidthPolicy::TimeoutReason BandwidthPolicy::getTimeoutReason() {
    return m_timeoutReason;
}

bool BandwidthPolicy::onValidSubchannel() const {
    bool valid = false;
    if (!m_channelBandwidths.empty()) {
        valid = m_currentBandwidth->getLabelledBitrate() != SubChannel().getLabelledBitrate();
    }
    return valid;
}

void BandwidthPolicy::setContentBitrate(const porting::string &theSubchannel, const BitsPerSecond theObservedBitrate) {
    // A bitrate of 0 is erroneous, and will cause us problems when we try to use the observed bitrate later
    // so don't add it if it's 0.

    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);
    bool updated = (theObservedBitrate == 0);
    for (SubChannels::iterator iter = ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH; 
        iter != m_channelBandwidths.end() && !updated;
        ++iter) {

        if(iter->getLabelledBitrate() == theSubchannel) {
            iter->addObservedBitrate(theObservedBitrate);
            updated = true;
        }
    }
}

BitsPerSecond BandwidthPolicy::getContentBitrate(const porting::string &labelledBitrate) const {
    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);
    BitsPerSecond accurateBitrate = 0;
    for (SubChannels::const_iterator iter = ABR_BANDWIDTHPOLICY_LOWEST_BANDWIDTH; 
        iter != m_channelBandwidths.end() && accurateBitrate == 0;
        ++iter) {

        if(iter->getLabelledBitrate() == labelledBitrate) {
            using namespace legacy_abr::porting;
            accurateBitrate = max(iter->getObservedBitrate(), iter->getLabelledBitrateAsbps());
        }
    }
    return accurateBitrate;
}


void BandwidthPolicy::sortSubchannels() {

    // @TODO: make use of STL's sort?
    SubChannels copy;
    m_channelBandwidths.swap(copy);
    for (SubChannels::iterator iter = copy.begin();
        iter != copy.end();
        ++iter) {

        if (m_channelBandwidths.empty() || m_channelBandwidths.back().getLabelledBitrateAsbps() < iter->getLabelledBitrateAsbps() ) {
            m_channelBandwidths.push_back(*iter);
        } else {
            for (SubChannels::iterator iter2 = m_channelBandwidths.begin();
                iter2 != m_channelBandwidths.end();
                ++iter2) {
                
                if (iter->getLabelledBitrateAsbps() < iter2->getLabelledBitrateAsbps()) {
                    m_channelBandwidths.insert(iter2, *iter);
                    // since we have had to do an insert, a relocation may have occurred, which means we cant trust our iterator (iter2) to be valid. Break out!
                    break;
                }
            }
        }
    }
	
#if VIASAT_MNT_ABR
	if (m_channelBandwidths.size() > 1) {
		gViasatBandwidthEnabled = 1;
	}
	else {
		gViasatBandwidthEnabled = 0;
	}
#endif
	
}

void BandwidthPolicy::setSubchannelBitrates(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &source, const int multiplier) {
    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);

    m_channelBandwidths.clear();

    for (porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::const_iterator iter = source.begin(); iter != source.end(); ++iter) {
        if((iter->_canBeSelected & DEPRECATED_USE_SUBCHANNEL) == DEPRECATED_USE_SUBCHANNEL) {
            porting::string bitrateLabel = porting::lexical_cast<porting::string>(iter->_bitrate);
            SubChannel subchan(bitrateLabel, multiplier, iter->_canBeSelected);
            m_channelBandwidths.push_back(subchan);
        }
    }

    if(m_channelBandwidths.empty()) {
        LOG_ERROR("Pointer file contains no usable sub-channels!");
    }

    // Sort the subchannels so that they are in order from the lowest to the highest.
    sortSubchannels();

    // This is sufficient, as the getSubchannel Call will override this anyway.
    dropToLowest();
}

void BandwidthPolicy::removeSubchannel(const porting::string &subchanLabel) {

    SubChannels temp;
    for(SubChannels::const_iterator iter = m_channelBandwidths.begin();
        iter != m_channelBandwidths.end();
        ++iter) {
            
        if(iter->getLabelledBitrate() != subchanLabel) {
            temp.push_back(*iter);
        }else {
            LOG_MESSAGE("Subchannel " + subchanLabel + " removed");
        }
    }
    m_channelBandwidths.swap(temp);
    dropToLowest();
}


DEPRECATED_ABR_SERIALISE_SESSION_RETURNS BandwidthPolicy::serializeSessionStatus(char* buffer, int* bufferLength){
    static const int amountToSerialise = sizeof(abr_uint32_t)+sizeof(BitsPerSecond);
    DEPRECATED_ABR_SERIALISE_SESSION_RETURNS result = DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS;
    if(buffer != NULL && bufferLength != NULL) {
        if(*bufferLength >= amountToSerialise) {
            porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
            abr_uint32_t state = static_cast<abr_uint32_t>(static_cast<BandwidthPolicyState::State>(m_bandwidthPolicyState));
            BitsPerSecond bps = m_observedTransferRates.getAverage();
            memcpy(buffer,&state,sizeof(abr_uint32_t));
            memcpy(buffer+sizeof(abr_uint32_t),&bps,sizeof(BitsPerSecond));
        } else {
            //not enough space provided, so just tell the host how much is needed
            result = DEPRECATED_ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
        }
    } else {
        result = DEPRECATED_ABR_SERIALISE_SESSION_FAILED;
    }
    //Even if no buffer was specified but the length was assume the host wants to find out how many bytes to store
    //so it can allocate exactly the right amount of space. Essentially, it's always correct to populate the
    //amount if the host specified a buffer length parameter!
    if(bufferLength != NULL) {
        *bufferLength = amountToSerialise;
    }
    return result;
}

DEPRECATED_ABR_SERIALISE_SESSION_RETURNS BandwidthPolicy::restoreSessionStatus(char* const buffer, int* bufferLength) {

    DEPRECATED_ABR_SERIALISE_SESSION_RETURNS result = DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS;
    BitsPerSecond bps;
    if(buffer != NULL && bufferLength != NULL) {
        if(*bufferLength >= BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE) {
            porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
            BandwidthPolicyState::State new_state;

            memcpy(&new_state, buffer, sizeof(BandwidthPolicyState::State));
            LOG_MESSAGE("Persisted state is " + porting::lexical_cast<porting::string>(new_state));
            memcpy(&bps, buffer + sizeof(BandwidthPolicyState::State), sizeof(BitsPerSecond));
            
            // If there is no transfer rates history then move to InitialTune state.
            // Otherwise use the channel change logic.
            if (bps == 0) {
                new_state = BandwidthPolicyState::INITIAL_TUNE;
                LOG_MESSAGE("State is changed to INITIAL_TUNE because the given bitrate is 0. ");
            } else {
                new_state = BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK;
                LOG_MESSAGE("State is changed to CHANNEL_CHANGE_1ST_CHUNK because the given bitrate is not 0. ");
            }
            m_bandwidthPolicyState.transitionTo(new_state);

            m_observedTransferRates.clear();
            m_observedTransferRates.add(bps);
            LOG_MILESTONE("Restoring serialized BR  = " + porting::lexical_cast<porting::string>(bps));
        } else {
            result = DEPRECATED_ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
        }
    } else {
        result = DEPRECATED_ABR_SERIALISE_SESSION_FAILED;
    }
    if (result == DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS && m_notifyRestoreSession.get()) {
        (*m_notifyRestoreSession)(bps);
    }
    return result;
}

DurationMs BandwidthPolicy::getAfterChangeTuneTimeMs() const {
    porting::mutex::scoped_lock lock(m_tuneTimeMutex);
    return m_afterChangeTuneTimeMs;
}

} // namespace legacy_abr
