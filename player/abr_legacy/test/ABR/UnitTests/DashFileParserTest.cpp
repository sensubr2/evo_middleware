/*
 * Copyright (c) 2012: NDS Limited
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

#include "FileParserVistor.h"
#include "DashFileParserTest.h"
#include "DashFileParser.h"
#include "DashMPD.h"

#include "SystemCounter.h"
#include "PortableObjectsXML.h"
#include "DeliveryMode.h"
#include "DashFileAssetDetail.h"
#include "StreamReferencePoint.h"
#include "DeliveryClock.h"
#include "UrlBuilder.h"

#include "gtest/gtest.h"

#include <fstream>
#include <string>
#include <map>


#include "AbrCommon.h"

namespace abr {

enum { LIVE_MAX_CHUNK_USAGE = 4 };

porting::string DashFileParserTest::test_path = "../UnitTests/TestData/mpd/";
DummyDownloadCallback DashFileParserTest::dummyDownloadCallback;
DummyTimeoutPolicy DashFileParserTest::dummyTimeoutPolicy;

typedef struct {
    porting::string m_fileName;
    unsigned long m_startChunk;
    unsigned long m_endChunk;
    DurationMs m_accurateSegmentDurationMs;
    DurationMs m_assetDurationMs;
    int m_position1;
    int m_position2;
    int m_reviewBufferDepthInSegments;
    int m_segmentLengthMs;
    porting::string m_representationBandwidth;
    porting::string m_expectedURI;
    ABR_SUBCHANNEL_DETAIL *m_subChannelDetails;
} expectedValues;


struct IsReloadRequired: IFileParserVisitor {
    IsReloadRequired(){}
    virtual void visit(PointerFileParser& fileParser){
        EXPECT_TRUE(false) << "this is supposed to be DashFileParser not a PointerFileParser";
    }
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    virtual void visit(dash::DashFileParser& fileParser){
        dash::DashFileParser::ReloadContext context = {
            m_currentTime,m_lastReadTime,
        };
        m_result = fileParser.isReloadRequired(context);

    }
#endif
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    virtual void visit(m3u8::M3u8FileParser& fileParser){
        EXPECT_TRUE(false) << "this is supposed to be DashFileParser not a M3u8FileParser";
    }
#endif
    Primitive<AbsoluteTimeValue,0> m_currentTime;
    Primitive<AbsoluteTimeValue,0> m_lastReadTime;
    Primitive<bool, false> m_result;
};


typedef std::map<porting::string, expectedValues> ResultMap;

static ABR_SUBCHANNEL_DETAIL avatar_local_subChannelDetail[] = {
        {true, 600, 0, 0},
        {true, 1000, 0, 0},
        {true, 1500, 0, 0},
        {true, 2000, 0, 0}
};

static ABR_SUBCHANNEL_DETAIL BackToTheFuture_subChannelDetail[] = {
        {true, 1000, 0, 0},
        {true, 1500, 0, 0},
        {true, 2000, 0, 0}
};

static ABR_SUBCHANNEL_DETAIL BttfMultiplePeriods_subChannelDetail[] = {
        {true, 1000, 0, 0},
};

static ABR_SUBCHANNEL_DETAIL BttfSegmentList_subChannelDetail[] = {
        {true, 1000, 0, 0},
        {true, 1500, 0, 0},
        {true, 2000, 0, 0}
};

static ABR_SUBCHANNEL_DETAIL BttfSegmentListWithMissingChunk_subChannelDetail[] = {
        {true, 1000, 0, 0},
        {true, 1500, 0, 0},
        {true, 2000, 0, 0}
};

static expectedValues data[] = {
        {"avatar_local.mpd",                    0, 96,   0, 288000,  14845, -14845, 97,   2969, "600000", "file://c:\\temp\\download_avatar\\content\\0.ts", avatar_local_subChannelDetail},
        {"BackToTheFuture.mpd",                 0, 1334, 0, 6676760, 25005, -25005, 1335, 5001, "1000000", "http://testurl/1000/00000000.ts", BackToTheFuture_subChannelDetail},
        {"BttfMultiplePeriods.mpd",             0, 32,   0, 162768,  24660, -24660, 33,   4932, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000000.ts", BttfMultiplePeriods_subChannelDetail},
        {"BttfSegmentList.mpd",                 0, 13,   0, 70000,   25000, -25000, 14,   5000, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000529.ts", BttfSegmentList_subChannelDetail},
        {"BttfSegmentListWithMissingChunk.mpd", 0, 20,   0, 105000,  25000, -25000, 21,   5000, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000500.ts", BttfSegmentListWithMissingChunk_subChannelDetail}
};

static const ResultMap::value_type rawData[] = {
        ResultMap::value_type(data[0].m_fileName, data[0]),
        ResultMap::value_type(data[1].m_fileName, data[1]),
        ResultMap::value_type(data[2].m_fileName, data[2]),
        ResultMap::value_type(data[3].m_fileName, data[3]),
        ResultMap::value_type(data[4].m_fileName, data[4]),
};

static const int numElems = sizeof rawData / sizeof rawData[0];
static ResultMap expected(rawData, rawData + numElems);

bool DashFileParserTest::compareStringWithFile(porting::string actualResult, porting::string mpd_file) {
    porting::vector<char> expected_result;
    bool match = false;

    std::ifstream file;
    file.open((test_path + mpd_file + ".expected").c_str(), std::ios::in | std::ios::binary);
    if (!file.fail())
    {
        file.seekg(0, std::ios::end);
        std::streampos length(file.tellg());
        if (length) {
            file.seekg(0, std::ios::beg);
            expected_result.resize(static_cast<std::size_t>(length));
            file.read(&expected_result.front(), static_cast<std::size_t>(length));
        }

        porting::string expected_r(expected_result.begin(), expected_result.end());

        // only checks the first 30 characters, not a good test
        int compare = strncmp(actualResult.c_str(), expected_r.c_str(), 30);

        match = (compare == 0);
    }

    return match;
}

porting::auto_ptr<FileParserBase> DashFileParserTest::parseMPDTestFile(porting::string file_name) {
    porting::vector<char> doc;
    std::ifstream file;
    file.open((test_path + file_name).c_str());

    if (!file.fail())
    {
        file.seekg(0, std::ios::end);
        std::streampos length(file.tellg());
        if (length) {
            file.seekg(0, std::ios::beg);
            doc.resize(static_cast<std::size_t>(length));
            file.read(&doc.front(), static_cast<std::size_t>(length));
        }
    }
    doc.push_back('\0');

    porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory(test_path, file_name, 30000, 0);
    fileParser->parseDocument(doc, "");

    return fileParser;
}

TEST_P(DashFileParserTest, test_basicParse) {
    porting::string s(GetParam());
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(s);
    IsReloadRequired isReloadRequired;

    EXPECT_TRUE(mpd->isValid());
    isReloadRequired.m_currentTime = 10000;
    isReloadRequired.m_lastReadTime = 0;
    mpd->accept(isReloadRequired);
    EXPECT_FALSE(isReloadRequired.m_result);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, mpd->getAssetType());
    EXPECT_EQ((unsigned int)1000, mpd->getBitrateMultiplier());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    mpd->getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(expected[GetParam()].m_startChunk, startChunk);
    EXPECT_EQ(expected[GetParam()].m_endChunk, endChunk);
    EXPECT_EQ(expected[GetParam()].m_segmentLengthMs, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(expected[GetParam()].m_reviewBufferDepthInSegments, mpd->getReviewBufferDepthInSegments(""));

    EXPECT_TRUE(mpd->isValid());
    isReloadRequired.m_currentTime = 0;
    isReloadRequired.m_lastReadTime = 10000;
    mpd->accept(isReloadRequired);
    EXPECT_FALSE(isReloadRequired.m_result);
}


TEST_P(DashFileParserTest, DISABLED_test_generateURI) {

    /*TODO This test is failing at the moment.
     *
     * DashAdaptationSet::getSegmentInfo(const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) is where the failure occurs
     * When that method is called it looks for a Representation that matches the one passed in as a parameter.
     * Most calls to this method have been passed a blank representation to match against - so when other stuff calls it there are no problems
     * but this test calls DashMPD::generateURI which calls DashMPD::getSegmentInfoBySegmentIndex which calls DashAdaptationSet::getSegmentInfo
     * with a Representation parameter set with the bandwidth as specified by the document -
     * and none of the Representations stored in DashAdaptationSet::m_representations match it because they're all blank ...
     * The solution to this issue may be to properly populate DashAdaptationSet::m_representations
     * But then quite a few other things will fail as all other calls to this method have been passing in blank representations to match against
     * which will no longer match ... so they'll need to be fixed too.  Best confirm that this really is the required behaviour.
     *
     * DashAdaptationSet::m_representations are created in the DashAdaptationSet constructor
     *
     */

    porting::string s(GetParam());
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(s);

    porting::string bandwidth = expected[GetParam()].m_representationBandwidth;
    porting::string baseURL = "http://testurl";
    unsigned long chunkNumber = 0x0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri URIDetails = mpd->generateURI(baseURL, bandwidth, chunkNumber, decryptionKey, manifestUri);

    EXPECT_STREQ(expected[GetParam()].m_expectedURI.c_str(), static_cast<porting::string>(URIDetails.getAbsoluteUri()).c_str());
}

