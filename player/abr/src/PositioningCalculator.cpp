/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "PositioningCalculator.h"
#include "Casts.h"

namespace abr {

    PositioningCalculator::PositioningCalculator(Protocol& protocol)
        : m_protocol(protocol) {
    }

    DurationMs PositioningCalculator::requestSeek(SeekPosition seekPosition, DurationMs currentPositionFromPlaylistStart, const UtcTimeBounds& bounds) {
        m_hasTargetSeekPosition = true;
        m_targetSeekPosition = seekPosition;
        m_seekBounds = bounds;
        m_positionFromPlaylistStartAtSeek = currentPositionFromPlaylistStart;

        m_hasTargetSeekPositionFromPlaylistStart = false;
        m_TargetSeekOriginatedFromUTC = false;
        m_targetSeekPositionFromPlaylistStart = 0;

        m_hasAttainedSeekPosition = false;
        m_attainedSeekPosition = 0;
        m_attainedSeekPositionFromPlaylistStart = -1;
        m_attainedSeekClipping = ABR_SEEK_NOT_CLIPPED;

        if(m_targetSeekPosition.isAbsolutePosition()) {
            LOG_MESSAGE("Requested Seek mode=UTC position=" + m_targetSeekPosition.getAbsolutePosition().toString());
        } else {
            LOG_MESSAGE("Requested Seek mode=" + porting::lexical_cast<porting::string>(m_targetSeekPosition.getRelativePositionType())
                + " position=" + porting::lexical_cast<porting::string>(m_targetSeekPosition.getRelativePosition()));
        }

        calculateRequestedSeekPositionFromPlaylistStart();
        return m_targetSeekPositionFromPlaylistStart;
    }

    void PositioningCalculator::setNewPositionFromPlaylistStart(DurationMs currentPositionFromPlaylistStart) {
        m_positionFromPlaylistStartAtSeek = currentPositionFromPlaylistStart;
        m_hasTargetSeekPositionFromPlaylistStart = false;
        m_TargetSeekOriginatedFromUTC = false;
        m_targetSeekPositionFromPlaylistStart = 0;
        LOG_LOW("Adjusting current position to " + porting::lexical_cast<porting::string>(m_positionFromPlaylistStartAtSeek) + "ms from start");
        calculateRequestedSeekPositionFromPlaylistStart();
    }

    void PositioningCalculator::setStartOffset(DurationMs offset) {
        m_configuredStartOffset = offset;
        m_hasConfiguredStartOffset = true;
        m_hasActiveStartOffset = false;
        LOG_LOW("Using provided start offset: " + porting::lexical_cast<porting::string>(offset) + "ms");
        calculateRequestedSeekPositionFromPlaylistStart();
    }

    void PositioningCalculator::resetStartOffset() {
        m_configuredStartOffset = 0;
        m_hasConfiguredStartOffset = false;
        m_hasActiveStartOffset = false;
    }

    bool PositioningCalculator::hasTargetPositionFromPlaylistStart() const { return m_hasTargetSeekPositionFromPlaylistStart; }
    bool PositioningCalculator::hasTargetPositionFromAbsoluteSeek() const { return m_hasTargetSeekPositionFromPlaylistStart && m_TargetSeekOriginatedFromUTC; }
    bool PositioningCalculator::hasAttainedPosition() const { return m_hasAttainedSeekPosition; }

