/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "TimeoutModel.h"

namespace abr {

    TimeoutModel::TimeoutModel(const AbsoluteTimeValue& startTime) : m_startTime(startTime), m_restartTime(startTime) {}

    bool TimeoutModel::dataReceived(const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes) {
        porting::mutex::scoped_lock lock(m_mutex);
        if(m_paused) { // safety-check for broken HTTP clients that forget to unpause the transfer before continuing
            const DurationMs pauseDuration = arrivedTime - m_pauseStartTime;
            m_pauseStartTime = arrivedTime;
            m_paused = false;
            m_pauseDuration += pauseDuration;
            // would it be better to assert that m_paused is false?
            LOG_ERROR("Got data while paused after " + porting::lexical_cast<porting::string>(pauseDuration) + "ms - auto-unpausing");
        }
        return internalDataReceived(lock, arrivedTime, receivedDataBytes);
    }
        
    bool TimeoutModel::internalDataReceived(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t receivedDataBytes) {
        m_totalSize += receivedDataBytes;
        return internalTimeout(lock, arrivedTime, m_totalSize, m_expectedDownloadSize);
    }
        
    bool TimeoutModel::internalRestartAndCheckTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t expectedDownloadSize) {
        m_restartTime = arrivedTime;
        m_pauseDuration = 0;
        m_pauseStartTime = arrivedTime;
        m_paused = false;
        m_expectedDownloadSize = expectedDownloadSize;
        m_totalSize = 0;
        return internalTimeout(lock, arrivedTime, 0, expectedDownloadSize);
    }

    DurationMs TimeoutModel::internalElapsed(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) {
        return arrivedTime - m_restartTime;
    }
    DurationMs TimeoutModel::internalElapsedWithoutPause(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) {
        return (arrivedTime - m_restartTime) - m_pauseDuration;
    }

    void TimeoutModel::requestPaused(const AbsoluteTimeValue& arrivedTime) {
        porting::mutex::scoped_lock lock(m_mutex);
        if (!m_paused) {
            m_pauseStartTime = arrivedTime;
            m_paused = true;
        }
    }
    DurationMs TimeoutModel::requestContinuing(const AbsoluteTimeValue& arrivedTime) {
        porting::mutex::scoped_lock lock(m_mutex);
        const DurationMs pauseDuration = (m_paused) ? (arrivedTime - m_pauseStartTime) : 0;
        if (m_paused) {
            m_pauseStartTime = arrivedTime;
            m_paused = false;
            m_pauseDuration += pauseDuration;
        }
        return pauseDuration;
    }

} // namespace abr // LCOV_EXCL_LINE

