#include "AssetTimeline.h"
#include "AssetTimelineTest.h"


namespace abr {


AssetTimelineTest::AssetTimelineTest()
{
}

size_t AssetTimelineTest::getTimeLineSize(const AssetTimeline& tl){
    return tl.m_timeline.size();
}

void AssetTimelineTest::checkRanges(const AssetTimeline& tl,int seqFirst,int seqLast,int timeFirts,int TimeLast){
    PairOf<MediaSequenceType> mediaSegRange = tl.getMediaSequenceRange();
    EXPECT_EQ(mediaSegRange.first,seqFirst);
    EXPECT_EQ(mediaSegRange.second,seqLast);
    PairOf<AssetTimeline::TimelinePositionMs> tiemLineRange = tl.getTimelineRange();
    EXPECT_EQ(tiemLineRange.first,timeFirts);
    EXPECT_EQ(tiemLineRange.second,TimeLast);

}

 void AssetTimelineTest::dumpTimeLine(const AssetTimeline& tl){
     for (AssetTimeline::Timeline::const_iterator it = tl.m_timeline.begin();
          it != tl.m_timeline.end();++it){

         LOG_MESSAGE("seq  : " + porting::lexical_cast<porting::string>(it->first)+
                    "  time : " + porting::lexical_cast<porting::string>(it->second.timelinePositionMs)+
                     "  UTC time : " +porting::lexical_cast<porting::string>(it->second.utcTimeInstant())
                     );
     }

 }


 void AssetTimelineTest::checkTimeLineValues(const AssetTimeline& tl,const porting::list<AssetTimeline::TimelineReferencePoint>& timeLineValues){

     AssetTimeline::Timeline::const_iterator tlit = tl.m_timeline.begin();
     porting::list<AssetTimeline::TimelineReferencePoint>::const_iterator vit = timeLineValues.begin();
     for (;
          tlit!=tl.m_timeline.end()&&
          vit!=timeLineValues.end();
          ++tlit,++vit){
         EXPECT_EQ(tlit->first,vit->first);

         EXPECT_EQ(tlit->second.timelinePositionMs,vit->second);
     }
     EXPECT_TRUE(tlit==tl.m_timeline.end());
     EXPECT_TRUE(vit==timeLineValues.end());

 }



TEST_F(AssetTimelineTest, newTimelineShoulBeEmpty ) {

    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());
    checkRanges(assetTimeline,0,0,0,0);
    checkTimeLineValues(assetTimeline,porting::list<AssetTimeline::TimelineReferencePoint>());

    UtcTimeInstant posInstant("2013-08-27T02:30:47-04:00");
    AssetTimeline::MediaSequencePositionResolution prUtc = assetTimeline.resolveByUtcTimeInstan(posInstant);

}


TEST_F(AssetTimelineTest, AddingConsecutiveValuesToTimeLine) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(1,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    for (MediaSequenceType seq = 2;seq<11;seq++){
        assetTimeline.add(seq,duration,segmentInstant);
        segmentInstant+=duration;
    }
    EXPECT_EQ(getTimeLineSize(assetTimeline),10U);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                 AssetTimeline::TimelineReferencePoint(1,0))
                (AssetTimeline::TimelineReferencePoint(2,duration))
                (AssetTimeline::TimelineReferencePoint(3,duration*2))
                (AssetTimeline::TimelineReferencePoint(4,duration*3))
                (AssetTimeline::TimelineReferencePoint(5,duration*4))
                (AssetTimeline::TimelineReferencePoint(6,duration*5))
                (AssetTimeline::TimelineReferencePoint(7,duration*6))
                (AssetTimeline::TimelineReferencePoint(8,duration*7))
                (AssetTimeline::TimelineReferencePoint(9,duration*8))
                (AssetTimeline::TimelineReferencePoint(10,duration*9));

    checkTimeLineValues(assetTimeline,result);
}




TEST_F(AssetTimelineTest, AddingBeforeInitialPointToTimeLine) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    assetTimeline.add(197,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),3U);
    checkRanges(assetTimeline,197,199,duration*(-2),0);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                 AssetTimeline::TimelineReferencePoint(197,duration*-2))
                (AssetTimeline::TimelineReferencePoint(198,duration*-1))
                (AssetTimeline::TimelineReferencePoint(199,0));
    checkTimeLineValues(assetTimeline,result);


}



