#include "AssetTimelineResolverTest.h"

#include "AssetTimelineResolver.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "DeliveryMode.h"
#include "SegmentRange.h"
#include "StreamReferencePoint.h"
#include "SeekRequest.h"


namespace abr {


AssetTimelineResolverTest::AssetTimelineResolverTest(){

}

static const DurationMs chunkDuration = 4800;
static const unsigned int startChunk = 110;
static const unsigned int endChunk = 120;



porting::vector<ABR_SUBCHANNEL_DETAIL> createDefaultSubchannelDetail(){

    ABR_SUBCHANNEL_DETAIL subchannel[] ={
        {1,1000,480,512},
        {1,1500,480,512},
        {1,2000,480,512},
        {1,3000,480,512},
    };
    return  porting::vector<ABR_SUBCHANNEL_DETAIL>(subchannel,subchannel+4);

}

porting::shared_ptr<AssetTimelineResolver> AssetTimelineResolverTest::createAssetTimelineResolver(const porting::vector<ABR_SUBCHANNEL_DETAIL>& subchanCollection,
                                                   const bool enableVirtualLivePoint,
                                                   const DurationMs livePointGuardMs,
                                                   const ABR_ASSET_TYPE assetType,
                                                   DeliveryMode &deliveryMode,
                                                   const DurationMs segmentTargetDurationMs,
                                                   const int firstSegment,
                                                   const int lastSegment){

   UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00");
   porting::shared_ptr<AssetTimelineResolver> atlr(new AssetTimelineResolver(subchanCollection,
                                     enableVirtualLivePoint,livePointGuardMs,
                                     assetType,deliveryMode,segmentTargetDurationMs));

    for(int i = firstSegment;i<lastSegment;++i){
        atlr->add(i,segmentTargetDurationMs,segmentInstant);
        segmentInstant+=segmentTargetDurationMs;
    }

    checkAssetTimelineRanges(atlr,
                             PairOf<MediaSequenceType>(firstSegment,lastSegment-1),
                             PairOf<AssetTimeline::TimelinePositionMs>(0,segmentTargetDurationMs*(lastSegment-firstSegment-1)));

    return atlr;
}

DurationMs AssetTimelineResolverTest::getAssetDurationMs(porting::shared_ptr<AssetTimelineResolver> atlr){
    return atlr->getAssetDurationMs();
}


DurationMs AssetTimelineResolverTest::getAccurateSegmentDurationMs(porting::shared_ptr<AssetTimelineResolver> atlr,const MediaSequenceType mediaSequenceNo){
    return atlr->getAccurateSegmentDurationMs(mediaSequenceNo);
}

AssetTimeline::TimelinePositionMs AssetTimelineResolverTest::utcToTimeLine(porting::shared_ptr<AssetTimelineResolver> atlr,const UtcTimeInstant& instant) const{
    return atlr->utcToTimeLine(instant);
}


UtcTimeInstant AssetTimelineResolverTest::timeLineToUtc(porting::shared_ptr<AssetTimelineResolver> atlr,const AssetTimeline::TimelinePositionMs& instant) const{
    return atlr->timeLineToUtc(instant);
}

SeekResponse AssetTimelineResolverTest::getSeekPosition(porting::shared_ptr<AssetTimelineResolver> atlr,const SeekRequest &seekRequest){
    return atlr->getSeekPosition(seekRequest);
}

int AssetTimelineResolverTest::getCurrentPosition(porting::shared_ptr<AssetTimelineResolver> atlr,const PositionResolutionData &positionResolutionData,bool isAtVirtualLivePoint){
    atlr->m_isAtVirtualLivePoint = isAtVirtualLivePoint;
    return atlr->getCurrentPosition(positionResolutionData);
}

ABR_ASSET_TYPE AssetTimelineResolverTest::getAssetType(porting::shared_ptr<AssetTimelineResolver> atlr){
    return atlr->getAssetType();
}

AssetTimeline::TimelineReferencePoint AssetTimelineResolverTest::getReferencePoint(porting::shared_ptr<AssetTimelineResolver> atlr){

    return atlr->getReferencePoint();
}

void AssetTimelineResolverTest::restoreReferencePoint(porting::shared_ptr<AssetTimelineResolver> atlr, const AssetTimeline::TimelineReferencePoint &referencePoint){

    return atlr->restoreReferencePoint(referencePoint);
}

void AssetTimelineResolverTest::getNonTransientData(porting::shared_ptr<AssetTimelineResolver> atlr, AssetDetail::NonTransientData &nonTransientData){

    atlr->getNonTransientData(nonTransientData);
}

void AssetTimelineResolverTest::restoreNonTransientData(porting::shared_ptr<AssetTimelineResolver> atlr,const AssetDetail::NonTransientData &nonTransientData){

    atlr->restoreNonTransientData(nonTransientData);
}

PairOf<MediaSequenceType>  AssetTimelineResolverTest::getMediaSequenceRange(porting::shared_ptr<AssetTimelineResolver> atlr){
    return atlr->getMediaSequenceRange();
}


PairOf<AssetTimeline::TimelinePositionMs>  AssetTimelineResolverTest::getTimelineRange(porting::shared_ptr<AssetTimelineResolver> atlr){
    return atlr->getTimelineRange();
}

void AssetTimelineResolverTest::addChunk(porting::shared_ptr<AssetTimelineResolver> atlr, const int segmentNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime){
    atlr->add(segmentNo,segmentDurationMs,segmentStartTime);
}

void AssetTimelineResolverTest::checkAssetTimelineRanges(porting::shared_ptr<AssetTimelineResolver> atlr, const PairOf<MediaSequenceType>& mediaSegRange, const PairOf<AssetTimeline::TimelinePositionMs>& timeLineRange){

    PairOf<MediaSequenceType> atlr_mediaSegRange = atlr->getMediaSequenceRange();
    EXPECT_EQ(atlr_mediaSegRange.first,mediaSegRange.first);
    EXPECT_EQ(atlr_mediaSegRange.second,mediaSegRange.second);
    PairOf<AssetTimeline::TimelinePositionMs> atlr_timeLineRange = atlr->getTimelineRange();
    EXPECT_EQ(atlr_timeLineRange.first,timeLineRange.first);
    EXPECT_EQ(atlr_timeLineRange.second,timeLineRange.second);
}



static porting::shared_ptr<AssetTimelineResolver> createAssetTimelineResolverForTestWithDifferentSegmentDurations(AssetTimelineResolverTest* test,bool isLive, DeliveryMode &dm) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00");
    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DurationMs livePointGuardMs = chunkDuration*2;
    porting::shared_ptr<AssetTimelineResolver> atlr =  porting::shared_ptr<AssetTimelineResolver>( test->createAssetTimelineResolver(subchanCollection,
                               isLive,
                               livePointGuardMs,
                               (isLive?ABR_ASSET_TYPE_LIVE:ABR_ASSET_TYPE_VOD),
                               dm,chunkDuration,200,201));
    EXPECT_EQ(test->getAssetDurationMs(atlr),0);
    test->addChunk(atlr,199,5400,segmentInstant);
    EXPECT_EQ(test->getAssetDurationMs(atlr),5400);
    segmentInstant+=5400;
    test->addChunk(atlr,202,4800,segmentInstant);
    EXPECT_EQ(test->getAssetDurationMs(atlr),5400+(4800*2));
    segmentInstant+=4800;
    test->addChunk(atlr,203,5700,segmentInstant);
    segmentInstant+=5700;
    test->addChunk(atlr,204,5700,segmentInstant);
    segmentInstant+=5700;
    test->addChunk(atlr,205,5700,segmentInstant);
    EXPECT_EQ(test->getAssetDurationMs(atlr),5400+(4800*3)+(5700*2));
    test->checkAssetTimelineRanges(atlr,PairOf<MediaSequenceType>(199,205),PairOf<AssetTimeline::TimelinePositionMs>(-5400,(4800*3)+(5700*2)));
    return atlr;
}


