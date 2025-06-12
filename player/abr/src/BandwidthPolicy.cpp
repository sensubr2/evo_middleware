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

#include "BandwidthPolicy.h"
#include "BandwidthPolicyInline.h"
#include "Casts.h"
#include "ConsumerCallback.h"
#include "DeliveryClock.h"
#include "LabelStreams.h"
#include "SegmentCount.h"
#include "SystemCounter.h"
#include "PandaAlgorithm.h"

namespace abr {

enum {
    TIMEOUT_DIVISOR = 5,  /* Our download timeout is split into 5 smaller timeout durations. */
};

using ::SelectionState;

Static<porting::map<SelectionState, BandwidthPolicy::SelectSubChannelHandler>, ABR_STATIC_POLICY> BandwidthPolicy::m_selectSubChannelHandlers(&BandwidthPolicy::selectSubChannelHandlersInitializer);

Static<porting::map<SelectionState, BandwidthPolicy::IsTimeoutRequiredHandler>, ABR_STATIC_POLICY> BandwidthPolicy::m_isTimeoutRequiredHandlers(&BandwidthPolicy::isTimeoutRequiredHandlersInitializer);

static const DurationMs defaultSegmentDurationMs = 2000;

porting::map<SelectionState, BandwidthPolicy::SelectSubChannelHandler> BandwidthPolicy::selectSubChannelHandlersInitializer() {
    return porting::map_list_of<SelectionState, BandwidthPolicy::SelectSubChannelHandler>
        (ABR_SELECTION_STATE_PRE_FLIGHT, &BandwidthPolicy::preflightSelectSubchannel)
        (ABR_SELECTION_STATE_TRANSITION, &BandwidthPolicy::transitionSelectSubchannel)
        (ABR_SELECTION_STATE_BUFFER_FILL, &BandwidthPolicy::bufferFillSelectSubChannel)
        (ABR_SELECTION_STATE_LOOKAHEAD, &BandwidthPolicy::lookaheadSelectSubchannel);
}

porting::map<SelectionState, BandwidthPolicy::IsTimeoutRequiredHandler> BandwidthPolicy::isTimeoutRequiredHandlersInitializer() {
    return porting::map_list_of<SelectionState, BandwidthPolicy::IsTimeoutRequiredHandler>
        (ABR_SELECTION_STATE_PRE_FLIGHT, &BandwidthPolicy::preflightIsTimeoutRequired)
        (ABR_SELECTION_STATE_TRANSITION, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, true>)) // TODO, should this be same as normal playback? I think i'd rather it not go up...
        (ABR_SELECTION_STATE_BUFFER_FILL, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<true, true>))
        (ABR_SELECTION_STATE_LOOKAHEAD, static_cast<BandwidthPolicy::IsTimeoutRequiredHandler>(&BandwidthPolicy::applyTimeoutPolicy<false, true>));
}

BandwidthPolicy::BandwidthPolicy(BaseSystemCounter &systemCounter,
                                 deliverer::DeliveryClock &deliveryClock,
                                 const ABR_SESSION_CONFIG &config,
                                 ConsumerStatusCallback& callbacks):
    m_systemCounter(systemCounter),
    m_deliveryClock(deliveryClock),
    m_sessionConfig(config),
    m_bandwidthPolicyState(callbacks),
    m_bufferDurationMs(0),
    m_ptsBurstAdaptationMs(static_cast<DurationMs>(config._ptsBurstAdaptationMs)),
    m_observedChunkDurationsMs(defaultSegmentDurationMs),
    m_segmentTimer(m_systemCounter),
    m_numConsecutiveLowBitratesToClearAvgBitrate(config._numConsecutiveLowBitratesToClearAvgBitrate),
    m_selectionCriteria(&config._selection._tune)
{
    m_avGap.invalidate();
    m_currentBandwidth = m_channelBandwidths.begin();
    setEstimatedSegmentDuration(defaultSegmentDurationMs);
    configureStrategy(m_channelBandwidths, m_sessionConfig._selection._transitionPoints._maxBufferMs);
}

BandwidthPolicy::~BandwidthPolicy() {
    // needs visibility of the PandaInterface structure!
    m_pandaAlgorithm.reset();
}

bool BandwidthPolicy::isStrategyPandaAlgorithm() const {
    bool isPanda;
    switch(m_sessionConfig._strategyType)
    {
    case ABR_STRATEGY_COOPERATIVE:
    case ABR_STRATEGY_DEFAULT_ADAPTIVE:
        isPanda = true;
        break;
    case ABR_STRATEGY_SELFISH:
        isPanda = false;
        break;
    default:
        // Default adaptive strategy should be converted to specific stratagy
        // unknown strategies should be added to this switch statement
        LOG_ASSERT_ALWAYS("Unknown strategy in BandwidthPolicy");
        isPanda = false;
        break;
    }
    return isPanda;
}

void BandwidthPolicy::configureStrategy(const porting::vector<SubChannel>& subchannels, DurationMs bufferLevel) {
    // convert default setting to our preferred strategy
    if(m_sessionConfig._strategyType == ABR_STRATEGY_DEFAULT_ADAPTIVE) {
        LOG_MESSAGE("Default adaptive strategy is: ABR_STRATEGY_COOPERATIVE");
    }

    if(isStrategyPandaAlgorithm()) {
        LOG_LOW("Using ABR Strategy: Cooperative (PANDA)");
        m_pandaAlgorithm.reset(new PandaAlgorithm(subchannels, bufferLevel, PandaSettings::getLive(), PandaSettings::getVod()));
    } else {
        LOG_LOW("Using ABR Strategy: Selfish");
        m_pandaAlgorithm.reset();
    }
}

void BandwidthPolicy::setIsLive(bool _isLive) {
    m_isLive = _isLive;
    if (!m_isLive && m_pandaAlgorithm.get() != NULL) {
        m_pandaAlgorithm->setTargetBuffer(m_sessionConfig._selection._transitionPoints._maxBufferMs, m_isLive);
    }
}

void BandwidthPolicy::setLiveTargetBuffer(DurationMs liveTargetBufferDuration) {
    if (m_pandaAlgorithm.get() != NULL) {
        m_pandaAlgorithm->setTargetBuffer(liveTargetBufferDuration, m_isLive);
    }
}

bool BandwidthPolicy::isLive() {
    return m_isLive;
}

void BandwidthPolicy::setEstimatedSegmentDuration(const DurationMs chunkDurationMs) {
    if (chunkDurationMs) {
        m_estimatedChunkDurationMs = chunkDurationMs;
        LOG_LOW("Estimated chunk duration is set to " + porting::lexical_cast<porting::string>(m_estimatedChunkDurationMs) + " ms");
        m_estimatedChunkDurationMsIsPrescribed = false;

        // By this point, isLive has already been updated, so we can validate differently for VOD/LIVE.
        if (m_isLive) {
            // we cannot in live, request playback from underflow in less than a segment duration.  This could push us closer to live!
            if (!checkisGreaterOrEqual(static_cast<DurationMs>(m_sessionConfig._selection._underflow._targetDeadlineMs), m_estimatedChunkDurationMs.value(),
                "Video deadline for underflow is less than segment duration, this could put us closer to live! Overriding.")) {
                const_cast<ABR_SESSION_CONFIG&>(m_sessionConfig)._selection._underflow._targetDeadlineMs = static_cast<int>(m_estimatedChunkDurationMs.value());
            }
        }

        porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
        m_observedChunkDurationsMs.clear(chunkDurationMs);
    }
    else {
        LOG_WARNING("NOT setting duration to 0ms to avoid potential div0 errors");
    }
}
DurationMs BandwidthPolicy::getEstimatedSegmentDuration() const {
    return m_estimatedChunkDurationMs;
}
void BandwidthPolicy::setSegmentDurationMs(const DurationMs chunkDurationMs, const bool estimateIsPrescribed) {
    if (chunkDurationMs) {
        m_estimatedChunkDurationMs = chunkDurationMs;
        LOG_LOW(porting::string(estimateIsPrescribed ? "Prescribed" : "Estimated") + " chunk duration is set to " + porting::lexical_cast<porting::string>(m_estimatedChunkDurationMs) + " ms");
        m_estimatedChunkDurationMsIsPrescribed = estimateIsPrescribed;
    } else {
        LOG_WARNING("NOT setting duration to 0ms (" + porting::string(estimateIsPrescribed ? "Prescribed" : "Estimated") + ") to avoid potential div0 errors");
    }
}

