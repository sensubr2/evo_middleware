#ifndef ASSETTIMELINETEST_H
#define ASSETTIMELINETEST_H


#include "gtest/gtest.h"

namespace abr {

class AssetTimeline;

class AssetTimelineTest: public ::testing::Test {

public:
    AssetTimelineTest();
    size_t getTimeLineSize(const AssetTimeline& tl);

    void checkRanges(const AssetTimeline& tl,int seqFirst,int seqLast,int timeFirts,int TimeLast);
    void dumpTimeLine(const AssetTimeline& tl);
    void checkTimeLineValues(const AssetTimeline& tl,const porting::list<AssetTimeline::TimelineReferencePoint>& timeLineValues);

};


} // namespace abr
#endif // ASSETTIMELINETEST_H