TEST_F(AssetTimelineTest, AddingValuesInTheMiddleOfTheTimeLine) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(200,duration,segmentInstant);
    EXPECT_FALSE(assetTimeline.isEmpty());
    segmentInstant+=duration;
    assetTimeline.add(204,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),5U);
    checkRanges(assetTimeline,200,204,0,duration*4);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                 AssetTimeline::TimelineReferencePoint(200,0))
                (AssetTimeline::TimelineReferencePoint(201,duration))
                (AssetTimeline::TimelineReferencePoint(202,duration*2))
                (AssetTimeline::TimelineReferencePoint(203,duration*3))
                (AssetTimeline::TimelineReferencePoint(204,duration*4));
    checkTimeLineValues(assetTimeline,result);

}


TEST_F(AssetTimelineTest, rangeValuesShouldBeFirtsAndLast) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(1,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    for (MediaSequenceType seq = 2;seq<11;seq++){
        assetTimeline.add(seq,duration,segmentInstant);
        segmentInstant+=duration;
    }
    EXPECT_EQ(getTimeLineSize(assetTimeline),10U);

    checkRanges(assetTimeline,1,10,0,duration*9);

}



TEST_F(AssetTimelineTest, getMediaSequenceDurationMsTest) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(1,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    for (MediaSequenceType seq = 2;seq<11;seq++){
        assetTimeline.add(seq,duration,segmentInstant);
        segmentInstant+=duration;
    }
    EXPECT_EQ(getTimeLineSize(assetTimeline),10U);

    for(int i = 1;i<11;i++){
        EXPECT_EQ(assetTimeline.getMediaSequenceDurationMs(i),4800);
    }

}



TEST_F(AssetTimelineTest, expiringSequencesMustUpdateRanges) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    EXPECT_FALSE(assetTimeline.isEmpty());
    segmentInstant+=duration;
    assetTimeline.add(205,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),7U);
    checkRanges(assetTimeline,199,205,0,duration*6);
    segmentInstant+=duration;
    assetTimeline.expire(199);
    checkRanges(assetTimeline,200,205,duration,duration*6);
    assetTimeline.expire(200);
    checkRanges(assetTimeline,201,205,duration*2,duration*6);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                 AssetTimeline::TimelineReferencePoint(201,duration*2))
                (AssetTimeline::TimelineReferencePoint(202,duration*3))
                (AssetTimeline::TimelineReferencePoint(203,duration*4))
                (AssetTimeline::TimelineReferencePoint(204,duration*5))
                (AssetTimeline::TimelineReferencePoint(205,duration*6));
    checkTimeLineValues(assetTimeline,result);


}




TEST_F(AssetTimelineTest, expiringInTheMiddleSequenceMustUpdateRanges) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    EXPECT_FALSE(assetTimeline.isEmpty());
    segmentInstant+=duration;
    assetTimeline.add(205,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),7U);
    checkRanges(assetTimeline,199,205,0,duration*6);


    assetTimeline.expire(201);
    checkRanges(assetTimeline,202,205,duration*3,duration*6);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                AssetTimeline::TimelineReferencePoint(202,duration*3))
                (AssetTimeline::TimelineReferencePoint(203,duration*4))
                (AssetTimeline::TimelineReferencePoint(204,duration*5))
                (AssetTimeline::TimelineReferencePoint(205,duration*6));
    checkTimeLineValues(assetTimeline,result);


}



TEST_F(AssetTimelineTest, AddingBeforeInitialPointToTimeLineAndExpiresSequencesMustUpdateRanges) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    EXPECT_FALSE(assetTimeline.isEmpty());
    segmentInstant+=duration;
    assetTimeline.add(196,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),4U);
    checkRanges(assetTimeline,196,199,duration*(-3),0);

    assetTimeline.expire(196);
    checkRanges(assetTimeline,197,199,(-2)*duration,0);

    segmentInstant+=duration;
    assetTimeline.add(200,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),4U);
    checkRanges(assetTimeline,197,200,(-2)*duration,duration);

    segmentInstant+=duration;
    assetTimeline.add(201,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),5U);
    checkRanges(assetTimeline,197,201,(-2)*duration,duration*2);

    assetTimeline.expire(199);
    EXPECT_EQ(getTimeLineSize(assetTimeline),2U);
    checkRanges(assetTimeline,200,201,duration,duration*2);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                AssetTimeline::TimelineReferencePoint(200,duration))
                (AssetTimeline::TimelineReferencePoint(201,duration*2));
    checkTimeLineValues(assetTimeline,result);

}


