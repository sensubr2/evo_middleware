/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "FixedTimeoutModel.h"

namespace abr {

    FixedTimeoutModel::FixedTimeoutModel(const AbsoluteTimeValue& startTime, DurationMs timeoutValue)
        : TimeoutModel(startTime)
        , m_timeout(timeoutValue)
    {}

    bool FixedTimeoutModel::internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize) {
        return internalElapsedWithoutPause(lock, arrivedTime) >= m_timeout;
    }
    DurationMs FixedTimeoutModel::internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime) {
        return m_timeout - internalElapsedWithoutPause(lock, arrivedTime);
    }

} // namespace abr // LCOV_EXCL_LINE
