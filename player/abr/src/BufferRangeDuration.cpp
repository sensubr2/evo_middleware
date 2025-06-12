/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferRangeDuration.h"

namespace abr {
    
    bool BufferRangeDuration::contains(const DurationMs& elapsedTime) const {
        if (elapsedTime <= m_elapsedTime) {
            return true;
        }
        return false;
    }

    bool BufferRangeDuration::adjust(DurationMs removeDuration, DurationMs& leftover) {
        if (removeDuration >= m_elapsedTime) {
            leftover = removeDuration - m_elapsedTime;
            m_elapsedTime = 0;
        }
        else {
            leftover = 0;
            m_elapsedTime -= removeDuration;
        }
        return (m_elapsedTime == 0);
    }

    bool BufferRangeDuration::adjust(DurationMs removeDuration) {
        DurationMs leftover;
        return adjust(removeDuration, leftover);
    }

    DurationMs BufferRangeDuration::duration() const { 
        return m_elapsedTime; 
    }

    void BufferRangeDuration::addDuration(const DurationMs& duration_) {
        m_elapsedTime += duration_;
    }

} // namespace abr // LCOV_EXCL_LINE
