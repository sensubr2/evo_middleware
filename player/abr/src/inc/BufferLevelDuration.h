/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERLEVELDURATION_H
#define BUFFERLEVELDURATION_H

#include "AbrCommon.h"
#include "BufferRangeDuration.h"
#include "Primitive.h"
#include "BufferLevelBase.h"

namespace abr {

    /**
     * Class to manage a list of ranges and update the ranges based on displayed PTS values
     */
    class BufferLevelDuration : public BufferLevelBase
    {
    public:
        BufferLevelDuration(const ABR_STREAM_TYPE streamType, DelivererCallback& delivererCallback)
            : BufferLevelBase(streamType, delivererCallback) {}

        ~BufferLevelDuration() {}

        /// @see BufferLevelBase::insert
        void insert(porting::shared_ptr<BufferRangeBase> entry, bool discontinuity);

        /// @see BufferLevelBase::update
        bool update(AbsoluteTimeValue now, ABR_PTS_90_KHZ elapsedTime);

        /// @see BufferLevelBase::updateUnderflow
        bool updateUnderflow(AbsoluteTimeValue now);

        /// @see BufferLevelBase::enteringUnderflow
        bool enteringUnderflow(AbsoluteTimeValue now, ABR_PTS_90_KHZ elapsedTime);

        /// @see BufferLevelBase::clear
        void clear();

        /// @see BufferLevelBase::insertBufferRange
        void insertBufferRange(ABR_PTS_90_KHZ firstPts, DurationMs duration, ABR_CHUNK_TOKEN token,
            abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, bool discontinuity);

        void insertBufferRange(DurationMs duration, ABR_CHUNK_TOKEN token, abr_uint16_t streamId, bool discontinuity);

        bool trackExpiredRanges() const { return false; }
    };

} // namespace abr

#endif // BUFFERLEVELDURATION_H
