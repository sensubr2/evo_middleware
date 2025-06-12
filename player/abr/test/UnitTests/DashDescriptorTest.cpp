/*
 * Copyright (c) 2015: NDS Limited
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

#include "DashDescriptorTest.h"
#include "DashMPD.h"
#include "DashSegmentInfo.h"
#include "DashPeriod.h"
#include "DashAdaptationSet.h"
#include "DashDescriptor.h"

#include "GtestHelper.h"
#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include <fstream>
#include <string>

#include "AbrCommon.h"

using ::testing::StartsWith;
using testing::HasSubstr;

#define ABR_ROLE_DESCRIPTOR_FLAGS  (ABR_MEDIA_SELECTION_DASH_MAIN |            \
                                    ABR_MEDIA_SELECTION_DASH_SUPPLEMENTARY |   \
                                    ABR_MEDIA_SELECTION_DASH_COMMENTARY |      \
                                    ABR_MEDIA_SELECTION_DASH_ALTERNATE  |      \
                                    ABR_MEDIA_SELECTION_DASH_DUB |             \
                                    ABR_MEDIA_SELECTION_DASH_CAPTION |         \
                                    ABR_MEDIA_SELECTION_DASH_SUBTITLE )


abr::porting::string DashDescriptorTest::test_path = "../UnitTests/TestData/mpd/";


namespace abr {

namespace dash {

    TEST_F(DashDescriptorTest, test_oneRoleDescriptor) {
        const porting::string fileLocation = test_path + "roledesc.mpd";
        DashMPD mpd = DashMPD(fileLocation,0);

        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentInfo;
        porting::vector<ExtMediaStreamData> extMediaData;
        mpd.getAllStreamData(segmentInfo,extMediaData);

        porting::uint32_t size = extMediaData.size();
        porting::uint32_t flag = 0;

        for (size_t i = 0; i < size ; i++ )
        {
            flag |= extMediaData[i].getMediaSelectionFlags();
        }

        /*  In "roledesc.mpd" ,  only one role descriptor is set.
            The value being "main",  this corresponds to "ABR_MEDIA_SELECTION_DASH_MAIN" [0x400]
            The lower 2 bits are set cause of "ABR_MEDIA_SELECTION_DEFAULT" and "ABR_MEDIA_SELECTION_AUTOSELECT"
            ANDing with ABR_ROLE_DESCRIPTOR_FLAGS [the bits that role descriptor correspond to when set to extract only role descriptor flags
        */
        flag &= (porting::uint32_t) ABR_ROLE_DESCRIPTOR_FLAGS;
        EXPECT_EQ(0x400u,flag);
    }

    TEST_F(DashDescriptorTest, test_multipleRoleDescriptor)
    {
        const porting::string fileLocation = test_path + "multiroledesc.mpd";
        DashMPD mpd = DashMPD(fileLocation,0);

        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentInfo;
        porting::vector<ExtMediaStreamData> extMediaData;
        mpd.getAllStreamData(segmentInfo,extMediaData);

        porting::uint32_t size = extMediaData.size();
        porting::uint32_t flag = 0;


        for (size_t i = 0; i < size ; i++ )
        {
            flag |= extMediaData[i].getMediaSelectionFlags();
        }

        /*  In "multiroledesc.mpd" ,  more than one role descriptors are set.
            The value being "main" and "dub" in the mpd file,  
            this corresponds to "ABR_MEDIA_SELECTION_DASH_MAIN" [0x400] and "ABR_MEDIA_SELECTION_DASH_DUB" [0x1000]
            The lower 2 bits are set cause of "ABR_MEDIA_SELECTION_DEFAULT" and "ABR_MEDIA_SELECTION_AUTOSELECT"
            ANDing with ABR_ROLE_DESCRIPTOR_FLAGS [the bits that role descriptor correspond to when set to extract only role descriptor flags
        */
        flag &= (porting::uint32_t) ABR_ROLE_DESCRIPTOR_FLAGS;
        EXPECT_EQ(0x1400u,flag);
    }

    TEST_F(DashDescriptorTest, test_accessibilityDescriptor) {
        const porting::string fileLocation = test_path + "accessibilitydesc.mpd";
        DashMPD mpd = DashMPD(fileLocation,0);

        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentInfo;
        porting::vector<ExtMediaStreamData> extMediaData;
        mpd.getAllStreamData(segmentInfo,extMediaData);

        porting::uint32_t size = extMediaData.size();
        porting::uint32_t flag = 0;

        for (size_t i = 0; i < size; i++) {
            flag |= extMediaData[i].getMediaSelectionFlags();
        }

        // In "accessibilitydesc.mpd", there is an accessibility descriptor == 2 (hard of hearing).
        // This corresponds to "ABR_MEDIA_SELECTION_DASH_HARD_OF_HEARING" [0x8000]
        // The lower 2 bits are set because of "ABR_MEDIA_SELECTION_DEFAULT" and "ABR_MEDIA_SELECTION_AUTOSELECT"
        // ANDing with ABR_MEDIA_SELECTION_DASH_HARD_OF_HEARING will let us check just the bit that we need.

        flag &= (porting::uint32_t) ABR_MEDIA_SELECTION_DASH_HARD_OF_HEARING;
        EXPECT_EQ(0x8000u, flag);
    }

    TEST_F(DashDescriptorTest, test_ttmlSubtitle)
    {
        const porting::string fileLocation = test_path + "ttmlsubtitle.mpd";
        ABR_STREAM_TYPE streamType = ABR_STREAM_TYPE_MAX;


        DashMPD mpd = DashMPD(fileLocation,0);
        LOG_ERROR(" file path " + fileLocation);
        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentInfo;
        porting::vector<ExtMediaStreamData> extMediaData;
        mpd.getAllStreamData(segmentInfo,extMediaData);

        porting::uint32_t size = extMediaData.size();
        porting::uint32_t subtitlesCount = 0;


        for (size_t i = 0; i < size ; i++ ) {
            streamType = extMediaData[i].getStreamType();
            if (streamType == ABR_STREAM_SUBTITLE ) {
                subtitlesCount++;
            }
        }
        EXPECT_EQ(2u,subtitlesCount);
    }

    TEST_F(DashDescriptorTest, test_subtitleDescriptor)
    {
        const porting::string fileLocation = test_path + "subtitledesc.mpd";
        DashMPD mpd = DashMPD(fileLocation,0);

        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);
        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentInfo;
        porting::vector<ExtMediaStreamData> extMediaData;
        mpd.getAllStreamData(segmentInfo,extMediaData);

        porting::uint32_t size = extMediaData.size();
        porting::uint32_t flag = 0;

        for (size_t i = 0; i < size ; i++ )
        {
            flag |= extMediaData[i].getMediaSelectionFlags();
        }

        /*  In "subtitledesc.mpd" ,  subtitle descriptor is set.
            Unit test has been added for US 1572. The value of 'subtitle' corresponds to "ABR_MEDIA_SELECTION_DASH_SUBTITLE" [0x200]
            The lower 2 bits are set cause of "ABR_MEDIA_SELECTION_DEFAULT" and "ABR_MEDIA_SELECTION_AUTOSELECT"
            ANDing with ABR_ROLE_DESCRIPTOR_FLAGS [the bits that role descriptor correspond to when set to extract only role descriptor flags
        */
        flag &= (porting::uint32_t) ABR_ROLE_DESCRIPTOR_FLAGS;
        EXPECT_EQ(0x200u,flag);
    }

    TEST_F(DashDescriptorTest, testIframeURIs) {

        const porting::string fileLocation = "TestData/mpd/Astro_VOD_Manifest_DASH_MultiPeriod.mpd";
        DashMPD mpd = DashMPD(fileLocation,0);
        porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);
        ASSERT_TRUE(mpd.parse(doc, ""));

        SegmentRequestInfo segmentRequestInfo;
        segmentRequestInfo.segmentIndex = static_cast<unsigned int>(0);
        DashAdaptationSetID adaptationSetId;
        adaptationSetId.m_contentType = porting::string("video");
        DashRoutingInfo routingInfo(adaptationSetId);
        routingInfo.setIframeAdaptationsOnly(true);
        bool valid;
        ByteRangeUri uri = mpd.generateURI(routingInfo, segmentRequestInfo, valid);
        EXPECT_FALSE(uri.getRelativeUri().empty());
        EXPECT_THAT(uri.getRelativeUri().toString(), StartsWith("i-frame"));

        routingInfo.setIframeAdaptationsOnly(false);
        uri = mpd.generateURI(routingInfo, segmentRequestInfo, valid);
        EXPECT_FALSE(uri.getRelativeUri().empty());
        EXPECT_THAT(uri.getRelativeUri().toString(), StartsWith("video_seg_auto"));

        segmentRequestInfo.segmentIndex = static_cast<unsigned int>(5219);
        routingInfo.setIframeAdaptationsOnly(true);
        uri = mpd.generateURI(routingInfo, segmentRequestInfo, valid);
        EXPECT_FALSE(uri.getRelativeUri().empty());
        EXPECT_THAT(uri.getRelativeUri().toString(), StartsWith("i-frame"));
        EXPECT_THAT(uri.getRelativeUri().toString(), HasSubstr("video2"));

        segmentRequestInfo.segmentIndex = static_cast<unsigned int>(1739);
        routingInfo.setIframeAdaptationsOnly(false);
        uri = mpd.generateURI(routingInfo, segmentRequestInfo, valid);
        EXPECT_FALSE(uri.getRelativeUri().empty());
        EXPECT_THAT(uri.getRelativeUri().toString(), StartsWith("video_seg_auto"));
        EXPECT_THAT(uri.getRelativeUri().toString(), HasSubstr("video2"));

        segmentRequestInfo.segmentIndex = static_cast<unsigned int>(1749);
        uri = mpd.generateURI(routingInfo, segmentRequestInfo, valid);
        EXPECT_TRUE(uri.getRelativeUri().empty());
    }
}

}

#endif

