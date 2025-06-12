/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferLevelPts.h"
#include "StreamTypeMap.h"

namespace abr {
    /// Allowed difference between expected and actual PTS values after adding on previous duration, to still be counted as part of the same range
    static const iso13818_1::PCR PTS_DURATION_DELTA = iso13818_1::PCR().fromMilliseconds(500);

    /**
     * @returns map containing audio, video and subtitle strings for logging
     */
    StreamTypeMap<porting::string> buildMap();
    /**
     * Because the same class is used for audio, video and subtitle buffer ranges,
     * log messages are confusing if they do not indicate which type they apply to
     * @param t Stream type
     * @returns audio, video or subtitle string for logging
     */
    const porting::string& getType(ABR_STREAM_TYPE t);

    StreamTypeMap<porting::string> buildMap() {
        StreamTypeMap<porting::string> output;
        output.insert(ABR_STREAM_AUDIO, "[AUDIO]");
        output.insert(ABR_STREAM_VIDEO, "[VIDEO]");
        output.insert(ABR_STREAM_SUBTITLE, "[SUBTITLE]");
        return output;
    }

    const porting::string& getType(ABR_STREAM_TYPE t) {
        static const StreamTypeMap<porting::string> typeNames = buildMap();
        return typeNames[t];
    }

    porting::string BufferLevelPts::logBuffer(const BufferRangeBase* b) const {
        porting::string details;
#ifdef ABR_ENABLE_LOGGING
        details = porting::string("[token: ") + porting::lexical_cast<porting::string>(b->token())
                + (b->isMissing() ? "] MISSING " : "] ")
                + b->startOfRange().toHexString()
                + " to " + b->endOfRange().toHexString()
                + " duration = " + porting::lexical_cast<porting::string>(b->duration());
#endif
        return details;
    }

