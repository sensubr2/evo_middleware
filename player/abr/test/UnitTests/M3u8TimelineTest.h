#ifndef M3U8TIMELINETEST_H
#define M3U8TIMELINETEST_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "gtest/gtest.h"
#include "M3u8Timeline.h"
#include "AsyncCallbackHelper.h"

namespace abr {
namespace m3u8 {

class M3u8TimelineTest: public ::testing::Test {

public:
    void checkSynchronization(iso13818_1::PCR currentVideoPts, DurationMs currentVideoDuration, 
                          iso13818_1::PCR ptsToCheck, DurationMs durationToCheck, 
                          bool synced, NEXT_FRAGMENT_DIRECTION nextFragmentToTry,
                          ABR_STREAM_TYPE streamType);
};

} // namespace m3u8
} // namespace abr

#endif

#endif


