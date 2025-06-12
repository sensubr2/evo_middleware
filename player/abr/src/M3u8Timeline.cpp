/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Timeline.h"
#include "CommonSlot.h"

namespace abr {

namespace m3u8 {

    void M3u8Timeline::deactivateInactiveMediaPlaylists(MediaPlaylistsUris& playlistsUrls) {

        M3u8TimelineMap::iterator playlistTimelineIter;
        for(MediaPlaylistsUris::const_iterator it = playlistsUrls.begin();
            it != playlistsUrls.end(); ++it) {

            playlistTimelineIter = m_mapPlaylistsTimelines.find(it->first);
            // If this playlist url is not in M3u8Timeline, it should be added
            if(playlistTimelineIter == m_mapPlaylistsTimelines.end()) {
                PresentationTimeline emptyPresentationTimeline;
                MediaPlaylistTimeline emptyMediaPlaylistTimeline(it->second, emptyPresentationTimeline);
                m_mapPlaylistsTimelines.insert(porting::make_pair(it->first, emptyMediaPlaylistTimeline));
                playlistTimelineIter = m_mapPlaylistsTimelines.find(it->first); // should get this in return value from insert but non-stl version fails to return anything
            }
            // Deactivate it
            playlistTimelineIter->second.m_presentationTimeline.deactivateMedia();
        }
    }

    bool M3u8Timeline::activateSelectedMediaPlaylist(const Uri& playlistsUrl) {
        
        bool res = false;
        M3u8TimelineMap::iterator playlistTimelineIter;
        playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistsUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            (*playlistTimelineIter).second.m_presentationTimeline.activateMedia();
            res = true;
        } else {
            LOG_ERROR("Cannot find the playlist: " + playlistsUrl.getFileName() + " to activate it.");
        }
        return res;
    }

