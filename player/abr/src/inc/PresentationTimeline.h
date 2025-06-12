/*
 * Copyright (c) 2014: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef PRESENTATIONTIMELINE_H
#define PRESENTATIONTIMELINE_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "M3u8RepresentationSet.h"
#include "SystemCounter.h"
#include "PCR.h"

namespace abr {
    namespace m3u8 {

        // A const member to indicate an invalid position.
        const DurationMs INVALID_POSITION = -1;

        typedef struct {
            // position from the beginning of the last downloaded piece of this media playlist to the last downloaded fragment
            Primitive<DurationMs, -1> playlistPosition;

            // position from the actual starting point of this media playlist to the last downloaded fragment
            Primitive<DurationMs, -1> presentationPosition;

            // number of the current fragment
            Uri currentFragmentUri;

        } CurrentPosition;

        class PresentationTimeline : public Allocatable
        {
        public:

            /**
             * C'tor
             */
            PresentationTimeline();

            /**
             * Deacticates this media playlist which means that the playlist is currently not selected.
             * A media playlist is deactivated when it is no selected any more and in the beginning of a positioning request.
             */
            void deactivateMedia();

            /**
             * Activates this media playlist which means that the playlist is currently selected.
             * A media playlist is activated when it is selected or in the beginning of a positioning request.
             */
            void activateMedia();

            /**
             * Returns true if this media playlist is active.
             * @return true if this media playlist is active. False otherwise.
             */
            bool isActive();

            /**
             * Resets the presentation timeline.
             */
            void resetPresentationTimeline();

            /**
             * Gets the current position of this media playlist.
             * @return the current position including the playlist and the presentation positions.
             */
            CurrentPosition& getCurrentPosition();

            /**
             * Updates the current position of this media playlist with the pending position.
             */
            void updateCurrentPosition();


            /**
             * Sets the pending position of this media playlist.
             * @param downloadPositionMs the download position in milliseconds.
             * @param requestedFragmentDuration is the duration of the requested fragment
             * @param nextDirection is the direction of the next fragment
             */
            void setPendingPosition(const CurrentPosition& downloadPosition,  
                                    const DurationMs requestedFragmentDuration,
                                    const NEXT_FRAGMENT_DIRECTION nextDirection);

            /**
             * Marks this media playlist as synchronized with the video.
             */
            void markMediaAsSynced();

            /**
             * Sets the duration of the current fragment.
             * @param the duration of the current fragment in milliseconds.
             */
            void setCurrentFragmentDuration(const DurationMs fragmentDuration);

            /**
             * Gets the duration of the current fragment.
             * @return the duration of the current fragment in milliseconds.
             */
            DurationMs getCurrentFragmentDuration() const;

            /**
             * Gets the last pts.
             * @return the last pts.
             */
            iso13818_1::PCR getLastPts() const;

            /**
             * Sets the last pts.
             * @param pts the last pts.
             */
            void setLastPts(iso13818_1::PCR pts);

            /**
             * Returns true if this media playlist is synchronized with the video.
             * @return true if this media playlist is synchronized with the video. False otherwise.
             */
            bool isSynced();
        
            /**
             * Sets the direction in the playlist of the next fragment to download.
             * @param[in] nextFragmentDirection is the direction in the playlist (NEXT or PREVIOUS) of the next fragment to download.
             */
            void setNextFragmentDirection(const NEXT_FRAGMENT_DIRECTION nextFragmentDirection);

            /**
             * Returns the direction in the playlist of the next fragment to download.
             * @return the direction in the playlist (NEXT or PREVIOUS) of the next fragment to download.
             */
            NEXT_FRAGMENT_DIRECTION getNextFragmentDirection();

        private:

            // It holds the current position
            CurrentPosition m_currentPosition;

            // It holds the pending position
            CurrentPosition m_pendingPosition;

            // It's true if the media playlist had been activated. False otherwise
            Primitive<bool, false> m_isActive;

            // The last pts used
            iso13818_1::PCR m_lastPts;

            // The duration of the current fragment
            Primitive<DurationMs> m_currentFragmentDuration;

            // The duration of the pending fragment
            Primitive<DurationMs> m_pendingFragmentDuration;

            // Flag which indicates if this media playlist is synchronized with the video
            Primitive<bool, false> m_isSynced;

            // Direction in the playlist for the next fragment to download
            Primitive<NEXT_FRAGMENT_DIRECTION, DIRECTION_NONE> m_nextFragmentDirection;

            // Pending direction in the playlist for the next fragment to download
            Primitive<NEXT_FRAGMENT_DIRECTION, DIRECTION_NONE> m_nextPendingFragmentDirection;

        };

    }; // namespace m3u8
}; // namespace abr

#endif
#endif