void BandwidthPolicy::setObservedChunkDurationMs(const DurationMs durationMs) {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    m_observedChunkDurationsMs.add(durationMs);
    LOG_LOW("Average observed chunk duration currently " + porting::lexical_cast<porting::string>(m_observedChunkDurationsMs.getAverage()));
}

unsigned long BandwidthPolicy::getCurrentBitrateEstimatedSegmentSizeBytes() const {
    BitsPerSecond observedBitrate = getContentBitrate(m_currentBandwidth->getLabelledBitrate());
    return static_cast<unsigned long>(multiplyThenDivide64Bit(observedBitrate, m_estimatedChunkDurationMs, BITS_IN_BYTE * MILLISECONDS_IN_SECOND));
}

bool BandwidthPolicy::wasEarlyTimeout() const {
    return m_wasEarlyTimeout;
}

void BandwidthPolicy::resetEarlyTimeout() {
    m_wasEarlyTimeout = false;
}

void BandwidthPolicy::setExpectedRequests(int requestsPerSegment, ABR_TRICK_MODE_TYPE tmType) {
    m_expectedRequests = requestsPerSegment;
    m_trickModeType = tmType;
}

DurationMs BandwidthPolicy::getExpectedLatencyImpact() {
    return m_observedLatencies.getAverage() * m_expectedRequests;
}

DurationMs BandwidthPolicy::estimateChunkDownloadTimeMs(const BitsPerSecond subchannelRate, const DurationMs estimatedChunkDurationMs, const BitsPerSecond averageTransferRate) {
    return saturating_cast<DurationMs>(getExpectedLatencyImpact() +
        multiplyThenDivide64Bit(estimatedChunkDurationMs, subchannelRate, averageTransferRate <= 0 ? 1 : averageTransferRate));
}

DurationMs BandwidthPolicy::getCurrentEstimatedDLTimeMs(const BitsPerSecond averageTransferRate) {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    const DurationMs chunkDurationToUse = m_wasEarlyTimeout ? static_cast<DurationMs>(m_moreAccurateDurationMs) : m_observedChunkDurationsMs.getAverage();

    return estimateChunkDownloadTimeMs(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), chunkDurationToUse, averageTransferRate);
}

DurationMs BandwidthPolicy::getLowestEstimatedDLTimeMs() {
    porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
    const DurationMs chunkDurationToUse = m_wasEarlyTimeout ? static_cast<DurationMs>(m_moreAccurateDurationMs) : m_observedChunkDurationsMs.getAverage();

    return estimateChunkDownloadTimeMs(getContentBitrate(m_channelBandwidths.begin()->getLabelledBitrate()), chunkDurationToUse, getAverageTransferRate());
}

void BandwidthPolicy::setFlowTransitionPointFromAVGap(iso13818_1::PCR avGap) {
    m_avGap = avGap;
}

iso13818_1::PCR BandwidthPolicy::getFlowTransitionPointFromAVGap() const{
    return m_avGap;
}

DurationMs BandwidthPolicy::getMaximumDelayWithoutTimeout() {
    DurationMs maximumDelay = 0;
    DurationMs chunkDownloadTime =  0;
    {
        porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
        const DurationMs chunkDurationToUse = m_wasEarlyTimeout ? static_cast<DurationMs>(m_moreAccurateDurationMs) : m_observedChunkDurationsMs.getAverage();

        chunkDownloadTime = estimateChunkDownloadTimeMs(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), chunkDurationToUse,  getAverageTransferRate());
    }
    {
        DurationMs timeWeCanSpendMs = getBufferDuration() - m_targetBufferLevel;
        if (!m_isUnpaced) {
            timeWeCanSpendMs -= getFirstBurstGuardMs();
        }
        if(chunkDownloadTime < timeWeCanSpendMs) {
            maximumDelay = timeWeCanSpendMs - chunkDownloadTime;
        }
    }
    return maximumDelay;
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
    return (m_pandaAlgorithm.get() != NULL) && (m_bandwidthPolicyState.inBufferFill() || m_bandwidthPolicyState.inLookahead());
}

bool BandwidthPolicy::usedPandaAlgorithm() const  {
    return m_pandaAlgorithm.get() != NULL && !m_pandaAlgorithm->isInitialising();
}