    void PositioningCalculator::attainedSeek(DurationMs positionFromPlaylistStart, bool seekToDate) {
        m_hasAttainedSeekPosition = true;
        m_attainedSeekPositionFromPlaylistStart = positionFromPlaylistStart;

        m_attainedSeekClipping = ABR_SEEK_NOT_CLIPPED;
        checkBoundsClipping(getRequestedSeekFromPlaylistStart(), m_attainedSeekClipping);

        if(m_targetSeekPosition.isAbsolutePosition()) {
            // UTC should have been converted to relative position before seek, but new position has now been reported. 
            // Should not happen, but we got this far so log it and carry on.
            LOG_ERROR("Unsuccessful conversion from UTC to relative seek position");
        }
        DurationMs attemptedSeekPosition = 0;
        switch(m_targetSeekPosition.getRelativePositionType())
        {
        case ABR_POSITION_REVIEW_BUFFER_START:
            m_attainedSeekPosition = positionFromPlaylistStart;
            attemptedSeekPosition = m_targetSeekPosition.getRelativePosition();
            break;
        case ABR_POSITION_RESTART:
            // The seek request is relative to the start of the current asset.
            m_attainedSeekPosition = positionFromPlaylistStart;
            attemptedSeekPosition = m_targetSeekPosition.getRelativePosition();
            break;
        case ABR_POSITION_START_POINT:
            m_attainedSeekPosition = positionFromPlaylistStart - m_startOffset;
            attemptedSeekPosition = m_startOffset + m_targetSeekPosition.getRelativePosition();
            break;
        case ABR_POSITION_END_POINT:
            // extra offset needed for last segment?
            if (m_fixedLength) {
                m_attainedSeekPosition = positionFromPlaylistStart - m_endPoint;
            } else {
                m_attainedSeekPosition = positionFromPlaylistStart - m_VLP;
            }
            attemptedSeekPosition = m_targetSeekPosition.getRelativePosition();
            break;
        case ABR_POSITION_RELATIVE:
            m_attainedSeekPosition = m_attainedSeekPositionFromPlaylistStart - m_positionFromPlaylistStartAtSeek;
            attemptedSeekPosition = m_positionFromPlaylistStartAtSeek + m_targetSeekPosition.getRelativePosition();
            break;
        default:
            break;
        }

        // Set seek clippings and check that attained seek position is within boundaries
        if (attemptedSeekPosition < 0) {
            if (m_targetSeekPosition.getRelativePositionType() != ABR_POSITION_END_POINT) { // seek from end point can be negative
                m_attainedSeekClipping = ABR_SEEK_CLIPPED_START;
                if (m_attainedSeekPosition < 0) {
                    m_attainedSeekPosition = 0;
                }
            } else {
                if (!m_fixedLength) {
                    if (attemptedSeekPosition < -m_VLP) {
                        m_attainedSeekClipping = ABR_SEEK_CLIPPED_START;
                        if (m_attainedSeekPosition < -m_VLP) {
                            m_attainedSeekPosition = -m_VLP;
                        }
                    }
                } else {
                    if (attemptedSeekPosition < -m_endPoint) {
                        m_attainedSeekClipping = ABR_SEEK_CLIPPED_START;
                        if (m_attainedSeekPosition < -m_endPoint) {
                            m_attainedSeekPosition = -m_endPoint;
                        }
                    }
                }
            }
        } else if (!m_fixedLength && !seekToDate) {
            if (attemptedSeekPosition > m_VLP || (attemptedSeekPosition > 0 && m_targetSeekPosition.getRelativePositionType() == ABR_POSITION_END_POINT)) {
                m_attainedSeekClipping = ABR_SEEK_CLIPPED_END;
                if (m_attainedSeekPosition > m_VLP) {
                    m_attainedSeekPosition = m_VLP;
                }
            }
        } else if (attemptedSeekPosition > m_endPoint) {
            m_attainedSeekClipping = ABR_SEEK_CLIPPED_END;
            if (m_attainedSeekPosition > m_endPoint) {
                m_attainedSeekPosition = m_endPoint;
            }
        }

        LOG_LOW("Attained Seek fromStart=" + porting::lexical_cast<porting::string>(m_attainedSeekPositionFromPlaylistStart) + " position=" + porting::lexical_cast<porting::string>(m_attainedSeekPosition));
    }

    DurationMs PositioningCalculator::boundedDifferenceMs(const UtcTimeInstant& a, const UtcTimeInstant& b) {
        DurationMs difference = 0;
        if(a > b) {
            uint64_t aMinusBMs = a() - b();
            difference = saturating_cast<DurationMs>(aMinusBMs);
        } else {
            uint64_t bMinusAMs = b() - a();
            difference = -(saturating_cast<DurationMs>(bMinusAMs));
        }
        return difference;
    }

