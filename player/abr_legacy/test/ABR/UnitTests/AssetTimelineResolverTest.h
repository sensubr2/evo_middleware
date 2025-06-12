#ifndef ASSETTIMELINERESOLVERTEST_H
#define ASSETTIMELINERESOLVERTEST_H


#include "gtest/gtest.h"
#include "AssetTimelineResolver.h"

namespace abr {


class AssetTimelineResolverTest: public ::testing::Test {
public:
    AssetTimelineResolverTest();

    porting::shared_ptr<AssetTimelineResolver> createAssetTimelineResolver(const porting::vector<ABR_SUBCHANNEL_DETAIL>& subchanCollection,
                                                       const bool enableVirtualLivePoint,
                                                       const DurationMs livePointGuardMs,
                                                       const ABR_ASSET_TYPE assetType,
                                                       DeliveryMode &deliveryMode,
                                                       const DurationMs segmentTargetDurationMs, const int firstSegment, const int lastSegment);


    DurationMs getAssetDurationMs(porting::shared_ptr<AssetTimelineResolver> atlr);

    DurationMs getAccurateSegmentDurationMs(porting::shared_ptr<AssetTimelineResolver>, const MediaSequenceType mediaSequenceNo);

    AssetTimeline::TimelinePositionMs utcToTimeLine(porting::shared_ptr<AssetTimelineResolver> atlr,const UtcTimeInstant& instant) const;

    UtcTimeInstant timeLineToUtc(porting::shared_ptr<AssetTimelineResolver> atlr,const AssetTimeline::TimelinePositionMs& instant) const;

    SeekResponse getSeekPosition(porting::shared_ptr<AssetTimelineResolver> atlr, const SeekRequest &seekRequest);

    int getCurrentPosition(porting::shared_ptr<AssetTimelineResolver>, const PositionResolutionData &positionResolutionData, bool isAtVirtualLivePoint =false);

    ABR_ASSET_TYPE getAssetType(porting::shared_ptr<AssetTimelineResolver>);

    AssetTimeline::TimelineReferencePoint getReferencePoint(porting::shared_ptr<AssetTimelineResolver> atlr);

    void restoreReferencePoint(porting::shared_ptr<AssetTimelineResolver> atlr,const AssetTimeline::TimelineReferencePoint &referencePoint);

    void getNonTransientData(porting::shared_ptr<AssetTimelineResolver> atlr,AssetDetail::NonTransientData &nonTransientData);

    void restoreNonTransientData(porting::shared_ptr<AssetTimelineResolver> atlr, const AssetDetail::NonTransientData &nonTransientData);

    PairOf<MediaSequenceType>  getMediaSequenceRange(porting::shared_ptr<AssetTimelineResolver> atlr);

    PairOf<AssetTimeline::TimelinePositionMs>  getTimelineRange(porting::shared_ptr<AssetTimelineResolver> atlr);


    //-----

    void addChunk(porting::shared_ptr<AssetTimelineResolver> atlr, const int segmentNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime);
    void checkAssetTimelineRanges(porting::shared_ptr<AssetTimelineResolver> atlr, const PairOf<MediaSequenceType>& mediaSegRange, const PairOf<AssetTimeline::TimelinePositionMs>& timeLineRange);


};

}

#endif // ASSETTIMELINERESOLVERTEST_H
