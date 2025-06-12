/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TIMEOUTMODEL_H
#define TIMEOUTMODEL_H

#include "AbrCommon.h"
#include "MemoryManagement.h"
#include "SystemCounter.h"

namespace abr {
    /// Base class for calculating timeouts during transfers
    class TimeoutModel : public Allocatable
    {
    protected:
        mutable porting::mutex m_mutex;

        /// Timer to use for measuring elapsed time
        const AbsoluteTimeValue m_startTime;
        /// Timer used when headers are received (eg without initial request latency)
        AbsoluteTimeValue m_restartTime;

        /// Expected download size, based on requested size or content length header
        Primitive<porting::uint64_t> m_expectedDownloadSize;
        /// Total data downloaded so far
        Primitive<porting::uint64_t> m_totalSize;

        /// Flag set to true when the HttpClient tells us the transfer is paused due to lack of memory space
        Primitive<bool> m_paused;
        /// Timestamp to measure from to calculate elapsed time of the current pause in transfer
        Primitive<AbsoluteTimeValue> m_pauseStartTime;
        /// Total accumulated pauses for this transfer, this time does not count in the transfer rate calculations
        Primitive<DurationMs> m_pauseDuration;
        /// Flag to indicate that data has started to be received
        Primitive<DurationMs> m_headersReceived;

        // Virtual functions called with lock held
    protected:

        virtual bool internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) = 0;
        virtual DurationMs internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) = 0;

        virtual bool internalRestartAndCheckTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t expectedDownloadSize);
        virtual bool internalDataReceived(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes);
        virtual BitsPerSecond internalTransferComplete(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, DurationMs latency) {
            return 0;
        }

        DurationMs internalElapsed(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime);
        DurationMs internalElapsedWithoutPause(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime);

    public:
        TimeoutModel(const AbsoluteTimeValue& startTime);
        virtual ~TimeoutModel() {}

        /**
         * Called whenever data arrives, used to calculate network transfer rate
         * @param arrivedTime Time data arrived
         * @param receivedDataBytes Number of bytes to add to data downloaded
         * @returns true if the transfer should timeout
         */
        bool dataReceived(const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes);

        /**
         * Called when the transfer completes, calculates final transfer rate
         * @param arrivedTime Time data arrived
         * @param totalDownloadedSize Total amount received
         * @returns measured network bandwidth
         */
        BitsPerSecond transferComplete(const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, DurationMs latency) {
            porting::mutex::scoped_lock lock(m_mutex);
            return internalTransferComplete(lock, arrivedTime, totalDownloadedSize, latency);
        }

        /**
         * @returns true if the transfer should be stopped due to a timeout
         * @param[in] arrivedTime is the arrived time
         * @param[in] totalDownloadedSize is the downloaded size until now
         * @param[in] expectedDownloadSize is the expected downloaded size given from http headers
         */
        bool timeout(const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) {
            porting::mutex::scoped_lock lock(m_mutex);
            return internalTimeout(lock, arrivedTime, totalDownloadedSize, expectedDownloadSize);
        }

        /**
         * Restarts the starting point when the http headers are received
         * @param[in] arrivedTime is the arrived time
         * @param[in] expectedDownloadSize is the expected downloaded size given from http headers
         * @returns true if the transfer should be stopped due to a timeout
         */
        bool restartAndCheckTimeout(const AbsoluteTimeValue& arrivedTime, const porting::uint64_t expectedDownloadSize) {
            porting::mutex::scoped_lock lock(m_mutex);
            m_headersReceived = true;
            return internalRestartAndCheckTimeout(lock, arrivedTime, expectedDownloadSize);
        }

        /// @returns predicted number of milliseconds until timeout will be raised
        DurationMs timeUntilTimeout(const AbsoluteTimeValue& arrivedTime) {
            porting::mutex::scoped_lock lock(m_mutex);
            return internalTimeUntilTimeout(lock, arrivedTime);
        }

        /// @returns elapsed number of milliseconds from start time until arrivedTime
        DurationMs elapsed(const AbsoluteTimeValue& arrivedTime) {
            porting::mutex::scoped_lock lock(m_mutex);
            return internalElapsed(lock, arrivedTime);
        }

        /**
         * Informs TimeoutModel that the request is paused for non-network reasons
         * Time spent paused is not used in network bandwidth calculations
         * @param arrivedTime time pause starts
         */
        void requestPaused(const AbsoluteTimeValue& arrivedTime);

        /**
         * Informs TimeoutModel that the request is unpaused
         * Time spent paused is not used in network bandwidth calculations
         * @param arrivedTime time pause ends
         * @returns number of milliseconds spent paused this time
         */
        DurationMs requestContinuing(const AbsoluteTimeValue& arrivedTime);

        /// @returns true if the request is currently paused
        bool isRequestPaused() const {
            porting::mutex::scoped_lock lock(m_mutex);
            return m_paused;
        }
    };
}

#endif // TIMEOUTMODEL_H