void BandwidthPolicy::getOptimumSubchannel(const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate) {

    SubChannels::iterator previousBandwidth = m_currentBandwidth;

    DurationMs bufferLevel = 0;
    {
        porting::mutex::scoped_lock lock(m_pendingBufferDurationMutex);
        porting::mutex::scoped_lock lock2(m_bufferDurationMutex);
        bufferLevel = m_bufferDurationMs + m_pendingBufferContentMs;
    }


    if(isPandaAlgorithmActive()         // is PANDA configured and we are in normal playback?
       && !m_wasEarlyTimeout            // PANDA doesn't understand early timeout and supplies same subchannel, use original algorithm
       && !m_channelBandwidths.empty()) // If there are no channels configured, don't bother with PANDA
    {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

        // use most recent value if bandwidth falling, otherwise average value
        const BitsPerSecond networkBandwidth = porting::min<BitsPerSecond>(m_observedThroughput.mostRecent(averageTransferRate), averageTransferRate);
        SubchannelLabelAndInterRequestDelay next = m_pandaAlgorithm->getNextBitrateAndDelay(
                getContentBitrate(m_currentBandwidth->getLabelledBitrate()),
                m_observedChunkDurationsMs.mostRecent(),
                networkBandwidth,
                bufferLevel,
                m_interRequestTime);

        m_targetInterRequestTime = next.second;
        SubChannels::iterator s = m_channelBandwidths.begin();
        while(s != m_channelBandwidths.end()) {
            if(s->getLabelledBitrate() == next.first) {
                m_currentBandwidth = s;
                break;
            }
            ++s;
        }

        if (previousBandwidth->getLabelledBitrate() != m_currentBandwidth->getLabelledBitrate()) {
            LOG_PROD_MILESTONE(abr::porting::string("PANDA Changing BR labelled from ") +
            previousBandwidth->getLabelledBitrate() + " to " +
                    m_currentBandwidth->getLabelledBitrate() + " with delay: " +
                    abr::porting::lexical_cast<abr::porting::string>(m_targetInterRequestTime) + "ms " +
                    "based on: bandwidth " + abr::porting::lexical_cast<abr::porting::string>(networkBandwidth) + "bps " +
                    ", average transfer rate " + abr::porting::lexical_cast<abr::porting::string>(averageTransferRate) + "bps " +
                    ", inter-request time " + abr::porting::lexical_cast<abr::porting::string>(m_interRequestTime) + "ms " +
                    ", buffer level " + abr::porting::lexical_cast<abr::porting::string>(bufferLevel) + "ms " +
                    ", chunk duration " + abr::porting::lexical_cast<abr::porting::string>(m_observedChunkDurationsMs.mostRecent()) + "ms");
        } else {
            LOG_MILESTONE(abr::porting::string("PANDA Choosing BR labelled ") +
                    m_currentBandwidth->getLabelledBitrate() + " with delay: " +
                    abr::porting::lexical_cast<abr::porting::string>(m_targetInterRequestTime) + "ms " +
                    "based on: bandwidth " + abr::porting::lexical_cast<abr::porting::string>(networkBandwidth) + "bps " +
                    ", average transfer rate " + abr::porting::lexical_cast<abr::porting::string>(averageTransferRate) + "bps " +
                    ", inter-request time " + abr::porting::lexical_cast<abr::porting::string>(m_interRequestTime) + "ms " +
                    ", buffer level " + abr::porting::lexical_cast<abr::porting::string>(bufferLevel) + "ms "
                    ", chunk duration " + abr::porting::lexical_cast<abr::porting::string>(m_observedChunkDurationsMs.mostRecent()) + "ms");
        }

    } else if (timeForDownloadMs <= 0) {
        // Time for download can be negative if our system time has moved ahead of the channel change deadline
        dropToLowest();
        LOG_MILESTONE("Choosing lowest BR as time for DL = " + porting::lexical_cast<porting::string>(timeForDownloadMs));

    } else {
        BitsPerSecond usableBandwidth = averageTransferRate;
        bool optimumFound = false;
        // If we timed out to go down a bitrate, ensure that we do go down at least one bitrate
        if (m_timeoutReason != TIMEOUT_GO_TO_LOWER_BW) {
            m_currentBandwidth = m_channelBandwidths.end();
        }

        // Chances are we will still need the metadata for atleast one bitrate, so calculate the impact in advance to stop it being done multiple times
        DurationMs metadataImpact = 0;
        if (m_metadataInfo._indexSize != 0 || m_metadataInfo._initSize != 0) {
            // Indexes can be big, so we need to work out how much time we are likely to spend on metadata, and remove this from the time allowed.
            if (m_metadataInfo._indexSize != 0) {
                metadataImpact = getExpectedDownloadTimeForBytes(m_metadataInfo._indexSize, averageTransferRate);
            }
            // Inits are tiny, but still inculde it in case latency is significant
            if (m_metadataInfo._initSize != 0) {
                metadataImpact += getExpectedDownloadTimeForBytes(m_metadataInfo._initSize, averageTransferRate);
            }
        } else {
            // There is metadata to fetch, but we have no idea how much, use a generic value
            const DurationMs DefaultMetadataFetchDuration = 250;
            metadataImpact = DefaultMetadataFetchDuration;
        }

        while (!optimumFound && m_currentBandwidth != m_channelBandwidths.begin()) {
            --m_currentBandwidth;
            const DurationMs avgTimeMs = getCurrentEstimatedDLTimeMs(usableBandwidth);

            DurationMs timeAllowedForThisBitrate = timeForDownloadMs;
            if (m_currentBandwidth->stillNeedsMetadata()) {
                timeAllowedForThisBitrate -= metadataImpact;
                LOG_LOW("Still need metadata, so adjusting time allowed for transfer from " +
                    porting::lexical_cast<porting::string>(timeForDownloadMs)  + " to "  + porting::lexical_cast<porting::string>(timeAllowedForThisBitrate));
            }

            LOG_MESSAGE("Current bandwidth being tested: " +
                porting::lexical_cast<porting::string>(getContentBitrate(m_currentBandwidth->getLabelledBitrate())) +
                ", labeled BR: " + m_currentBandwidth->getLabelledBitrate() +
                ", expected latency: " + porting::lexical_cast<porting::string>(getExpectedLatencyImpact()) +
                ", observed Throughput: " + porting::lexical_cast<porting::string>(usableBandwidth) +
                ", expected DL time: " + porting::lexical_cast<porting::string>(avgTimeMs) +
                ", time allowed for this DL: " +
                ((timeAllowedForThisBitrate>0)? porting::lexical_cast<porting::string>(timeAllowedForThisBitrate): "Restored BR!" ));

            if ((m_currentBandwidth > previousBandwidth) ?
                subchannelAcceptableForEstimatedTransferRate(timeAllowedForThisBitrate, avgTimeMs, getContentBitrate(previousBandwidth->getLabelledBitrate()), usableBandwidth) :
                (avgTimeMs <= timeAllowedForThisBitrate))
            {

                optimumFound = true;
            }
        }
        if (!optimumFound) {
            if (!m_channelBandwidths.empty()) {
                LOG_PROD_MILESTONE("Unable to find optimal BR so choosing BR labelled " + m_currentBandwidth->getLabelledBitrate() +
                    ", actual BR is " + porting::lexical_cast<porting::string>(getContentBitrate(m_currentBandwidth->getLabelledBitrate())) +
                    ", expected latency: " + porting::lexical_cast<porting::string>(getExpectedLatencyImpact()) + "ms " +
                    ", observed Throughput: " + porting::lexical_cast<porting::string>(usableBandwidth) + "bps " +
                    ", buffer level " + abr::porting::lexical_cast<abr::porting::string>(bufferLevel) + "ms " +
                    ", time allowed for download " + porting::lexical_cast<porting::string>(timeForDownloadMs) + "ms");
            } else {
                LOG_ERROR("No subchannels available no bitrate selected");
            }
        } else {
            if (previousBandwidth->getLabelledBitrate() != m_currentBandwidth->getLabelledBitrate()) {
                LOG_PROD_MILESTONE("Choosing optimal BR labelled " + m_currentBandwidth->getLabelledBitrate() +
                    ", actual BR is " + porting::lexical_cast<porting::string>(getContentBitrate(m_currentBandwidth->getLabelledBitrate())) +
                    ", expected latency: " + porting::lexical_cast<porting::string>(getExpectedLatencyImpact()) + "ms "
                    ", observed Throughput: " + porting::lexical_cast<porting::string>(usableBandwidth) + "bps "
                    ", buffer level " + abr::porting::lexical_cast<abr::porting::string>(bufferLevel) + "ms "
                    ", time allowed for download " + porting::lexical_cast<porting::string>(timeForDownloadMs) + "ms");
            }
        }
    }


    // We sometimes embarrassingly discover that we will timeout and try a lower bitrate immediately after starting a download
    // To avoid this, double-check the selected bitrate against the timeout logic and try picking a lower rate
    if (!isLowestBitrate()) {
        bool pickedNewRate = false;
#ifdef ABR_ENABLE_LOGGING
        const DurationMs timeout = getDownloadTimeout();
#endif
        const BitsPerSecond estimatedTransferRate = averageTransferRate;
        if (estimatedTransferRate > 0) {
            DurationMs timeWeNeedToCompleteByMs;
            {
                porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
                if (m_bandwidthPolicyState.inPreFlight()) {
                    const DurationMs segmentsRequiredInPreflight = porting::max(DurationMs(1), m_selectionCriteria->_minContentBufferedMs == 0 ? 1 : m_selectionCriteria->_minContentBufferedMs / getEstimatedSegmentDuration());
                    const DurationMs timeForEachSegment = m_selectionCriteria->_targetDeadlineMs > segmentsRequiredInPreflight ? m_selectionCriteria->_targetDeadlineMs / segmentsRequiredInPreflight : getDownloadTimeout();
                    timeWeNeedToCompleteByMs = timeForEachSegment;
                }
                else {
                    timeWeNeedToCompleteByMs = getBufferDuration();
                }
            }
            while (!isLowestBitrate()) {
                const porting::int64_t estimatedContentLength = getCurrentBitrateEstimatedSegmentSizeBytes();
                const DurationMs estimatedTimeRemainingMs = saturating_cast<DurationMs>(estimatedContentLength * BITS_IN_BYTE * MILLISECONDS_IN_SECOND / estimatedTransferRate);
                LOG_LOW("Checking for immediate timeout with label " + m_currentBandwidth->getLabelledBitrate()
                        + " est length: " + porting::lexical_cast<porting::string>(estimatedContentLength)
                        + " est rate: " + porting::lexical_cast<porting::string>(estimatedTransferRate)
                        + " timelimit: " + porting::lexical_cast<porting::string>(timeout)
                        + " est time needed: " + porting::lexical_cast<porting::string>(estimatedTimeRemainingMs)
                );
                porting::vector<SubChannel>::const_iterator lowerBandwidth = m_currentBandwidth;
                --lowerBandwidth;

                // If we are going to underflow...
                if (estimatedTimeRemainingMs > timeWeNeedToCompleteByMs && estimateChunkDownloadTimeMs(getContentBitrate(lowerBandwidth->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate) < estimatedTimeRemainingMs) {
                    LOG_LOW("Forcing lower BR selection: another subchannel can complete in time, but the current one cannot. Estimate to complete in " +
                                porting::lexical_cast<porting::string>(timeWeNeedToCompleteByMs) + ", Next lower can complete in " +
                                porting::lexical_cast<porting::string>(estimateChunkDownloadTimeMs(getContentBitrate(lowerBandwidth->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate)) +
                                " but current will take " + porting::lexical_cast<porting::string>(estimatedTimeRemainingMs));
                    --m_currentBandwidth;
                    pickedNewRate = true;
                } else {
                    break;
                }
            }
            if (pickedNewRate) {
                LOG_MILESTONE("Picking BR labelled " + m_currentBandwidth->getLabelledBitrate() + " as would have timed out anyway");
                // reset PANDA algorithm so we get back to good state faster
                if (m_pandaAlgorithm.get() != NULL) {
                    m_pandaAlgorithm->reset();
                }
            }
        }
    }
}

SubChannel BandwidthPolicy::getSubchannel(const bool channelChanged, const SegmentCount &segmentCount, DurationMs &targetInterRequestTime) {
    // reset target delay between requests
    m_targetInterRequestTime = 0;
    // I know we aren't changing the observed content bitrate container in here, but since we are using the copy constructor, we want to make sure it is stable.
    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);
    m_targetDLTimeout = 0;
    porting::recursive_mutex::scoped_lock lock1(m_policyAndRatesMutex);
    if (channelChanged) {
        //TODO Is this too soon for below line? Does it happen always? may need moved in US2
        m_selectionCriteria = &m_sessionConfig._selection._seek;
        m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_PRE_FLIGHT);
        m_chunksSinceChannelChange = 0;
    }

    (this->*(static_cast<porting::map<SelectionState, SelectSubChannelHandler> &>(m_selectSubChannelHandlers)[m_bandwidthPolicyState]))(segmentCount);

    // SelectSubChannelHandler should have updated the target delay between requests
    // Copy the value into this function's out parameter so the caller can use it
    targetInterRequestTime = m_targetInterRequestTime;

    if (m_currentBandwidth != m_channelBandwidths.end()) {
        // As we are about to download from this bitrate, flag that we will not need to fetch metadata for it in the future
        m_currentBandwidth->setHasMetadata();
        return *m_currentBandwidth;
    } else {
        return  SubChannel();
    }
}

