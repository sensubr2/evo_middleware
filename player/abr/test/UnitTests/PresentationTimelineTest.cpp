/*
* Copyright (c) Synamedia.All rights reserved
*/

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PresentationTimelineTest.h"

namespace abr {
namespace m3u8 {

TEST_F(PresentationTimelineTest, testPresentationTimeline) {

    // Create
    PresentationTimeline presentationTimeline;
    EXPECT_FALSE(presentationTimeline.getLastPts().isValid());

    // Deactivate
    presentationTimeline.deactivateMedia();
    EXPECT_FALSE(presentationTimeline.isActive());
    EXPECT_FALSE(presentationTimeline.isSynced());

    // Activate
    presentationTimeline.activateMedia();
    EXPECT_TRUE(presentationTimeline.isActive());
    EXPECT_FALSE(presentationTimeline.isSynced());

    // Reset
    presentationTimeline.resetPresentationTimeline();
    EXPECT_EQ(INVALID_POSITION, presentationTimeline.getCurrentPosition().playlistPosition);
    EXPECT_EQ(DIRECTION_NONE, presentationTimeline.getNextFragmentDirection());

    // SetPendingPosition and UpdateCurrentPosition
    CurrentPosition positionToSet;
    positionToSet.playlistPosition = 10000;
    presentationTimeline.setPendingPosition(positionToSet, 2000, m3u8::DIRECTION_NEXT);
    presentationTimeline.updateCurrentPosition();
    CurrentPosition positionToCheck = presentationTimeline.getCurrentPosition();
    EXPECT_EQ(10000, positionToCheck.playlistPosition);
    EXPECT_EQ(10000, positionToCheck.presentationPosition);
    EXPECT_EQ(2000, presentationTimeline.getCurrentFragmentDuration());
    EXPECT_EQ(m3u8::DIRECTION_NEXT, presentationTimeline.getNextFragmentDirection());

    // Mark as synced
    presentationTimeline.markMediaAsSynced();
    EXPECT_TRUE(presentationTimeline.isActive());
    EXPECT_TRUE(presentationTimeline.isSynced());
}

} // namespace m3u8
} // namespace abr

#endif