    void BufferLevelPts::logBufferRange(porting::string prefix, ABR_CHUNK_TOKEN onlyToken) const {
#ifdef ABR_ENABLE_LOGGING
        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
            const porting::shared_ptr<BufferRangeBase>& range = m_bufferRanges[i];
            if ((onlyToken == -1) || (onlyToken == range.get()->token())) {
                LOG_LOW(prefix + " " + getType(m_streamType) + " Buffer[" + porting::lexical_cast<porting::string>(i) + "]: " + logBuffer(range.get()));
            }
        }
#endif
    }

    void BufferLevelPts::insert(porting::shared_ptr<BufferRangeBase> entry, bool discontinuity) {
        bool newRange = true;
        entry->updateStartTime(entry->startOfRange() + m_ptsOffset);
        if (!discontinuity && !m_bufferRanges.empty()) {
            BufferRangeBase& previous = *m_bufferRanges.back();
            if (previous.isMissing() == entry->isMissing()) {
                if (entry->isMissing()) {
                    // merge adjacent missing entries
                    previous.addDuration(entry->duration());
                    newRange = false;
                }
                else {
                    const iso13818_1::PCR lastPts = previous.endOfRange();
                    if (lastPts.isValid() && entry->startOfRange().isValid()) {
                        const iso13818_1::PCR delta = entry->startOfRange() - lastPts;

                        const iso13818_1::PCR::PCR_DELTA_TYPE deltaValue = delta.getSignedValue();
                        const iso13818_1::PCR::PCR_DELTA_TYPE maxDeviation = PTS_DURATION_DELTA.getSignedValue();
                        // check delta is within allowed range
                        if ((-maxDeviation < deltaValue) && (deltaValue < maxDeviation)) {
                            // correct for duration inaccuracy by updating duration of previous entry
                            previous.addDuration(static_cast<DurationMs>(delta.toMilliseconds()));
                            // if we are using simplified tokens then we can combine entries
                            if (previous.token() == entry->token()) {
                                previous.addDuration(entry->duration());
                                newRange = false;
                            }
                        }
                    }
                }
            }
        }
        if (newRange) {
            if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA);
            }
            LOG_LOW(getType(m_streamType) + "Buffer added: " + logBuffer(entry.get()));
            m_bufferRanges.push_back(entry);
        }
    }

    bool BufferLevelPts::checkPtsInRange(size_t first, size_t second, const iso13818_1::PCR& ptsToCheck) {
        return (m_bufferRanges[first]->contains(ptsToCheck) ||
               ((second < m_bufferRanges.size()) &&
               !(m_bufferRanges[first]->isMissing()) &&
               !(m_bufferRanges[second]->isMissing()) &&
               (m_bufferRanges[first]->endOfRange() != m_bufferRanges[second]->startOfRange()) &&
               (m_bufferRanges[first]->contains(ptsToCheck, true))));
    }

    bool BufferLevelPts::updateRangeToDisplayedPts(const iso13818_1::PCR& displayedPtsValue) {
        bool missingData = false;
        size_t erasePoint = 0;
        size_t first = 0;
        size_t second = 1;
        m_reportedMidSegmentDiscontinuity = false;
        while (first != m_bufferRanges.size()) {
            if (m_bufferRanges[first]->isMissing()) {
                m_timeSinceStartOfChunk = 0;
                m_bufferRanges[first]->adjust(displayedPtsValue);
                missingData = true;
                break;
            }

            // record details of current segment for later reporting
            m_latestToken = m_bufferRanges[first]->token();
            m_latestSegmentId = m_bufferRanges[first]->segmentId();
            m_latestLabel = m_bufferRanges[first]->label();

            if(checkPtsInRange(first, second, displayedPtsValue)) {

                DurationMs displayedDuration = m_bufferRanges[first]->distance(displayedPtsValue);
                DurationMs leftover = 0;
                // we can not have leftover here as contains() said the pts value was within the range
                m_bufferRanges[first]->adjust(displayedPtsValue, displayedDuration, leftover);

                m_timeSinceStartOfChunk += displayedDuration;
                m_timeSinceFlush += displayedDuration;
                break;
            } else {
                m_timeSinceStartOfChunk = 0;
                m_timeSinceFlush += m_bufferRanges[first]->duration();
                LOG_LOW(getType(m_streamType) + "Buffer range finished: " + logBuffer(m_bufferRanges[first].get()));
                ++first;
                ++second;
                erasePoint = first;
            }
        }
        if (erasePoint != 0) {
            m_bufferRanges.erase(m_bufferRanges.begin(), m_bufferRanges.begin() + erasePoint);
            if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
            }
        }
        return missingData;
    }

    bool BufferLevelPts::removeFirstBufferRange() {
        bool missingData = false;
        if (!m_bufferRanges.empty()) {
            m_reportedMidSegmentDiscontinuity = false;
            m_timeSinceStartOfChunk = 0;
            BufferRangeBaseList::iterator first = m_bufferRanges.begin();
            m_timeSinceFlush += (*first)->duration();
            LOG_LOW(getType(m_streamType) + " Buffer range removed: " + logBuffer(first->get()));
            first = m_bufferRanges.erase(first, first + 1);
            if (m_bufferRanges.empty()) {
                if (ABR_STREAM_VIDEO == m_streamType) {
                    m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                }
            } else {
                if ((*first)->isMissing()) {
                    missingData = true;
                }
            }
        }
        return missingData;
    }

    bool BufferLevelPts::update(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts) {
        bool missingData = false;
        const iso13818_1::PCR displayedPtsValue(displayedPts, 0);
        if (m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }

        bool ptsIsInAnyRange = false;
        for (size_t i = 0, j = 1; i < m_bufferRanges.size(); ++i, ++j) {
            if(checkPtsInRange(i, j, displayedPtsValue)) {
                ptsIsInAnyRange = true;
                break;
            }
        }

        if (ptsIsInAnyRange) {
            // We can adjust the start of the buffer range to match the PTS value
            // deleting any part before this PTS and shrinking the buffer
            missingData = updateRangeToDisplayedPts(displayedPtsValue);

            BufferRangeBaseList empty2;
            m_invalidatedBufferRanges.swap(empty2);
        }
        else if (!m_bufferRanges.empty() && displayedPts != ABR_PTS_90_KHZ_UNDEFINED) {
            // We received a PTS that didn't match any of the buffer ranges we know about
            // We need to take some action to update our understanding of the buffer ranges
            LOG_LOW(getType(m_streamType) + " Range: " + m_bufferRanges.begin()->get()->startOfRange().toHexString()
                + " to " + m_bufferRanges.rbegin()->get()->endOfRange().toHexString()
                + ", new PTS: " + displayedPtsValue.toHexString());

            bool ptsIsInAnyInvalidatedRange = false;
            for (size_t i = 0; i < m_invalidatedBufferRanges.size(); ++i) {
                if (m_invalidatedBufferRanges[i]->contains(displayedPtsValue)) {
                    ptsIsInAnyInvalidatedRange = true;
                    break;
                }
            }
            if (ptsIsInAnyInvalidatedRange) {
                LOG_LOW(getType(m_streamType) + " Ignoring PTS update as matched against recently expired range");
            } else {

                LOG_LOW(getType(m_streamType) + " Before adjusting for out of range values");
                logBufferRange("Before");

                bool removedDataFromBuffer = false; // flag to track if we removed the first range from the buffer
                bool dontAdjustYet = false;
                if (m_bufferRanges.begin()->get()->endOfRange() == displayedPtsValue) {
                    // We are about to remove the first range. Starting with the change for IPDTH-24301 we don't
                    // immediately do an 'adjustment' for the displayed PTS thats not in any range if we see the range
                    // that follows the one about to be removed has PTS that are below the first one. for e.g :
                    // m_bufferRanges == [ (10, 20), (0, 1), (1, 2)... ] and displayed PTS = 20.
                    //
                    // This appears to help avoid double adjustments in multiperiod DASH scenarios (which have
                    // discontinous-unrelated PTS-es). In the Desktop client and cases where the drop is actually due
                    // to a forward movement of PTS the adjustment would happen in another PTS update - just not in this
                    // call. Thats only one adjustment matching the direction of incoming decoder PTS sequence.
                    dontAdjustYet = (m_bufferRanges.size() > 1)
                        && (m_bufferRanges[0].get()->endOfRange() > m_bufferRanges[1].get()->startOfRange());

                    // On Desktop, we have seen issues with the delivery PTS matching the end of the range
                    // ideally, this would mean the PTS matches the start of the next range
                    // however, if we get here then something went wrong, so we remove the whole first range
                    // then we will adjust the second range to start with the display PTS and hopefully
                    // new PTS values will work out and the buffer will drop naturally
                    LOG_LOW(getType(m_streamType) + " Got PTS at edge of first range, eliminating range before continuing");
                    missingData = removeFirstBufferRange();
                    removedDataFromBuffer = true;
                    logBufferRange("RemovedFirst");
                }
                if (!m_bufferRanges.empty() && !dontAdjustYet) {
                    // if the PTS is not in any specific range, but is between the first and last of the total buffer
                    // we have a mid segment discontinuity.  Our buffer will be innacurate for a segment duration,
                    // but after that is should correct itself, so just log and take no action.
                    if (m_bufferRanges.begin()->get()->startOfRange() <= displayedPtsValue &&
                        m_bufferRanges.rbegin()->get()->endOfRange() >= displayedPtsValue) {
                        // first, check if the new PTS matches any of our original PTS values, in case the correction we have applied is no longer needed
                        bool adjustedRange = false;
                        for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
                            const porting::shared_ptr<BufferRangeBase>& range = m_bufferRanges[i];
                            if (range->containedOriginally(displayedPtsValue)) {
                                if (i > 0) {
                                    LOG_WARNING(getType(m_streamType) + " Received a PTS " + displayedPtsValue.toHexString() + " that matches original range before discontinuity adjustment, reverting adjustment");
                                    adjustedRange = true;
                                    missingData = removeFirstBufferRange();
                                    m_ptsOffset = iso13818_1::PCR(0);
                                    if (!m_bufferRanges.empty()) {
                                        for (size_t j = 0; j < m_bufferRanges.size(); ++j) {
                                            m_bufferRanges[j]->updateStartTimeToOriginal();
                                        }
                                        LOG_LOW(getType(m_streamType) + " New Range: " + m_bufferRanges.begin()->get()->startOfRange().toHexString()
                                            + " to " + m_bufferRanges.rbegin()->get()->endOfRange().toHexString());
                                        // now we have removed the first buffer and reverted to unadjusted values, we can update the range start basd on the PTS
                                        missingData = updateRangeToDisplayedPts(displayedPtsValue);
                                    } else {
                                        LOG_LOW(getType(m_streamType) + " buffer empty");
                                    }
                                }
                                break;
                            }
                        }

                        if (!adjustedRange && !m_reportedMidSegmentDiscontinuity) {
                            LOG_WARNING(getType(m_streamType) + " Mid segment discontinuity! Should be corrected by itself on next segment.");
                            m_reportedMidSegmentDiscontinuity = true;
                        }
                    } else {
                        if (!m_bufferRanges[0]->isMissing()) {
                            // PTS is not within any of our ranges, so we adjust
                            m_ptsOffset = displayedPtsValue - m_bufferRanges[0]->startOfRange();
                            if (!removedDataFromBuffer) {
                                // make sure we eliminate 10ms each time we do this, so we eventually make progress
                                // failing to make progress looks like the buffer is not shrinking even though we continually get new PTS values!
                                // if we already removed the first buffer range earlier, then we skip this adjustment
                                m_ptsOffset -= iso13818_1::PCR().fromMilliseconds(10);
                            }
                            LOG_WARNING(getType(m_streamType) + " Received a PTS " + displayedPtsValue.toHexString() + " that is nowhere in range, correcting internal pts values by " + m_ptsOffset.toHexString());
                            for (size_t i = 0; i < m_bufferRanges.size(); ++i) {
                                m_bufferRanges[i]->updateStartTime(m_bufferRanges[i]->startOfRange() + m_ptsOffset);
                            }
                            if (!removedDataFromBuffer) {
                                if (m_bufferRanges[0]->contains(displayedPtsValue)) {
                                    LOG_LOW(getType(m_streamType) + " Removing 10ms from start of range");
                                    // if we already removed the first buffer range earlier, then we skip this adjustment
                                    // otherwise we are triming the from 10ms from the buffer range here
                                    missingData = updateRangeToDisplayedPts(displayedPtsValue);
                                } else {
                                    const DurationMs firstBufferDuration = m_bufferRanges[0]->duration();
                                    if (firstBufferDuration <= 10) {
                                        LOG_LOW(getType(m_streamType) + " Removing first range");
                                        missingData = removeFirstBufferRange();
                                    } else {
                                        LOG_WARNING(getType(m_streamType) + " Unable to ensure buffer is shrinking: buffer duration=" + porting::lexical_cast<porting::string>(firstBufferDuration));
                                    }
                                }
                            }
                            if (!m_bufferRanges.empty()) {
                                LOG_LOW(getType(m_streamType) + " New Range: " + m_bufferRanges.begin()->get()->startOfRange().toHexString()
                                    + " to " + m_bufferRanges.rbegin()->get()->endOfRange().toHexString());
                            } else {
                                LOG_LOW(getType(m_streamType) + " buffer empty");
                            }
                        } else {
                            LOG_LOW(getType(m_streamType) + " has missing data");
                            missingData = true;
                        }
                    }
                } else {
                    LOG_LOW(getType(m_streamType) + " buffer empty");
                }
                LOG_LOW(getType(m_streamType) + " After adjusting for out of range values");
                logBufferRange("After");
            }
        }

        m_lastPts = displayedPtsValue;
        m_lastUpdate = now;

        return missingData;
    }

    bool BufferLevelPts::updateUnderflow(AbsoluteTimeValue now) {
        bool missingDataRemains = true;
        if (m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }
        DurationMs timeSinceLastUpdate = now - m_lastUpdate;
        while (!m_bufferRanges.empty()) {
            if (m_bufferRanges[0]->isMissing()) {
                DurationMs leftover = 0;
                if (m_bufferRanges[0]->adjust(m_lastPts, timeSinceLastUpdate, leftover)) {
                    // empty
                    LOG_LOW(getType(m_streamType) + "Buffer range finished underflow: " + logBuffer(m_bufferRanges[0].get()));
                    m_bufferRanges.erase(m_bufferRanges.begin());
                    m_reportedMidSegmentDiscontinuity = false;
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

    bool BufferLevelPts::enteringUnderflow(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts) {
        bool missingDataRemains = false;
        if(m_firstUpdate) {
            m_lastUpdate = now;
            m_firstUpdate = false;
        }
        LOG_LOW(getType(m_streamType) + " Entering underflow - current range is:");
        logBufferRange();

        while(!m_bufferRanges.empty()) {
            if(m_bufferRanges[0]->isMissing()) {
                LOG_LOW(getType(m_streamType) + "First buffer range is missing!");
                missingDataRemains = true;
                break;
            } else {
                m_timeSinceStartOfChunk = 0;
                m_timeSinceFlush += m_bufferRanges[0]->duration();
                LOG_LOW(getType(m_streamType) + "Buffer range erased: " + logBuffer(m_bufferRanges[0].get()));

                m_invalidatedBufferRanges.push_back(*m_bufferRanges.begin());
                m_bufferRanges.erase(m_bufferRanges.begin());

                m_reportedMidSegmentDiscontinuity = false;
                if (m_bufferRanges.empty() && ABR_STREAM_VIDEO == m_streamType) {
                    m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                }
            }
        }
        cleanupAfterRemovingTokens();
        LOG_LOW(getType(m_streamType) + " Entered underflow - after removing undeflowed data:");
        logBufferRange();

        return missingDataRemains;
    }

    void BufferLevelPts::removeToken(ABR_CHUNK_TOKEN token) {
        for (BufferRangeBaseList::iterator it = m_bufferRanges.begin(); it != m_bufferRanges.end(); ++it) {
            if ((*it)->token() == token) {
                if (it == m_bufferRanges.begin()) {
                    // removing front chunk, will move on to next one, need to reset time since start
                    m_timeSinceStartOfChunk = 0;
                }
                
                m_invalidatedBufferRanges.push_back((*it));
                LOG_LOW(getType(m_streamType) + "Buffer range removed: " + logBuffer((*it).get()));

                BufferRangeBaseList::iterator iterAfterErase = m_bufferRanges.erase(it);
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

    void BufferLevelPts::clear() {
        // reset m_bufferRanges to original size by swapping with empty vector
        BufferRangeBaseList empty;
        m_bufferRanges.swap(empty);
        BufferRangeBaseList empty2;
        m_invalidatedBufferRanges.swap(empty2);
        m_lastPts.invalidate();
        m_firstUpdate.initialise();
        m_ptsOffset = iso13818_1::PCR(0);
        m_reportedMidSegmentDiscontinuity = false;

        m_timeSinceFlush.initialise();
        m_timeSinceStartOfChunk.initialise();
        m_latestToken.initialise();
        m_latestSegmentId.initialise();
        m_latestLabel.clear();
    }

    void BufferLevelPts::insertBufferRange(ABR_PTS_90_KHZ firstPts, DurationMs duration, ABR_CHUNK_TOKEN token,
        abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, bool discontinuity) {

        porting::shared_ptr<BufferRangePts> bufferRangePts(new BufferRangePts(iso13818_1::PCR(firstPts, 0), duration, token, streamId, segmentId, label));
        insert(bufferRangePts, discontinuity);
    }

    void BufferLevelPts::insertBufferRange(DurationMs duration, ABR_CHUNK_TOKEN token, abr_uint16_t streamId, bool discontinuity) {
        porting::shared_ptr<BufferRangePts> bufferRangePts(new BufferRangePts(duration, streamId));
        insert(bufferRangePts, discontinuity);
    }

} // namespace abr // LCOV_EXCL_LINE
