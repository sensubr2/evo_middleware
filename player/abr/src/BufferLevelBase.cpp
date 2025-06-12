/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferLevelBase.h"

namespace abr {

    DurationMs BufferLevelBase::getDuration() const {
        DurationMs bufferLevel = 0;
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            bufferLevel += m_bufferRanges[i]->duration();
        }
        return bufferLevel;
    }

    DurationMs BufferLevelBase::remainingMissingData() const {
        DurationMs bufferLevel = 0;
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            if (m_bufferRanges[i]->isMissing()) {
                bufferLevel += m_bufferRanges[i]->duration();
            }
            else {
                break;
            }
        }
        return bufferLevel;
    }

    void BufferLevelBase::getTokens(porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >& tokens) {
        tokens.clear();
        tokens.reserve(m_bufferRanges.size());
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            if (!m_bufferRanges[i]->isMissing()) {
                tokens.push_back(porting::make_pair(m_bufferRanges[i]->token(), m_bufferRanges[i]->streamId()));
            }
        }
    }

    void BufferLevelBase::cleanupAfterRemovingTokens() {
        // makes sure we are not remembering more than 40 sec of tokens
        static const DurationMs MaxBufferDuration = 40 * MILLISECONDS_IN_SECOND;
        if (!m_invalidatedBufferRanges.empty()) {
            DurationMs duration = 0;
            for (BufferRangeBaseList::const_iterator it = m_invalidatedBufferRanges.begin(); it != m_invalidatedBufferRanges.end(); ++it) {
                duration += (*it)->duration();
            }
            BufferRangeBaseList::iterator start = m_invalidatedBufferRanges.begin();
            while (duration > MaxBufferDuration && start != m_invalidatedBufferRanges.end()) {
                duration -= (*start)->duration();
                ++start;
            }
            if (start != m_invalidatedBufferRanges.begin()) {
                BufferRangeBaseList newRange;
                newRange.assign(start, m_invalidatedBufferRanges.end());
                m_invalidatedBufferRanges.swap(newRange);
            }
        }
    }

    void BufferLevelBase::removeToken(ABR_CHUNK_TOKEN token) {
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            if (m_bufferRanges[i]->token() == token) {
                if (i == 0) {
                    // removing front chunk, will move on to next one, need to reset time since start
                    m_timeSinceStartOfChunk = 0;
                }
                if (trackExpiredRanges()) {
                    m_invalidatedBufferRanges.push_back(m_bufferRanges[i]);
                }
                BufferRangeBaseList::iterator iterAfterErase = m_bufferRanges.erase(m_bufferRanges.begin() + i);
                if (m_bufferRanges.end() == iterAfterErase && ABR_STREAM_VIDEO == m_streamType) {
                    m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                }
                break;
            }
        }

        if (m_latestToken == token) {
            for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
                if (!m_bufferRanges[i]->isMissing()) {
                    m_latestToken = m_bufferRanges[i]->token();
                    m_latestSegmentId = m_bufferRanges[i]->segmentId();
                    m_latestLabel = m_bufferRanges[i]->label();
                    break;
                }
            }
        }
    }

    bool BufferLevelBase::containsToken(ABR_CHUNK_TOKEN token) {
        bool tokenFound = false;
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            if (m_bufferRanges[i]->token() == token) {
                tokenFound = true;
                break;
            }
        }
        return tokenFound;
    }

} // namespace abr // LCOV_EXCL_LINE
