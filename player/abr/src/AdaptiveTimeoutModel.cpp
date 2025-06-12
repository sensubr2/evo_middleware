/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AdaptiveTimeoutModel.h"
#include "Casts.h"

namespace abr {

    AdaptiveTimeoutModel::AdaptiveTimeoutModel(const AbsoluteTimeValue& startTime,
                                               TimeoutPolicy& timeoutPolicy,
                                               const porting::shared_ptr<SegmentCount>& segmentCount,
                                               const DurationMs& minimumGapBetweenRateUpdatesMs,
                                               ConsumerStatusCallback* statusCallback)

        : TimeoutModel(startTime)
        , m_timeoutPolicy(timeoutPolicy)
        , m_segmentCount(segmentCount)
        , m_timeout(1000)
        , m_statusCallback(statusCallback)
        , m_minimumGapBetweenRateUpdates(minimumGapBetweenRateUpdatesMs)
    {
        m_timeout = m_timeoutPolicy.getDownloadTimeout();
    }

    void AdaptiveTimeoutModel::startRateMeasurement(const AbsoluteTimeValue& arrivedTime) {
        m_rateMeasurementStart = arrivedTime;
        m_rateMeasurementDataSize = 0;
        m_rateMeasurementPauseDuration = m_pauseDuration;
    }

    bool AdaptiveTimeoutModel::rateMeasurementReady(const AbsoluteTimeValue& arrivedTime) {
        // Allow up to a second before the first rate measurement, in case there is a large latency. Afterwards, drop back to the normal 500ms
        return (getElapsedTime(arrivedTime) >= (m_headersReceived ? m_minimumGapBetweenRateUpdates : MILLISECONDS_IN_SECOND));
    }

    BitsPerSecond AdaptiveTimeoutModel::makeRateMeasurement(const AbsoluteTimeValue& arrivedTime) {
        m_rateMeasurementMade = true;
        // measure at least 1 bps as 0 bps is ignored by timeout calculations
        return porting::max<BitsPerSecond>(1, calculateBitrate(m_rateMeasurementDataSize, getElapsedTime(arrivedTime)));
    }

    DurationMs AdaptiveTimeoutModel::getElapsedTime(const AbsoluteTimeValue& arrivedTime) {
        // our granularity is 1ms, so if necessary round the elapsed time up to 1ms
        return porting::max<DurationMs>(1, (arrivedTime - m_rateMeasurementStart) - (m_pauseDuration - m_rateMeasurementPauseDuration));
    }

