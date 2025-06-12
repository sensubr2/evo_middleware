/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERLEVELPTS_H
#define BUFFERLEVELPTS_H

#include "AbrCommon.h"
#include "BufferRangePts.h"
#include "Primitive.h"
#include "BufferLevelBase.h"

namespace abr {

    /**
     * Class to manage a list of ranges and update the ranges based on displayed PTS values
     */
    class BufferLevelPts : public BufferLevelBase
    {
        friend class BufferManagerTest;

        iso13818_1::PCR m_lastPts;
        iso13818_1::PCR m_ptsOffset;
        Primitive<bool> m_reportedMidSegmentDiscontinuity;

        /**
         * Adjusts range to start at displayedPts
         * precondition: displayedPts must be contained within the internal buffer range
         * @param displayedPts PTS value within range that has been displayed
         * @returns true if range is now at missing data
         */
        bool updateRangeToDisplayedPts(const iso13818_1::PCR& displayedPts);

        /**
         * Removes the first buffer range unconditionally
         * @returns true if range is now at missing data
         */
        bool removeFirstBufferRange();

        /**
         * Helper function that logs the buffer ranges to help debug issues with the buffer level
         * optionally provide a prefix to add to the range logs also filter range matching a specific token
         * The options are primarily for debug.
         * @param prefix A prefix to add to the ranges being logged so the
         *               log will look like "<prefix> [VIDEO] Buffer[....".
         * @param onlyToken A chunk token to use as an exclusive filter on the
         *                  ranges, -1 (default) does not filter the ranges.
         */
        void logBufferRange(porting::string prefix="", ABR_CHUNK_TOKEN onlyToken=-1) const;

        porting::string logBuffer(const BufferRangeBase* b) const;

        /**
         * Helper function to check whether an incoming PTS is within a range or not. If the primary check failss
         * then a secondary check is done but with few additional conditions.
         * @param first index of buffer range to be used for checking
         * @param second index of buffer to range be used for checking
         * @param ptsToCheck PTS value to be checked.
         * @returns true if PTS is within range.
         */
        bool checkPtsInRange(size_t first, size_t second, const iso13818_1::PCR& ptsToCheck);
    public:
        BufferLevelPts(const ABR_STREAM_TYPE streamType, DelivererCallback& delivererCallback)
            : BufferLevelBase(streamType, delivererCallback)
            , m_ptsOffset(iso13818_1::PCR(0)) {}

        ~BufferLevelPts() {}

        /// @see BufferLevelBase::insert
        void insert(porting::shared_ptr<BufferRangeBase> entry, bool discontinuity);

        /// @see BufferLevelBase::update
        bool update(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts);

        /// @see BufferLevelBase::updateUnderflow
        bool updateUnderflow(AbsoluteTimeValue now);

        /// @see BufferLevelBase::enteringUnderflow
        bool enteringUnderflow(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts);

        /// @see BufferLevelBase::clear
        void clear();

        /// @see BufferLevelBase::removeToken
        void removeToken(ABR_CHUNK_TOKEN token);

        /// @see BufferLevelBase::insertBufferRange
        void insertBufferRange(ABR_PTS_90_KHZ firstPts, DurationMs duration, ABR_CHUNK_TOKEN token,
            abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, bool discontinuity);

        /// @see BufferLevelBase::insertBufferRange
        void insertBufferRange(DurationMs duration, ABR_CHUNK_TOKEN token, abr_uint16_t streamId, bool discontinuity);

        bool trackExpiredRanges() const { return true; }
    };

} // namespace abr

#endif // BUFFERLEVELPTS_H
