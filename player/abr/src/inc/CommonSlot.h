/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMMONSLOT_H
#define COMMONSLOT_H

#include "AbrCommon.h"
#include "HttpHandleWrapper.h"
#include "DownloadableSegment.h"
#include "ContentCommonTypes.h"

namespace abr {

    /// List of possible stream types, to simplify code that does the same operation for each stream type
    static const porting::list<ABR_STREAM_TYPE> StreamTypeList = porting::list_of<ABR_STREAM_TYPE>(ABR_STREAM_VIDEO)(ABR_STREAM_AUDIO)(ABR_STREAM_SUBTITLE);

    /// Single segment that is stored in a delivery slot
    struct SlotEntry
    {
    private:
        DurationNanos m_durationNanos;
    public:
        virtual void setDurationMs(DurationMs durationMs) {
            m_durationNanos = DurationHelpers::Ms(durationMs);
        }
        virtual void setDurationNanos(DurationNanos durationNanos) {
            m_durationNanos = durationNanos;
        }
        virtual DurationMs getDurationInMs() const {
            return DurationHelpers::nanosToMillis(m_durationNanos);
        }
        virtual DurationNanos getDurationInNanos() const {
            return m_durationNanos;
        }

        porting::shared_ptr<DownloadableSegment> downloadableSegment;
        HttpHandleWrapper::Ptr handle;
        Fragment fragment;
        Padding padding;
        Primitive<bool> atEnd;
        Primitive<bool> missingSegment;

        /// Only for DASH: tag the period ID to the entry so we can
        // identify a new slot with different period ID. There is some
        // overlap of purpose with the streamInfo. This tries to fill
        // the gap of saving the period switch closer to the slot creation.
        porting::string segmentPeriodId;

        /// Follows the semantics of ABR_STREAM_INFO_FLAGS, but a subset of it.
        Primitive<unsigned int, ABR_STREAM_INFO_CLEAR_FLAGS> streamInfo;

        bool nextEntryPertainsToDifferentPeriod() {
            return (streamInfo & ABR_STREAM_INFO_LAST_OF_A_PERIOD) == ABR_STREAM_INFO_LAST_OF_A_PERIOD;
        }

        void setNextEntryPertainsToDifferentPeriod(bool nextSegIsDiffPeriod) {
            streamInfo = (nextSegIsDiffPeriod ? ABR_STREAM_INFO_LAST_OF_A_PERIOD : ABR_STREAM_INFO_CLEAR_FLAGS);
        }

        SlotEntry()
            : m_durationNanos(0)
        {}

        /**
         * Frees any stored fragment data through the HttpHandleWrapper
         * @returns true if data was freed, false if there was nothing to free
         */
        bool freeFragment();

        /// Convertor function to get a chunk for delivery queue
        porting::shared_ptr<Chunk> getChunk(ABR_STREAM_TYPE streamType, bool isFirst);


    };

} // namespace abr

#endif // COMMONSLOT_H
