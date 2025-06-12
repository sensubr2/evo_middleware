/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERRANGEDURATION_H
#define BUFFERRANGEDURATION_H

#include "AbrCommon.h"
#include "PCR.h"
#include "BufferLevelBase.h"

namespace abr {
    /**
     * Represents a continguous time range, based on Start time and elapsed time
     * Can also represent a missing data range
     */
    class BufferRangeDuration : public BufferRangeBase
    {
        // The elapsed time since the start of range
        DurationMs m_elapsedTime;
    public:
        /**
         * Constructs a new time range
         * @param elapsedTime_ Elapsed time since the start of the range
         * @param token_ Chunk token corresponding to this range
         * @param streamId the stream ID
         * @param segmentId_ the segment ID
         * @param label_ the labelled bitrate
         */
        BufferRangeDuration(DurationMs elapsedTime_, ABR_CHUNK_TOKEN token_,
            abr_uint16_t streamId_, unsigned long segmentId_, const porting::string& label_)
            : BufferRangeBase(token_, streamId_, segmentId_, label_)
            , m_elapsedTime(elapsedTime_)
        {}

        /**
         * Constructs a new missing data range
         * @param elapsedTime_ Elapsed time since the start of the range
         * @param streamId the stream ID
         */
        BufferRangeDuration(DurationMs elapsedTime_, ABR_CHUNK_TOKEN token_, abr_uint16_t streamId_)
            : BufferRangeBase(token_, streamId_)
            , m_elapsedTime(elapsedTime_)
        {}

        /**
         * Copy constructor
         * @param o Other BufferRangeDuration object to copy from
         */
        BufferRangeDuration(const BufferRangeDuration& o)
            : BufferRangeBase(o)
            , m_elapsedTime(o.m_elapsedTime)
        {}

        ~BufferRangeDuration() {}

        /**
         * Assignment operator
         * @param o Other BufferRangeDuration object to copy from
         */
        BufferRangeDuration& operator=(const BufferRangeDuration& o) {
            m_missing = o.m_missing;
            m_elapsedTime = o.m_elapsedTime;
            m_token = o.m_token;
            m_streamId = o.m_streamId;
            m_segmentId = o.m_segmentId;
            m_label = o.m_label;
            return *this;
        }

        /// @see BufferRangeBase::duration
        DurationMs duration() const;

        /// @see BufferRangeBase::addDuration
        void addDuration(const DurationMs& duration_);

        /// @see BufferRangeBase::contains
        bool contains(const DurationMs& elapsedTime) const;

        /// @see BufferRangeBase::adjust
        bool adjust(DurationMs removeDuration, DurationMs& leftover);

        /// @see BufferRangeBase::adjust
        bool adjust(DurationMs removeDuration);

    };

} // namespace abr

#endif // BUFFERRANGEDURATION_H