    void PositioningCalculator::calculateRequestedSeekPositionFromPlaylistStart() {
        if(m_hasTargetSeekPosition && m_durationSet && !m_hasTargetSeekPositionFromPlaylistStart) {

            if(!m_hasActiveStartOffset) {
                // calculate the start offset for ABR_POSITION_START_POINT
                m_hasActiveStartOffset = true;
                if(m_hasConfiguredStartOffset) {
                    if(m_configuredStartOffset >= 0) {
                        m_startOffset = m_configuredStartOffset;
                    } else {
                        m_startOffset = m_totalDuration + m_configuredStartOffset;
                    }
                } else {
                    if(!m_fixedLength) {
                        m_startOffset = m_liveStartPoint;
                    } else {
                        m_startOffset = 0;
                    }
                }
            }
            bool utcSeek = false;
            if(m_targetSeekPosition.isAbsolutePosition()) {
                utcSeek = true;
                m_TargetSeekOriginatedFromUTC = true; // flag position as originating from an absolute seek request
                if (m_playlistStart.isValid()) {
                    // convert from absolute to relative seek position taking account of uint64 to int32 conversion
                    DurationMs offset = boundedDifferenceMs(m_targetSeekPosition.getAbsolutePosition(), m_playlistStart);
                    LOG_LOW("Converting UTC seek " + m_targetSeekPosition.getAbsolutePosition().toString() + " to relative seek: " + porting::lexical_cast<porting::string>(offset));
                    m_targetSeekPosition = SeekPosition(offset, ABR_POSITION_REVIEW_BUFFER_START);
                } else {
                    LOG_ERROR("No UTC time reference available from asset - cannot seek to UTC position");
                    // having got this far it is easiest to continue the seek, so go to current position
                    m_targetSeekPosition = SeekPosition(0, ABR_POSITION_RELATIVE);
                }
            }

            switch(m_targetSeekPosition.getRelativePositionType())
            {
            case ABR_POSITION_REVIEW_BUFFER_START:
            case ABR_POSITION_RESTART:
                m_targetSeekPositionFromPlaylistStart = m_targetSeekPosition.getRelativePosition();
                break;
            case ABR_POSITION_START_POINT:
                // turn oversized start offsets into oversized seek requests
                // triggers seek clipping logic
                if(!m_fixedLength) {
                    if(m_startOffset > m_liveStartPoint) {
                        DurationMs extra = m_startOffset - m_liveStartPoint;
                        m_startOffset -= extra;
                        m_targetSeekPosition.increaseRelativePosition(extra);
                    }
                } else {
                    if(m_startOffset > m_endPoint) {
                        DurationMs extra = m_startOffset - m_endPoint;
                        m_startOffset -= extra;
                        m_targetSeekPosition.increaseRelativePosition(extra);
                    }
                }
                // negative start offsets are not valid, convert to negative seek request
                if(m_startOffset < 0) {
                    m_targetSeekPosition.increaseRelativePosition(m_startOffset);
                    m_startOffset = 0;
                }
                m_targetSeekPositionFromPlaylistStart = m_startOffset + m_targetSeekPosition.getRelativePosition();
                if(!m_fixedLength && m_liveStartPoint != 0) {
                    if(m_targetSeekPositionFromPlaylistStart > m_liveStartPoint) {
                        // can't seek too close to the live point
                        m_targetSeekPositionFromPlaylistStart = m_liveStartPoint;
                    }
                }
                break;
            case ABR_POSITION_END_POINT:
                if (m_fixedLength) {
                    m_targetSeekPositionFromPlaylistStart = m_endPoint + m_targetSeekPosition.getRelativePosition();
                } else {
                    m_targetSeekPositionFromPlaylistStart = m_VLP + m_targetSeekPosition.getRelativePosition();
                }
                break;
            case ABR_POSITION_RELATIVE:
                m_targetSeekPositionFromPlaylistStart = m_positionFromPlaylistStartAtSeek + m_targetSeekPosition.getRelativePosition();
                break;
            default:
                break;
            }

            // clamp within available range
            applyBounds(m_targetSeekPositionFromPlaylistStart);

            if (m_targetSeekPositionFromPlaylistStart < 0) {
                m_targetSeekPositionFromPlaylistStart = 0;
            } else {
                if (m_fixedLength || utcSeek) {
                    if(m_targetSeekPositionFromPlaylistStart > m_endPoint) {
                        m_targetSeekPositionFromPlaylistStart = m_endPoint;
                    }
                } else {
                    if(m_targetSeekPositionFromPlaylistStart > m_VLP) {
                        m_targetSeekPositionFromPlaylistStart = m_VLP;
                    }
                }
            }
            m_hasTargetSeekPositionFromPlaylistStart = true;
            LOG_LOW("From start, seek position=" + porting::lexical_cast<porting::string>(m_targetSeekPositionFromPlaylistStart));

            m_protocol.findRetuneType();
        }
    }

