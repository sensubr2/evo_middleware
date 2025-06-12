/*
 * Copyright (c) 2016: NDS Limited 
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

#include "DashSegmentDefaultTest.h"
#include "PortableObjectsXML.h"
#include "IsoBmffFragment.h"

namespace abr   {

namespace dash  {

typedef porting::shared_ptr<DashSegmentDefault> DashSegmentDefaultPtr;

DashSegmentDefaultTest::DashSegmentDefaultTest() {
}

// Hidden worker class to inspect the DashSegmentDefault internals
class DashSegmentDefaultTestFriend {
public:
    DashSegmentDefaultTestFriend(DashSegmentDefaultPtr segmentDefault) : ptr(segmentDefault) {
    }

    uint64_t getSegmentCount() {
        return ptr->getSegmentCount();
    }

    DashSegmentDefaultPtr ptr;
};

static porting::shared_ptr<DashSegmentDefault> getSegmentDefault(porting::string& doc) {
    // Create segment default from the sample mpd
    porting::shared_ptr<DashSegmentDefault> DefaultSegment;
                    
    porting::XMLDocument xmlDoc;
    xmlDoc.load(doc);
    porting::XMLNode mpdNode = xmlDoc.findChild(constants::nodeNameMPD, constants::xmlns, porting::XmlNsCaseInsensitive);
    porting::XMLNode reporesentationNode = mpdNode.findChild(constants::nodeNameRepresentation, constants::xmlns, porting::XmlNsCaseInsensitive);
    
    // Create a SegmentDefault object if we can't find Segment Template/List/Base node
    porting::XMLNode nodeSegment = reporesentationNode.findChild(constants::nodeNameSegmentTemplate, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (nodeSegment.empty())  {
        nodeSegment = reporesentationNode.findChild(constants::nodeNameSegmentList, constants::xmlns, porting::XmlNsCaseInsensitive);
        if (nodeSegment.empty())  {
            nodeSegment = reporesentationNode.findChild(constants::nodeNameSegmentBase, constants::xmlns, porting::XmlNsCaseInsensitive);
            if (nodeSegment.empty())  {
                porting::XMLNode nodeBaseURL = reporesentationNode.findChild(constants::nodeNameBaseURL, constants::xmlns, porting::XmlNsCaseInsensitive);
                if(!nodeBaseURL.empty()) {
                    porting::shared_ptr<DashSegmentInfo> parentInfo;
                    DefaultSegment = DashSegmentDefaultPtr(new DashSegmentDefault(0, nodeSegment, parentInfo));
                } else {
                    // Error! BaseURL is mandatory if it's sub-segment
                    LOG_ERROR("No baseURL available");
                }
            }
        }
    }
    return DefaultSegment;
}


// Check default segment is created if there is no segment information.
TEST_F(DashSegmentDefaultTest, testCheckSegmentCount) {
    porting::string mpd("<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<MPD xmlns=\"urn:mpeg:dash:schema:mpd:2011\" minBufferTime=\"PT5S\" type=\"static\" mediaPresentationDuration=\"PT0H9M54.00S\" profiles=\"urn:mpeg:dash:profile:isoff-on-demand:2011, http://dashif.org/guidelines/dash264\">"
    "<Representation id=\"1\" bandwidth=\"1200000\">"
    "       <BaseURL>English_track.xml</BaseURL>"
    "</Representation>"
    "</MPD>"
    );
    DashSegmentDefaultPtr segmentDefault = getSegmentDefault(mpd);
    DashSegmentDefaultTestFriend segmentDefaultFriend(segmentDefault);
    // Index Segment should be ready
    EXPECT_TRUE(segmentDefault->isIndexSegmentReady());
    // Check Index URI
    SegmentRequestInfo sinfo;
    sinfo.baseUrl = "English_track.xml";
    
    // Check index URI
    ByteRangeUri idxUri = segmentDefault->generateIndexURI(sinfo);
    EXPECT_EQ(idxUri.getRelativeUri().toString(), "");
    
    // Check init URI 
    ByteRangeUri initUri = segmentDefault->generateInitURI(sinfo);
    EXPECT_EQ(initUri.getRelativeUri().toString(), "");
    
    // Check if URI is generated
    bool valid;
    ByteRangeUri segmentUri = segmentDefault->generateURI(sinfo, valid);
    EXPECT_EQ(segmentUri.getRelativeUri().toString(), sinfo.baseUrl);
    
    // SegmentBase class sets the count to 1 by default
    EXPECT_EQ(segmentDefaultFriend.getSegmentCount(), 1u);
}

}   // namespace dash

}   // namespace abr

#endif  // ABR_ENABLE_DASH_MPD_SUPPORT

