/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PresentationTimeline.h"

namespace abr {

namespace m3u8 {

    PresentationTimeline::PresentationTimeline() {
        m_lastPts.invalidate();
    }

    void PresentationTimeline::deactivateMedia() {
        m_isActive = false;
        m_isSynced = false;
    }

    void PresentationTimeline::activateMedia() {
        m_isActive = true;
        m_isSynced = false;
    }

    bool PresentationTimeline::isActive() {
        return m_isActive;
    }

    void PresentationTimeline::resetPresentationTimeline() {
        // Presentation position and the current fragment number should not be reset
        // in order to be used in the next piece of the media playlist.
        m_currentPosition.playlistPosition = INVALID_POSITION;
        m_nextFragmentDirection = DIRECTION_NONE;
    }

    CurrentPosition& PresentationTimeline::getCurrentPosition() {
        return m_currentPosition;
    }

    void PresentationTimeline::updateCurrentPosition() {
 
        if(m_currentPosition.presentationPosition == INVALID_POSITION) {
            m_currentPosition.presentationPosition = m_pendingPosition.playlistPosition;
        } else {
            if(m_currentPosition.playlistPosition == INVALID_POSITION) {
                m_currentPosition.presentationPosition += m_pendingPosition.playlistPosition;
            } else {
                m_currentPosition.presentationPosition += (m_pendingPosition.playlistPosition - m_currentPosition.playlistPosition);
            }
        }

        m_currentPosition.playlistPosition = m_pendingPosition.playlistPosition;
        m_currentPosition.currentFragmentUri = m_pendingPosition.currentFragmentUri;
        m_currentFragmentDuration = m_pendingFragmentDuration;

        m_nextFragmentDirection = m_nextPendingFragmentDirection;
    }

    void PresentationTimeline::setPendingPosition(const CurrentPosition& downloadPosition,
                                                  const DurationMs requestedFragmentDuration,
                                                  const NEXT_FRAGMENT_DIRECTION nextDirection) {
 
        m_pendingPosition = downloadPosition;
        m_pendingFragmentDuration = requestedFragmentDuration;
        m_nextPendingFragmentDirection = nextDirection;
    }

    void PresentationTimeline::markMediaAsSynced() {
        m_isSynced = m_isActive ? true : false;
    }

    void PresentationTimeline::setCurrentFragmentDuration(const DurationMs fragmentDuration) {
        m_currentFragmentDuration = fragmentDuration;
    }

    DurationMs PresentationTimeline::getCurrentFragmentDuration() const {
        return m_currentFragmentDuration;
    }

    bool PresentationTimeline::isSynced() {
        bool res = false;
        if(m_isActive) {
            res = m_isSynced;
        }
        return res;
    }

    iso13818_1::PCR PresentationTimeline::getLastPts() const {
        return m_lastPts;
    }

    void PresentationTimeline::setLastPts(iso13818_1::PCR pts) {
        m_lastPts = pts;
    }

    void PresentationTimeline::setNextFragmentDirection(const NEXT_FRAGMENT_DIRECTION nextFragmentDirection) {
        m_nextFragmentDirection = nextFragmentDirection;
    }

    NEXT_FRAGMENT_DIRECTION PresentationTimeline::getNextFragmentDirection() {
        return m_nextFragmentDirection;
    }

}; // namespace m3u8

}; // namespace abr // LCOV_EXCL_LINE

#endif