    CurrentPosition M3u8Timeline::getCurrentPosition(const Uri& playlistsUrl) {

        CurrentPosition currentPosition;
        M3u8TimelineMap::iterator playlistTimelineIter;
        playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistsUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            currentPosition = (*playlistTimelineIter).second.m_presentationTimeline.getCurrentPosition();
        }
        return currentPosition;
    }

    void M3u8Timeline::resetPresentationTimeline(const Uri& playlistUrl) {

        M3u8TimelineMap::iterator it = m_mapPlaylistsTimelines.find(playlistUrl);
        if (it != m_mapPlaylistsTimelines.end()) {
            it->second.m_presentationTimeline.resetPresentationTimeline();
        }
    }

    void M3u8Timeline::updateCurrentPosition(const Uri& playlistUrl) {

        M3u8TimelineMap::iterator it = m_mapPlaylistsTimelines.find(playlistUrl);
        if (it != m_mapPlaylistsTimelines.end()) {
            it->second.m_presentationTimeline.updateCurrentPosition();
        }
    }

    void M3u8Timeline::setPendingPosition(const Uri& playlistUrl, 
                                          const CurrentPosition& downloadPosition, 
                                          const DurationMs requestedFragmentDuration,
                                          const NEXT_FRAGMENT_DIRECTION nextDirection) {

        M3u8TimelineMap::iterator it = m_mapPlaylistsTimelines.find(playlistUrl);
        if (it != m_mapPlaylistsTimelines.end()) {
            it->second.m_presentationTimeline.setPendingPosition(downloadPosition, requestedFragmentDuration, nextDirection);
        }
    }

    bool M3u8Timeline::isExtMediaPtsSynced(const Uri& playlistUrl,
                                           const Uri& currentVideoUrl,
                                           const iso13818_1::PCR& ptsToCheck,
                                           const ABR_STREAM_TYPE streamType) {

        bool continueTransfer = false;

        // find Pts of the currently used video
        M3u8TimelineMap::iterator videoPlaylistTimelineIter;
        videoPlaylistTimelineIter = m_mapPlaylistsTimelines.find(currentVideoUrl);
        if(videoPlaylistTimelineIter != m_mapPlaylistsTimelines.end() && 
            videoPlaylistTimelineIter->second.m_presentationTimeline.isActive()) {

            iso13818_1::PCR currentVideoPts = videoPlaylistTimelineIter->second.m_presentationTimeline.getLastPts();
            if(currentVideoPts.isValid()) {

                // find if the received fragment is synchronized with the video 
                NEXT_FRAGMENT_DIRECTION nextFragmentDirection = DIRECTION_NEXT;
                continueTransfer = isPtsSynchronizedWithVideo(currentVideoPts, 
                                                              getCurrentFragmentDuration(currentVideoUrl), 
                                                              ptsToCheck, 
                                                              getCurrentFragmentDuration(playlistUrl), 
                                                              nextFragmentDirection,
                                                              streamType,
                                                              false);
                if(continueTransfer) {
                    markMediaAsSynced(playlistUrl);
                } else {
                    setNextFragmentDirection(playlistUrl, nextFragmentDirection);
                }
            } else {
                // don't know yet if the video matches the audio
                continueTransfer = true;
            }
        }
        return continueTransfer;
    }

    bool M3u8Timeline::estimatedSubsPtsPoorly(const iso13818_1::PCR& subsPts, const iso13818_1::PCR& currentVideoPts, const DurationMs durationToCheck) {
        bool badEstimate = false;
        iso13818_1::PCR gap;
        if (subsPts > currentVideoPts) {
            gap = subsPts - currentVideoPts;
        }
        else {
            gap = currentVideoPts - subsPts;
        }
        const iso13818_1::PCR durationAsPts = iso13818_1::PCR().fromMilliseconds( 3 * durationToCheck);
        if (gap > durationAsPts) {
            badEstimate = true;
            LOG_MESSAGE("Subtitle Pts estimation was poor, doing best effort sync for this stream");
        }
        return badEstimate;
    }

    bool M3u8Timeline::isPtsSynchronizedWithVideo(const iso13818_1::PCR& currentVideoPts, 
                                                   const DurationMs currentVideoDuration, 
                                                   const iso13818_1::PCR& ptsToCheck, 
                                                   const DurationMs durationToCheck, 
                                                   NEXT_FRAGMENT_DIRECTION& nextFragmentToTry,
                                                   const ABR_STREAM_TYPE streamType,
                                                   const bool verboseLogging) {
       

        const iso13818_1::PCR currentVidDurationPts =  iso13818_1::PCR().fromMilliseconds(currentVideoDuration);
        bool goodMatch = false;

        if (streamType == ABR_STREAM_AUDIO) {
            // Desktop team claim to be able to cope with 8 seconds A/V sync, beyond this there are lip-sync issues 
            static const long MAX_PTS_DELTA = 7500;

            // Prefered sync algorithm
            // checks that the current audio segment is closer to the start of the video than the next or previous one
            // assumes all segments have same duration, large differences in segment size may give poor results
            DurationMs deltaCurrentSeg = (currentVideoPts - ptsToCheck).toMilliseconds();
            if (deltaCurrentSeg < 0) {
                // video PTS < slot PTS
                goodMatch = false;
                nextFragmentToTry = DIRECTION_PREVIOUS;
                // compare video with PTS of previous segment
                iso13818_1::PCR estimatedPrevPts = ptsToCheck - iso13818_1::PCR().fromMilliseconds(durationToCheck);
                DurationMs deltaPreviousSeg = (currentVideoPts - estimatedPrevPts).toMilliseconds();
                if (deltaPreviousSeg > 0) {
                    // target in-between current and previous, see which is better
                    if (llabs(deltaCurrentSeg) < llabs(deltaPreviousSeg)) {
                        if (verboseLogging) {
                            if (llabs(deltaCurrentSeg) > MAX_PTS_DELTA) {
                                LOG_MESSAGE("Position: " + to_string(streamType) + " not synced with video, but close as possible, accepting but expect A/V sync problems."
                                    + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                                    + " prev delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaPreviousSeg)));
                            } else {
                                LOG_LOW("Position: " + to_string(streamType) + " not synced with video, but close as possible, accepting."
                                    + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                                    + " prev delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaPreviousSeg)));
                            }
                        }
                        nextFragmentToTry = DIRECTION_NONE;
                        goodMatch = true;
                    }
                }
                if (!goodMatch && verboseLogging) {
                    LOG_LOW("Position: " + to_string(streamType) + " not synced with video, prefer previous."
                        + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                        + " prev delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaPreviousSeg)));
                }
            } else if (deltaCurrentSeg == 0) {
                if (verboseLogging) {
                    LOG_LOW("Position: " + to_string(streamType) + " synced with video");
                }
                nextFragmentToTry = DIRECTION_NONE;
                goodMatch = true;
            } else {
                // video PTS > slot PTS
                goodMatch = false;
                nextFragmentToTry = DIRECTION_NEXT;
                // compare video with PTS of next segment
                iso13818_1::PCR estimatedNextPts = ptsToCheck + iso13818_1::PCR().fromMilliseconds(durationToCheck);
                DurationMs deltaNextSeg = (currentVideoPts - estimatedNextPts).toMilliseconds();
                if (deltaNextSeg < 0) {
                    // target in-between current and next, see which is better
                    if (llabs(deltaCurrentSeg) <= llabs(deltaNextSeg)) {
                        if (verboseLogging) {
                            if (llabs(deltaCurrentSeg) > MAX_PTS_DELTA) {
                                LOG_MESSAGE("Position: " + to_string(streamType) + " not synced with video, but close as possible, accepting but expect A/V sync problems."
                                    + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                                    + " next delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaNextSeg)));
                            } else {
                                LOG_LOW("Position: " + to_string(streamType) + " not synced with video, but close as possible, accepting."
                                    + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                                    + " next delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaNextSeg)));
                            }
                        }
                        nextFragmentToTry = DIRECTION_NONE;
                        goodMatch = true;
                    }
                }
                if (!goodMatch && verboseLogging) {
                    LOG_LOW("Position: " + to_string(streamType) + " not synced with video, prefer next."
                        + " current delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaCurrentSeg))
                        + " next delta=" + porting::lexical_cast<porting::string>(static_cast<DurationMs>(-deltaNextSeg)));
                }
            }
        } else {
            static const iso13818_1::PCR SMALL_AUDIO_SLACK = iso13818_1::PCR().fromMilliseconds(300);

            if (ptsToCheck > currentVideoPts + currentVidDurationPts) {
                // subs start too late
                goodMatch = false;
                nextFragmentToTry = DIRECTION_PREVIOUS;
            } else {
                // subs end before (or just after) the current video segment
                // But if the gap is massive, we're looking at a scenario where we've had to estimate subs PTS and done it poorly
                if (!estimatedSubsPtsPoorly(ptsToCheck, currentVideoPts, durationToCheck)
                    && ptsToCheck + iso13818_1::PCR().fromMilliseconds(durationToCheck) <= currentVideoPts + SMALL_AUDIO_SLACK) {
                    // subs end before video starts
                    goodMatch = false;
                    nextFragmentToTry = DIRECTION_NEXT;
                } else {
                    // subs end after or when video starts
                    nextFragmentToTry = DIRECTION_NONE;
                    goodMatch = true;
                }
            }
        }
        return goodMatch;
    }

    void M3u8Timeline::markMediaAsSynced(const Uri& playlistUrl) {

        M3u8TimelineMap::iterator playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            playlistTimelineIter->second.m_presentationTimeline.markMediaAsSynced();
        }
    }

    void M3u8Timeline::setNextFragmentDirection(const Uri& playlistUrl, const NEXT_FRAGMENT_DIRECTION nextFragmentDirection) {
        M3u8TimelineMap::iterator playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            playlistTimelineIter->second.m_presentationTimeline.setNextFragmentDirection(nextFragmentDirection);
        }
    }

    NEXT_FRAGMENT_DIRECTION M3u8Timeline::getNextFragmentDirection(const Uri& playlistUrl) {
        
        NEXT_FRAGMENT_DIRECTION nextFragmentDirection = DIRECTION_NEXT;
        M3u8TimelineMap::iterator playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            nextFragmentDirection = playlistTimelineIter->second.m_presentationTimeline.getNextFragmentDirection();
        }
        return nextFragmentDirection;
    }

    DurationMs M3u8Timeline::getCurrentFragmentDuration(const Uri& playlistUrl) {
        
        DurationMs fragmentDuration = 0;
        M3u8TimelineMap::iterator playlistTimelineIter;
        playlistTimelineIter = m_mapPlaylistsTimelines.find(playlistUrl);
        if(playlistTimelineIter != m_mapPlaylistsTimelines.end()) {
            fragmentDuration = playlistTimelineIter->second.m_presentationTimeline.getCurrentFragmentDuration();
        }
        return fragmentDuration;
    }

    bool M3u8Timeline::setVideoPts(const Uri& currentVideoUrl, const iso13818_1::PCR videoPts) {

        bool result = false;
        M3u8TimelineMap::iterator videoPlaylistTimelineIter;
        videoPlaylistTimelineIter = m_mapPlaylistsTimelines.find(currentVideoUrl);
        if(videoPlaylistTimelineIter != m_mapPlaylistsTimelines.end() && 
            videoPlaylistTimelineIter->second.m_presentationTimeline.isActive()) {

            videoPlaylistTimelineIter->second.m_presentationTimeline.setLastPts(videoPts);
            result = true;
        }
        return result;
    }

}; // namespace m3u8

}; // namespace abr // LCOV_EXCL_LINE

#endif

