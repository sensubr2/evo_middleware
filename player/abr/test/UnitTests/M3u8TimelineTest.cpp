/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8TimelineTest.h"

namespace abr {
namespace m3u8 {

void M3u8TimelineTest::checkSynchronization(
    iso13818_1::PCR currentVideoPts, DurationMs currentVideoDuration, 
    iso13818_1::PCR ptsToCheck, DurationMs durationToCheck, 
    bool synced, NEXT_FRAGMENT_DIRECTION nextFragmentToTry,
    ABR_STREAM_TYPE streamType = ABR_STREAM_AUDIO) {
    
    NEXT_FRAGMENT_DIRECTION nextFragment;
    M3u8Timeline m3u8Timeline;
    
    EXPECT_EQ(synced, m3u8Timeline.isPtsSynchronizedWithVideo(
        currentVideoPts, currentVideoDuration, ptsToCheck, durationToCheck, nextFragment, streamType, false));

    if(!synced) {
        EXPECT_EQ(nextFragmentToTry, nextFragment);
    }
}

TEST_F(M3u8TimelineTest, samePtsSlightlyShorterExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2880), 9900 /*less than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, samePtsSlightlyLongerExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2880), 10100 /*less than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, samePtsShorterExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2880), 9600 /*more than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, samePtsLongerExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2880), 10400 /*more than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, smallerExtMediaPtsSameDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2480), 10000, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationLateNearPts) {
    // audio is 320ms ahead of video, but up to 7.5 seconds out of sync is allowed if closer than other segments
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2680), 10000,
                         iso13818_1::PCR().fromMilliseconds(3000), 10000,
                         true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationLateMiddlePts) {
    // audio is 5000ms ahead of video, exactly 1/2 segment duration, prefer earlier segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(3000), 10000,
        iso13818_1::PCR().fromMilliseconds(8000), 10000,
        false, DIRECTION_PREVIOUS);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationEarlyMiddlePts) {
    // audio is 5000ms behind video, exactly 1/2 segment duration, prefer earlier segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(8000), 10000,
        iso13818_1::PCR().fromMilliseconds(3000), 10000,
        true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationEarlyNearPts) {
    // audio is 320ms before video, but up to 7.5 seconds out of sync is allowed if closer than other segments
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(3000), 10000,
                         iso13818_1::PCR().fromMilliseconds(2680), 10000,
                         true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationLateFarPts) {
    // audio is 5320ms ahead of video, previous segment is a better match, and less than 7.5 seconds of correction needed
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2680), 10000, 
                         iso13818_1::PCR().fromMilliseconds(8000), 10000, 
                         false, DIRECTION_PREVIOUS);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDurationEarlyFarPts) {
    // audio is 5320ms behind video, next segment is a better match, and less than 7.5 seconds of correction needed
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(8000), 10000,
                         iso13818_1::PCR().fromMilliseconds(2680), 10000,
                         false, DIRECTION_NEXT);
}


TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sLateNearPts) {
    // audio is 320ms ahead of video, but up to 7.5 seconds out of sync is allowed if closer than other segments
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2680), 2000,
        iso13818_1::PCR().fromMilliseconds(3000), 2000,
        true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sLateMiddlePts) {
    // audio is 1000ms ahead of video, exactly 1/2 segment duration, prefer earlier segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(3000), 2000,
        iso13818_1::PCR().fromMilliseconds(4000), 2000,
        false, DIRECTION_PREVIOUS);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sEarlyMiddlePts) {
    // audio is 1000ms behind video, exactly 1/2 segment duration, prefer earlier segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(4000), 2000,
        iso13818_1::PCR().fromMilliseconds(3000), 2000,
        true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sEarlyNearPts) {
    // audio is 320ms before video, but up to 7.5 seconds out of sync is allowed if closer than other segments
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(3000), 2000,
        iso13818_1::PCR().fromMilliseconds(2680), 2000,
        true, DIRECTION_NONE);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sLateFarPts) {
    // audio is 5320ms ahead of video, previous segment is a better match, and less than 7.5 seconds of correction needed
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2680), 2000,
        iso13818_1::PCR().fromMilliseconds(8000), 2000,
        false, DIRECTION_PREVIOUS);
}

TEST_F(M3u8TimelineTest, biggerExtMediaPtsSameDuration2sEarlyFarPts) {
    // audio is 5320ms behind video, next segment is a better match, and less than 7.5 seconds of correction needed
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(8000), 2000,
        iso13818_1::PCR().fromMilliseconds(2680), 2000,
        false, DIRECTION_NEXT);
}

TEST_F(M3u8TimelineTest, smallerExtMediaPtsShorterExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2480), 9600 /*more than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}

TEST_F(M3u8TimelineTest, smallerExtMediaPtsLongerExtMediaDuration) {

    checkSynchronization(iso13818_1::PCR().fromMilliseconds(2880), 10000, 
                         iso13818_1::PCR().fromMilliseconds(2480), 10400 /*more than 300 ms difference*/, 
                         true, DIRECTION_NONE /*not checked*/);
}