TEST_F(AssetTimelineResolverTest, getAssetDurationTest){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver>  atlr( createAssetTimelineResolver(subchanCollection,
                               false,
                               livePointGuardMs,
                               ABR_ASSET_TYPE_VOD,
                               dm,chunkDuration,startChunk,endChunk));

    EXPECT_EQ(getAssetDurationMs(atlr),static_cast<int>(chunkDuration*(endChunk-startChunk-1)));
}





TEST_F(AssetTimelineResolverTest, getAccurateSegmentDurationMsTest){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              false,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_VOD,
                              dm,chunkDuration,startChunk,endChunk);

    for (unsigned int seq = startChunk+1;seq<endChunk;++seq){
        EXPECT_EQ(getAccurateSegmentDurationMs(atlr,seq),chunkDuration);
    }

}




TEST_F(AssetTimelineResolverTest, getAccurateSegmentDurationMsWithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,false,dm);

    EXPECT_EQ(getAssetDurationMs(atlr),5400+(4800*3)+(5700*2));
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,199),5400);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,200),4800);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,201),4800);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,202),4800);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,203),5700);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,204),5700);
    EXPECT_EQ(getAccurateSegmentDurationMs(atlr,205),5700);


}



TEST_F(AssetTimelineResolverTest, vodGetSeekPosition_ABR_POSITION_START_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              false,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_VOD,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 110;
    unsigned int start = startChunk;
    unsigned int end = endChunk;
    SegmentRange segRange(4, 0, false, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,0));
    SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);


    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    SeekResponse response2 = getSeekPosition(atlr,sr2);
    unsigned long seekPosition2 = response2.getSegmentId();


    EXPECT_EQ(seekPosition,start);
    EXPECT_EQ(seekPosition2,seekPosition);


 }




