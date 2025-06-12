/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERRANGEBASE_H
#define BUFFERRANGEBASE_H

#include "AbrCommon.h"
#include "PCR.h"

namespace abr {
    /**
     * Represents a continguous time range, based on Start time and duration
     * Can also represent a missing data range
     */
    class BufferRangeBase
    {
    protected:
        bool m_missing;
        ABR_CHUNK_TOKEN m_token;
        abr_uint16_t m_streamId;
        unsigned long m_segmentId;
        porting::string m_label;
    public:
        /**
         * Constructs a new time range
         * @param token_ Chunk token corresponding to this range
         * @param streamId_ the id of the stream
         * @param segmentId_ the segment ID
         * @param label_ the labelled bitrate
         */
        BufferRangeBase(ABR_CHUNK_TOKEN token_, abr_uint16_t streamId_, unsigned long segmentId_, const porting::string& label_)
            : m_missing(false)
            , m_token(token_)
            , m_streamId(streamId_)
            , m_segmentId(segmentId_)
            , m_label(label_)
        {}

        /**
         * Constructs a new missing data range
         * @param streamId_ Stream id
         */
        BufferRangeBase(ABR_CHUNK_TOKEN token_, abr_uint16_t streamId_)
            : m_missing(true)
            , m_token(token_)
            , m_streamId(streamId_)
            , m_segmentId(-1)
            , m_label()
        {}

        /**
         * Copy constructor
         * @param o Other BufferRangeBase object to copy from
         */
        BufferRangeBase(const BufferRangeBase& o)
            : m_missing(o.m_missing)
            , m_token(o.m_token)
            , m_streamId(o.m_streamId)
            , m_segmentId(o.m_segmentId)
            , m_label(o.m_label)
        {}

        virtual ~BufferRangeBase() {}

        /**
         * Assignment operator
         * @param o Other BufferRangeBase object to copy from
         */
        BufferRangeBase& operator=(const BufferRangeBase& o) {
            m_missing = o.m_missing;
            m_token = o.m_token;
            m_streamId = o.m_streamId;
            m_segmentId = o.m_segmentId;
            m_label = o.m_label;
            return *this;
        }

        /// @returns true if this is a missing data range
        bool isMissing() const { return m_missing; }

        /// @returns the token corresponding to this range
        ABR_CHUNK_TOKEN token() const { return m_token; }

        /// @returns the stream id corresponding to this range
        abr_uint16_t streamId() const { return m_streamId; }

        /// @returns the segment id corresponding to this range
        unsigned long segmentId() const { return m_segmentId; }

        /// @returns the label of this range
        const porting::string& label() const { return m_label; }

        /// @returns the duration of the range
        virtual DurationMs duration() const = 0;

        /// @return the start of the range
        virtual const iso13818_1::PCR startOfRange() const { return iso13818_1::PCR(); }

        /// @returns the end of the range
        virtual iso13818_1::PCR endOfRange() const { return iso13818_1::PCR(); }

        /**
         * For a time range, sees if a point lies within it
         * @param elapsedTime The elapsed time to check
         * @returns true if the elapsed time lies within the range
         */
        virtual bool contains(const DurationMs& elapsedTime) const { return false; }

        /**
         * @param removeDuration Subtracted from the current range duration
         * @param[out] leftover Extra amount removed, beyond the end of the range
         * @returns true if the range is now empty
         */
        virtual bool adjust(DurationMs removeDuration, DurationMs& leftover) { return true; }

        /**
         * @param removeDuration Subtracted from the current range duration
         * @returns true if the range is now empty
         */
        virtual bool adjust(DurationMs removeDuration) { return true; }

        /**
         * For a time range, sees if a point lies within it
         * @param pts PTS value to check
         * @param inclusiveRangeCheck determines if both ranges start and end needs to be checked or just the start.
         * @returns true if pts lies within the range
         */
        virtual bool contains(const iso13818_1::PCR& pts, bool inclusiveRangeCheck = false) const { return false; }

        /**
         * For a time range, sees if a point lies within it
         * Uses PTS values as originally created, ignoring calls to updateStartTime()
         * @param pts PTS value to check
         * @returns true if pts lies within the range
         */
        virtual bool containedOriginally(const iso13818_1::PCR& pts) const { return false; }

        /**
         * @param pts Sets a new start point for the range
         * @returns true if the range is now empty
         */
        virtual bool adjust(const iso13818_1::PCR& newPts) { return true; }

        /**
         * @param pts Sets a new start point for the range
         * @param removeDuration Subtracted from the current range duration
         * @param[out] leftover Extra amount removed, beyond the end of the range
         * @returns true if the range is now empty
         */
        virtual bool adjust(const iso13818_1::PCR& newPts, DurationMs removeDuration, DurationMs& leftover) { return true; }

        /**
         * @param duration_ Duration to append to the range duration
         */
        virtual void addDuration(const DurationMs& duration_) = 0;

        /**
         * @param pts PTS value to check
         * @returns time duration from start of range to PTS value
         */
        virtual DurationMs distance(const iso13818_1::PCR& pts) const { return 0; }

        /**
         * Updates the start time in PTS buffer ranges. Duration ranges have no start time so has no affect.
         * @param[in] the new PTS value
         */
        virtual void updateStartTime(const iso13818_1::PCR& newPts) {}
        /**
         * Updates the start time in PTS buffer ranges. Duration ranges have no start time so has no affect.
         * Reverts to the original value supplied before any call to updateStartTime()
         * Adjusted for any duration removed by adjust()
         */
        virtual void updateStartTimeToOriginal() {}

    };

} // namespace abr

#endif // BUFFERRANGEBASE_H