// All above are audio, these are subtitles, which uses a different Sync process
TEST_F(M3u8TimelineTest, subsStartTooFarAhead) {
    // subs too far ahead
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(5000), 10000, 
                         iso13818_1::PCR().fromMilliseconds(16000), 9600, 
                         false, DIRECTION_PREVIOUS, ABR_STREAM_SUBTITLE);
}

TEST_F(M3u8TimelineTest, subsStartNearEnd) {
    // subs start near end of current video segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(5000), 10000, 
                         iso13818_1::PCR().fromMilliseconds(15000), 9600, 
                         true, DIRECTION_NONE, ABR_STREAM_SUBTITLE);
}

TEST_F(M3u8TimelineTest, subsStartBeforeButEndInside) {
    // Subs start before but continue into current video segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(5000), 10000, 
                         iso13818_1::PCR().fromMilliseconds(4000), 8600, 
                         true, DIRECTION_NONE, ABR_STREAM_SUBTITLE);
}

TEST_F(M3u8TimelineTest, subsStartAndEndBefore) {
    // Subs start and finish before start of video segment
    checkSynchronization(iso13818_1::PCR().fromMilliseconds(12000), 10000, 
                         iso13818_1::PCR().fromMilliseconds(1000), 10000, 
                         false, DIRECTION_NEXT, ABR_STREAM_SUBTITLE);
}


TEST_F(M3u8TimelineTest, updateAndIncrementTimeline) {
    M3u8Timeline timeline;
    porting::map<Uri, ABR_STREAM_TYPE> playlistsUrls;

    // Add some playlists
    Uri videoUri("video_playlist");
    playlistsUrls.insert(porting::make_pair(videoUri, ABR_STREAM_VIDEO));

    Uri audioUri("audio_playlist");
    playlistsUrls.insert(porting::make_pair(audioUri, ABR_STREAM_AUDIO));

    Uri subtitleUri("subtitle_playlist");
    playlistsUrls.insert(porting::make_pair(subtitleUri, ABR_STREAM_SUBTITLE));

    // Deactivate them (add them in the M3u8Timeline)
    timeline.deactivateInactiveMediaPlaylists(playlistsUrls);
    
    // Activate them
    timeline.activateSelectedMediaPlaylist(videoUri);
    timeline.activateSelectedMediaPlaylist(videoUri);
    timeline.activateSelectedMediaPlaylist(videoUri);

    // Update video timeline
    CurrentPosition downloadPosition;
    downloadPosition.playlistPosition = 7000;
    timeline.setPendingPosition(videoUri, downloadPosition, 5000, m3u8::DIRECTION_NONE);
    downloadPosition.playlistPosition = 10000;
    timeline.setPendingPosition(videoUri, downloadPosition, 5000, m3u8::DIRECTION_NEXT);
    timeline.updateCurrentPosition(videoUri);
    EXPECT_EQ(10000, timeline.getCurrentPosition(videoUri).playlistPosition);
    EXPECT_EQ(10000, timeline.getCurrentPosition(videoUri).presentationPosition);

    // Update audio timeline
    downloadPosition.playlistPosition = 2000;
    timeline.setPendingPosition(audioUri, downloadPosition, 2000, m3u8::DIRECTION_NEXT);
    downloadPosition.playlistPosition = 3000;
    timeline.setPendingPosition(audioUri, downloadPosition, 2000, m3u8::DIRECTION_NEXT);
    timeline.updateCurrentPosition(audioUri);
    EXPECT_EQ(3000, timeline.getCurrentPosition(audioUri).playlistPosition);
    EXPECT_EQ(3000, timeline.getCurrentPosition(audioUri).presentationPosition);

    // Update subtitle timeline
    downloadPosition.playlistPosition = 3000;
    timeline.setPendingPosition(subtitleUri, downloadPosition, 3000, m3u8::DIRECTION_NEXT);
    downloadPosition.playlistPosition = 4000;
    timeline.setPendingPosition(subtitleUri, downloadPosition, 3000, m3u8::DIRECTION_NEXT);
    timeline.updateCurrentPosition(subtitleUri);
    EXPECT_EQ(4000, timeline.getCurrentPosition(subtitleUri).playlistPosition);
    EXPECT_EQ(4000, timeline.getCurrentPosition(subtitleUri).presentationPosition);

}

} // namespace m3u8
} // namespace abr

#endif