    bool AdaptiveTimeoutModel::internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) {
        // convert size values to TimeoutPolicy values, avoiding wrap-around, unlikely to reach limits since we can't download 4GB+
        const unsigned long currentSize = saturating_cast<unsigned long>(totalDownloadedSize);
        const unsigned long targetSize = saturating_cast<unsigned long>(expectedDownloadSize);
        const DurationMs elapsedTimeMs = internalElapsedWithoutPause(lock, arrivedTime);

        if (rateMeasurementReady(arrivedTime)) {
            const DurationMs elapsedWithoutPause = internalElapsedWithoutPause(lock, arrivedTime);
            const BitsPerSecond measuredTransferRateBps = makeRateMeasurement(arrivedTime);
            LOG_LOW("Timeout check transfer rate after " + porting::lexical_cast<porting::string>(elapsedWithoutPause) + "ms :"
                    + " rate (" + porting::lexical_cast<porting::string>(m_rateMeasurementDataSize) + "): " + porting::lexical_cast<porting::string>(measuredTransferRateBps));
            startRateMeasurement(arrivedTime);
            m_timeoutPolicy.setObservedTransferRate(measuredTransferRateBps, elapsedWithoutPause, m_statusCallback , -1);
        }

        m_timeout = m_timeoutPolicy.getUpdatedDownloadTimeout(elapsedTimeMs) + elapsedTimeMs;
        const bool res = m_timeoutPolicy.isTimeoutRequired(currentSize, elapsedTimeMs, targetSize, m_timeout, *m_segmentCount);
        if (res) {
            LOG_LOW("TimeoutPolicy said timeout with totalDownloadedSize=" + porting::lexical_cast<porting::string>(currentSize)
                    + " elapsedTimeMs=" + porting::lexical_cast<porting::string>(elapsedTimeMs)
                    + " expectedDownloadSize=" + porting::lexical_cast<porting::string>(targetSize)
                    + " m_timeout=" + porting::lexical_cast<porting::string>(m_timeout));
        }
        return res;
    }

    DurationMs AdaptiveTimeoutModel::internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) {
        return m_timeout - internalElapsedWithoutPause(lock, arrivedTime);
    }

    bool AdaptiveTimeoutModel::internalRestartAndCheckTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t expectedDownloadSize) {
        // called after response received from server
        m_expectedDownloadSize = expectedDownloadSize;
        m_totalSize = 0;
        m_rateMeasurementMade = false;
        startRateMeasurement(arrivedTime);
        return TimeoutModel::internalRestartAndCheckTimeout(lock, arrivedTime, expectedDownloadSize);
    }

    bool AdaptiveTimeoutModel::internalDataReceived(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes) {
        m_totalSize += receivedDataBytes;
        m_rateMeasurementDataSize += receivedDataBytes;
        return rateMeasurementReady(arrivedTime) ? internalTimeout(lock, arrivedTime, m_totalSize, m_expectedDownloadSize) : false;
    }

    BitsPerSecond AdaptiveTimeoutModel::internalTransferComplete(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, DurationMs latency) {

        // Subtract any time that we are paused for, since that doesn't change the transfer rate
        // Avoid divide by zero - So everything takes at least a ms
        const DurationMs totalElapsedTimeMs = porting::max<DurationMs>(1, internalElapsedWithoutPause(lock, arrivedTime) + latency);
        const BitsPerSecond overallTransferRateBps = calculateBitrate(m_totalSize, totalElapsedTimeMs);
        BitsPerSecond measuredThroughputBps = 0;
        if(canAccuratelyMeasureThroughput(arrivedTime)) {
            if (rateMeasurementReady(arrivedTime)) {
                measuredThroughputBps = makeRateMeasurement(arrivedTime);
                LOG_LOW("At end, transfer rate after " + porting::lexical_cast<porting::string>(totalElapsedTimeMs) + "ms :"
                        + " rate (" + porting::lexical_cast<porting::string>(m_rateMeasurementDataSize) + "): " + porting::lexical_cast<porting::string>(measuredThroughputBps));
                m_timeoutPolicy.setObservedTransferRate(measuredThroughputBps, totalElapsedTimeMs, m_statusCallback, latency, true);
            } else {
                measuredThroughputBps = calculateBitrate(m_totalSize, porting::max<DurationMs>(1, totalElapsedTimeMs - latency));
                LOG_LOW("Calculating overall rate at end = " + porting::lexical_cast<porting::string>(measuredThroughputBps));
                m_timeoutPolicy.setObservedTransferRate(measuredThroughputBps, totalElapsedTimeMs, m_statusCallback, latency, true);
            }
        } else {
            LOG_MILESTONE("Final transfer rate: Latency=" + porting::lexical_cast<porting::string>(latency)
                + ", Throughput Not calculated for this download due to size smaller than 1 MTU: "
                + porting::lexical_cast<porting::string>(m_totalSize) + "bytes, or transfer took <= 1ms");
        }

        if (measuredThroughputBps > 0 ) {
            LOG_MILESTONE("Final transfer rate: Latency=" + porting::lexical_cast<porting::string>(latency) + ", transfer time of "
                + porting::lexical_cast<porting::string>(getElapsedTime(arrivedTime)) + " Throughput="
                + porting::lexical_cast<porting::string>(measuredThroughputBps) + ", Meaning total transfer rate of "
                + porting::lexical_cast<porting::string>(overallTransferRateBps) + " for segment of "
                + porting::lexical_cast<porting::string>(m_totalSize) + "bytes");
        }
        startRateMeasurement(arrivedTime);

        return overallTransferRateBps;
    }

    bool AdaptiveTimeoutModel::canAccuratelyMeasureThroughput(const AbsoluteTimeValue& arrivedTime) {
        enum {wholeMTUSize = 1526};
        bool retVal = false;
        if (wholeMTUSize <= m_totalSize) {
            if (getElapsedTime(arrivedTime) > 1) {
                retVal = true;
            } else {
                LOG_LOW("Not using this data portion to calulate throughput as it arrived in <= 1ms");
            }
        } else {
            LOG_LOW("Not using this data portion to calculate throughput as it contains less than a single MTU");
        }
        return retVal;
    }

} // LCOV_EXCL_LINE
