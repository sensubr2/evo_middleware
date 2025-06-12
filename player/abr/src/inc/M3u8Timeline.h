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
#ifndef M3U8TIMELINE_H
#define M3U8TIMELINE_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8RepresentationSet.h"
#include "PresentationTimeline.h"

namespace abr {
    namespace m3u8 {

        class M3u8Timeline
        {
        public:

            struct MediaPlaylistTimeline {
                ABR_STREAM_TYPE m_mediatype;
                PresentationTimeline m_presentationTimeline;

                MediaPlaylistTimeline(const ABR_STREAM_TYPE& mediaType, const PresentationTimeline& presentationTimeline) 
                    : m_mediatype(mediaType),
                      m_presentationTimeline(presentationTimeline) {
                };
            };

            // @TODO_TechDebt Check if we could store the label here instead of Uri.
            typedef porting::map<Uri, MediaPlaylistTimeline> M3u8TimelineMap;

            /**
             * Deactivates all the available media playlists
             * @param[in] playlistsUrls are the media playlists' urls
             */
            void deactivateInactiveMediaPlaylists(MediaPlaylistsUris& playlistsUrls);

            /**
             * Activates a media playlist
             * @param[in] playlistUrl is the media playlist's url
             * @return true if the given playlist exists. False otherwise.
             */
            bool activateSelectedMediaPlaylist(const Uri& playlistsUrl);

            /**
             * Gets the current position of a media playlist
             * @param[in] playlistUrl is the media playlist's url
             * @return the current position.
             */
            CurrentPosition getCurrentPosition(const Uri& playlistsUrl);

            /**
             * Resets the presentation timeline of a given media playlist
             * @param[in] playlistUrl is the media playlist's url
             */
            void resetPresentationTimeline(const Uri& playlistUrl);

            /**
             * Updates the presentation timeline of a given media playlist
             * @param[in] playlistUrl is the media playlist's url
             */
            void updateCurrentPosition(const Uri& playlistUrl);

            /**
             * Sets the pending position of the presentation timeline of a given media playlist.
             * The current position will be updated when the transfer of a requested fragment 
             * is completed, cancelled or failed.
             * @param[in] playlistUrl is the media playlist's url
             * @param[in] downloadPosition is the new download position
             * @param[in] nextFragmentDuration is the duration of the requested fragment
             * @param[in] nextDirection is the direction of the next requested fragment
             */
            void setPendingPosition(const Uri& playlistUrl, 
                                    const CurrentPosition& downloadPosition, 
                                    const DurationMs requestedFragmentDuration,
                                    const NEXT_FRAGMENT_DIRECTION nextDirection);

            /**
             * Checks if an audio or subtitle media is syncrhonized with the active video playlist
             * @param[in] playlistUrl the media playlist's url
             * @param[in] currentVideoUrl the current video playlist's url
             * @param[in] ptsToCheck the pts of the audio or subtitle media to be checked
             * @param[in] streamType the stream type we are comparing to the video (either audio or subtitles).
             * @return true if the given pts is synchronized with the current video pts and the download 
             *         of this fragment continues. False otherwise.
             */
            bool isExtMediaPtsSynced(const Uri& playlistUrl, 
                                     const Uri& currentVideoUrl,
                                     const iso13818_1::PCR& ptsToCheck,
                                     const ABR_STREAM_TYPE streamType);

            /*
             * I realise this seems a bit hacky, but sometimes we do a terrible job at estimating, and a best effort
             * estimate should not hold up everything. Since we will only retry a sync 3x, if our estimate is more than
             * 3x out, we may as well give up now, instead of giving up in 3 retries time.
             * @param[in] subPts we estimated
             * @param[in] videoPts we are comparing against
             * @param[in] one segment duration
             * @return if they are out by more than 3x segment duration and we should just continue.
             */
            static bool estimatedSubsPtsPoorly(const iso13818_1::PCR& subsPts, const iso13818_1::PCR& currentVideoPts, const DurationMs durationToCheck);


            /**
             * Decides if a given pts of an audio or subtitle fragment is synchronized with
             * the current video fragment.
             * @param[in] currentVideoPts the pts of the current video fragment
             * @param[in] currentVideoDuration the current video fragment's duration
             * @param[in] ptsToCheck the pts of the audio or subtitle media to be checked
             * @param[in] durationToCheck the duration of the audio or subtitle fragment
             * @param[in] nextFragmentToTry is the direction of the next fragment to try
             * @param[in] streamType the stream type we are comparing to the video (either audio or subtitles).
             * @param[in] verboseLogging Set to true if this decision should be explained in the logs
             * @return true if the given pts is synchronized with the current video pts. False otherwise.
             */
            static bool isPtsSynchronizedWithVideo(const iso13818_1::PCR& currentVideoPts, 
                                            const DurationMs currentVideoDuration, 
                                            const iso13818_1::PCR& ptsToCheck, 
                                            const DurationMs durationToCheck, 
                                            NEXT_FRAGMENT_DIRECTION& nextFragmentToTry,
                                            const ABR_STREAM_TYPE streamType,
                                            const bool verboseLogging);

            /**
             * Marks a media playlist as synchronized.
             * @param[in] playlistUrl the media playlist's url
             */
            void markMediaAsSynced(const Uri& playlistUrl);

            /**
             * Sets the direction of the next fragment to try in the presentation timeline.
             * @param[in] playlistUrl the media playlist's url
             * @param[in] nextFragmentDirection is the direction in the playlist of the next fragment to try
             */
            void setNextFragmentDirection(const Uri& playlistUrl, const NEXT_FRAGMENT_DIRECTION nextFragmentDirection);

            /**
             * Gets the direction of the next fragment to try in the presentation timeline.
             * @param[in] playlistUrl the media playlist's url
             * @return the direction in the playlist of the next fragment to try
             */
            NEXT_FRAGMENT_DIRECTION getNextFragmentDirection(const Uri& playlistUrl);

            /**
             * Sets the last pts of the avtive video media playlist.
             * @param[in] playlistUrl the media playlist's url
             * @param[in] videoPts the video pts
             * @return true if the video playlist was found and it's active. False otherwise.
             */
            bool setVideoPts(const Uri& currentVideoUrl, const iso13818_1::PCR videoPts);

        private:

            /**
             * Gets the duration of a fragment of a given media playlist.
             * @param[in] playlistUrl the media playlist's url
             * @return the duration of the fragment.
             */
            DurationMs getCurrentFragmentDuration(const Uri& playlistUrl);

            // This map contains media playlists and their presentation timelines
            M3u8TimelineMap m_mapPlaylistsTimelines;

        };

    }; // namespace m3u8
}; // namespace abr

#endif
#endif