SubChannel BandwidthPolicy::dropDownOneBitrate() {
    if(m_currentBandwidth != m_channelBandwidths.begin()) {
        --m_currentBandwidth;
    }
    return m_currentBandwidth == m_channelBandwidths.end() ? SubChannel() : *m_currentBandwidth;
}

BitsPerSecond BandwidthPolicy::getAverageTransferRate() const {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    return m_observedThroughput.getAverage();
}

void BandwidthPolicy::setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency, bool finalUpdate) {
    m_observedChunkDownloadMs = chunkDownloadMs;
    const int thirdDivisor = 3;
    const BitsPerSecond avg = getAverageTransferRate();
    if (bitrate > 0) {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

        if (bitrate <= avg / thirdDivisor) // if there is a significant drop in bitrate, clear observed bitrates.
        {
            if (++m_consecutiveLowBitrates >= m_numConsecutiveLowBitratesToClearAvgBitrate)
            {
                LOG_PROD_MILESTONE("Average Bitrate was " + porting::lexical_cast<porting::string>(avg) + " but actual bitrate is " + porting::lexical_cast<porting::string>(bitrate) + " so clearing observed bitrates.");
                m_observedThroughput.clear();
            }
        }
        else
        {
            m_consecutiveLowBitrates = 0;
        }
        
        do {
            if (m_observedThroughput.add(bitrate) && statusNotifier != 0) {
                if (m_observedThroughput.getAverage() < getContentBitrate(m_channelBandwidths.begin()->getLabelledBitrate())) {
                    if (!m_bandwidthTooLowNotificationSent) {
                        statusNotifier->handleStatusNotification(ABR_STATUS_BANDWIDTH_TOO_LOW);
                        m_bandwidthTooLowNotificationSent = true;
                    }
                }
                else if (m_bandwidthTooLowNotificationSent) {
                    statusNotifier->handleStatusNotification(ABR_STATUS_BANDWIDTH_OK);
                    m_bandwidthTooLowNotificationSent = false;
                }
                else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }
            }
            ++m_updatesOnCurrentSegment;
            // number plucked out air, feel free to suggest one using logic or something...
        } while (m_updatesOnCurrentSegment < 3 && finalUpdate);

        if (latency >= 0) {
            m_observedLatencies.add(latency);
        }

        LOG_MESSAGE("Observed Transfer Rate = " + porting::lexical_cast<porting::string>(bitrate) +
                " Average bitrate now = " + porting::lexical_cast<porting::string>(m_observedThroughput.getAverage()));

        if (m_notifyStatsReportNeeded.get()) {
            (*m_notifyStatsReportNeeded)(bitrate, false); // send a new stats report, if report limit allows this
        }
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
}

void BandwidthPolicy::externallyTriggeredTimeout() {
    m_timeoutOccurred = true;
    setTimeoutGoingLower();
}

bool BandwidthPolicy::isLowestBitrate() const {
    return m_channelBandwidths.empty() ? true : m_currentBandwidth->getLabelledBitrate() == m_channelBandwidths.begin()->getLabelledBitrate();
}

bool BandwidthPolicy::isHighestBitrate() const {
    return m_channelBandwidths.empty() ? true : m_currentBandwidth->getLabelledBitrate() == m_channelBandwidths.rbegin()->getLabelledBitrate();
}

DurationMs BandwidthPolicy::getBufferDuration() const {
    porting::mutex::scoped_lock lock(m_pendingBufferDurationMutex);
    porting::mutex::scoped_lock lock2(m_bufferDurationMutex);

    const AbsoluteTimeValue t = m_systemCounter.get();

    DurationMs decoderContentAdjustmentFactor = 0;

    if (!m_firstValidDeliveryClockSeenTime) {
        m_firstValidDeliveryClockSeenTime = t;
    }
    const DurationMs tDelta = t - m_firstValidDeliveryClockSeenTime;

    enum {
        RETURN_BORROWED_TIME_RATE = 30 // every 30 ms we will be returning 1 ms of time "borrowed" from the decoder
    };

    if ((m_ptsBurstAdaptationMs > 0) && (tDelta <= (RETURN_BORROWED_TIME_RATE * m_ptsBurstAdaptationMs))) {
        decoderContentAdjustmentFactor = m_ptsBurstAdaptationMs - (tDelta / RETURN_BORROWED_TIME_RATE);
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

    if(m_sessionConfig._sessionType != ABR_SESSION_TYPE_PLAYBACK) {
        m_downloadTimeoutMode = DOWNLOAD_TIMEOUT_SHOULD_NOT_HAPPEN;
        if (m_sessionConfig._sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
            downloadTimeout = m_estimatedChunkDurationMs * TIMEOUT_DIVISOR; // this will mean we will re-evaluate the timeout after every chunk duration.
            LOG_MESSAGE("In download session so using large timeout (5x chunkDuration)");
        } else {
            downloadTimeout = NRT_TIMEOUT_ONE_DAY;
            LOG_LOW("In NRT Download session so timeout is set at 1 day. Only 1 day without any data will result in timeout");
        }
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
            if (m_sessionConfig._sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
                downloadTimeout = m_estimatedChunkDurationMs * TIMEOUT_DIVISOR; // this will mean we will re-evaluate the timeout after every chunk duration.
                LOG_MESSAGE("timeout will remain at 5 chunks as we are in a download session");
            } else {
                downloadTimeout = NRT_TIMEOUT_ONE_DAY;
                LOG_LOW("In NRT Download session so timeout will remain at 1 day. Only 1 day without any data will result in timeout");
            }
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    downloadTimeout = porting::max(downloadTimeout, static_cast<DurationMs>(m_targetDLTimeout));
    return downloadTimeout;
}

void BandwidthPolicy::dropToLowest() {
    m_currentBandwidth = m_channelBandwidths.begin();
}

void BandwidthPolicy::chooseFirstBitrate() {
    bool foundSubChannelToStartFrom = false;
    for (porting::vector<SubChannel>::iterator bw = m_channelBandwidths.begin(); bw != m_channelBandwidths.end() && !foundSubChannelToStartFrom; ++bw) {
        if (bw->startFromThis()) {
            m_currentBandwidth = bw;
            foundSubChannelToStartFrom = true;
        }
    }
    if (!foundSubChannelToStartFrom) {
        LOG_WARNING("Could not determine first bitrate in playlist. Starting from lowest.");
        dropToLowest();
    }
}

bool BandwidthPolicy::isTimeoutRequired(const unsigned long amountTransferred,
                                        const DurationMs elapsedTransferTime,
                                        const unsigned long contentLength,
                                        const DurationMs totalTimeout,
                                        const SegmentCount &segmentCount) {
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    checkState();
    bool ret = false;
    if ((m_trickModeType == ABR_TRICK_MODE_TYPE_NONE) && (m_sessionConfig._sessionType != ABR_SESSION_TYPE_NRTRECORDING)) {
        ret =
        (this->*(static_cast<porting::map<SelectionState, IsTimeoutRequiredHandler> &>(m_isTimeoutRequiredHandlers)[m_bandwidthPolicyState]))
            (amountTransferred, elapsedTransferTime, contentLength, totalTimeout, segmentCount);
    }
    return ret;
}

void BandwidthPolicy::setChannelChangeTime() {
    m_timeAtChannelChange = m_systemCounter.get();
}

unsigned long BandwidthPolicy::getEstimatedFileSizeInBits() const {
    return static_cast<unsigned long>(multiplyThenDivide64Bit(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), m_estimatedChunkDurationMs, 1 * MILLISECONDS_IN_SECOND));
}

void BandwidthPolicy::addPendingBufferContent(const DurationMs durationMs) {
    porting::mutex::scoped_lock lock(m_pendingBufferDurationMutex);
    m_pendingBufferContentMs += durationMs;
    LOG_LOW("Adding pending buffer content.  Buffer level (ms): " + porting::lexical_cast<porting::string>(m_bufferDurationMs + m_pendingBufferContentMs));
}

void BandwidthPolicy::beginNextSegment() {
    m_updatesOnCurrentSegment = 0;
    ++m_chunksSinceChannelChange;
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    // when we transition to Normal playback state we can start using PANDA algorithm
    // to ensure we start with similar settings to default algorithm we will reset the
    // PANDA settings and initialise with the current transfer rates

    checkState();

    m_timeoutOccurred = false;
    m_wasEarlyTimeout = false;
    m_timeoutReason = TIMEOUT_NONE;
}
void BandwidthPolicy::checkState() {
    bool resetPanda = false;

    switch (static_cast<SelectionState>(m_bandwidthPolicyState)) {
        case ABR_SELECTION_STATE_PRE_FLIGHT:
            // Pre flight state is managing data acquisition up to a point.  Only leave if
            // 1) we have data in our buffer
            // 2) the amount of data is larger than the configured minimum.
            if (getBufferDuration() >= (porting::max(1, m_selectionCriteria->_minContentBufferedMs))) {
                if (m_chunksSinceChannelChange < m_maxSegmentsToFinishTransition) {
                    m_transitionedOnChunk = m_chunksSinceChannelChange;
                    m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_TRANSITION);
                }
                else {
                    resetPanda = true; // TODO investigate impact of this, why do we do it currently when transitioning to using panda?
                    m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_BUFFER_FILL);
                }
            }
            break;
        case ABR_SELECTION_STATE_TRANSITION:
            if (m_chunksSinceChannelChange >= m_maxSegmentsToFinishTransition) {
                resetPanda = true; // TODO investigate impact of this, why do we do it currently when transitioning to using panda?
                m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_BUFFER_FILL);
            }
            break;
        case ABR_SELECTION_STATE_BUFFER_FILL:
            if (lookaheadBoundariesSet() &&
                getBufferDuration() > m_sessionConfig._selection._transitionPoints._fillToLookaheadMs &&
                getBufferDuration() < m_sessionConfig._selection._transitionPoints._maxBufferMs) {
                m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_LOOKAHEAD);
            }
            break;
        case ABR_SELECTION_STATE_LOOKAHEAD:
            if (getBufferDuration() < m_sessionConfig._selection._transitionPoints._lookaheadToFillMs) {
                m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_BUFFER_FILL);
            }
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    if (resetPanda && m_pandaAlgorithm.get() != NULL) {
        m_pandaAlgorithm->reset();
    }

}