TEST_F(AssetTimelineTest, resolveByTimelinePositionMsTests) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    checkRanges(assetTimeline,199,199,0,0);

    assetTimeline.add(196,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_EQ(getTimeLineSize(assetTimeline),4U);
    checkRanges(assetTimeline,196,199,duration*(-3),0);

    DurationMs searchedPos = duration*(-3) + duration/12;
    DurationMs returnedPos =  duration/12;
    AssetTimeline::MediaSequencePositionResolution pr = assetTimeline.resolveByTimelinePositionMs(searchedPos);

    EXPECT_EQ(pr.first,196);
    EXPECT_EQ(pr.second,returnedPos);


    assetTimeline.add(201,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),6U);
    checkRanges(assetTimeline,196,201,duration*(-3),duration*2);

    searchedPos = duration/12;
    returnedPos =  (duration*3)+ (duration/12);
    pr = assetTimeline.resolveByTimelinePositionMs(searchedPos);

    EXPECT_EQ(pr.first,199);
    EXPECT_EQ(pr.second,duration/12);


    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                AssetTimeline::TimelineReferencePoint(196,duration*-3))
                (AssetTimeline::TimelineReferencePoint(197,duration*-2))
                (AssetTimeline::TimelineReferencePoint(198,duration*-1))
                (AssetTimeline::TimelineReferencePoint(199,0))
                (AssetTimeline::TimelineReferencePoint(200,duration))
                (AssetTimeline::TimelineReferencePoint(201,duration*2));
    checkTimeLineValues(assetTimeline,result);

}




TEST_F(AssetTimelineTest, resolveByTimelinePositionMsWithOneSegmentTests ) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs posInstant = 2000;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;

    AssetTimeline::MediaSequencePositionResolution pr = assetTimeline.resolveByTimelinePositionMs(posInstant);

    EXPECT_EQ(pr.first,199);
    EXPECT_EQ(pr.second,2000);

}



TEST_F(AssetTimelineTest, resolveByUtcTimeInstanBasicTests) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(1,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    for (MediaSequenceType seq = 2;seq<11;seq++){
        assetTimeline.add(seq,duration,segmentInstant);
        segmentInstant+=duration;
    }
    EXPECT_EQ(getTimeLineSize(assetTimeline),10U);

    segmentInstant = UtcTimeInstant("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant posInstant("2013-08-27T02:30:47-04:00");

    AssetTimeline::MediaSequencePositionResolution prUtc = assetTimeline.resolveByUtcTimeInstan(posInstant);
    AssetTimeline::MediaSequencePositionResolution prReletive = assetTimeline.resolveByTimelinePositionMs((posInstant-segmentInstant)());

    EXPECT_EQ(prUtc.first,prReletive.first);
    EXPECT_EQ(prUtc.second,prReletive.second);

}





TEST_F(AssetTimelineTest, resolveByUtcTimeInstanTests) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    checkRanges(assetTimeline,199,199,0,0);

    assetTimeline.add(196,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_EQ(getTimeLineSize(assetTimeline),4U);
    checkRanges(assetTimeline,196,199,duration*(-3),0);

    DurationMs searchedPos = duration*(-3) + duration/12;
    DurationMs returnedPos =  duration/12;
    AssetTimeline::MediaSequencePositionResolution pr = assetTimeline.resolveByTimelinePositionMs(searchedPos);

    EXPECT_EQ(pr.first,196);
    EXPECT_EQ(pr.second,returnedPos);

    UtcTimeInstant posInstant = segmentInstant+searchedPos-(duration*2);//initial segment is now 196,segmentInstant is for 199, we have to substract the Duration of 2 segments.
    AssetTimeline::MediaSequencePositionResolution prUtc = assetTimeline.resolveByUtcTimeInstan(posInstant);

    EXPECT_EQ(prUtc.first,196);
    EXPECT_EQ(prUtc.second,returnedPos);


    assetTimeline.add(201,duration,segmentInstant);
    EXPECT_EQ(getTimeLineSize(assetTimeline),6U);
    checkRanges(assetTimeline,196,201,duration*(-3),duration*2);

    searchedPos = duration/12;
    returnedPos =  (duration*3)+ (duration/12);
    pr = assetTimeline.resolveByTimelinePositionMs(searchedPos);

    EXPECT_EQ(pr.first,199);
    EXPECT_EQ(pr.second,duration/12);

    posInstant = segmentInstant+searchedPos-(duration*2);//initial segment is now 196,segmentInstant is for 199, we have to substract the Duration of 2 segments.
    prUtc = assetTimeline.resolveByUtcTimeInstan(posInstant);

    EXPECT_EQ(pr.first,199);
    EXPECT_EQ(pr.second,duration/12);


    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                AssetTimeline::TimelineReferencePoint(196,duration*-3))
                (AssetTimeline::TimelineReferencePoint(197,duration*-2))
                (AssetTimeline::TimelineReferencePoint(198,duration*-1))
                (AssetTimeline::TimelineReferencePoint(199,0))
                (AssetTimeline::TimelineReferencePoint(200,duration))
                (AssetTimeline::TimelineReferencePoint(201,duration*2));
    checkTimeLineValues(assetTimeline,result);

}