TEST_P(DashFileParserTest, testAssetDetail) {

    /* TODO
     * This test sometimes fails to create the FileParserBase mpd when calling FileParserBase::factory above in parseMPDTestFile()
     * Needs investigating: somehow the DashMPD constructor is not doing everything correctly - this is an intermittent issue.
     * Not sure why this happens - it currently manifests only on testAssetDetail/1, where GetParam() = "BackToTheFuture.mpd"
     * but only when enabling test_generateURI with the hack of using a blank representation
     * Unfortunately it also occurs when running the whole test suite even with test_generateURI disabled
     */

    porting::string s(GetParam());
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(s);

    DeliveryMode dm;
    //dm.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);
    porting::auto_ptr<AssetDetail> ad = mpd->getAssetDetail(dm, false);

    porting::string index = GetParam();

    EXPECT_EQ(expected[GetParam()].m_accurateSegmentDurationMs, ad->getAccurateSegmentDurationMs(1));
    EXPECT_EQ(expected[GetParam()].m_assetDurationMs, ad->getAssetDurationMs());

    porting::vector<ABR_SUBCHANNEL_DETAIL>& subchannelDetails = ad->getSubchannelDetails();

    int i = 0;
    for(porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator it = subchannelDetails.begin(); it != subchannelDetails.end(); ++it) {
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._bitrate, it->_bitrate);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._horizontalRes, it->_horizontalRes);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._verticalRes, it->_verticalRes);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._canBeSelected, it->_canBeSelected);
        i++;
    }

    //CQ1825933: why does this take no account of the parameterised values?!
    SegmentRange segmentRange1(4, 0, false, false, 10, 20, 5000, 11);
    StreamReferencePoint srp;
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    PositionResolutionData prData(ABR_POSITION_START_POINT, segmentRange1, 10, srp, deliveryClock, 15, iso13818_1::PCR(0), 0);
    int position = ad->getCurrentPosition(prData);


    EXPECT_EQ(expected[GetParam()].m_position1, position);

    PositionResolutionData prData2(ABR_POSITION_START_POINT, segmentRange1, 10, srp, deliveryClock, 5, iso13818_1::PCR(0), 0);
    position = ad->getCurrentPosition(prData2);
    EXPECT_EQ(expected[GetParam()].m_position2, position);

    //Build a VOD positioning request for zero milliseconds relative to the end of the asset and check that the last segment is returned.
    expectedValues &forThisTest = expected[GetParam()];
    SegmentRange vodSegmentRange(4, 0, false, false, forThisTest.m_startChunk, forThisTest.m_endChunk, forThisTest.m_segmentLengthMs, forThisTest.m_reviewBufferDepthInSegments);
    SeekRequest::TimeLineMsSeekPosition milliPosition(0);
    SeekRequest seekRequest(milliPosition, ABR_POSITION_END_POINT, vodSegmentRange, forThisTest.m_startChunk, srp, deliveryClock, forThisTest.m_startChunk, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    EXPECT_EQ(expected[GetParam()].m_endChunk, ad->getSeekPosition(seekRequest).getSegmentId());

    //It's not entirely obvious to me why the DASH asset detail doesn't populate the reference point data but
    //the people involved have left so I'm just trying to trap if this behaviour changes.
    EXPECT_EQ(0, ad->getReferencePoint().first);
    EXPECT_EQ(0, ad->getReferencePoint().second);
    //Create arbitrary reference point and check that it has no effect
    AssetTimeline::TimelineReferencePoint arbitrary(42, 52);
    ad->restoreReferencePoint(arbitrary);
    EXPECT_EQ(0, ad->getReferencePoint().first);
    EXPECT_EQ(0, ad->getReferencePoint().second);
}

INSTANTIATE_TEST_CASE_P(MPD_Dashfiles,
                        DashFileParserTest,
                        ::testing::Values("avatar_local.mpd",
                                          "BackToTheFuture.mpd",
                                          "BttfMultiplePeriods.mpd",
                                          "BttfSegmentList.mpd",
                                          "BttfSegmentListWithMissingChunk.mpd"
                                          ));

} // namespace abr

#endif // ABR_ENABLE_DASH_MPD_SUPPORT

