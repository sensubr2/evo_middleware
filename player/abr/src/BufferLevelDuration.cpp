/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferLevelDuration.h"

namespace abr {

    void BufferLevelDuration::insert(porting::shared_ptr<BufferRangeBase> entry, bool discontinuity) {
        bool newRange = true;
        if (!discontinuity && !m_bufferRanges.empty()) {
            BufferRangeBase& previous = *m_bufferRanges.back();
            if (previous.isMissing() == entry->isMissing()) {
                if (entry->isMissing()) {
                    // merge adjacent missing entries
                    previous.addDuration(entry->duration());
                    newRange = false;
                }
            }
        }
        if (newRange) {
            if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA);
            }
            m_bufferRanges.push_back(entry);
        }
    }

    bool BufferLevelDuration::update(AbsoluteTimeValue now, ABR_PTS_90_KHZ elapsedTime) {

        if (m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }

        bool missingData = false;
        size_t erasePoint = 0;
        DurationMs leftover = static_cast<DurationMs>(elapsedTime);
        for (size_t rangeCount = 0; (rangeCount != m_bufferRanges.size() && leftover > 0); ++rangeCount) {
            if (m_bufferRanges[rangeCount]->isMissing()) {
                m_timeSinceStartOfChunk = 0;
                m_bufferRanges[rangeCount]->adjust(static_cast<DurationMs>(leftover), leftover);
                missingData = true;
            }
            else {
                // record details of current segment for later reporting
                m_latestToken = m_bufferRanges[rangeCount]->token();
                m_latestSegmentId = m_bufferRanges[rangeCount]->segmentId();
                m_latestLabel = m_bufferRanges[rangeCount]->label();

                DurationMs removeDuration = leftover;
                m_bufferRanges[rangeCount]->adjust(static_cast<DurationMs>(leftover), leftover);

                m_timeSinceStartOfChunk += static_cast<DurationMs>(leftover != 0 ? (removeDuration - leftover) : removeDuration);
                m_timeSinceFlush += static_cast<DurationMs>(leftover != 0 ? (removeDuration - leftover) : removeDuration);
            }
            if (0 == m_bufferRanges[rangeCount]->duration()) {
                m_timeSinceStartOfChunk = 0;
                erasePoint = rangeCount + 1;
            }
        }

        if (erasePoint != 0) {
            m_bufferRanges.erase(m_bufferRanges.begin(), m_bufferRanges.begin() + erasePoint);
            if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
            }
        }

        m_lastUpdate = now;
        return missingData;
    }

    bool BufferLevelDuration::updateUnderflow(AbsoluteTimeValue now) {
        bool missingDataRemains = true;
        if (m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }
        DurationMs timeSinceLastUpdate = now - m_lastUpdate;
        while (!m_bufferRanges.empty()) {
            if (m_bufferRanges[0]->isMissing()) {
                DurationMs leftover = 0;
                if (m_bufferRanges[0]->adjust(timeSinceLastUpdate, leftover)) {
                    // empty
                    m_bufferRanges.erase(m_bufferRanges.begin());
                    if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                        m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                    }
                    m_timeSinceStartOfChunk = 0;
                    m_timeSinceFlush += timeSinceLastUpdate - leftover;
                    timeSinceLastUpdate = leftover;
                }
                else {
                    m_timeSinceFlush += timeSinceLastUpdate;
                    m_timeSinceStartOfChunk += timeSinceLastUpdate;
                    break;
                }
            }
            else {
                missingDataRemains = false;
                break;
            }
        }

        if (m_bufferRanges.empty()) {
            missingDataRemains = false;
        }
        m_lastUpdate = now;
        return missingDataRemains;
    }

    bool BufferLevelDuration::enteringUnderflow(AbsoluteTimeValue now, ABR_PTS_90_KHZ elapsedTime) {
        if (m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }

        LOG_LOW("Entering underflow - checking buffer ranges: " + porting::lexical_cast<porting::string>(m_bufferRanges.size()));
        while(!m_bufferRanges.empty()) {
            if(m_bufferRanges[0]->isMissing()) {
                LOG_LOW("First buffer range is missing!");
                break;
            } else {
                m_timeSinceStartOfChunk = 0;
                m_timeSinceFlush += m_bufferRanges[0]->duration();
                m_bufferRanges.erase(m_bufferRanges.begin());
                LOG_LOW("Buffer range erased.");
                if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                    LOG_LOW("Sending ABR_STATUS_BUFFER_IS_EMPTY.");
                    m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                } else {
                    if (!m_bufferRanges.empty()) {
                        LOG_LOW("Buffer ranges are not empty.");
                    }
                    if (ABR_STREAM_VIDEO == m_streamType) {
                        LOG_LOW("Stream type is not ABR_STREAM_VIDEO.");
                    }
                }
            }
        }

        return false;
    }

    void BufferLevelDuration::clear() {
        // reset m_bufferRanges to original size by swapping with empty vector
        BufferRangeBaseList empty;
        m_bufferRanges.swap(empty);
        m_firstUpdate.initialise();

        m_timeSinceFlush.initialise();
        m_timeSinceStartOfChunk.initialise();
        m_latestToken.initialise();
        m_latestSegmentId.initialise();
        m_latestLabel.clear();
    }

    void BufferLevelDuration::insertBufferRange(ABR_PTS_90_KHZ firstPts, DurationMs duration, ABR_CHUNK_TOKEN token,
        abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, bool discontinuity) {

        porting::shared_ptr<BufferRangeDuration> bufferRangeDuration(new BufferRangeDuration(duration, token, streamId, segmentId, label));
        insert(bufferRangeDuration, discontinuity);
    }


    void BufferLevelDuration::insertBufferRange(DurationMs duration, ABR_CHUNK_TOKEN token, abr_uint16_t streamId, bool discontinuity) {
        porting::shared_ptr<BufferRangeDuration> bufferRangeDuration(new BufferRangeDuration(duration, token, streamId));
        insert(bufferRangeDuration, discontinuity);
    }

} // namespace abr // LCOV_EXCL_LINE