TEST_F(AssetTimelineResolverTest, vodGetSeekPosition_ABR_POSITION_START_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,false,dm);


    unsigned int tunePosition = 203;
    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(4, 0, false, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();
    EXPECT_EQ(seekPosition,start);


    SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,0));
    SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response2 = getSeekPosition(atlr,sr2);
    unsigned long seekPosition2 = response2.getSegmentId();
    EXPECT_EQ(seekPosition2,seekPosition);



 }





TEST_F(AssetTimelineResolverTest, vodGetSeekPosition_ABR_POSITION_END_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              false,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_VOD,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 110;
    unsigned int start = startChunk;
    unsigned int end = endChunk;
    SegmentRange segRange(4, 0, false, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();


    EXPECT_EQ(seekPosition,endChunk-1);

    SeekRequest::UtcInstantSeekPosition uIp1(timeLineToUtc(atlr,0));
    SeekRequest sr2(uIp1, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response2 = getSeekPosition(atlr,sr2);
    unsigned long seekPosition2 = response2.getSegmentId();

    EXPECT_EQ(seekPosition2,start);

    SeekRequest::UtcInstantSeekPosition uIp2(timeLineToUtc(atlr,43200));
    SeekRequest sr3(uIp2, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response3 = getSeekPosition(atlr,sr3);
    unsigned long seekPosition3 = response3.getSegmentId();

    EXPECT_EQ(seekPosition3,end-1);


 }





TEST_F(AssetTimelineResolverTest, vodGetSeekPosition_ABR_POSITION_END_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,false,dm);


    unsigned int tunePosition = 199;
    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(4, 0, false, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,end);


    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);
    {
        SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,range.first));
        SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
        SeekResponse response2 = getSeekPosition(atlr,sr2);
        unsigned long seekPosition2 = response2.getSegmentId();
        EXPECT_EQ(seekPosition2,start);
    }
    {
        SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,range.second));
        SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
        SeekResponse response2 = getSeekPosition(atlr,sr2);
        unsigned long seekPosition2 = response2.getSegmentId();
        EXPECT_EQ(seekPosition2,end-1);
    }

 }



TEST_F(AssetTimelineResolverTest, liveGetSeekPosition_ABR_POSITION_START_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_LIVE,
                              dm,chunkDuration,startChunk,endChunk);




    unsigned int start = startChunk;
    unsigned int end = endChunk;
    for (unsigned int tunePosition = start;tunePosition<end;tunePosition++){
       SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
       SystemCounter sc(0);
       deliverer::DeliveryClock dc(sc);
       dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
       StreamReferencePoint srp;
       SeekRequest::TimeLineMsSeekPosition tlsp(0U);
       SeekRequest sr(tlsp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

       SeekResponse response = getSeekPosition(atlr,sr);
       unsigned long seekPosition = response.getSegmentId();

       EXPECT_EQ(seekPosition,tunePosition);
    }
 }



