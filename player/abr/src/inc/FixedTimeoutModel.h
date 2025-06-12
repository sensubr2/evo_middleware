/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FIXEDTIMEOUTMODEL_H
#define FIXEDTIMEOUTMODEL_H

#include "TimeoutModel.h"

namespace abr {

    class FixedTimeoutModel : public TimeoutModel
    {
    private:
        DurationMs m_timeout;
    protected:
        virtual bool internalTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime, const porting::uint64_t totalDownloadedSize, const porting::uint64_t expectedDownloadSize);
        virtual DurationMs internalTimeUntilTimeout(porting::mutex::scoped_lock& lock, const AbsoluteTimeValue& arrivedTime);

    public:
        FixedTimeoutModel(const AbsoluteTimeValue& startTime, DurationMs timeoutValue);
    };

}

#endif // FIXEDTIMEOUTMODEL_H