    void PositioningCalculator::applyBounds(DurationMs& seekFromPlaylistStart) {
        if(m_seekBounds.openBounds() && m_playlistStart.isValid()) {
            UtcTimeInstant utcSeek = m_playlistStart + seekFromPlaylistStart;
            if(m_seekBounds.m_end.isValid() && (utcSeek > m_seekBounds.m_end)) {
                LOG_MESSAGE("Limiting seek to upper bound");
                seekFromPlaylistStart = boundedDifferenceMs(m_seekBounds.m_end, m_playlistStart);
            }
            if(m_seekBounds.m_start.isValid() && (utcSeek < m_seekBounds.m_start)) {
                LOG_MESSAGE("Limiting seek to lower bound");
                seekFromPlaylistStart = boundedDifferenceMs(m_seekBounds.m_start, m_playlistStart);
            }
        }
    }

    void PositioningCalculator::checkBoundsClipping(const DurationMs seekFromPlaylistStart, ABR_SEEK_BOUNDARY_CLIPPING& clip) {
        if(m_seekBounds.openBounds() && m_playlistStart.isValid()) {
            UtcTimeInstant utcSeek = m_playlistStart + seekFromPlaylistStart;
            if(m_seekBounds.m_end.isValid() && (utcSeek >= m_seekBounds.m_end)) {
                LOG_LOW("Seek clipped against upper bound");
                clip = ABR_SEEK_CLIPPED_END;
            }
            if(m_seekBounds.m_start.isValid() && (utcSeek <= m_seekBounds.m_start)) {
                LOG_LOW("Seek clipped against lower bound");
                clip = ABR_SEEK_CLIPPED_START;
            }
        }
    }

    void PositioningCalculator::setTotalDuration(DurationMs totalAssetDuration, DurationMs lastChunkDuration, const UtcTimeInstant& playlistStart) {
        m_totalDuration = totalAssetDuration;
        m_endPoint = m_totalDuration - lastChunkDuration;
        m_playlistStart = playlistStart;
        m_fixedLength = true;
        m_durationSet = true;
        LOG_LOW("Total duration=" + porting::lexical_cast<porting::string>(m_totalDuration));
        LOG_LOW("Playlist start=" + m_playlistStart.toString());
        calculateRequestedSeekPositionFromPlaylistStart();
    }

    void PositioningCalculator::setReviewDuration(DurationMs totalAssetDuration, DurationMs  gapFromLiveMs, DurationMs lastChunkDuration, DurationMs livePosition, const UtcTimeInstant& playlistStart) {
        m_totalDuration = totalAssetDuration;
        m_endPoint = m_totalDuration - lastChunkDuration;
        m_VLP = m_totalDuration - gapFromLiveMs;
        m_liveStartPoint = livePosition;
        m_playlistStart = playlistStart;
        m_fixedLength = false;
        m_durationSet = true;
        LOG_LOW("Total duration=" + porting::lexical_cast<porting::string>(m_totalDuration));
        LOG_LOW("Playlist start=" + m_playlistStart.toString());
        calculateRequestedSeekPositionFromPlaylistStart();
    }