bool BandwidthPolicy::lookaheadBoundariesSet() {
    return m_sessionConfig._selection._transitionPoints._fillToLookaheadMs > 0 &&
        m_sessionConfig._selection._transitionPoints._lookaheadToFillMs > 0;
}

DurationMs BandwidthPolicy::startingSegmentDownload() {
    DurationMs delayAfterDownload = 0;

    m_interRequestTime = m_segmentTimer.elapsed();
    m_segmentTimer.restart();
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    if (m_bandwidthPolicyState >= ABR_SELECTION_STATE_BUFFER_FILL) {
        if (m_pandaAlgorithm.get() != NULL) {
            delayAfterDownload = m_pandaAlgorithm->finaliseDecision();
        }
    } else {
        // delay only applies if we are using PANDA, we only use PANDA for normal playback
        // At tune time or after a seek we don't want delays
    }
    return delayAfterDownload;
}

void BandwidthPolicy::finishedSegmentDownload() {
}

void BandwidthPolicy::preflightSelectSubchannel(const SegmentCount& segmentCount) {
    if (!m_deliveryClock.isValid()) {
        m_firstValidDeliveryClockSeenTime = 0;
    }
    // Accumulate the values to use based on what has been provided to us...
    // what values are in the config ?
    // do we have a bandwidth history ?
    // As a result how long do we want to spend before moving to panda ?
    m_targetBufferLevel = porting::max(static_cast<DurationMs>(m_selectionCriteria->_minContentBufferedMs), getEstimatedSegmentDuration());
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    if (getBufferDuration() == 0 && m_timeoutOccurred) {
        LOG_WARNING("Observed bitrates are unreliable, and led to timeout, clearing");
        m_observedThroughput.clear();
    }

    if (!m_observedThroughput.empty() && m_selectionCriteria->_targetDeadlineMs != ABR_CONFIG_PARAMETER_NOT_SET) {
        LOG_LOW("In pre flight mode " + porting::lexical_cast<porting::string>(m_bandwidthPolicyState) + ", got bandwidth history and a target, so making BR decision");
        // We have a desired pre flight buffer level, and a target duration to achieve this in.
        // 1) calculate how many segments we need to fetch to get that amount of data.
        const DurationMs bufferNeeded = porting::max(static_cast<DurationMs>(m_selectionCriteria->_minContentBufferedMs), getEstimatedSegmentDuration()) - getBufferDuration();
        const int noOfSegsNeededForPreflight = static_cast<int>(bufferNeeded / m_estimatedChunkDurationMs +(bufferNeeded % m_estimatedChunkDurationMs != 0 ? 1 : 0));
        if (noOfSegsNeededForPreflight > 0) {
            LOG_LOW("Assuming segment duration of " + porting::lexical_cast<porting::string>(m_estimatedChunkDurationMs) + ", we need "
                + porting::lexical_cast<porting::string>(noOfSegsNeededForPreflight) + " to satisfy preflight");

            // 2) How long can we spend on each download as a result (ensure non negative number!)
            // In trickmode buffer level will not be updated and so the session stays in 'pre-flight' mode.
            // The use of targetDeadlineMs would cause weird blips of higher bandwidth which soon drops down to
            // lowest over the span of _targetDeadlineMs. In change #83206 we tie the timeRemainingMs to 1 in case
            // of trickmode.
            DurationMs timeRemainingMs = (m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME)?DurationMs(1):(m_selectionCriteria->_targetDeadlineMs - (m_systemCounter.get() - m_timeAtChannelChange));
            timeRemainingMs = porting::max(DurationMs(1), timeRemainingMs);
            const DurationMs timePerSegMs = timeRemainingMs / noOfSegsNeededForPreflight;
            LOG_LOW("Total time remaining is " + porting::lexical_cast<porting::string>(timeRemainingMs) + "ms, meaning " + porting::lexical_cast<porting::string>(timePerSegMs) + "ms per segment");
            // 3) is this on or higher than the lower bound BPS? If so, great, if not LOG BIG BAD WARNING!
            getOptimumSubchannel(timePerSegMs, getAverageTransferRate());
            if ((m_currentBandwidth != m_channelBandwidths.end()) && (m_currentBandwidth->getLabelledBitrateAsbps() < m_selectionCriteria->_lowerBoundBps)) {
                LOG_WARNING("Optimum subchannel is " + porting::lexical_cast<porting::string>(m_currentBandwidth->getLabelledBitrateAsbps())
                    + ", but lower bound for configured at " + porting::lexical_cast<porting::string>(m_selectionCriteria->_lowerBoundBps));
                selectFirstRepresentationAbove(m_selectionCriteria->_lowerBoundBps);
            }
        }
    }
    else {
        if (m_observedThroughput.empty()) {
            LOG_LOW("No observed history, so defaulting to configured starting bitrate.")
        }
        else {
            LOG_LOW("No configured deadline for mode " + porting::lexical_cast<porting::string>(m_bandwidthPolicyState) + ", so defaulting to configured starting bitrate");
        }
        if (m_sessionConfig._behaviourWithoutObservedThroughput == ABR_CHOOSE_FIRST_BITRATE) {
            if (canUseFirstBitrate()) {
                LOG_MILESTONE("Selecting first bitrate from the playlist due to the selected configuration option.");
                chooseFirstBitrate();
            }
            else {
                LOG_MILESTONE("Not selecting the first bitrate in the playlist as it previously timed out. Selecting lowest bitrate instead.");
                dropToLowest();
            }
        }
        else {
            LOG_MILESTONE("Selecting lowest bitrate in the playlist due to the selected configuration option.");
            dropToLowest();
        }
    }
    m_internalSeek = false;
}

