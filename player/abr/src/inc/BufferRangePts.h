/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERRANGEPTS_H
#define BUFFERRANGEPTS_H

#include "AbrCommon.h"
#include "PCR.h"
#include "BufferLevelBase.h"

namespace abr {
    /**
     * Represents a continguous time range, based on Start time and duration
     * Can also represent a missing data range
     */
    class BufferRangePts : public BufferRangeBase
    {
        iso13818_1::PCR m_firstPts;
        iso13818_1::PCR m_firstPtsOriginal;
        DurationMs m_duration;
        DurationMs m_durationOriginal;
    public:
        /**
         * Constructs a new time range
         * @param pts_ First PTS in the range
         * @param duration_ Duration of the range
         * @param token_ Chunk token corresponding to this range
         * @param streamId the stream ID
         * @param segmentId_ the segment ID
         * @param label_ the labelled bitrate
         */
        BufferRangePts(const iso13818_1::PCR& pts_, DurationMs duration_, ABR_CHUNK_TOKEN token_,
            abr_uint16_t streamId_, unsigned long segmentId_, const porting::string& label_)
            : BufferRangeBase(token_, streamId_, segmentId_, label_)
            , m_firstPts(pts_)
            , m_firstPtsOriginal(pts_)
            , m_duration(duration_)
            , m_durationOriginal(duration_)
        {}

        /**
         * Constructs a new missing data range
         * @param duration_ Duration of the range
         * @param streamId the stream ID
         */
        BufferRangePts(DurationMs duration_, abr_uint16_t streamId_)
            : BufferRangeBase(InvalidChunkToken, streamId_)
            , m_firstPts()
            , m_firstPtsOriginal()
            , m_duration(duration_)
            , m_durationOriginal(duration_)
        {}

        /**
         * Copy constructor
         * @param o Other BufferRange object to copy from
         */
        BufferRangePts(const BufferRangePts& o)
            : BufferRangeBase(o)
            , m_firstPts(o.m_firstPts)
            , m_firstPtsOriginal(o.m_firstPtsOriginal)
            , m_duration(o.m_duration)
            , m_durationOriginal(o.m_durationOriginal)
        {}

        ~BufferRangePts() {}

        /**
         * Assignment operator
         * @param o Other BufferRange object to copy from
         */
        BufferRangePts& operator=(const BufferRangePts& o) {
            m_missing = o.m_missing;
            m_firstPts = o.m_firstPts;
            m_firstPtsOriginal = o.m_firstPtsOriginal;
            m_duration = o.m_duration;
            m_durationOriginal = o.m_durationOriginal;
            m_token = o.m_token;
            m_streamId = o.m_streamId;
            m_segmentId = o.m_segmentId;
            m_label = o.m_label;
            return *this;
        }

        /// @see BufferRangeBase::startOfRange
        const iso13818_1::PCR startOfRange() const { return m_firstPts; }

        /// @see BufferRangeBase::endOfRange
        iso13818_1::PCR endOfRange() const { return m_firstPts + iso13818_1::PCR().fromMilliseconds(m_duration); }

        /// @see BufferRangeBase::duration
        DurationMs duration() const;

        /// @see BufferRangeBase::addDuration
        void addDuration(const DurationMs& duration_);

        /// @see BufferRangeBase::contains
        bool contains(const iso13818_1::PCR& pts, bool inclusiveRangeCheck = false) const;

        /// @see BufferRangeBase::containedOriginally
        bool containedOriginally(const iso13818_1::PCR& pts) const;

        /// @see BufferRangeBase::distance
        DurationMs distance(const iso13818_1::PCR& pts) const;

        /// @see BufferRangeBase::adjust
        bool adjust(const iso13818_1::PCR& newPts);

        /// @see BufferRangeBase::adjust
        bool adjust(const iso13818_1::PCR& newPts, DurationMs removeDuration, DurationMs& leftover);

        /// @see BufferRangeBase::updateStartTime
        void updateStartTime(const iso13818_1::PCR& newPts);

        /// @see BufferRangeBase::updateStartTimeToOriginal
        void updateStartTimeToOriginal();

    };

} // namespace abr

#endif // BUFFERRANGEPTS_H
