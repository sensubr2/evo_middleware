/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ADAPTIVETIMEOUTMODEL_H
#define ADAPTIVETIMEOUTMODEL_H

#include "TimeoutModel.h"
#include "TimeoutPolicy.h"
#include "SegmentCount.h"

namespace abr {
    /// Implements dynamic timeout based on buffer levels and transfer rates
    class AdaptiveTimeoutModel : public TimeoutModel
    {
        TimeoutPolicy& m_timeoutPolicy;
        porting::shared_ptr<SegmentCount> m_segmentCount;
        DurationMs m_timeout;
        ConsumerStatusCallback *m_statusCallback;

        /// Time the current data block was started
        Primitive<AbsoluteTimeValue> m_rateMeasurementStart;
        /// Amount of data accumulated since the start of the current block
        Primitive<porting::uint64_t> m_rateMeasurementDataSize;
        /// Amount of time spent paused before the start of the current block, so it can be ignored
        Primitive<DurationMs> m_rateMeasurementPauseDuration;
        /// Flag to say if we made any rate measurements during this download
        Primitive<bool> m_rateMeasurementMade;

        /// We will make a new download rate measurement if this much time has elapsed
        DurationMs m_minimumGapBetweenRateUpdates;

        /**
         * Initialises the rate measurement logic
         * Rates will be calculated based on amount of data received until rateMeasurementReady returns true
         * @param arrivedTime timestamp to measure from
         */
        void startRateMeasurement(const AbsoluteTimeValue& arrivedTime);
        /**
         * @returns true if enough time has elapsed to make a new measurement
         * @param arrivedTime timestamp to use as "now"
         */
        bool rateMeasurementReady(const AbsoluteTimeValue& arrivedTime);
        /**
         * @returns bitrate measured since startRateMeasurement() was called, based on amount of data received
         * @param arrivedTime timestamp to use as "now"
         * @note Only call if rateMeasurementReady() returned true
         */
        BitsPerSecond makeRateMeasurement(const AbsoluteTimeValue& arrivedTime);

    protected:
        virtual bool internalDataReceived(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes);
        virtual BitsPerSecond internalTransferComplete(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, DurationMs latency);
        virtual bool internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize);
        virtual bool internalRestartAndCheckTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t expectedDownloadSize);
        virtual DurationMs internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime);
    private:
        bool canAccuratelyMeasureThroughput(const AbsoluteTimeValue& arrivedTime);
        DurationMs getElapsedTime(const AbsoluteTimeValue& arrivedTime);


    public:
        AdaptiveTimeoutModel(const AbsoluteTimeValue& startTime,
                             TimeoutPolicy& timeoutPolicy,
                             const porting::shared_ptr<SegmentCount>& segmentCount,
                             const DurationMs& minimumGapBetweenRateUpdatesMs,
                             ConsumerStatusCallback* statusCallback = NULL);

    };
}

#endif // ADAPTIVETIMEOUTMODEL_H