void BandwidthPolicy::transitionSelectSubchannel(const SegmentCount& segmentCount) {
    // Selfish algorithm will be used for remaining x chunks as we are in Transition state

    // We will start in this state with the max of 1 segment duration, and preFlightMinBuffered.
    // we want to either 1) build up two segments (so that one can be spent on downloads whilst the other is kept as backup)
    //                   2) Or if the configured buffer is already larger than 2, maintain it.

    DurationMs bufferAtTransitionStart = porting::max(static_cast<DurationMs>(m_selectionCriteria->_minContentBufferedMs), getEstimatedSegmentDuration());

    // first check how many segments we'll spend in this state and how many we've already spent in this state,
    const int segsForState = m_maxSegmentsToFinishTransition - m_transitionedOnChunk;
    const int transitionsegmentNumber = m_chunksSinceChannelChange - m_transitionedOnChunk + 1;

    DurationMs targetBufferIncrease = 0;
    if (bufferAtTransitionStart < (getEstimatedSegmentDuration() * 2)) {
        // Progressively increase the target buffer level. We want to reach 2 segs in buffer before going to normal playback, so we can start spending 1 seg dur per seg
        targetBufferIncrease = ((getEstimatedSegmentDuration()) / segsForState) * transitionsegmentNumber;
    }
    m_targetBufferLevel = bufferAtTransitionStart + targetBufferIncrease;


    DurationMs timeForDownload = getBufferDuration() + getEstimatedSegmentDuration()  - m_targetBufferLevel;
    if (!m_isUnpaced) {
        timeForDownload -= getFirstBurstGuardMs();
    }
    // we're still building, dont spend more than a segment on a segment!
    timeForDownload = porting::min(timeForDownload, getEstimatedSegmentDuration());
    timeForDownload = porting::max(DurationMs(1), timeForDownload);

    selectSubChannelUsingTarget(timeForDownload);
}


void BandwidthPolicy::bufferFillSelectSubChannel(const SegmentCount& segmentCount) {
    // this is normal playback of old!

    DurationMs timeForDownload = getBufferDuration() + getEstimatedSegmentDuration() - m_targetBufferLevel;
    if (!m_isUnpaced) {
        timeForDownload -= getFirstBurstGuardMs();
    }
    timeForDownload = porting::max(DurationMs(1), timeForDownload);
    selectSubChannelUsingTarget(timeForDownload);
}

void BandwidthPolicy::selectSubChannelUsingTarget(DurationMs timeForDownload) {
    //TODO PolicyANDRatesMutex, check what it protects and scope it
    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

    if (m_timeoutOccurred) {
        if (m_observedThroughput.empty()) {
            LOG_MILESTONE("Observed transfer rates are empty so using lowest bitrate.");
            dropToLowest();
        }
        else {
            // Use only the most recent observed bitrate as long as it is smaller than the average transfer rate.
            getOptimumSubchannel(timeForDownload, porting::min(m_observedThroughput.mostRecent(), getAverageTransferRate()));
        }
    }
    else {
        getOptimumSubchannel(timeForDownload, getAverageTransferRate());
    }
}

void BandwidthPolicy::lookaheadSelectSubchannel(const SegmentCount& segmentCount) {
    DurationMs timeForDownload = getBufferDuration() + getEstimatedSegmentDuration() - m_targetBufferLevel;
    if (!m_isUnpaced) {
        timeForDownload -= getFirstBurstGuardMs();
    }
    timeForDownload = porting::max(DurationMs(1), timeForDownload);
    SubChannels::iterator previous = m_currentBandwidth;
    getOptimumSubchannel(timeForDownload, getAverageTransferRate());
    if (m_currentBandwidth->getLabelledBitrateAsbps() < previous->getLabelledBitrateAsbps()) {
        LOG_MESSAGE("Lookahead state will not allow probes down, overriding to stay on previous bandwidth");
        m_currentBandwidth = previous;
    }
}


bool BandwidthPolicy::preflightIsTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const long contentLength, const DurationMs totalTimeout, const SegmentCount&) {
    bool timeoutRequired = false;

    // Dont timeout when in VOD and lowest subchannel
    const bool vodAndLowestBR = !m_isLive && isLowestBitrate();
    if (!vodAndLowestBR) {
        // have we used up our allocated transfer time?
        if (elapsedTransferTime >= totalTimeout) {
            timeoutRequired = true;
        }
    }
    return timeoutRequired;
}

void BandwidthPolicy::selectFirstRepresentationAbove(const BitsPerSecond lowerBound) {
    for (SubChannels::iterator iter = m_channelBandwidths.begin(); iter != m_channelBandwidths.end(); ++iter) {
        if (iter->getLabelledBitrateAsbps() > lowerBound) {
            m_currentBandwidth = iter;
            LOG_MESSAGE("Selecting subchannel " + porting::lexical_cast<porting::string>(m_currentBandwidth->getLabelledBitrateAsbps()) + " as it's the first one above the bound of "
                + porting::lexical_cast<porting::string>(lowerBound));
            break;
        }
    }
}

void BandwidthPolicy::notifyInternalSeek() {
    m_internalSeek = true;
}

bool BandwidthPolicy::canUseFirstBitrate() {
    bool useFirst = !m_firstBitrateIsBad && !m_internalSeek;
    if (useFirst) {
        bool foundFirst = false;
        for (porting::vector<SubChannel>::iterator bw = m_channelBandwidths.begin(); bw != m_channelBandwidths.end(); ++bw) {
            if (bw->startFromThis()) {
                foundFirst = true;
                /*
                Leaving this commented out just now, as it's not what was specifically requested, but makes sense so will persuade them to try it in the future
                if (!m_observedThroughput.empty() && (m_observedThroughput.getAverage() < bw->getObservedBitrate())) {
                    useFirst = false;
                }*/
                break;
            }
        }
        if (!foundFirst) {
            useFirst = false;
        }
    }
    return useFirst;
}

DurationMs BandwidthPolicy::getFirstBurstGuardMs() const {
    DurationMs firstBurstGuardMs = 0;

    if (!m_deliveryClock.isValid()){
        if (getFlowTransitionPointFromAVGap().isValid()){
            firstBurstGuardMs = static_cast<int>(getFlowTransitionPointFromAVGap().toMilliseconds());
        } else {
            // Assume PCR/PTS of half a chunk.
            firstBurstGuardMs = porting::max(m_ptsBurstAdaptationMs, m_estimatedChunkDurationMs / 2);
        }
        m_firstValidDeliveryClockSeenTime = 0;
    }

    return firstBurstGuardMs;
}

