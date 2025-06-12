/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferRangePts.h"

namespace abr {

    bool BufferRangePts::contains(const iso13818_1::PCR& pts, bool inclusiveRangeCheck) const {
        bool inRange = false;
        if(pts.isValid() && m_firstPts.isValid()) {
            const iso13818_1::PCR rangeEnd = m_firstPts + iso13818_1::PCR().fromMilliseconds(m_duration);
            if((pts >= m_firstPts && pts < rangeEnd) ||
               (inclusiveRangeCheck && (pts >= m_firstPts && pts <= rangeEnd))) {
                inRange = true;
            }
        }
        return inRange;
    }

    bool BufferRangePts::containedOriginally(const iso13818_1::PCR& pts) const {
        bool inRange = false;
        if (pts.isValid() && m_firstPtsOriginal.isValid()) {
            const iso13818_1::PCR rangeStart = m_firstPtsOriginal + iso13818_1::PCR().fromMilliseconds(m_durationOriginal - m_duration);
            const iso13818_1::PCR rangeEnd = m_firstPtsOriginal + iso13818_1::PCR().fromMilliseconds(m_durationOriginal);
            if (pts >= rangeStart && pts < rangeEnd) {
                inRange = true;
            }
        }
        return inRange;
    }

    DurationMs BufferRangePts::distance(const iso13818_1::PCR& pts) const {
        return static_cast<DurationMs>((pts - m_firstPts).toMilliseconds());
    }

    bool BufferRangePts::adjust(const iso13818_1::PCR& newPts, DurationMs removeDuration, DurationMs& leftover) {
        m_firstPts = newPts;
        if(removeDuration >= m_duration) {
            leftover = removeDuration - m_duration;
            m_duration = 0;
        } else {
            leftover = 0;
            m_duration -= removeDuration;
        }
        return (m_duration == 0);
    }

    bool BufferRangePts::adjust(const iso13818_1::PCR& newPts) {
        DurationMs leftover = 0;
        return adjust(newPts, 0, leftover);
    }

    DurationMs BufferRangePts::duration() const {
        return m_duration;
    }

    void BufferRangePts::addDuration(const DurationMs& duration_) {
        m_duration += duration_;
        m_durationOriginal += duration_;
    }

    void BufferRangePts::updateStartTime(const iso13818_1::PCR& newPts) {
        m_firstPts = newPts;
    }
    void BufferRangePts::updateStartTimeToOriginal() {
        m_firstPts = m_firstPtsOriginal + iso13818_1::PCR().fromMilliseconds(m_durationOriginal - m_duration);
    }

} // namespace abr // LCOV_EXCL_LINE