    DurationMs PositioningCalculator::getTotalDuration() const {
        // note: BufferReceiver used the m_endPoint for VOD instead of the totalVodAssetDuration, 
        // but the total duration makes more sense
        return m_totalDuration;
    }

    DurationMs PositioningCalculator::getRequestedSeekFromPlaylistStart() const { return m_targetSeekPositionFromPlaylistStart; }

    DurationMs PositioningCalculator::calculateCurrentPosition(DurationMs playbackTime, DurationMs timeFromPlaylistStart, ABR_POSITION_TYPE mode) {
        DurationMs currentPosition = 0;
        if(m_hasAttainedSeekPosition) {
            DurationMs currentPositionFromOriginalPlaylistStart = m_attainedSeekPositionFromPlaylistStart + playbackTime;

            if(!m_fixedLength) {
                // dynamic playlist
                switch(mode)
                {
                case ABR_POSITION_START_POINT:
                    if(m_targetSeekPosition.getRelativePositionType() == ABR_POSITION_START_POINT) {
                        // the start point should be at time 0, so correct position for the start point offset
                        currentPosition = currentPositionFromOriginalPlaylistStart - m_startOffset;
                    } else {
                        currentPosition = timeFromPlaylistStart;
                    }
                    break;
                case ABR_POSITION_REVIEW_BUFFER_START:
                case ABR_POSITION_RESTART:
                    if(m_targetSeekPosition.getRelativePositionType() == ABR_POSITION_START_POINT) {
                        // ignore start points to get position relative to original start of playlist
                        currentPosition = currentPositionFromOriginalPlaylistStart;
                    } else {
                        currentPosition = timeFromPlaylistStart;
                        if(currentPosition < 0) {
                            currentPosition = 0;
                        }
                    }
                    break;
                case ABR_POSITION_END_POINT:
                    currentPosition = timeFromPlaylistStart - m_VLP;
                    if(currentPosition > 0) {
                        currentPosition = 0;
                    }
                    if(currentPosition < -m_VLP) {
                        currentPosition = -m_VLP;
                    }
                    break;
                case ABR_POSITION_RELATIVE:
                    // by definition the current position is 0
                    currentPosition = 0;
                    break;
                default:
                    break;
                }
            } else {
                // vod playlist
                switch(mode)
                {
                case ABR_POSITION_REVIEW_BUFFER_START:
                case ABR_POSITION_RESTART:
                    currentPosition = currentPositionFromOriginalPlaylistStart;
                    if(currentPosition < 0) {
                        currentPosition = 0;
                    }
                    break;
                case ABR_POSITION_START_POINT:
                    currentPosition = currentPositionFromOriginalPlaylistStart - m_startOffset;
                    break;
                case ABR_POSITION_END_POINT:
                    // extra offset needed for last segment?
                    currentPosition = currentPositionFromOriginalPlaylistStart - m_endPoint;
                    if(currentPosition > 0) {
                        currentPosition = 0;
                    }
                    if(currentPosition < -m_endPoint) {
                        currentPosition = -m_endPoint;
                    }
                    break;
                case ABR_POSITION_RELATIVE:
                    // by definition the current position is 0
                    currentPosition = 0;
                    break;
                default:
                    break;
                }
            }
        }
        return currentPosition;
    }

    DurationMs PositioningCalculator::getAttainedSeekPosition(ABR_POSITION_TYPE& mode, ABR_SEEK_BOUNDARY_CLIPPING& clipping) {
        mode = m_targetSeekPosition.getRelativePositionType();
        clipping = m_attainedSeekClipping;
        return m_attainedSeekPosition;
    }

    DurationMs PositioningCalculator::getVLP() {
        return m_VLP;
    }

} // namespace abr // LCOV_EXCL_LINE