TEST_F(AssetTimelineResolverTest, liveGetSeekPosition_ABR_POSITION_START_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);



    unsigned int start = 199;
    unsigned int end = 205;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);
    for (unsigned int tunePosition = start;tunePosition<end;tunePosition++){
       SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
       SystemCounter sc(0);
       deliverer::DeliveryClock dc(sc);
       dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
       StreamReferencePoint srp;
       SeekRequest::TimeLineMsSeekPosition tlsp(0U);
       SeekRequest sr(tlsp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

       SeekResponse response = getSeekPosition(atlr,sr);
       unsigned long seekPosition = response.getSegmentId();

       EXPECT_EQ(seekPosition,tunePosition);

       {
           SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,range.first));
           SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
           SeekResponse response2 = getSeekPosition(atlr,sr2);
           unsigned long seekPosition2 = response2.getSegmentId();
           EXPECT_EQ(seekPosition2,start);
       }
       {
           SeekRequest::UtcInstantSeekPosition uIp(timeLineToUtc(atlr,range.second));
           SeekRequest sr2(uIp, ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
           SeekResponse response2 = getSeekPosition(atlr,sr2);
           unsigned long seekPosition2 = response2.getSegmentId();
           EXPECT_EQ(seekPosition2,end-1);
       }

    }
 }





TEST_F(AssetTimelineResolverTest, liveGetSeekPosition_ABR_POSITION_END_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_LIVE,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 110;
    unsigned int start = startChunk;
    unsigned int end = endChunk;
    unsigned int basepoint=117;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,basepoint);


 }



TEST_F(AssetTimelineResolverTest, liveGetSeekPosition_ABR_POSITION_END_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int tunePosition = 199;
    unsigned int start = 199;
    unsigned int end = 205;
    unsigned int basepoint=203;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0U);
    SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);

    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,basepoint);


 }







TEST_F(AssetTimelineResolverTest, vodGetCurrentPosition_ABR_POSITION_START_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_VOD,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 110;
    unsigned int start = startChunk;
    unsigned int end = endChunk;
    unsigned int currentChunk=117;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    unsigned int position;

    PositionResolutionData prData0(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, currentChunk, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
    position = getCurrentPosition(atlr,prData0);
    EXPECT_EQ(position,(currentChunk-start)*chunkDuration);


 }







TEST_F(AssetTimelineResolverTest, vodGetCurrentPosition_ABR_POSITION_START_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,false,dm);


    unsigned int tunePosition = 199;
    unsigned int start = 199;
    unsigned int end = 205;
    unsigned int currentChunk=203;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    unsigned int position;

    PositionResolutionData prData0(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, currentChunk, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
    position = getCurrentPosition(atlr,prData0);
    EXPECT_EQ(position,19800U);


 }




TEST_F(AssetTimelineResolverTest, liveGetCurrentPosition_ABR_POSITION_START_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_LIVE,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 110;
    unsigned int start = startChunk;
    unsigned int end = endChunk;

    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    unsigned int position;
    for (unsigned int segment_to_be_deliver = start;
        segment_to_be_deliver<end;
        ++segment_to_be_deliver){
       PositionResolutionData prData0(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, segment_to_be_deliver, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
       position = getCurrentPosition(atlr,prData0);
       EXPECT_EQ(position,(segment_to_be_deliver-startChunk)*chunkDuration);
    }


 }





TEST_F(AssetTimelineResolverTest, liveGetCurrentPosition_ABR_POSITION_START_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);


    unsigned int tunePosition = 199;
    unsigned int start = 199;
    unsigned int end = 205;

    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    unsigned int expected_position[] = {0,5400,10200,15000,19800,25500};
    unsigned int position;
    for (unsigned int segment_to_be_deliver = start;
        segment_to_be_deliver<end;
        ++segment_to_be_deliver){
       PositionResolutionData prData0(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, segment_to_be_deliver, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
       position = getCurrentPosition(atlr,prData0);
       EXPECT_EQ(position,expected_position[segment_to_be_deliver-start]);
    }


 }



TEST_F(AssetTimelineResolverTest, liveGetCurrentPosition_ABR_POSITION_END_POINT_Test){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_LIVE,
                              dm,chunkDuration,startChunk,endChunk);


    unsigned int tunePosition = 117;
    unsigned int start = startChunk;
    unsigned int end = endChunk;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    int position = -1;


    for (unsigned int segment_to_be_deliver = 116; // one behind the base point for m3u8
        segment_to_be_deliver< end;
        ++segment_to_be_deliver
        ){
       PositionResolutionData prData0(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, segment_to_be_deliver, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
       position = getCurrentPosition(atlr,prData0,true);
       EXPECT_EQ(position,0);
    }


 }




TEST_F(AssetTimelineResolverTest, liveGetCurrentPosition_ABR_POSITION_END_POINT_WithDifferentSegmentDurastionsTest){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int tunePosition = 203;
    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    int position = -1;
    for (unsigned int segment_to_be_deliver = 202; // one behind the base point for m3u8
        segment_to_be_deliver< end;
        ++segment_to_be_deliver
        ){
       PositionResolutionData prData0(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, segment_to_be_deliver, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get());
       position = getCurrentPosition(atlr,prData0,true);
       EXPECT_EQ(position,0);
    }


 }


TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPosition_begin){

        porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
        DeliveryMode dm;
        DurationMs livePointGuardMs = chunkDuration*2;

        porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                              true,
                              livePointGuardMs,
                              ABR_ASSET_TYPE_LIVE,
                              dm,chunkDuration,startChunk,endChunk);

        unsigned int start = startChunk;
        unsigned int end = endChunk;
        PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);

        SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
        SystemCounter sc(0);
        deliverer::DeliveryClock dc(sc);
        dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
        StreamReferencePoint srp;

        SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.first));
        SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, start, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
        SeekResponse response = getSeekPosition(atlr,sr);
        unsigned long seekPosition = response.getSegmentId();

        EXPECT_EQ(seekPosition,start);



}


TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPositionWithDifferentSegmentDurastions_begin){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);


    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.first));
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, end, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,start);



}

TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPosition_Beforebegin){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                          true,
                          livePointGuardMs,
                          ABR_ASSET_TYPE_LIVE,
                          dm,chunkDuration,startChunk,endChunk);

    unsigned int start = startChunk;
    unsigned int end = endChunk;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);

    SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.first)- (4 * 60 * 1000));// substract 4 minutes
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, start, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,start);



}


TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPositionWithDifferentSegmentDurastions_Beforebegin){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);


    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.first) - (4 * 60 * 1000));// substract 4 minutes
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, end, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,start);


}


TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPosition_end){
    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                          true,
                          livePointGuardMs,
                          ABR_ASSET_TYPE_LIVE,
                          dm,chunkDuration,startChunk,endChunk);

    unsigned int start = startChunk;
    unsigned int end = endChunk;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);

    SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.second));
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, start, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,end - 1);

}

TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPositionWithDifferentSegmentDurastions_end){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);


    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.second ));
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, end, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,end -1 );//first is negative, see how this timeline is constructed.

}


TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPosition_afterend){

    porting::vector<ABR_SUBCHANNEL_DETAIL>  subchanCollection = createDefaultSubchannelDetail();
    DeliveryMode dm;
    DurationMs livePointGuardMs = chunkDuration*2;

    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolver(subchanCollection,
                          true,
                          livePointGuardMs,
                          ABR_ASSET_TYPE_LIVE,
                          dm,chunkDuration,startChunk,endChunk);

    unsigned int start = startChunk;
    unsigned int end = endChunk;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);

    SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;

    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.second) + (4 * 60 * 1000));// add 4 minutes
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, start, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,end - 1);
    EXPECT_EQ(response.getBoundaryClipping(),ABR_SEEK_CLIPPED_END);


}

TEST_F(AssetTimelineResolverTest, liveGetUTCSeekPositionWithDifferentSegmentDurastions_afterend){

    DeliveryMode dm;
    porting::shared_ptr<AssetTimelineResolver> atlr = createAssetTimelineResolverForTestWithDifferentSegmentDurations(this,true,dm);

    unsigned int start = 199;
    unsigned int end = 205;
    SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(sc.get()),iso13818_1::PCR(0));
    StreamReferencePoint srp;
    PairOf<AssetTimeline::TimelinePositionMs> range = getTimelineRange(atlr);


    SeekRequest::UtcInstantSeekPosition uIp (timeLineToUtc(atlr,range.second) + (4 * 60 * 1000));// add 4 minutes
    SeekRequest sr(uIp, ABR_POSITION_START_POINT, segRange, 0, srp, dc, end, iso13818_1::PCR().fromMilliseconds(sc.get()), sc.get(), ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = getSeekPosition(atlr,sr);
    unsigned long seekPosition = response.getSegmentId();

    EXPECT_EQ(seekPosition,end);
    EXPECT_EQ(response.getBoundaryClipping(),ABR_SEEK_CLIPPED_END);

}




}