template<bool timeoutCheckLowerBitrate, bool timeoutAttemptHigherBitrate>
bool BandwidthPolicy::applyTimeoutPolicy(
        const unsigned long amountTransferred,
        const DurationMs elapsedTransferTime,
        const long contentLength,
        const DurationMs totalTimeout,
        const SegmentCount &segmentCount) {

    bool timeoutRequired = elapsedTransferTime > totalTimeout && !isLowestBitrate();

    if (timeoutRequired) {
        m_timeoutReason = TIMEOUT_GO_TO_LOWER_BW;
    }

    // Do not re-evaluate the decision if it was forced on us by a client configuration option.
    {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
    }

    porting::int64_t remainingContent = 0;
    bool haveRemainingContent = false;
    if (contentLength == 0) {
        // Without a content length, we will try estimating the segment size
        if (m_estimatedChunkDurationMsIsPrescribed && m_estimatedChunkDurationMs != 0) {
            const unsigned long estimatedContentLength = getCurrentBitrateEstimatedSegmentSizeBytes();
            if (estimatedContentLength > amountTransferred) {
                remainingContent = estimatedContentLength - amountTransferred;
                haveRemainingContent = true;
                LOG_LOW("No content length, estimated "
                        + porting::lexical_cast<porting::string>(estimatedContentLength) + " bytes from current bitrate and duration");
            } else {
                LOG_LOW("No content length, no early timeout, estimation is less than amount received, received "
                        + porting::lexical_cast<porting::string>(amountTransferred) + " bytes but estimated "
                        + porting::lexical_cast<porting::string>(estimatedContentLength) + " bytes from current bitrate and duration");
            }
        } else {
            LOG_LOW("No chunk duration, no early timeout");
        }
    } else {
        remainingContent = contentLength - amountTransferred;
        haveRemainingContent = true;
    }

    if (!timeoutRequired && haveRemainingContent) {

        // Our calculations relate to how much content remains to be downloaded
        porting::int64_t estimatedTimeRemainingMs = 0;

        BitsPerSecond estimatedTransferRate = getAverageTransferRate();
        if (estimatedTransferRate) {
            estimatedTimeRemainingMs = remainingContent * BITS_IN_BYTE * MILLISECONDS_IN_SECOND / estimatedTransferRate;
            LOG_LOW("Evaluating early timeout from content length: average rate is " +
                porting::lexical_cast<porting::string>(estimatedTransferRate) + "b/s, ETA of chunk is " +
                porting::lexical_cast<porting::string>(estimatedTimeRemainingMs) + "ms, time until buffer is empty is " +
            porting::lexical_cast<porting::string>(getBufferDuration()));
        } else {
            // Assume a pessimistic 1bps since we have no average bitrate.
            estimatedTimeRemainingMs = remainingContent * BITS_IN_BYTE * MILLISECONDS_IN_SECOND;
        }

        m_moreAccurateDurationMs = calculateDurationMs(getContentBitrate(m_currentBandwidth->getLabelledBitrate()), contentLength);

        timeoutRequired =
            (timeoutCheckLowerBitrate && shouldTimeoutEarlyToAvoidStarvation(elapsedTransferTime, totalTimeout, estimatedTransferRate, saturating_cast<DurationMs>(estimatedTimeRemainingMs))) ||
            (timeoutAttemptHigherBitrate && shouldTimeoutEarlyToUseHigherSubchannel(estimatedTransferRate, segmentCount));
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
    } else if (m_estimatedChunkDurationMsIsPrescribed) {
        LOG_LOW("Using prescribed chunk duration of " + porting::lexical_cast<porting::string>(durationMs) + "ms for bitrate calculations.");

        LOG_LOW(
            "Content-length was " + porting::lexical_cast<porting::string>(contentLength) +
            ". Would have used chunk duration of " + porting::lexical_cast<porting::string>(
                multiplyThenDivide64Bit(contentLength * BITS_IN_BYTE, 1 * MILLISECONDS_IN_SECOND, bitrateBitsPerSecond)
            ) + "ms for bitrate " + porting::lexical_cast<porting::string>(bitrateBitsPerSecond));
    } else {
        durationMs = static_cast<DurationMs>(multiplyThenDivide64Bit(contentLength * BITS_IN_BYTE, 1 * MILLISECONDS_IN_SECOND, bitrateBitsPerSecond));
        LOG_LOW(
            "Content-length was " + porting::lexical_cast<porting::string>(contentLength) +
            ".  Calculated more accurate chunk duration of " + porting::lexical_cast<porting::string>(durationMs) +
            "ms for bitrate " + porting::lexical_cast<porting::string>(bitrateBitsPerSecond));
    }
    return durationMs;
}

void BandwidthPolicy::setTimeoutGoingLower() {
    m_timeoutReason = TIMEOUT_GO_TO_LOWER_BW;
    // reset PANDA algorithm so we get back to good state faster
    if (m_pandaAlgorithm.get() != NULL) {
        m_pandaAlgorithm->reset();
    }
}