TEST_F(AssetTimelineTest, resolveByUtcTimeInstanWithOneSegmentTests ) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    UtcTimeInstant posInstant = segmentInstant + 2000;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;

    AssetTimeline::MediaSequencePositionResolution prUtc = assetTimeline.resolveByUtcTimeInstan(posInstant);

    EXPECT_EQ(prUtc.first,199);
    EXPECT_EQ(prUtc.second,2000);

}





TEST_F(AssetTimelineTest, resolveByMediaSequenceNoTests) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());

    assetTimeline.add(199,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_FALSE(assetTimeline.isEmpty());
    checkRanges(assetTimeline,199,199,0,0);

    assetTimeline.add(196,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_EQ(getTimeLineSize(assetTimeline),4U);
    checkRanges(assetTimeline,196,199,duration*(-3),0);

    AssetTimeline::TimelinePositionMs tlp;
    tlp = assetTimeline.resolveByMediaSequenceNo(196);
    EXPECT_EQ(tlp,duration*(-3));

    assetTimeline.add(201,duration,segmentInstant);
    segmentInstant+=duration;
    EXPECT_EQ(getTimeLineSize(assetTimeline),6U);
    checkRanges(assetTimeline,196,201,duration*(-3),duration*2);

    tlp = assetTimeline.resolveByMediaSequenceNo(199);

    EXPECT_EQ(tlp,0);

    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                AssetTimeline::TimelineReferencePoint(196,duration*-3))
                (AssetTimeline::TimelineReferencePoint(197,duration*-2))
                (AssetTimeline::TimelineReferencePoint(198,duration*-1))
                (AssetTimeline::TimelineReferencePoint(199,0))
                (AssetTimeline::TimelineReferencePoint(200,duration))
                (AssetTimeline::TimelineReferencePoint(201,duration*2));
    checkTimeLineValues(assetTimeline,result);



}




TEST_F(AssetTimelineTest, restoreReferencePointTest) {

    UtcTimeInstant segmentInstant("2013-08-27T02:30:29-04:00") ;
    DurationMs  duration = 4800;
    AssetTimeline assetTimeline(duration);

    EXPECT_TRUE(assetTimeline.isEmpty());
    for (MediaSequenceType seq = 100;seq<110;seq++){
        assetTimeline.add(seq,duration,segmentInstant);
        segmentInstant+=duration;
    }
    EXPECT_FALSE(assetTimeline.isEmpty());
    EXPECT_EQ(getTimeLineSize(assetTimeline),10U);

    checkRanges(assetTimeline,100,109,0,duration*9);

    AssetTimeline::TimelineReferencePoint rp(101,5700);
    assetTimeline.restoreReferencePoint(rp);
    porting::list<AssetTimeline::TimelineReferencePoint>
            result = porting::list_of<AssetTimeline::TimelineReferencePoint>(
                 AssetTimeline::TimelineReferencePoint(100,900))
                (AssetTimeline::TimelineReferencePoint(101,5700))
                (AssetTimeline::TimelineReferencePoint(102,10500))
                (AssetTimeline::TimelineReferencePoint(103,15300))
                (AssetTimeline::TimelineReferencePoint(104,20100))
                (AssetTimeline::TimelineReferencePoint(105,24900))
                (AssetTimeline::TimelineReferencePoint(106,29700))
                (AssetTimeline::TimelineReferencePoint(107,34500))
                (AssetTimeline::TimelineReferencePoint(108,39300))
                (AssetTimeline::TimelineReferencePoint(109,44100));
    checkTimeLineValues(assetTimeline,result);




}



}
