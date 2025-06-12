/*
 * Copyright (c) 2011: NDS Limited 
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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include <iostream>

#include "DashSegmentTemplateTest.h"


namespace abr {

namespace dash {

DashSegmentTemplateTest::DashSegmentTemplateTest() {
    m_dashSegmentTemplate.m_timeline.resize(200);
    m_dashSegmentTemplate.m_timeline[123].time = 98765;
}

void DashSegmentTemplateTest::setMedia(const porting::string &str) {
    m_dashSegmentTemplate.m_media = str;
}


TEST_F(DashSegmentTemplateTest, testGenerateURI) {

    /************ TEST DATA **********************/

    

    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.bandwidth = 1234567890123456LL;
    segmentRequestInfo.baseUrl = "http://testurl";
    segmentRequestInfo.representationID = "TEST_REPRESENTATION_ID";
    segmentRequestInfo.segmentIndex = 123;

    porting::map<porting::string, porting::string> testData;
    testData["$$a$$$$b$$$$$$c"] = "http://testurl/$a$$b$$$c";
    testData["$RepresentationID$"] = "http://testurl/TEST_REPRESENTATION_ID";
    testData["$Number$"] = "http://testurl/124";
    testData["$Number%02$"] = "http://testurl/124";
    testData["$Number%010$"] = "http://testurl/0000000124";
    testData["$Bandwidth$"] = "http://testurl/1234567890123456";
    testData["$Time$"] = "http://testurl/98765";
    testData["$RepresentationID$$Number$$Bandwidth$.mpd"] = "http://testurl/TEST_REPRESENTATION_ID1241234567890123456.mpd";
    testData["$RepresentationID$-$Bandwidth$-$Time$.mpd"] = "http://testurl/TEST_REPRESENTATION_ID-1234567890123456-98765.mpd";
    testData["Test$RepresentationID$$Number$$Bandwidth$Test.mpd"] = "http://testurl/TestTEST_REPRESENTATION_ID1241234567890123456Test.mpd";
    testData["Test/$RepresentationID$/$Number%010$/$Bandwidth$/Test.mpd"] = "http://testurl/Test/TEST_REPRESENTATION_ID/0000000124/1234567890123456/Test.mpd";

    /*******************************************/
    
    for (porting::map<porting::string, porting::string>::iterator iter = testData.begin(); iter != testData.end(); ++iter) {
        setMedia(iter->first);
        porting::string uri = m_dashSegmentTemplate.generateURI(segmentRequestInfo);
        EXPECT_STREQ(iter->second.c_str(), uri.c_str());
    }
}

}   // namespace dash

}   // namespace abr

#endif  // ABR_ENABLE_DASH_MPD_SUPPORT