bool BandwidthPolicy::shouldTimeoutEarlyToAvoidStarvation(const DurationMs elapsedTransferTime, const DurationMs totalTimeout, const BitsPerSecond estimatedTransferRate, const DurationMs estimatedTimeRemainingMs) {
    bool timeoutRequired = false;

    DurationMs timeWeNeedToCompleteByMs;
    {
        porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
        timeWeNeedToCompleteByMs = getBufferDuration(); // todo leaving this 'as is', but its a bit aggressive! Seems like even a small cusion (10% seg dur?) would be better
    }

    // If we are going to underflow...
    if (estimatedTimeRemainingMs > timeWeNeedToCompleteByMs) {
        // If we are not already on the lowest subchannel
        // And we know that a lower subchannel can complete in time
        const DurationMs timeToDownloadOnLowest = estimateChunkDownloadTimeMs(getContentBitrate(m_channelBandwidths.begin()->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate);

        LOG_MESSAGE("Need to complete in " + porting::lexical_cast<porting::string>(timeWeNeedToCompleteByMs) +
            "ms, lowest can complete in " + porting::lexical_cast<porting::string>(timeToDownloadOnLowest) +
            "ms but current will take " + porting::lexical_cast<porting::string>(estimatedTimeRemainingMs) + "ms."
            " (based on download timeout: " + porting::lexical_cast<porting::string>(getDownloadTimeout()) +
            "ms, elapsed transfer time: " + porting::lexical_cast<porting::string>(elapsedTransferTime) + "ms)");

        if (!isLowestBitrate() && timeToDownloadOnLowest < estimatedTimeRemainingMs) {
            LOG_MESSAGE("Triggering timeout as another subchannel can complete in time, but the current one cannot");
            timeoutRequired = true;
            m_wasEarlyTimeout = true;
        } else if (timeWeNeedToCompleteByMs <= 0 && elapsedTransferTime >= totalTimeout && !isLowestBitrate()) {
            timeoutRequired = true;
            LOG_MESSAGE("Total timeout elapsed. Triggering timeout.");
        } else {
            static const DurationMs minimumRequestDurationForCancellation = 10000;
            DurationMs chunkDuration = 0;
            {
                porting::mutex::scoped_lock observedChunkDurationsLock(m_observedChunkDurationsMutex);
                chunkDuration = m_observedChunkDurationsMs.mostRecent(static_cast<DurationMs>(m_moreAccurateDurationMs));
            }
            if (!isLowestBitrate()
                && elapsedTransferTime > minimumRequestDurationForCancellation
                && elapsedTransferTime > chunkDuration * 2) {
                timeoutRequired = true;
                LOG_MESSAGE("Triggering timeout for long-running transfer after: " + porting::lexical_cast<porting::string>(elapsedTransferTime) + " ms");
            } else {
                LOG_WARNING("Might time out but no other subchannel is suitable, so may as well continue");
            }
        }
    }

    if (timeoutRequired) {
        setTimeoutGoingLower();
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
            BitsPerSecond currentChoiceBps = getContentBitrate(m_currentBandwidth->getLabelledBitrate());
            ++subchan;

            DurationMs estNewSubchanDlTimeMs = estimateChunkDownloadTimeMs(getContentBitrate(subchan->getLabelledBitrate()), m_moreAccurateDurationMs, estimatedTransferRate);
            DurationMs buffDuration = getBufferDuration();
            if (subchannelAcceptableForEstimatedTransferRate(buffDuration - m_targetBufferLevel - getFirstBurstGuardMs(), estNewSubchanDlTimeMs, currentChoiceBps, estimatedTransferRate)) {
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
    for (SubChannels::iterator iter = m_channelBandwidths.begin();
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
    for (SubChannels::const_iterator iter = m_channelBandwidths.begin();
        iter != m_channelBandwidths.end() && accurateBitrate == 0;
        ++iter) {

        if(iter->getLabelledBitrate() == labelledBitrate) {
            using namespace abr::porting;
            accurateBitrate = max(iter->getObservedBitrate(), iter->getLabelledBitrateAsbps());
        }
    }

    return accurateBitrate;
}

struct Sorter {
    bool operator()(const SubChannel &l, const SubChannel &r) {
        return l.getLabelledBitrateAsbps() < r.getLabelledBitrateAsbps();
    }
};
void BandwidthPolicy::sortSubchannels() {
    Sorter sorter;
    porting::sort(m_channelBandwidths.begin(), m_channelBandwidths.end(), sorter);
}

void BandwidthPolicy::setSubchannelBitrates(const porting::vector<ABR_SUBCHANNEL_DETAIL> &source, bool needsSeperateMetadata) {
    porting::recursive_mutex::scoped_lock lock(m_observeredContentBitrateMutex);

    m_channelBandwidths.clear();

    bool firstBitrate = true;
    for (porting::vector<ABR_SUBCHANNEL_DETAIL>::const_iterator iter = source.begin(); iter != source.end(); ++iter) {
        if((iter->_canBeSelected & USE_SUBCHANNEL) == USE_SUBCHANNEL) {
            porting::string bitrateLabel = Label::fromBitrate(*iter);
            int horizontalRes = iter->_horizontalRes;
            int verticalRes = iter->_verticalRes;
            SubChannel subchan(bitrateLabel,horizontalRes,verticalRes, needsSeperateMetadata, firstBitrate);
            m_channelBandwidths.push_back(subchan);
            if (firstBitrate) {
                m_firstSubchannelLabel = bitrateLabel;
            }
            firstBitrate = false;
        }
    }

    if(m_channelBandwidths.empty()) {
        LOG_ERROR("Pointer file contains no usable sub-channels!");
    }

    // Sort the subchannels so that they are in order from the lowest to the highest.
    sortSubchannels();

    // reset metadata info as we may no longer have it.
    m_metadataInfo = metadataInfo();

    // This is sufficient, as the getSubchannel Call will override this anyway.
    if (m_sessionConfig._behaviourWithoutObservedThroughput == ABR_CHOOSE_FIRST_BITRATE) {
        chooseFirstBitrate();
    } else { // must be ABR_DROP_TO_LOWEST_BITRATE
        dropToLowest();
    }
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


ABR_SERIALISE_SESSION_RETURNS BandwidthPolicy::serializeSessionStatus(char* buffer, int* bufferLength){
    static const int amountToSerialise = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
    ABR_SERIALISE_SESSION_RETURNS result = ABR_SERIALISE_SESSION_SUCCESS;
    if(buffer != NULL && bufferLength != NULL) {
        if(*bufferLength >= amountToSerialise) {
            porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);

            ABR_SERIALISE_SESSION_TYPE sessionType = ABR_SERIALISE_SESSION_TYPE_HLS;
            abr_uint32_t state = static_cast<abr_uint32_t>(static_cast<SelectionState>(m_bandwidthPolicyState));
            BitsPerSecond bps = m_observedThroughput.getAverage();

            memcpy(buffer, &sessionType, sizeof(ABR_SERIALISE_SESSION_TYPE));
            memcpy(buffer + sizeof(ABR_SERIALISE_SESSION_TYPE), &state, sizeof(abr_uint32_t));
            memcpy(buffer + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &bps, sizeof(BitsPerSecond));
        } else {
            //not enough space provided, so just tell the host how much is needed
            result = ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
        }
    } else {
        result = ABR_SERIALISE_SESSION_FAILED;
    }
    //Even if no buffer was specified but the length was assume the host wants to find out how many bytes to store
    //so it can allocate exactly the right amount of space. Essentially, it's always correct to populate the
    //amount if the host specified a buffer length parameter!
    if(bufferLength != NULL) {
        *bufferLength = amountToSerialise;
    }
    return result;
}

ABR_SERIALISE_SESSION_RETURNS BandwidthPolicy::restoreSessionStatus(const char * buffer, const int* bufferLength) {
    ABR_SERIALISE_SESSION_RETURNS result = ABR_SERIALISE_SESSION_SUCCESS;
    BitsPerSecond bps;

    if (buffer != NULL && bufferLength != NULL) {
        // First, let's check that the data was created for the right type of session
        if (static_cast<unsigned int>(*bufferLength) >= sizeof(ABR_SERIALISE_SESSION_TYPE)) {
            ABR_SERIALISE_SESSION_TYPE sessionType;
            memcpy(&sessionType, buffer, sizeof(ABR_SERIALISE_SESSION_TYPE));

            if (sessionType == ABR_SERIALISE_SESSION_TYPE_HLS) {
                if (*bufferLength >= BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE) {
                    porting::recursive_mutex::scoped_lock lock(m_policyAndRatesMutex);
                    SelectionState new_state;
                    memcpy(&new_state, buffer + sizeof(ABR_SERIALISE_SESSION_TYPE), sizeof(SelectionState));
                    LOG_MESSAGE("Persisted state is " + porting::lexical_cast<porting::string>(new_state));

                    memcpy(&bps, buffer + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(SelectionState), sizeof(BitsPerSecond));

                    // If there is no transfer rates history then move to InitialTune state.
                    // Otherwise use the channel change logic.

                    // Keeping consistant with previous behaviour: 3 segments for tune, 5 for channel change before normal playback
                    if (bps == 0) {
                        m_maxSegmentsToFinishTransition = 3;
                    } else {
                        m_maxSegmentsToFinishTransition = 5;
                    }

                    m_observedThroughput.clear();
                    m_observedThroughput.add(bps);
                    LOG_PROD_MILESTONE("Restoring serialized BR  = " + porting::lexical_cast<porting::string>(bps));
                } else {
                    result = ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
                }
            } else {
                result = ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE;
            }
        } else {
            result = ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE;
        }
    } else {
        result = ABR_SERIALISE_SESSION_FAILED;
    }

    if (result == ABR_SERIALISE_SESSION_SUCCESS && m_notifyStatsReportNeeded.get()) {
        (*m_notifyStatsReportNeeded)(bps);
    }
    return result;
}

void BandwidthPolicy::setIsUnpaced(bool isUnpaced) {
    m_isUnpaced = isUnpaced;
}

void BandwidthPolicy::notifyIndexSize(int size) {
    m_metadataInfo._indexSize = porting::max(size, static_cast<int>(m_metadataInfo._indexSize));
}
void BandwidthPolicy::notifyInitSize(int size) {
    m_metadataInfo._initSize = porting::max(size, static_cast<int>(m_metadataInfo._initSize));
}

DurationMs BandwidthPolicy::getExpectedDownloadTimeForBytes(int byteCount, BitsPerSecond averageTransferRate) {
    DurationMs time = getExpectedLatencyImpact();
    const BitsPerSecond rateForUse = porting::max(static_cast<BitsPerSecond>(1), averageTransferRate);
    time += static_cast<DurationMs>(byteCount * BITS_IN_BYTE * MILLISECONDS_IN_SECOND / rateForUse);
    return time;
}

void BandwidthPolicy::setFirstBitrateBad() {
    m_firstBitrateIsBad = true;
}

void BandwidthPolicy::setFirstBitrateOk() {
    m_firstBitrateIsBad = false;
}

porting::string BandwidthPolicy::getFirstSubchannelLabel() {
    return m_firstSubchannelLabel;
}

void BandwidthPolicy::notifyUnderflow() {
    LOG_MESSAGE("We have underflowed, moving to underflow pre flight");
    // BRAND NEW INFORMATION! This will change behaviour in this US, which wasn't initially part of the plan, delay calling for now?! :/

    m_selectionCriteria = &m_sessionConfig._selection._underflow;
    m_bandwidthPolicyState.transitionTo(ABR_SELECTION_STATE_PRE_FLIGHT);
}

void BandwidthPolicy::validateScenario(DurationMs tuneDistanceFromLive, const ABR_SELECTION_CRITERIA* criteria) const {
    DurationMs targetBufferLevel = porting::max(static_cast<DurationMs>(m_selectionCriteria->_minContentBufferedMs), getEstimatedSegmentDuration() * 2);

    checkisGreaterOrEqual(tuneDistanceFromLive, targetBufferLevel,
        "Target buffer level is larger than distance from live, this will seriously impact bitrate selection");
}

DurationMs BandwidthPolicy::notifyDistanceFromLiveForValidation(DurationMs tuneDistanceFromLive) const {
    validateScenario(tuneDistanceFromLive, &m_sessionConfig._selection._tune);
    validateScenario(tuneDistanceFromLive, &m_sessionConfig._selection._seek);
    validateScenario(tuneDistanceFromLive, &m_sessionConfig._selection._underflow);

    // need to take action (go further from live) if any of these fail, so return the largest of the 4 values.
    return porting::max(tuneDistanceFromLive,
        static_cast<DurationMs>(porting::max(m_sessionConfig._selection._underflow._minContentBufferedMs,
                                porting::max(m_sessionConfig._selection._tune._minContentBufferedMs,
                                             m_sessionConfig._selection._seek._minContentBufferedMs))));

}


} // namespace abr // LCOV_EXCL_LINE
