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

#include "UtcTimeInstant.h"
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>

#include "FileParserVistor.h"
#include "DashFileParserTest.h"
#include "DashFileParser.h"
#include "DashMPD.h"
#include "Casts.h"

#include "SystemCounter.h"
#include "PortableObjectsXML.h"
#include "DeliveryMode.h"
#include "DeliveryClock.h"
#include "UrlBuilder.h"
#include "LabelStreams.h"
#include "Base64String.h"
#include "PlayReadyCencBackwardsCompatibility.h"

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include <sstream>
#include <fstream>
#include <string>
#include <map>

#include "AbrCommon.h"

namespace abr {

// In case of periodId which are generated, do a back and forth transform
// of the time value in it to have nicer way to specify period ID constants without
// variations between boost and internal/stdlibc++ floating point serialization.
porting::string reformPeriodId(porting::string targetPeriodId) {
    porting::string prefix = "__abr_client_";
    porting::string::size_type prefix_pos = 0;
    prefix_pos = targetPeriodId.rfind(prefix);
    if (prefix_pos != 0) {
        return targetPeriodId;
    }
    uint64_t duration = porting::xsdDurationTouint64_t(targetPeriodId.substr(prefix.size()), MILLISECONDS_IN_SECOND);
    return prefix + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
}

porting::string utcTimeInstantToResponseTime(UtcTimeInstant &instant) {
#if _MSC_VER
#define snprintf _snprintf_s
#define GMTIME(TIME_T, TM) gmtime_s(TM, TIME_T)
#else
#define GMTIME(TIME_T, TM) gmtime_r(TIME_T, TM)
#endif

    const porting::string format = "%a, %e %b %Y %H:%M:%S";

    char buff[64];
    struct tm tm;
    porting::uint64_t l_instant = instant();
    tm.tm_year = 0;

    // catch attempt to convert unset time
    if (l_instant == UtcTimeInstant::indefinite) {
        return "indefinite";
    }
    // get the value in seconds
    time_t epochTime = static_cast<time_t>(l_instant / 1000);
    GMTIME(&epochTime, &tm);
    if (tm.tm_year <= 0) {
        return "undefined"; // conversion failed
    }
    strftime(buff, 64, format.c_str(), &tm);
    porting::string ret(buff);
    return ret;
}

void getMpdFilesInDir(const porting::string &directory, porting::vector<porting::string> &mpdList, bool prefixDirectory) {
    DIR *_dstream = opendir(directory.c_str());
    struct dirent *_dir = NULL;
    while ((_dir = readdir(_dstream)) != NULL) {
        std::string name = std::string(_dir->d_name);
        std::string::size_type _extn = name.rfind(".mpd");
        if ((_extn != std::string::npos) && ((_extn + 4) == name.size())) {
            mpdList.push_back(prefixDirectory ? directory + "/" + name : name);
        }
    }
    closedir(_dstream);
    std::sort(mpdList.begin(), mpdList.end());
    for (porting::vector<porting::string>::const_iterator mpd = mpdList.begin(); mpd != mpdList.end(); mpd++) {
        LOG_LOW("Will load " + *mpd);
    }
}

namespace dash {

enum { LIVE_MAX_CHUNK_USAGE = 4 };

porting::string DashFileParserBase::test_path = "../UnitTests/TestData/mpd/";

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
    porting::string m_labelOrBandwidth;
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

// Only first Period.
static ABR_SUBCHANNEL_DETAIL BttfSegmentList_AstroB2BAdsWithUSR[] = {
        {true,  750, 640, 360},
        {true, 1200, 854, 480},
        {true, 1600, 1024, 576},
        {true, 2500, 1280, 720},
        {true, 3500, 1280, 720},
        {true, 4500, 1920, 1080},
        {true, 5000, 1920, 1080}
};

static expectedValues data[] = {
        {"avatar_local.mpd",                    0, 72,   0, 288000,  14845, -14845, 73,   3960, "600000", "file://c:\\temp\\download_avatar\\content\\0.ts", avatar_local_subChannelDetail},
        {"BackToTheFuture.mpd",                 0, 1334, 0, 6676760, 25005, -25005, 1335, 5005, "1000000", "http://testurl/1000/00000000.ts", BackToTheFuture_subChannelDetail},
        {"BttfMultiplePeriods.mpd",             0, 32,   0, 162768,  24660, -24660, 33,   4932, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000000.ts", BttfMultiplePeriods_subChannelDetail},
        {"BttfSegmentList.mpd",                 0, 13,   0, 70000,   25000, -25000, 14,   5000, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000529.ts", BttfSegmentList_subChannelDetail},
        {"BttfSegmentListWithMissingChunk.mpd", 0, 20,   0, 105000,  25000, -25000, 21,   5000, "1000000", "http://172.20.102.1/~gpitt/abr/backtothefuture/1000/00000500.ts", BttfSegmentListWithMissingChunk_subChannelDetail},

        // accurate seg duration, asset duration, position 1 and 2, expected URI are not used in basicParse.
        // 5963 is avg (MP duration/segment count) trim(2630032/441)
        // In *absence* of clipping at period boundary, 442 [0-441] segments would be present for the subtitles.
        {"astro_vod_dai_b2b_ads.mpd",           0, 440,  0,      0,      0,      0, 441,  5963, "Media/subs/may/4/0/2/stpp", "", BttfSegmentList_AstroB2BAdsWithUSR}
};

static const ResultMap::value_type rawData[] = {
        ResultMap::value_type(data[0].m_fileName, data[0]),
        ResultMap::value_type(data[1].m_fileName, data[1]),
        ResultMap::value_type(data[2].m_fileName, data[2]),
        ResultMap::value_type(data[3].m_fileName, data[3]),
        ResultMap::value_type(data[4].m_fileName, data[4]),
        ResultMap::value_type(data[5].m_fileName, data[5]),
};

static const int numElems = sizeof rawData / sizeof rawData[0];
static ResultMap expected(rawData, rawData + numElems);

bool DashFileParserBase::compareStringWithFile(porting::string actualResult, porting::string mpd_file) {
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



porting::auto_ptr<FileParserBase> DashFileParserBase::parseMPDTestFile(porting::string file_name) {
    porting::vector<char> doc = test::loadDocumentFromFile(file_name.find(':') != porting::string::npos ? file_name : test_path + file_name);

    porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory(test_path, file_name, 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
    fileParser->parseDocument(doc, "", "");

    return fileParser;
}

void DashFileParserBase::parseMPDTestFile(porting::string file_name, porting::auto_ptr<FileParserBase>& fileParser) {
    porting::vector<char> doc = test::loadDocumentFromFile(test_path + file_name);

    fileParser->parseDocument(doc, "", "");
}

DashAdaptationSetID DashFileParserTest::getDefaultAdaptationSet(porting::shared_ptr<dash::DashFileParser>& parser) {
    return parser->m_defAdaptationSetID;
}

unsigned int DashFileParserTest::getSegmentInfoForSegmentIndexRange(porting::shared_ptr<dash::DashFileParser> parser,
                                                                    const porting::string label,
                                                                    const unsigned long start, const unsigned long end,
                                                                    IndexToSegmentInfoMap &segmentInfoMap,
                                                                    const size_t limit) const
{
    return parser->m_dashMPD->getSegmentInfoForSegmentIndexRange(parser->getRoutingInfo(label), start, end, segmentInfoMap, limit);
}

TEST_P(DashFileParserTest, test_basicParse) {
    porting::string s(GetParam());
    LOG_LOW("file = " + s);
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(s);
    IsReloadRequired isReloadRequired;

    EXPECT_TRUE(mpd->isValid());
    isReloadRequired.m_currentTime = 10000;
    isReloadRequired.m_lastReadTime = 0;
    mpd->accept(isReloadRequired);
    EXPECT_FALSE(isReloadRequired.m_result);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    porting::string label = expected[GetParam()].m_labelOrBandwidth;
    if (std::isdigit(label[0])) {
        label = "Bitrate/"+expected[GetParam()].m_labelOrBandwidth;
    }
    LOG_LOW("Using label : '" + label +"'");
    mpd->getSegmentRange(startChunk, endChunk, label);
    EXPECT_EQ(expected[GetParam()].m_startChunk, startChunk);
    EXPECT_EQ(expected[GetParam()].m_endChunk, endChunk);
    EXPECT_EQ(expected[GetParam()].m_segmentLengthMs, mpd->getSegmentLengthMs(label));
    EXPECT_EQ(expected[GetParam()].m_reviewBufferDepthInSegments, mpd->getReviewBufferDepthInSegments(label));

    EXPECT_TRUE(mpd->isValid());
    isReloadRequired.m_currentTime = 0;
    isReloadRequired.m_lastReadTime = 10000;
    mpd->accept(isReloadRequired);
    EXPECT_FALSE(isReloadRequired.m_result);
}


TEST_P(DashFileParserTest, DISABLED_test_generateURI) {

    /** @todo This test is failing at the moment.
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

    porting::string bandwidth = expected[GetParam()].m_labelOrBandwidth;
    porting::string baseURL = "http://testurl";
    unsigned long chunkNumber = 0x0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri URIDetails = mpd->generateURI(baseURL, bandwidth, chunkNumber, decryptionKey, manifestUri);

    EXPECT_STREQ(expected[GetParam()].m_expectedURI.c_str(), static_cast<porting::string>(URIDetails.getAbsoluteUri()).c_str());
}

TEST_P(DashFileParserTest, testAssetDetail) {

    /** @TODO
     * This test sometimes fails to create the FileParserBase mpd when calling FileParserBase::factory above in parseMPDTestFile()
     * Needs investigating: somehow the DashMPD constructor is not doing everything correctly - this is an intermittent issue.
     * Not sure why this happens - it currently manifests only on testAssetDetail/1, where GetParam() = "BackToTheFuture.mpd"
     * but only when enabling test_generateURI with the hack of using a blank representation
     * Unfortunately it also occurs when running the whole test suite even with test_generateURI disabled
     */

    porting::string s(GetParam());
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(s);

    DeliveryMode dm;
    porting::vector<ABR_SUBCHANNEL_DETAIL> subchannelDetails = mpd->getSubchannelDetails();
    //dm.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);
    int i = 0;
    for(porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator it = subchannelDetails.begin(); it != subchannelDetails.end(); ++it) {
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._bitrate, it->_bitrate);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._horizontalRes, it->_horizontalRes);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._verticalRes, it->_verticalRes);
        EXPECT_EQ(expected[GetParam()].m_subChannelDetails[i]._canBeSelected, it->_canBeSelected);
        i++;
    }
}


TEST_F(DashFileParserTest, test_reloadMultiplePeriods) {
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("LivePeriod2152.mpd");
    IsReloadRequired isReloadRequired;

    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());
    isReloadRequired.m_currentTime = 10000;
    isReloadRequired.m_lastReadTime = 0;
    mpd->accept(isReloadRequired);
    EXPECT_TRUE(isReloadRequired.m_result);

    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    mpd->getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0u, startChunk);
    EXPECT_EQ(9u, endChunk);
    EXPECT_EQ(10000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(10, mpd->getReviewBufferDepthInSegments(""));
    DurationMs startTime = 0;
    DurationMs endTime = 0;
    mpd->getTimeUntilSegment("", startChunk, startTime);
    mpd->getTimeUntilSegment("", endChunk, endTime);
    EXPECT_EQ(0, startTime);
    EXPECT_EQ(90000, endTime);

    parseMPDTestFile("LivePeriod2152B.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    mpd->getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0u, startChunk);
    EXPECT_EQ(14u, endChunk);
    EXPECT_EQ(10000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(15, mpd->getReviewBufferDepthInSegments(""));
    mpd->getTimeUntilSegment("", startChunk, startTime);
    mpd->getTimeUntilSegment("", endChunk, endTime);
    EXPECT_EQ(0, startTime);
    EXPECT_EQ(140000, endTime);

    parseMPDTestFile("LivePeriod2152C.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    mpd->getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0u, startChunk);
    EXPECT_EQ(24u, endChunk);
    EXPECT_EQ(10000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(25, mpd->getReviewBufferDepthInSegments(""));
    mpd->getTimeUntilSegment("", startChunk, startTime);
    mpd->getTimeUntilSegment("", endChunk, endTime);
    EXPECT_EQ(0, startTime);
    EXPECT_EQ(240000, endTime);

    parseMPDTestFile("LivePeriod2153.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    mpd->getSegmentRange(startChunk, endChunk, "Bitrate/1");
    EXPECT_EQ(24u, startChunk);
    EXPECT_EQ(56u, endChunk);
    EXPECT_EQ(10000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(33, mpd->getReviewBufferDepthInSegments(""));
    mpd->getTimeUntilSegment("Bitrate/1", startChunk, startTime);
    mpd->getTimeUntilSegment("Bitrate/1", endChunk, endTime);
    /*EXPECT_EQ(240000, startTime);
    EXPECT_EQ(560000, endTime);*/
    EXPECT_EQ(0, startTime);
    EXPECT_EQ(320000, endTime);

    parseMPDTestFile("LivePeriod2154.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    mpd->getSegmentRange(startChunk, endChunk, "Bitrate/1");
    EXPECT_EQ(48u, startChunk);
    EXPECT_EQ(60u, endChunk);
    EXPECT_EQ(10000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(13, mpd->getReviewBufferDepthInSegments(""));
    mpd->getTimeUntilSegment("Bitrate/1", startChunk, startTime);
    mpd->getTimeUntilSegment("Bitrate/1", endChunk, endTime);
    /*EXPECT_EQ(480000, startTime);
    EXPECT_EQ(600000, endTime);*/
    EXPECT_EQ(0, startTime);
    EXPECT_EQ(120000, endTime);
}

INSTANTIATE_TEST_CASE_P(MPD_Dashfiles,
                        DashFileParserTest,
                        ::testing::Values("avatar_local.mpd",
                                          "BackToTheFuture.mpd",
                                          "BttfMultiplePeriods.mpd",
                                          "BttfSegmentList.mpd",
                                          "BttfSegmentListWithMissingChunk.mpd",
                                          "astro_vod_dai_b2b_ads.mpd"
                                          ));


TEST_P(DashInvalidParsingTest, test_parseFailures) {
    SCOPED_TRACE((porting::string("Parsing filename: ") + GetParam().filename).c_str());
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile(GetParam().filename);
    EXPECT_EQ(GetParam().isValid, mpd->isValid());
}

porting::list<FileTestParam> DashInvalidParsingTestCases = porting::list_of<FileTestParam>
    (FileTestParam("validManifest.mpd", true)) // check we can parse valid content, other cases are modifications of this file
    (FileTestParam("invalidManifestUnknownProfile.mpd", false)) // this file is valid but we don't recognise the profile
    (FileTestParam("invalidManifestUnknownContentType.mpd", false)) // this file is valid but we don't recognise the content type
    (FileTestParam("invalidManifestMissingVideoRepresentations.mpd", false)) // Adapatation sets must have at least one Representation
    (FileTestParam("invalidManifestMissingVideoRepresentationId.mpd", false)) // Representation@id is a required attribute
    (FileTestParam("invalidManifestMissingVideoRepresentationBandwidth.mpd", false)) // Representation@bandwidth is a required attribute
    (FileTestParam("invalidManifestMissingContentType.mpd", false)) // One of AdaptationSet or Representation must have a mimeType
    (FileTestParam("invalidManifestMissingAudioRepresentations.mpd", false)) // Adapatation sets must have at least one Representation
    (FileTestParam("invalidManifestMissingAudioRepresentationId.mpd", false)) // Representation@id is a required attribute
    ;

INSTANTIATE_TEST_CASE_P(MPD_ParsingFailures, DashInvalidParsingTest, ::testing::ValuesIn(DashInvalidParsingTestCases));


TEST_F(DashFileParserTest, ensureFailureOnRadio) {
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("client_manifest-audio.mpd");
    // Whilst the manifest is technically valid, we use valid to also mean usable.
    // The log output will clearly state the failure is due to the client not supporting audio only channels.
    EXPECT_FALSE(mpd->isValid());

}

TEST_F(DashFileParserTest, testLivePositionFromManifestWithGuidancePANDA) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LivePlaylistSuggestedTunePosition.mpd"), "","", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);

    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    EXPECT_EQ(livePoint, 80000); // 100 second asset, with MPD suggesting we tune 20 seconds back
}

TEST_F(DashFileParserTest, testLivePositionFromManifestWithGuidanceWOLF) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    ABR_SESSION_CONFIG cfg;
    cfg._strategyType = ABR_STRATEGY_SELFISH;
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, cfg, m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LivePlaylistSuggestedTunePosition.mpd"), "","", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    EXPECT_EQ(livePoint, 40000); // 100 second asset, with MPD suggesting we tune 20 seconds back
}

TEST_F(DashFileParserTest, testLivePositionFromManifestWithoutGuidance) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LivePlaylistWithNoSuggestedTunePosition.mpd"), "","", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    EXPECT_EQ(livePoint, 40000); // 100 second asset. No Suggested tune position, so we fall back to our defualt logic of (maxClientChunkUsage + guard chunks = 6x10s) 60 seconds back.
}

TEST_F(DashFileParserTest, GetServerEdgePointUsingUTCWithGuidancePANDA) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LiveTemplateWithSuggestedPosition.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    EXPECT_EQ(294000, livePoint);
}

TEST_F(DashFileParserTest, GetServerEdgePointUsingUTCWithGuidanceWOLF) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    ABR_SESSION_CONFIG cfg;
    cfg._strategyType = ABR_STRATEGY_SELFISH;
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, cfg, m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LiveTemplateWithSuggestedPosition.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    // Same test as above, only with agressive nds algorthim, which enforces we are a certain distance from live.
    // We start at segment 24.
    EXPECT_EQ(288000, livePoint);
}

TEST_F(DashFileParserTest, GetServerEdgePointUsingUTCWithoutGuidance) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LiveTemplate.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("TransformersRound3_First4min_800", livePoint, bandwidthPolicy));
    EXPECT_EQ(288000, livePoint);
}

TEST_F(DashFileParserTest, BigSuggestedTuneDistanceWithWOLF) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LargeSuggestedPosition.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getAssetType(), ABR_ASSET_TYPE_LIVE);
    DurationMs livePoint = 0;
    EXPECT_TRUE(parser->getLivePosition("Stream1", livePoint, bandwidthPolicy));
    // Asset duration (buffer depth) is 100 s. Suggested presentation delay is 80s.
    EXPECT_EQ(220000, livePoint);
}


TEST_F(DashFileParserTest, NegativeTimelineValues) {
    /*
    repeat segment until period duration is reached
    segment timeline for this representation looks like this:
    <SegmentTimeline>
        <S d="61440" r="-1" />
    </SegmentTimeline>
    */
    // This uglyness ensures the correct representation is selected when we ask for a segment range or a URI
    const porting::string label = Label::addMediaRate(Label::fromVideo(1, 1426587), 1426587);
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "crazyTimelines2.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    unsigned long start = 0;
    unsigned long end = 0;
    parser->getSegmentRange(start, end, label);
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ((end - start) + 1, 118ul);

    porting::shared_ptr<abr::crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri startUri = parser->generateURI("http://test", label, start, decryptionKey, manifestUri);
    ByteRangeUri nextUri = parser->generateURI("http://test", label, start + 1, decryptionKey, manifestUri);
    ByteRangeUri tenthUri = parser->generateURI("http://test", label, start + 10, decryptionKey, manifestUri);

    EXPECT_EQ(Uri(porting::string("BBB_720_1M_video_0.mp4")), startUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_1M_video_61440.mp4")), nextUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_1M_video_614400.mp4")), tenthUri.getRelativeUri());
}

TEST_F(DashFileParserTest, mixedRepeatingTimelineValues) {
    /*
    normal repeat followed by repeat segment until period duration is reached
    segment timeline for this representation looks like this:
    <SegmentTimeline>
        <S d="61440" r="3" />
        <S d="61440" r="-1" />
    </SegmentTimeline>
    */
    // This uglyness ensures the correct representation is selected when we ask for a segment range or a URI
    const porting::string label = Label::addMediaRate(Label::fromVideo(2, 2362505), 2362505);
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "crazyTimelines2.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    unsigned long start = 0;
    unsigned long end = 0;
    parser->getSegmentRange(start, end, label);
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ((end - start) + 1, 118ul);

    porting::shared_ptr<abr::crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri startUri = parser->generateURI("http://test", label, start, decryptionKey, manifestUri);
    ByteRangeUri nextUri = parser->generateURI("http://test", label, start + 1, decryptionKey, manifestUri);
    ByteRangeUri tenthUri = parser->generateURI("http://test", label, start + 10, decryptionKey, manifestUri);

    EXPECT_EQ(Uri(porting::string("BBB_720_2M_video_0.mp4")), startUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_2M_video_61440.mp4")), nextUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_2M_video_614400.mp4")), tenthUri.getRelativeUri());
}

TEST_F(DashFileParserTest, repeatUntilOffsetTimeline) {
    /*
    repeat segment until specific time offset is reached, then 2 segments with different durations to get different urls
    segment timeline for this representation looks like this:
    <SegmentTimeline>
        <S d="61440" r="-1" />
        <S t="307200" d="61441"/>
        <S d="61439"/>
        <S d="61440" r="-1" />
    </SegmentTimeline>
    */
    // This uglyness ensures the correct representation is selected when we ask for a segment range or a URI
    const porting::string label = Label::addMediaRate(Label::fromVideo(3, 4488217), 4488217);
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "crazyTimelines2.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    unsigned long start = 0;
    unsigned long end = 0;
    parser->getSegmentRange(start, end, label);
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ((end - start) + 1, 118ul);

    porting::shared_ptr<abr::crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri startUri = parser->generateURI("http://test", label, start, decryptionKey, manifestUri);
    ByteRangeUri nextUri = parser->generateURI("http://test", label, start + 1, decryptionKey, manifestUri);
    ByteRangeUri sixthUri = parser->generateURI("http://test", label, start + 6, decryptionKey, manifestUri);
    ByteRangeUri tenthUri = parser->generateURI("http://test", label, start + 10, decryptionKey, manifestUri);

    EXPECT_EQ(Uri(porting::string("BBB_720_4M_video_0.mp4")), startUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_4M_video_61440.mp4")), nextUri.getRelativeUri());
    // start + 5 is the <S t="307200" d="61441"/> segment
    // start + 6 url includes the odd duration
    EXPECT_EQ(Uri(porting::string("BBB_720_4M_video_368641.mp4")), sixthUri.getRelativeUri());
    EXPECT_EQ(Uri(porting::string("BBB_720_4M_video_614400.mp4")), tenthUri.getRelativeUri());
}

TEST_F(DashFileParserTest, test_EbuTTMPD) {
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("ebu_tt_subtitle.mpd");

    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    porting::vector<ExtMediaStreamData> streamInfoFromParser;
    mpd->populateStreamDetails(streamInfoFromParser);

    bool foundSubtitleStream = false;
    EXPECT_EQ(3u, streamInfoFromParser.size());
    for (porting::vector<ExtMediaStreamData>::const_iterator s = streamInfoFromParser.begin(); s != streamInfoFromParser.end(); ++s) {
        switch (s->getStreamType())
        {
        case ABR_STREAM_VIDEO:
            EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, mpd->getSegmentPayloadType(s->getLabel()));
            break;
        case ABR_STREAM_AUDIO:
            EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, mpd->getSegmentPayloadType(s->getLabel()));
            break;
        case ABR_STREAM_SUBTITLE:
            EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, mpd->getSegmentPayloadType(s->getLabel()));
            foundSubtitleStream = true;
            break;
        case ABR_STREAM_TYPE_MAX:
        default: // never get here
            GTEST_FAIL() << "Unexpected stream type in test";
            break;
        }
    }
    EXPECT_TRUE(foundSubtitleStream);
}

TEST_F(DashFileParserTest, test_ttmlXmlMPD) {
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("ttmlsubtitle.mpd");

    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());

    porting::vector<ExtMediaStreamData> streamInfoFromParser;
    mpd->populateStreamDetails(streamInfoFromParser);

    bool foundSubtitleStream = false;
    EXPECT_EQ(4u, streamInfoFromParser.size());
    for (porting::vector<ExtMediaStreamData>::const_iterator s = streamInfoFromParser.begin(); s != streamInfoFromParser.end(); ++s) {
        switch (s->getStreamType())
        {
        case ABR_STREAM_VIDEO:
            EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, mpd->getSegmentPayloadType(s->getLabel()));
            break;
        case ABR_STREAM_AUDIO:
            EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, mpd->getSegmentPayloadType(s->getLabel()));
            break;
        case ABR_STREAM_SUBTITLE:
            EXPECT_EQ(SUBTITLE_TEXT, mpd->getSegmentPayloadType(s->getLabel()));
            foundSubtitleStream = true;
            break;
        case ABR_STREAM_TYPE_MAX:
        default: // never get here
            GTEST_FAIL() << "Unexpected stream type in test";
            break;
        }
    }
    EXPECT_TRUE(foundSubtitleStream);
}

TEST_F(DashFileParserTest, test_alignOneSegmentDifferenceBasic) {
    // Expected behaviour Should combine the playlists at the correct sync point
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("Basic1.mpd");
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should be 6)
    unsigned long f=0, l=0;
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(f, 0ul);
    EXPECT_EQ(l, 5ul);
    EXPECT_EQ(l-f+1, 6ul);

    // Parse the second mpd
    parseMPDTestFile("Basic2.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should now be 7)
    // But the range will be different,range will be moved in timeshifted manner
    // for each reload,like [0,5],[1,6]
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(f, 1ul);
    EXPECT_EQ(l, 6ul);
    // l+1 gives the number of entries in our internal timeline (should now be 7)
    EXPECT_EQ(l+1, 7ul);

}

TEST_F(DashFileParserTest, test_alignOneSegmentDifferentPositiveRepeat) {
    // Expected behaviour Should combine the playlists at the correct sync point
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("positiveRepeat1.mpd");
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should be 6)
    unsigned long f=0, l=0;
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(l-f+1, 6ul);

    // Parse the second mpd
    parseMPDTestFile("positiveRepeat2.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should now be 7)
    // But the range will be different,range will be moved in timeshifted manner
    // for each reload,like [0,5],[1,6]
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(f, 1ul);
    EXPECT_EQ(l, 6ul);
    // l+1 gives the number of entries in our internal timeline (should now be 7)
    EXPECT_EQ(l+1, 7ul);
}

TEST_F(DashFileParserTest, test_alignOneSegmentDifferenceNegativeRepeat) {
    // Expected behaviour Should combine the playlists at the correct sync point
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("negativeRepeat1.mpd");
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should be 6)
    unsigned long f=0, l=0;
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(l-f+1, 6ul);

    // Parse the second mpd
    parseMPDTestFile("negativeRepeat2.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should now be 7)
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(f, 1ul);
    EXPECT_EQ(l, 6ul);
    // l+1 gives the number of entries in our internal timeline (should now be 7)
    EXPECT_EQ(l+1, 7ul);
}

TEST_F(DashFileParserTest, test_alignTwoIdenticalPlaylists) {
    // Expected behaviour outcome should mimic the identical inputs
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("positiveRepeat1.mpd");
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should be 6)
    unsigned long f=0, l=0;
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(l-f+1, 6ul);

    // Parse the second mpd
    parseMPDTestFile("positiveRepeat1.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should STILL be 6)
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(l-f+1, 6ul);
}

TEST_F(DashFileParserTest, test_alignNoSyncPosition) {
    // Expected behaviour to append the new playlist to the end of the old
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("Basic1.mpd");
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should be 6)
    unsigned long f=0, l=0;
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(l-f+1, 6ul);

    // Parse the second mpd
    parseMPDTestFile("Basic3.mpd", mpd);
    EXPECT_TRUE(mpd->isValid());
    // Check the number of entries in our internal timeline (should now be 12)
    // But the range will be different,range will be moved in timeshifted manner
    // for each reload,like [0,5],[1,6]
    mpd->getSegmentRange(f, l, "3500000");
    EXPECT_EQ(f, 6ul);
    EXPECT_EQ(l, 11ul);
    // l+1 gives the number of entries in our internal timeline (should now be 12)
    EXPECT_EQ(l+1, 12ul);
}

TEST_F(DashFileParserTest, ContentProtectionParseKeyId) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionOneKeyId.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    const porting::vector<porting::vector<unsigned char> > keyIds = parser->getContentProtectionKeyIds();
    EXPECT_EQ(2u, keyIds.size());
    EXPECT_EQ(16u, keyIds[0].size());

    EXPECT_EQ(porting::string("dcfd09f0-2403-37e3-9324-a90c80dcd510"), porting::formatUUID(&keyIds[0][0], keyIds[0].size()));

    const porting::vector<porting::vector<char> > pssh = parser->getContentProtectionPsshBoxes("");
    EXPECT_EQ(0u, pssh.size());
}

TEST_F(DashFileParserTest, ContentProtectionParseMultipleKeyIds) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionMultipleKeyIds.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    const porting::vector<porting::vector<unsigned char> > keyIds = parser->getContentProtectionKeyIds("");
    EXPECT_EQ(6u, keyIds.size());
    EXPECT_EQ(16u, keyIds[0].size());
    EXPECT_EQ(16u, keyIds[1].size());
    EXPECT_EQ(16u, keyIds[2].size());

    EXPECT_EQ(porting::string("dcfd09f0-2403-37e3-9324-a90c80dcd510"), porting::formatUUID(&keyIds[0][0], keyIds[0].size()));
    EXPECT_EQ(porting::string("dcfd09f0-2403-37e3-9324-a90c80dcd520"), porting::formatUUID(&keyIds[1][0], keyIds[1].size()));
    EXPECT_EQ(porting::string("dcfd09f0-2403-37e3-9324-a90c80dcd530"), porting::formatUUID(&keyIds[2][0], keyIds[2].size()));

    const porting::vector<porting::vector<char> > pssh = parser->getContentProtectionPsshBoxes("");
    EXPECT_EQ(0u, pssh.size());
}

TEST_F(DashFileParserTest, ContentProtectionParseCencPssh) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionCencPssh.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    const porting::vector<porting::vector<unsigned char> > keyIds = parser->getContentProtectionKeyIds("");
    EXPECT_EQ(6u, keyIds.size());

    const porting::vector<porting::vector<char> > pssh = parser->getContentProtectionPsshBoxes("");
    EXPECT_EQ(2u, pssh.size());
    EXPECT_EQ(97u, pssh[0].size());

    EXPECT_EQ(porting::string("AAAAYXBzc2gAAAAA7e+LqXnWSs6jyCfc1R0h7QAAAEEIARIQd5ORonJPaFIplUZXY4Az4hoIY2FzdGxhYnMiGGQ1T1JvbkpQYUZJcGxVWlhZNEF6NGc9PTIHZGVmYXVsdA=="),
              Base64Encoder::fromArray(&pssh[0][0], pssh[0].size()));
    // Not a PlayReady PSSH, no PRO
    EXPECT_EQ((unsigned char*)NULL, PrCencFindPRO(reinterpret_cast<const unsigned char* const>(&pssh[0][0]), reinterpret_cast<const unsigned char* const>(&pssh[0][0] + pssh[0].size()), NULL));
}

TEST_F(DashFileParserTest, ContentProtectionParseCencPsshMsprPro) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionCencPsshMsprPro.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    const porting::vector<porting::vector<unsigned char> > keyIds = parser->getContentProtectionKeyIds("");
    EXPECT_EQ(6u, keyIds.size());

    const porting::vector<porting::vector<char> > pssh = parser->getContentProtectionPsshBoxes("");
    EXPECT_EQ(2u, pssh.size());
    // MS PR entry is ignored when there is a CENC PSSH as well
    EXPECT_EQ(794u, pssh[0].size());
    // PlayReady PSSH, find PRO
    EXPECT_NE((unsigned char*)NULL, PrCencFindPRO(reinterpret_cast<const unsigned char* const>(&pssh[0][0]), reinterpret_cast<const unsigned char* const>(&pssh[0][0] + pssh[0].size()), NULL));
}

TEST_F(DashFileParserTest, ContentProtectionParseMsprPro) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionMsprPro.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    const porting::vector<porting::vector<unsigned char> > keyIds = parser->getContentProtectionKeyIds("");
    EXPECT_EQ(6u, keyIds.size());

    const porting::vector<porting::vector<char> > pssh = parser->getContentProtectionPsshBoxes("");
    EXPECT_EQ(2u, pssh.size());
    // MS PR entry is converted to a PSSH
    EXPECT_EQ(794u, pssh[0].size());
    // PlayReady PSSH, find PRO
    EXPECT_NE((unsigned char*)NULL, PrCencFindPRO(reinterpret_cast<const unsigned char* const>(&pssh[0][0]), reinterpret_cast<const unsigned char* const>(&pssh[0][0] + pssh[0].size()), NULL));
}



TEST_F(DashFileParserTest, getContentTypeFromMime) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "noContentTypeOnSubs.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    // This mpd has 1 video Adaptation set, one audio set and 6 subtitle options that were previously being treated as video streams due to content type not being present
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(extMediaData.size(), size_t(8));
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(1, vidCount);
    EXPECT_EQ(1, audCount);
    EXPECT_EQ(6, subCount);

}

TEST_F(DashFileParserTest, ignoreTrickmodeTracks) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "videoTrickmodeTrack.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    // This mpd has a specific "trickmode" track alongside the regular video subchannel - we don't support this
    // track type in the library so want to ensure that it is filtered out and not present in the list of
    // adaptation sets.
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(extMediaData.size(), size_t(5));
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(1, audCount);
    EXPECT_EQ(2, subCount);
}

TEST_F(DashFileParserTest, testSegmentStartTime) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "cDVR_singlePeriod.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(extMediaData.size(), size_t(5));

    // get all the labels for all the content
    porting::vector<porting::string> vid_labels;
    porting::vector<porting::string> aud_labels;
    porting::vector<porting::string> sub_labels;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            {
                porting::vector<ABR_SUBCHANNEL_DETAIL> subchannel = parser->getSubchannelDetails();
                for (porting::vector<ABR_SUBCHANNEL_DETAIL>::const_iterator sc = subchannel.begin(); sc != subchannel.end(); ++sc) {
                    vid_labels.push_back(Label::fromBitrate(*sc));
                }
            }
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            aud_labels.push_back(iter->getLabel());
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            sub_labels.push_back(iter->getLabel());
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(2, audCount);
    EXPECT_EQ(1, subCount);

    // check that we calculate the expected SegmentStartTime
    for (unsigned long seg = 0; seg < 306; ++seg) {
        // video has 306 segments
        for (porting::vector<porting::string>::const_iterator label = vid_labels.begin(); label != vid_labels.end(); ++label) {
            EXPECT_EQ((40346820000ULL + seg * 540000ULL) * 1000 / 90000ULL, parser->getSegmentStartTime(*label, seg));
        }
        // audio has 306 segments
        for (porting::vector<porting::string>::const_iterator label = aud_labels.begin(); label != aud_labels.end(); ++label) {
            EXPECT_EQ((40346820000ULL + seg * 540000ULL) * 1000 / 90000ULL, parser->getSegmentStartTime(*label, seg));
        }
    }
    // subtitles using smaller segments, so different calculation
    for (unsigned long seg = 0; seg < 918; ++seg) {
        for (porting::vector<porting::string>::const_iterator label = sub_labels.begin(); label != sub_labels.end(); ++label) {
            EXPECT_EQ((40346820000ULL + seg * 180000ULL) * 1000 / 90000ULL, parser->getSegmentStartTime(*label, seg));
        }
    }
}

TEST_F(DashFileParserTest, testHasCompleteStreamDetail) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);

    parser->parseDocument(test::loadDocumentFromFile(test_path + "ContentProtectionOneKeyId.mpd"), "", "Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    bool foundAllStreams = parser->hasCompleteStreamDetail();
    EXPECT_TRUE(foundAllStreams);
}

TEST_F(DashFileParserTest, test_ValidateRestartEventDuration) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    unsigned long startChunk = 0u;
    unsigned long endChunk = 0u;
    parser->parseDocument(test::loadDocumentFromFile(test_path + "DashRestartDuration.mpd"), "","", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, parser->getAssetType());
    parser->getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0u, startChunk);
    EXPECT_EQ(69u, endChunk);
    //For Restart/Growing VOD,entire asset duration is returned if review buffer depth is 0.
    EXPECT_EQ(420000,parser->getReviewBufferDepthMs());
}

TEST_F(DashFileParserTest, multiplePeriods) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro.mpd"), "", "Fri, 5 Apr 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    EXPECT_EQ(DurationMs((30*60+54)*1000 + 3), parser->getTotalDuration(""));
    unsigned long start, end;
    parser->getSegmentRange(start, end, "");

    // This mpd has a specific "trickmode" track alongside the regular video subchannel - we don't support this
    // track type in the library so want to ensure that it is filtered out and not present in the list of
    // adaptation sets.
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(size_t(5), extMediaData.size());
    std::string label;
    std::list<std::string> labels;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        labels.push_back(iter->getLabel());
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(1, audCount);
    EXPECT_EQ(2, subCount);

    unsigned int numStreams = 4;
    porting::vector<ABR_SUBCHANNEL_DETAIL> streamDetails = parser->getSubchannelDetails();
    EXPECT_EQ(numStreams, streamDetails.size());
    std::string label_bandwidthPolicy = Label::fromBitrate(streamDetails[2]);
    porting::string newLabel = parser->getSegmentLabel(label_bandwidthPolicy, start, 0);

    unsigned long bpl_start, bpl_end;
    parser->getSegmentRange(bpl_start, bpl_end, label_bandwidthPolicy);
    LOG_MESSAGE("XXX Range: " + porting::lexical_cast<porting::string>(bpl_start) + " - " + porting::lexical_cast<porting::string>(bpl_end) + ", "
        + " Label: " + label_bandwidthPolicy);

    for (size_t i = 0; i < streamDetails.size(); ++i) {
        std::string label_bp = Label::fromBitrate(streamDetails[i]);
        porting::string label_n = parser->getSegmentLabel(label_bp, start, 0);
        unsigned long bpl_start, bpl_end;
        parser->getSegmentRange(bpl_start, bpl_end, label_bp);
        LOG_MESSAGE("Range: " + porting::lexical_cast<porting::string>(bpl_start) + " - " + porting::lexical_cast<porting::string>(bpl_end) + ", "
            + " Label: " + label_bp);
        unsigned long n_start, n_end;
        parser->getSegmentRange(n_start, n_end, label_n);
        LOG_MESSAGE("Range: " + porting::lexical_cast<porting::string>(n_start) + " - " + porting::lexical_cast<porting::string>(n_end) + ", "
            + " Label: " + label_n);
    }

    for (std::list<std::string>::const_iterator l = labels.begin(); l != labels.end(); ++l) {
        LOG_MESSAGE("Label: " + *l);
    }

    porting::string oldLabel = label;
    unsigned long refPos = bpl_start;

    DurationMs position = 0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    bool expectSubchanelPath = true;
    for (unsigned long seg = bpl_start; seg <= bpl_end; ++seg) {
        porting::string bpLabel = parser->getSegmentLabel(label_bandwidthPolicy, seg, 0);
        porting::string newLabel = parser->getSegmentLabel(oldLabel, refPos, seg - refPos);
        if (newLabel != bpLabel) {
            LOG_MESSAGE("Difference " + porting::lexical_cast<porting::string>(seg) + " : " + newLabel + " != " + bpLabel);
        }
        if (newLabel != oldLabel) {
            LOG_MESSAGE("Label change at " + porting::lexical_cast<porting::string>(seg) + " from " + oldLabel + " to " + newLabel);
            oldLabel = newLabel;
            refPos = seg;

            expectSubchanelPath = false;
            porting::vector<ABR_SUBCHANNEL_DETAIL> periodStreamDetails = parser->getSubchannelDetails(newLabel);
            for (porting::vector<ABR_SUBCHANNEL_DETAIL>::const_iterator stream = periodStreamDetails.begin(); stream != periodStreamDetails.end(); ++stream) {
                LOG_MESSAGE("Sub: " + (stream->_name != NULL ? porting::string(stream->_name) : porting::string()) + " - bitrate = " + porting::lexical_cast<porting::string>(stream->_bitrateBps));
                if (stream->_bitrateBps == streamDetails[2]._bitrateBps) {
                    expectSubchanelPath = true;
                }
            }


            // todo - update functions that take labels to support new type
            /*std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), newLabel, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            EXPECT_STREQ("50000_50000_video_seg_auto_video_110/", path.c_str());*/
        }
        DurationMs timeUntilSegment;
        bool gotTimeUntilSegment = parser->getTimeUntilSegment(bpLabel, seg, timeUntilSegment);
        EXPECT_TRUE(gotTimeUntilSegment);
        if (gotTimeUntilSegment) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), bpLabel, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            if (expectSubchanelPath) {
                EXPECT_STREQ("50000_50000_video_seg_auto_video_110/", path.c_str());
            }
            EXPECT_TRUE(path.find("video") != std::string::npos);
        }

    }
}

TEST_F(DashFileParserTest, multiplePeriods2) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro-nochanges.mpd"), "", "Fri, 2 Aug 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    EXPECT_EQ(DurationMs((11* 60 + 26) * 1000 ), parser->getTotalDuration(""));
    unsigned long start, end;
    parser->getSegmentRange(start, end, "");

    // This mpd has a specific "trickmode" track alongside the regular video subchannel - we don't support this
    // track type in the library so want to ensure that it is filtered out and not present in the list of
    // adaptation sets.
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    //A close look at the used manifest suggests that two consecutive period has audio language english with adaptation set Id
    //as 3 in one and 4 as another one. So we treat it as separate streams. Same happened to Hebrew language as well. Since for
    //spanish audio, the adaptation set id is 3 in both periods, it has been treated as single audio stream. So we have one video,
    //5 audios (2 english, 2 hebrew and 1 spanish) and 4 subtitles.
    EXPECT_EQ(size_t(5), extMediaData.size());
    std::string label;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(3, audCount);
    EXPECT_EQ(0, subCount);

    DurationMs position = 0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    //This manifest contains two periods, one with segments 0 to 7 and next one with 8 to 171.
    DurationMs timeUntilSegment;
    //First period has an absolute baseurl http://vod-dai.pep-vod.dmz-dp-c.dmzivp.synamedialabs.com/vod-dai-vodcleardaf/TEST114.xml_BYw7hYEdjR9DMEylWlR.iclzxLKtA5Y8_b63o_canalplus.se_c_dp_ad_114_CAPL3010000000945364_1.4.0_hevc/first.mpd
    for (unsigned long seg = 0; seg <= 7; ++seg) {
        if (parser->getTimeUntilSegment(label, seg, timeUntilSegment)) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), label, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            // DashMPD will not get an exact match for routing info as the adaptation set id changes between periods, so will loop around all
            // representations getting a "best fit" match and will end up with the last representation for the adaptation set in the period.
            EXPECT_STREQ("http://vod-dai.pep-vod.dmz-dp-c.dmzivp.synamedialabs.com/vod-dai-vodcleardaf/TEST114.xml_BYw7hYEdjR9DMEylWlR.iclzxLKtA5Y8_b63o_canalplus.se_c_dp_ad_114_CAPL3010000000945364_1.4.0_hevc/video_seg_auto_337200_10787_video_480/", path.c_str());        }

    }
    for (unsigned long seg = 8; seg <= end; ++seg) {
        if (parser->getTimeUntilSegment(label, seg, timeUntilSegment)) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), label, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            EXPECT_STREQ("video_seg_auto_334800_15192_video_480/", path.c_str());
        }
    }
}

TEST_F(DashFileParserTest, testParserFunctionsForIFrameAdaptationSetWithSinglePeriod) {

    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "Astro_VOD_Manifest_DASH.mpd"), "", "", "");
    EXPECT_TRUE(parser->isValid());

    EXPECT_EQ(DurationMs((87 * 60) * 1000 ), parser->getTotalDuration(""));
    EXPECT_EQ(size_t(1),parser->getNumberOfPeriods());
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(size_t(10), extMediaData.size());
    std::string label;
    std::list<std::string> labels;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        labels.push_back(iter->getLabel());
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(4, audCount);
    EXPECT_EQ(4, subCount);

    unsigned int numStreams = 5;
    porting::vector<ABR_SUBCHANNEL_DETAIL> streamDetails = parser->getSubchannelDetails();
    EXPECT_EQ(numStreams, streamDetails.size());

    parser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS);
    porting::string label_bandwidthPolicy = Label::fromBitrate(streamDetails[4]);
    EXPECT_STREQ( "Bitrate/1600000", label_bandwidthPolicy.c_str());
    porting::string newLabel = parser->getSegmentLabel(label_bandwidthPolicy, 0, 0);
    EXPECT_STREQ("Dash|1|1|1|2|30|i-frame1717600_30920_video_481|4|1004", newLabel.c_str());
    unsigned long bpl_start, bpl_end;
    //This MPD has every I frame segment is spaced every 2 seconds.
    unsigned long expectedSegmentNum = 2609;
    parser->getSegmentRange(bpl_start, bpl_end, label_bandwidthPolicy);
    LOG_MESSAGE("I frame range: " + porting::lexical_cast<porting::string>(bpl_start) + " - " + porting::lexical_cast<porting::string>(bpl_end) + ", "
        + " Label: " + label_bandwidthPolicy);
    EXPECT_EQ(expectedSegmentNum, bpl_end);
    EXPECT_EQ(2000, parser->getSegmentLengthMs(newLabel));
    EXPECT_EQ(2610, parser->getReviewBufferDepthInSegments(label_bandwidthPolicy));
    DurationMs timeUntilSegment, position = 200000;
    EXPECT_TRUE(parser->getTimeUntilSegment(label_bandwidthPolicy, 100, timeUntilSegment));
    EXPECT_EQ(position, timeUntilSegment);
    unsigned long segNo = 0, expectedSegNo = 500;
    parser->getSegmentByTime(newLabel, 1000000, segNo);
    EXPECT_EQ(expectedSegNo, segNo);
    EXPECT_EQ(5220000, parser->getTotalDuration(newLabel));
    EXPECT_EQ(2000, parser->getSegmentDuration(newLabel, 2600));
    porting::uint64_t expectedPos = 5200000;
    EXPECT_EQ(expectedPos, parser->getSegmentStartTime(newLabel, 2600));
    EXPECT_STREQ("1", parser->getPeriodIdForTheSegment(newLabel, 34).c_str());
    porting::uint64_t expectedSegmentTimeLine = 4000000;
    EXPECT_EQ(expectedSegmentTimeLine, parser->getSegmentPresentationTimeline(newLabel, 2000, true));

    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    std::string manifestUri;
    ByteRangeUri uri = parser->generateURI(std::string(), label_bandwidthPolicy, expectedSegNo, decryptionKey, manifestUri);
    std::string path = uri.getRelativeUri().toString();
    EXPECT_STREQ("i-frame1717600_30920_video_481/500.m4f", path.c_str());
}

TEST_F(DashFileParserTest, testParserFunctionsForIFrameAdaptationSetWithMultiPeriodsWithEachPeriodHavingIFrameAdaptationSet) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro-nochanges.mpd"), "", "Fri, 2 Aug 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    EXPECT_EQ(DurationMs((11* 60 + 26) * 1000 ), parser->getTotalDuration(""));
    EXPECT_EQ(size_t(2),parser->getNumberOfPeriods());
    unsigned long start, end, expectedEnd = 342;

    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);

    EXPECT_EQ(size_t(5), extMediaData.size());
    std::string label;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";

        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(3, audCount);
    EXPECT_EQ(0, subCount);
    parser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS);
    unsigned int numStreams = 4;
    porting::vector<ABR_SUBCHANNEL_DETAIL> streamDetails = parser->getSubchannelDetails();
    EXPECT_EQ(numStreams, streamDetails.size());
    parser->getSegmentRange(start, end, "");
    EXPECT_EQ(expectedEnd, end);
    porting::string label_bandwidthPolicy = Label::fromBitrate(streamDetails[3]);
    EXPECT_STREQ( "Bitrate/2449920", label_bandwidthPolicy.c_str());

    DurationMs position = 0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    //This manifest contains two periods, one with I frame segments 0 to 15 and next one with 16 to 342.
    DurationMs timeUntilSegment;
    //First period has an absolute baseurl http://vod-dai.pep-vod.dmz-dp-c.dmzivp.synamedialabs.com/vod-dai-vodcleardaf/TEST114.xml_BYw7hYEdjR9DMEylWlR.iclzxLKtA5Y8_b63o_canalplus.se_c_dp_ad_114_CAPL3010000000945364_1.4.0_hevc/first.mpd

    for (unsigned long seg = 0; seg <= 15; ++seg) {
        if (parser->getTimeUntilSegment(label_bandwidthPolicy, seg, timeUntilSegment)) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), label_bandwidthPolicy, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            EXPECT_STREQ("http://vod-dai.pep-vod.dmz-dp-c.dmzivp.synamedialabs.com/vod-dai-vodcleardaf/TEST114.xml_BYw7hYEdjR9DMEylWlR.iclzxLKtA5Y8_b63o_canalplus.se_c_dp_ad_114_CAPL3010000000945364_1.4.0_hevc/i-frame2809600_10786_video_480/", path.c_str());        }

    }
    for (unsigned long seg = 16; seg <= end; ++seg) {
        if (parser->getTimeUntilSegment(label_bandwidthPolicy, seg, timeUntilSegment)) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), label_bandwidthPolicy, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            EXPECT_STREQ("i-frame2807600_15194_video_480/", path.c_str());
        }
    }
}

TEST_F(DashFileParserTest, testParserFunctionsForIFrameAdaptationSetWithMultiPeriodsWithSomePeriodsHavingIFrameAdaptationSet) {

    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro.mpd"), "", "Fri, 5 Apr 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    EXPECT_EQ(DurationMs((30*60+54)*1000 + 3), parser->getTotalDuration(""));
    unsigned long start, end;
    parser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS);
    parser->getSegmentRange(start, end, "");

    // This mpd has a specific "trickmode" track alongside the regular video subchannel - we don't support this
    // track type in the library so want to ensure that it is filtered out and not present in the list of
    // adaptation sets.
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(size_t(5), extMediaData.size());
    std::string label;
    std::list<std::string> labels;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        labels.push_back(iter->getLabel());
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";
        }
    }
    EXPECT_EQ(2, vidCount);
    EXPECT_EQ(1, audCount);
    EXPECT_EQ(2, subCount);

    unsigned int numStreams = 4;
    porting::vector<ABR_SUBCHANNEL_DETAIL> streamDetails = parser->getSubchannelDetails();
    EXPECT_EQ(numStreams, streamDetails.size());
    std::string label_bandwidthPolicy = Label::fromBitrate(streamDetails[2]);
    porting::string newLabel = parser->getSegmentLabel(label_bandwidthPolicy, start, 0);

    unsigned long bpl_start, bpl_end;
    parser->getSegmentRange(bpl_start, bpl_end, label_bandwidthPolicy);
    LOG_MESSAGE("XXX Range: " + porting::lexical_cast<porting::string>(bpl_start) + " - " + porting::lexical_cast<porting::string>(bpl_end) + ", "
        + " Label: " + label_bandwidthPolicy);

    for (size_t i = 0; i < streamDetails.size(); ++i) {
        std::string label_bp = Label::fromBitrate(streamDetails[i]);
        porting::string label_n = parser->getSegmentLabel(label_bp, start, 0);
        unsigned long bpl_start, bpl_end;
        parser->getSegmentRange(bpl_start, bpl_end, label_bp);
        LOG_MESSAGE("Range: " + porting::lexical_cast<porting::string>(bpl_start) + " - " + porting::lexical_cast<porting::string>(bpl_end) + ", "
            + " Label: " + label_bp);
        unsigned long n_start, n_end;
        parser->getSegmentRange(n_start, n_end, label_n);
        LOG_MESSAGE("Range: " + porting::lexical_cast<porting::string>(n_start) + " - " + porting::lexical_cast<porting::string>(n_end) + ", "
            + " Label: " + label_n);
    }

    for (std::list<std::string>::const_iterator l = labels.begin(); l != labels.end(); ++l) {
        LOG_MESSAGE("Label: " + *l);
    }

    porting::string oldLabel = label;
    unsigned long refPos = bpl_start;

    DurationMs position = 0;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    bool expectSubchanelPath = true;
    bool isIFrameAdaptationSetAvailable = true;
    for (unsigned long seg = bpl_start; seg <= bpl_end; ++seg) {
        porting::string bpLabel = parser->getSegmentLabel(label_bandwidthPolicy, seg, 0);
        porting::string newLabel = parser->getSegmentLabel(oldLabel, refPos, seg - refPos);
        if (newLabel != bpLabel) {
            LOG_MESSAGE("Difference " + porting::lexical_cast<porting::string>(seg) + " : " + newLabel + " != " + bpLabel);
        }
        if (newLabel != oldLabel) {
            LOG_MESSAGE("Label change at " + porting::lexical_cast<porting::string>(seg) + " from " + oldLabel + " to " + newLabel);
            oldLabel = newLabel;
            refPos = seg;

            expectSubchanelPath = false;
            isIFrameAdaptationSetAvailable = true;
            porting::vector<ABR_SUBCHANNEL_DETAIL> periodStreamDetails = parser->getSubchannelDetails(newLabel);
            for (porting::vector<ABR_SUBCHANNEL_DETAIL>::const_iterator stream = periodStreamDetails.begin(); stream != periodStreamDetails.end(); ++stream) {
                LOG_MESSAGE("Sub: " + (stream->_name != NULL ? porting::string(stream->_name) : porting::string()) + " - bitrate = " + porting::lexical_cast<porting::string>(stream->_bitrateBps));
                if (stream->_bitrateBps == streamDetails[2]._bitrateBps) {
                    expectSubchanelPath = true;
                }
            }
            //This if condition will be satisfied for Periods which does not
            //have I frame adaptation set
            if( newLabel.find("i-frame") == std::string::npos) {
                isIFrameAdaptationSetAvailable = false;
            }
        }
        DurationMs timeUntilSegment;
        bool gotTimeUntilSegment = parser->getTimeUntilSegment(bpLabel, seg, timeUntilSegment);
        EXPECT_TRUE(gotTimeUntilSegment);
        if (gotTimeUntilSegment) {
            EXPECT_GE(timeUntilSegment, position);
            position = timeUntilSegment;

            std::string manifestUri;
            ByteRangeUri uri = parser->generateURI(std::string(), bpLabel, seg, decryptionKey, manifestUri);
            std::string path = uri.getRelativeUri().removeFilename();
            if (isIFrameAdaptationSetAvailable) {
                EXPECT_TRUE(path.find("video") != std::string::npos);
            }
            if (expectSubchanelPath) {
                if (isIFrameAdaptationSetAvailable) {
                    EXPECT_STREQ("50000_50000_i-frame_video_110/", path.c_str());
                }
            }
        }
    }
}

TEST_F(DashFileParserTest, testParserFunctionsForMinimumUpdatePeriod) {

    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "dash_if_old_availabulity_start_time.mpd"), "", "Fri, 5 Apr 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());

    // This mpd has a specific "trickmode" track alongside the regular video subchannel - we don't support this
    // track type in the library so want to ensure that it is filtered out and not present in the list of
    // adaptation sets.
    int vidCount = 0, audCount = 0, subCount = 0;
    porting::vector<ExtMediaStreamData> extMediaData;
    parser->populateStreamDetails(extMediaData);
    EXPECT_EQ(size_t(2), extMediaData.size());
    std::string label;
    std::list<std::string> labels;
    for (porting::vector<ExtMediaStreamData>::const_iterator iter = extMediaData.begin(); iter != extMediaData.end(); ++iter) {
        labels.push_back(iter->getLabel());
        switch (iter->getStreamType()) {
        case ABR_STREAM_VIDEO:
            ++vidCount;
            label = iter->getLabel();
            break;
        case ABR_STREAM_AUDIO:
            ++audCount;
            break;
        case ABR_STREAM_SUBTITLE:
            ++subCount;
            break;
        default:
            ASSERT_FALSE(true) << "Should never get here!";
        }
    }
    EXPECT_EQ(1, vidCount);
    EXPECT_EQ(1, audCount);

    // Feb-2024: Going back on the below change since we still dont do
    // any re-assessing of segment references without loading. Some day
    // it would be reverted (perhaps when LL is dealt with).
    //
    // Jan-2024: Not helpful to override MUP with segment size. It gets us old
    // manifest when the average is less than signalled
    // minimumUpdatePeriod. Although asking too frequently is fine. We
    // dont compensate for the 'spurious' stale manifest by asking
    // quickly again.
    // EXPECT_EQ(3153600000000LL, parser->getMinimumUpdatePeriod(label)); // 100 years: 3600*24*365*100*1000
    EXPECT_EQ(2000, parser->getMinimumUpdatePeriod(label));

    DashSegmentRange r = parser->getSegmentRange("Bitrate/1");
    LOG_LOW("Range = " + porting::lexical_cast<porting::string>(r.start) + ", " + porting::lexical_cast<porting::string>(r.end));

    //Since for this MPD, the minimumupdate period is set to 100 years,
    //the value passed from Dash MPD being typecasted to Duration MS ensures
    //that value would evaluate to actual number of miilisecodns in 100years
    //if DurationMs is configured to be a 64bit type and maximum value represented
    //in provided data type if its a 32bit type.
    const DurationMs msIn100years = saturating_cast<DurationMs>(uint64_t(HOURS_IN_DAY) * uint64_t(MINUTES_IN_HOUR) * uint64_t(SECONDS_IN_MINUTE) * uint64_t(MILLISECONDS_IN_SECOND) * 365 * 100);
    EXPECT_EQ(msIn100years, parser->getMinimumUpdatePeriod());
}

TEST_F(DashFileParserTest, testParserFunctionOfGettingDrmSystemIds) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "subsFirstAdaptationSet.mpd"), "", "Fri, 5 Apr 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    porting::vector<porting::string> drmSystemIds = parser->getContentProtectionDrmSystemIds();
    EXPECT_EQ(9u, drmSystemIds.size());
    for(size_t i = 0; i < drmSystemIds.size(); i++) {
        EXPECT_STREQ(ABR_DRM_WIDEVINE_SYSTEM_ID, drmSystemIds[i].c_str());
    }
}

TEST_F(DashFileParserTest, testParserFunctionOfGettingDrmSystemIdsMSPRAndWV) {
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
    parser->parseDocument(test::loadDocumentFromFile(test_path + "dash_mpd_widevine_mspr.mpd"), "", "Fri, 5 Apr 2019 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    porting::vector<porting::string> drmSystemIds = parser->getContentProtectionDrmSystemIds();
    EXPECT_EQ(4u, drmSystemIds.size());
    for(size_t i = 0; i < drmSystemIds.size(); i++) {
        if(i % 2) {
            EXPECT_STREQ(ABR_DRM_WIDEVINE_SYSTEM_ID, drmSystemIds[i].c_str());
        } else {
            EXPECT_STREQ(ABR_DRM_PLAYREADY_SYSTEM_ID, drmSystemIds[i].c_str());
        }
    }
}

TEST_F(DashFileParserTest, testGettingSegmentRange) {
    porting::auto_ptr<FileParserBase> mpd = parseMPDTestFile("akamai_live_mpd_with_large_pto.mpd");
    IsReloadRequired isReloadRequired;

    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    mpd->getSegmentRange(startChunk, endChunk, "");
    unsigned long diff = (endChunk - startChunk);
    EXPECT_EQ(74u, diff);
    EXPECT_EQ(4000, mpd->getSegmentLengthMs(""));
    EXPECT_EQ(75, mpd->getReviewBufferDepthInSegments(""));
}

TEST_F(DashFileParserTest, testMpdDurationViaSegmentIndex) {

    // This MPD has subtitle adaptation set's whose overall duration is way less than the MPD duration.
    // When we seek past the duration of subtitle our period duration calculation should not get tripped.
    // By ascertaining the segment ID for a given seek position a check gainst the period duration is done
    // which can change the value of segment index being calculated.
    porting::auto_ptr<dash::DashFileParser> mpd;
    mpd.reset(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    mpd->parseDocument(test::loadDocumentFromFile(test_path + "MPD_duration.mpd"), "", "", "");

    EXPECT_TRUE(mpd->isValid());
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, mpd->getAssetType());
    EXPECT_EQ(MANIFEST_DASH, mpd->getManifestType());
    DurationMs timeUntilDesiredSegmentIndex = 0;
    unsigned long segmentNum[ABR_STREAM_TYPE_MAX] = { 0 };
    // Get the segment index for the givenn seek position.
    segmentNum[ABR_STREAM_VIDEO] = mpd->getSegmentIndexForGivenSeekPosition(3834000, porting::string(""), timeUntilDesiredSegmentIndex);
    // The period id for the generated segment index should not be an empty string.
    EXPECT_NE("", mpd->getPeriodIdForTheSegment(porting::string(""), segmentNum[ABR_STREAM_VIDEO]));
}

TEST_F(DashFileParserTest, testSaneDefaultForDefaultVideoAdaptationSetId) {
    dash::DashRoutingInfo ri;
    porting::auto_ptr<dash::DashFileParser> mpd;

    // MPD with two periods one of which has video AS marked up as 'main' using Role tag.
    mpd.reset(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    mpd->parseDocument(test::loadDocumentFromFile(test_path + "main_video_role_marker_in_some_periods.mpd"), "", "", "");
    EXPECT_TRUE(mpd->isValid());
    ri = mpd->getRoutingInfo("Bitrate/686777");
    // First period in the test MPD. second one has hevc codec and 'und' language.
    EXPECT_EQ(0U, ri.getAdapId().m_flags & ABR_MEDIA_SELECTION_DASH_MAIN); // Non 'main' default picked because of mixture.

    // MPD with two periods both of which have video AS with 'main' role
    mpd.reset(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    mpd->parseDocument(test::loadDocumentFromFile(test_path + "test_subtitle_disable_enable.mpd"), "", "", "");
    EXPECT_TRUE(mpd->isValid());
    ri = mpd->getRoutingInfo("Bitrate/300000");
    // The Def AS ID has main flag set.
    EXPECT_EQ(static_cast<unsigned int>(ABR_MEDIA_SELECTION_DASH_MAIN), ri.getAdapId().m_flags & ABR_MEDIA_SELECTION_DASH_MAIN);

    // MPD with lots of periods, none with 'main' role.
    mpd.reset(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    mpd->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro.mpd"), "", "", "");
    EXPECT_TRUE(mpd->isValid());
    ri = mpd->getRoutingInfo("Bitrate/656411");
    // The Def AS ID does not have main flag set.
    EXPECT_EQ(0U, ri.getAdapId().m_flags & ABR_MEDIA_SELECTION_DASH_MAIN);
}

TEST_F(DashFileParserTest, testPeriodSkippingAdvancement) {
    dash::DashRoutingInfo ri;
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("", "", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(test::loadDocumentFromFile(test_path + "temp-multiperiod-astro.mpd"), "", "", "");

    EXPECT_TRUE(parser->isValid());
    const porting::string label = "Bitrate/656411";
    const unsigned long t_INVALID = static_cast<unsigned long>(-1);

    unsigned long start, end;
    parser->getSegmentRange(start, end, label);
    LOG_MESSAGE("Segment Range: " + porting::lexical_cast<porting::string>(start) + " - " + porting::lexical_cast<porting::string>(end));

    // Forward.

    unsigned long toIndex = t_INVALID;
    porting::string toPeriod = "";

    // .. [ (from) 244, 245 ] [ (to) 246 ]...
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 244, 1, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 246U);

    toIndex = t_INVALID;
    // .. [ (from) 243 ] [ (to) 244, 245 ]...
    parser->getSegmentIndexSkippingPeriods(label, 243, 1, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 244U);

    toIndex = t_INVALID;
    // .. [ (from) 243 ] [ 244, 245 ] [ (to) 246 ]...
    parser->getSegmentIndexSkippingPeriods(label, 243, 2, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 246U);

    // ...] [280 ... 308] <- END ->
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 280, 1, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 309U);

    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 308, 1, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 309U);

    // Dont move.
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 300, 0, true, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 300U);

    // Reverse.

    // Middle of presentation.
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 23, 2, false, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 21U);

    // .. [ 243 ] [ 244, (to) 245 ] [ (from) 246 ] ...
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 246, 1, false, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 244U);

    // Updated for IPDTH-38428 to segment 241
    // .. [ (to) 243 ] [ 244, (from) 245 ] ...
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 245, 1, false, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 241U);

    // Beginning (end in reverse)
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 0, 2, false, toIndex, toPeriod);
    EXPECT_EQ(toIndex, t_INVALID);

    // Beginning (end in reverse)
    toIndex = t_INVALID;
    parser->getSegmentIndexSkippingPeriods(label, 0, 0, false, toIndex, toPeriod);
    EXPECT_EQ(toIndex, 0U);
}

TEST_F(DashFileParserTest, testGrabReloadUrls) {
    const porting::vector<porting::string> location_items = porting::list_of<porting::string>("https://example.com/this.mpd")("../that.mpd");
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(test::loadDocumentFromFile(test_path + "LiveTemplate.mpd"), "","Mon, 18 Jan 2016 13:05:00 GMT", "");
    EXPECT_TRUE(parser->isValid());
    EXPECT_EQ(parser->getManifestRefreshUrls().size(), 2UL);
    for (unsigned int i=0; i<parser->getManifestRefreshUrls().size(); i++) {
      EXPECT_EQ(parser->getManifestRefreshUrls()[i], location_items[i]);
    }
}

// Look for monotonic movement of range limits when different kinds of
// periods appear in live.
TEST_F(DashFileParserTest, testMultiPeriodLiveRangeSanity) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_1/";
    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList);

    UtcTimeInstant l_instant("2021-11-04T07:53:50Z");

    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + *mpdList.begin());
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(document, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    porting::pair<unsigned long, unsigned long> a_range, v_range;
    parser->getSegmentRange(v_range.first, v_range.second, "Bitrate/1");
    parser->getSegmentRange(a_range.first, a_range.second, "Media/audio/eng/0/0/0/mp4a.40.2");
    EXPECT_EQ(v_range.first, 0u);
    EXPECT_EQ(a_range.first, 0u);

    DurationMs mup = parser->getMinimumUpdatePeriod();
    l_instant += mup;

    for(porting::vector<porting::string>::const_iterator mpd = mpdList.begin()+1; mpd != mpdList.end(); mpd++)
    {
        porting::pair<unsigned long, unsigned long> a_range_new, v_range_new;
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + *mpd);

        porting::string rtime = abr::utcTimeInstantToResponseTime(l_instant);
        LOG_LOW(l_testname + ": Resp time = "+ rtime)
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", rtime);
        EXPECT_TRUE(parser->isValid());
        parser->getSegmentRange(v_range_new.first, v_range_new.second, "Bitrate/1");
        parser->getSegmentRange(a_range_new.first, a_range_new.second, "Media/audio/eng/0/0/0/mp4a.40.2");

        // Increasing range.
        EXPECT_GE(v_range_new.first, v_range.first);
        EXPECT_GE(v_range_new.second, v_range.second);
        EXPECT_GE(a_range_new.first, a_range.first);
        EXPECT_GE(a_range_new.second, a_range.second);

        mup = parser->getMinimumUpdatePeriod();
        l_instant += mup;

        LOG_LOW(l_testname + ": (video) Bitrate/1) range = [" + porting::lexical_cast<porting::string>(v_range_new.first)
                + ", " + porting::lexical_cast<porting::string>(v_range_new.second) +"].");
        LOG_LOW(l_testname + ": (audio) Media/audio/..) range = [" + porting::lexical_cast<porting::string>(a_range_new.first)
                + ", " + porting::lexical_cast<porting::string>(a_range_new.second) +"].");
        LOG_LOW(l_testname + ": Added mup " + porting::lexical_cast<porting::string>(mup) + " to next reload time, val = "
                + porting::lexical_cast<porting::string>(l_instant()) + ", " + l_instant.toString());
        a_range = a_range_new;
        v_range = v_range_new;
    }
}

// Exercises parts relevant to:
// - ghost period creation in multiperiod-multilanguage streams and
// - Workaround for Periods with Timeline carrying relatively placed timelines (till proper PTO support is put in).
TEST_F(DashFileParserTest, testMultiPeriodLiveRangeSanitySet2) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());

    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_2/";
    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList);
    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    UtcTimeInstant l_instant("2022-02-17T06:25:07.029Z");
    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + *mpdList.begin());
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(document, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    for(porting::vector<porting::string>::const_iterator mpd = mpdList.begin()+1; mpd != mpdList.end(); mpd++)
    {
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + *mpd);
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
        EXPECT_TRUE(parser->isValid());
    }

    unsigned long por_a_start, por_a_end;
    unsigned long eng_a_start, eng_a_end;
    parser->getSegmentRange(por_a_start, por_a_end, "Media/audio/por/0/0/0/mp4a.40.2");
    parser->getSegmentRange(eng_a_start, eng_a_end, "Media/audio/eng/0/0/0/mp4a.40.2");

    LOG_LOW("Eng : [" + porting::lexical_cast<porting::string>(eng_a_start) + ", " + porting::lexical_cast<porting::string>(eng_a_end)+ "]");
    LOG_LOW("Png : [" + porting::lexical_cast<porting::string>(por_a_start) + ", " + porting::lexical_cast<porting::string>(por_a_end)+ "]");
    // Failing portugese language audio segment range results are
    // - No ghost period fix : start = 10
    // - No relative S@t (0) fix : start = 2
    EXPECT_EQ(por_a_start, 3UL);
}

TEST_F(DashFileParserTest, testGetOffsetOfSegmentAtTimeShiftEdge) {
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_1/";
    UtcTimeInstant l_instant("2021-11-04T07:54:20");
    // NOTE: The numbers later in the test body are specific to this MPD.
    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + "mpd.F1.0002.5657-5739.mpd");
    porting::auto_ptr<dash::DashFileParser> parser(
        new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(document, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    const porting::string videoLabel = "Bitrate/1";
    const porting::string audioLabel = "Media/audio/eng/0/0/0/mp4a.40.2";

    //         P(last-2)                                P(last-1)                        P(last)
    // Video : [6375.0, 7500.0, 7500.0, 7500.0, 1125.0] [6375, 7500, 7500, 7500, 2125 ] [2 sec, 2 sec... 2sec]
    //                                                                              |<- 31000 - - - - - - - -|
    //                                                   |<- 61000- - - - - - - - - | - - - - - - - - - - - -|
    //                                           |<- 61100 - - - - - - - - - - - - -|- - - - - - - - - - - - |
    //                                           |       |                          |
    // Offset from edg:                         62125    61000                   32125
    const porting::vector<porting::pair<DurationMs,DurationMs> > testSPDAndOffset
                          = porting::list_of<porting::pair<DurationMs,DurationMs> >
        // List of ('SPD', 'expected offset returned by getOffsetOfSegmentAtTimeShiftEdge()')
        (porting::make_pair(0,0)) // FIXME: 0 should probably select one segment atleast
        (porting::make_pair(20000,20000))
        (porting::make_pair(31000,32125))
        (porting::make_pair(61000,61000))
        (porting::make_pair(61100,62125));
    for (porting::vector<porting::pair<DurationMs,DurationMs> >::const_iterator i=testSPDAndOffset.begin(); i!=testSPDAndOffset.end(); ++i) {
        DurationMs offset;
        parser->getOffsetOfSegmentAtTimeShiftEdge(videoLabel, i->first, offset, DashFileParser::AggregateOperationsLimit);
        LOG_LOW("Offset for '"+videoLabel+"' and spd = "+ porting::lexical_cast<porting::string>(i->first)+ "ms = " + porting::lexical_cast<porting::string>(offset));
        EXPECT_EQ(offset, i->second);
    }

    // Audio:
    // 3rd from last:
    //                                     |<-- 61 sec -->|
    // [6378.6, 7488.0, 7509.3, 7488.0, 1130.6] [. . . . .]
    // [6378.0, 7488.0, 7509.0, 7488.0, 1130.0] [. . . . .] (floor())
    // [6378.0, 7488.0, 7509.0, 7488.0, 1131.0] [. . . . .] (diffused error, IPDTH-39317)
    //                                  ------
    //                                  |<--- 62122 ms- ->|  <- updated for (Updated for IPDTH-39317) (5ms more than when not spreading error.)
    // Penultimate period:
    //                                    |<--- 31 seconds- - ->|
    // [6378.6, 7509.3, 7488.0, 7509.3, 2112.0] [ Last period.. ]
    // [6378.0, 7509.0, 7488.0, 7509.0, 2112.0] [ Last period.. ] (floor())
    // [6378.0, 7509.0, 7488.0, 7510.0  2112.0] [ Last period.. ] (diffused error, IPDTH-39317)
    //                          ------  |<-- 32106 ms - - - - ->| <- updated for (Updated for IPDTH-39317)
    //
    // Last period segment sizes: 29994.29ms / 30 second period
    //
    //                                    |<-- 20 seconds ------------------------------------------------------------------->|
    // [2048.0, 2005.3, 1984.0, 2005.3, 2005.3, 2005.3, 1984.0, 2005.3, 2005.3, 2005.3, 1984.0, 2005.3, 2005.3, 2005.3, 1941.3]
    // [2048.0, 2005.0, 1984.0, 2005.0, 2005.0, 2005.0, 1984.0, 2005.0, 2005.0, 2005.0, 1984.0, 2005.0, 2005.0, 2005.0, 1941.0] (floor())
    // [2048.0, 2005.0, 1984.0, 2005.0, 2005.0, 2006.0, 1984.0, 2005.0, 2005.0, 2006.0, 1984.0, 2005.0, 2005.0, 2006.0, 1941.0] (diffused error)
    //                                          ----                            ----                            ----       (Updated for IPDTH-39317)
    //                                  |<---- 21952 ms --------------------------------------------------------------------->|
    const porting::vector<porting::pair<DurationMs,DurationMs> > testSPDAndOffsetAud
                          = porting::list_of<porting::pair<DurationMs,DurationMs> >
        (porting::make_pair(0,0)) // FIXME: 0 should probably select one segment atleast.
        (porting::make_pair(20000,21952))
        (porting::make_pair(31000,32106))
        (porting::make_pair(61000,62122));
    for (porting::vector<porting::pair<DurationMs,DurationMs> >::const_iterator i=testSPDAndOffsetAud.begin(); i != testSPDAndOffsetAud.end(); ++i) {
        DurationMs offset;
        parser->getOffsetOfSegmentAtTimeShiftEdge("Media/audio/eng/0/0/0/mp4a.40.2", i->first, offset, DashFileParser::AggregateOperationsLimit);
        LOG_LOW("Offset for '"+audioLabel+"' and spd = "+ porting::lexical_cast<porting::string>(i->first)+ "ms = " + porting::lexical_cast<porting::string>(offset));
        EXPECT_EQ(offset, i->second);
    }

    // Check impact of limit in getOffsetOfSegmentAtTimeShiftEdge(..,limit) on getOffsetOfSegmentAtTimeShiftEdge();
    {
        DurationMs offset;

        parser->getOffsetOfSegmentAtTimeShiftEdge("Bitrate/1", 61000, offset, 10);
        EXPECT_EQ(offset, 20000); // Range gets clipped to 10 newest segments.

        parser->getOffsetOfSegmentAtTimeShiftEdge("Bitrate/1", 61000, offset, 00);
        EXPECT_EQ(offset, 61000); // Set to SPD By default 'Fallback'.
    }
}

TEST_F(DashFileParserTest, testUseUnalignedCountWithNumberUrlsForLive) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());
    porting::string ldaiMpdPath = "TestData/mpd/";
    UtcTimeInstant l_instant("2021-11-29T03:09:06");
    porting::string manifestUri = "http://unittest/manifest.mpd";

    // range = [0, 52], URL start number 88655
    porting::vector<char> mpd1 = test::loadDocumentFromFile(ldaiMpdPath + "live_timeline_number_url_0.mpd");

    // range = [1, 53], URL start number 88656
    porting::vector<char> mpd2 = test::loadDocumentFromFile(ldaiMpdPath + "live_timeline_number_url_1.mpd");

    porting::auto_ptr<dash::DashFileParser> parser(
        new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd1, manifestUri, abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    unsigned long start, end;
    parser->getSegmentRange(start, end, "Bitrate/1");
    LOG_LOW(l_testname + ": range(video) = " + porting::lexical_cast<porting::string>(start) + ", " + porting::lexical_cast<porting::string>(end));

    // Segments 0, [1, 2... 53],  where segment 0 is unavailable
    // now. Second MPD's typical video representation start number is
    // 88656. ABR-C's internal index '1' should correspond to the
    // start number i.e. the expired sequence should be removed before
    // applying $Number$ replacement.
    l_instant += parser->getMinimumUpdatePeriod();
    parser->parseDocument(mpd2, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    parser->getSegmentRange(start, end, "Bitrate/1");
    LOG_LOW(l_testname + ": range(video) = " + porting::lexical_cast<porting::string>(start) + ", " + porting::lexical_cast<porting::string>(end));

    porting::shared_ptr<crypt::DecryptionKey> dk;
    ByteRangeUri uri_1 = parser->generateURI(manifestUri, "Bitrate/1", 1, dk, manifestUri);

    // If we wont discount the expired segmetns the internal index 1
    // will map to second segment in the available segments (with
    // $Number$ being set to 88657 instead of 88656.
    EXPECT_EQ(uri_1.getRelativeUri().toString(), "http://d2d9k8lptv5p04.cloudfront.net/out/v1/51949716c9a14e639eb4b2ba7217db85/index_video_9_0_88656.mp4?m=1637217033");
}

struct TestParams_testPickSegmentByTimeWithLeadDirection {
    uint64_t segment_time;
    unsigned long segment_index;
    int lead_direction;
    TestParams_testPickSegmentByTimeWithLeadDirection(uint64_t st, unsigned long si, int ld) :
        segment_time(st), segment_index(si), lead_direction(ld) {}
};

TEST_F(DashFileParserTest, testPickSegmentByTimeWithLeadDirection) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());
    UtcTimeInstant l_instant("2021-11-04T07:53:59Z");
    porting::vector<char> mpd = test::loadDocumentFromFile("TestData/mpd/ldai_set_1/mpd.F1.0001.99-150.mpd");
    porting::auto_ptr<dash::DashFileParser> parser(
        new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    unsigned long start, end;
    parser->getSegmentRange(start, end, "Bitrate/1");
    LOG_LOW(l_testname + ": range(video) = " + porting::lexical_cast<porting::string>(start) + ", " + porting::lexical_cast<porting::string>(end));
    DurationMs timeTillSegment = 0;
    typedef struct TestParams_testPickSegmentByTimeWithLeadDirection TestParam;
    const porting::vector<TestParam> time_and_index = porting::list_of<TestParam>
        // No lead, and leads in to directions in action,
        (TestParam(157374, 24,  0))
        (TestParam(157375, 25,  0))
        (TestParam(157375, 24, -1))
        (TestParam(157374, 25,  1))

        // Inside and outside the lead threshold (+/- num periods ms).
        (TestParam(157368, 24,  1))
        (TestParam(157369, 25,  1))
        (TestParam(157380, 24, -1))
        (TestParam(157381, 25, -1))

        // TODO: This region has some missing bits.
        // When the seek pos is the first period, in *live*, often the first period won't
        // have segments spanning entire period effectively making any seek inside it kind of
        // incorrect.
        (TestParam(5,       0, -1))
        (TestParam(7375,    0, -1))
        (TestParam(7375,    0,  0))
        ;

    for (porting::vector<TestParam>::const_iterator i = time_and_index.begin();
         i != time_and_index.end(); ++i) {
        unsigned long pos_v = parser->getSegmentIndexForGivenSeekPosition(i->segment_time, "Bitrate/1", timeTillSegment, i->lead_direction);
        LOG_LOW(l_testname + ": time = " + porting::lexical_cast<porting::string>(i->segment_time) +
                ", video = " + porting::lexical_cast<porting::string>(pos_v)+
                ", lead dir = " + porting::lexical_cast<porting::string>(i->lead_direction));
        EXPECT_EQ(pos_v, i->segment_index);
    }
}

TEST_F(DashFileParserTest, testDefaultAdaptationSetIdUpdate) {
    porting::vector<char> mpd = test::loadDocumentFromFile("TestData/mpd/Astro_MultiPeriod_DefaultAdapID.mpd");
    porting::shared_ptr<dash::DashFileParser> parser( new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", "");
    EXPECT_TRUE(parser->isValid());

    DashAdaptationSetID defaultAadaptationSetId;

    porting::string periodId = abr::reformPeriodId("__abr_client_PT0.000000S");
    parser->updateDefaultVideoAdaptation(&periodId);
    defaultAadaptationSetId = getDefaultAdaptationSet(parser);
    EXPECT_EQ("avc1.640028", defaultAadaptationSetId.m_codec);

    periodId = abr::reformPeriodId("__abr_client_PT15.040000S");
    parser->updateDefaultVideoAdaptation(&periodId);
    defaultAadaptationSetId = getDefaultAdaptationSet(parser);
    EXPECT_EQ("avc1.64001F", defaultAadaptationSetId.m_codec);
}

TEST_F(DashFileParserTest, testDefaultAdaptationSetIdUpdateOnReload) {
    porting::vector<char> mpd = test::loadDocumentFromFile("TestData/mpd/Astro_MultiPeriod_DefaultAdapID.mpd");
    porting::shared_ptr<dash::DashFileParser> parser( new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));

    porting::string periodId = abr::reformPeriodId("__abr_client_PT0.000000S");
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", "" , "" ,&periodId);
    EXPECT_TRUE(parser->isValid());

    DashAdaptationSetID defaultAadaptationSetId;
    defaultAadaptationSetId = getDefaultAdaptationSet(parser);
    EXPECT_EQ("avc1.640028", defaultAadaptationSetId.m_codec);

    periodId = abr::reformPeriodId("__abr_client_PT15.040000S");
    parser->updateDefaultVideoAdaptation(&periodId);
    defaultAadaptationSetId = getDefaultAdaptationSet(parser);
    EXPECT_EQ("avc1.64001F", defaultAadaptationSetId.m_codec);
}

struct TestParams_testFindSegmentIndexByTimeWithOptions {
    DashCommon::ControlFlags m_flags;
    porting::uint64_t m_seekPosMs;
    unsigned long m_resultIndex;
    TestParams_testFindSegmentIndexByTimeWithOptions(DashCommon::ControlFlags flags,
                                                     porting::uint64_t seekPosMs,
                                                     unsigned long resultIndex) :
        m_flags(flags), m_seekPosMs(seekPosMs), m_resultIndex(resultIndex) {}
};

// Look for monotonic movement of range limits when different kinds of
// periods appear in live.
TEST_F(DashFileParserTest, testFindSegmentIndexByTimeWithOptions) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());

    UtcTimeInstant l_instant("2022-06-01T13:38:27.379Z");
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_4/";

    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList);

    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + *mpdList.begin());
    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(document, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
    EXPECT_TRUE(parser->isValid());

    for(porting::vector<porting::string>::const_iterator mpd = mpdList.begin()+1; mpd != mpdList.end(); mpd++)
    {
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + *mpd);
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
        EXPECT_TRUE(parser->isValid());
    }

    typedef struct TestParams_testFindSegmentIndexByTimeWithOptions TestParam;

    porting::vector<TestParam> testParams = porting::list_of<TestParam>
        // No lead, and leads in to directions in action,
        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY, 0,      0))
        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST             | DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY, 124000, 0))
        (TestParam(DashCommon::CF_TIME_REL_FIRST_PLAYLIST       | DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY, 154000, 0))

        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_INDICES_REL_PLAYLIST            , 0,      21))
        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST             | DashCommon::CF_INDICES_REL_PLAYLIST            , 124000, 21))
        (TestParam(DashCommon::CF_TIME_REL_FIRST_PLAYLIST       | DashCommon::CF_INDICES_REL_PLAYLIST            , 154000, 21))

        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_INDICES_REL_FIRST_PLAYLIST      , 0,      27))
        (TestParam(DashCommon::CF_TIME_REL_PLAYLIST             | DashCommon::CF_INDICES_REL_FIRST_PLAYLIST      , 124000, 27))
        (TestParam(DashCommon::CF_TIME_REL_FIRST_PLAYLIST       | DashCommon::CF_INDICES_REL_FIRST_PLAYLIST      , 154000, 27))
        ;

    porting::string vid= "Bitrate/1465000";
    for (porting::vector<TestParam>::const_iterator test = testParams.begin(); test != testParams.end(); test++) {
        DurationMs timeUntilSegment = 0;
        unsigned long segmentId = parser->getSegmentIndexForGivenSeekPosition(
            test->m_seekPosMs, vid, timeUntilSegment, 1000, 0,
            test->m_flags);
        EXPECT_EQ(test->m_resultIndex, segmentId);
        LOG_LOW(l_testname + ": " + "seekPosMs = " + porting::lexical_cast<porting::string>(test->m_seekPosMs) +
                ", segmentId = " + porting::lexical_cast<porting::string>(segmentId));
    }
}

TEST_F(DashFileParserTest, testSegCountFromFractionalSegDuration) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());
    porting::vector<char> mpd = test::loadDocumentFromFile(test_path + "SegCountFromFractionalSegDuration.mpd");
    porting::auto_ptr<dash::DashFileParser> parser(
        new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", "");
    EXPECT_TRUE(parser->isValid());
    unsigned long start, end;
    parser->getSegmentRange(start, end, "Bitrate/1");
    EXPECT_EQ(start, 0u);
    EXPECT_EQ(end, 6187u);
    /* Without fix in this commit no. of segments would have been 6193 ie. start:0 end:6192 */
    LOG_LOW(l_testname + "segment start: " + porting::lexical_cast<porting::string>(start) + ", end: " + porting::lexical_cast<porting::string>(end));
}

// Monotonic range redux.
// This is to check the correct proximity estimation with the 4cc part of codec
// used to slot the dying period's adaptation sets to the correct ghost adaptation set.
// This test strides through 3 mpds (selected from a larger set of 'loads') which does
// Setup a ghost adaptation set (one period expiry) and then look for one dying period.
TEST_F(DashFileParserTest, testMultiPeriodLiveRangeSanity3) {
    const porting::string l_testname(::testing::UnitTest::GetInstance()->current_test_info()->name());
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_5_4cc/";

    // Bunch of MPDs and response times. Response time set to one second after publish time.
    // Difference will not be 1s, however owing to the lack of sub-second resolution in response
    // time string.
    porting::map<porting::string, UtcTimeInstant> mpd_pubtimes = porting::map_list_of<porting::string, porting::string>
        ("mpd.F1.0036.41589-41692.mpd", UtcTimeInstant("2023-06-13T08:36:09.464Z")) // V: [ 0, 21], A: [ 0, 21]
        ("mpd.F1.0058.76367-76460.mpd", UtcTimeInstant("2023-06-13T08:37:03.437Z")) // V: [10, 30], A: [10, 30]
        ("mpd.F1.0073.98122-98210.mpd", UtcTimeInstant("2023-06-13T08:37:39.448Z"));// V: [15, 36], A: [15, 36] (without fix A: [10, 31])

    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));

    DashSegmentRange a_range = {0, 0}, v_range = {0, 0};
    for(porting::map<porting::string, UtcTimeInstant>::iterator i_mp = mpd_pubtimes.begin(); i_mp != mpd_pubtimes.end(); i_mp++)
    {
        DashSegmentRange a_range_new, v_range_new;
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + i_mp->first);
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(i_mp->second));
        EXPECT_TRUE(parser->isValid());
        v_range_new = parser->getSegmentRange("Bitrate/1");
        a_range_new = parser->getSegmentRange("Media/audio/eng/0/0/0/mp4a.40.5");

        EXPECT_GE(v_range_new.start, v_range.start);
        EXPECT_GE(v_range_new.end, v_range.end);
        EXPECT_GE(a_range_new.start, a_range.start);
        EXPECT_GE(a_range_new.end, a_range.end);

        LOG_LOW(l_testname + ": (video) Bitrate/1) range = [" + porting::lexical_cast<porting::string>(v_range_new.start)
                + ", " + porting::lexical_cast<porting::string>(v_range_new.end) +"].");
        LOG_LOW(l_testname + ": (audio) Media/audio/..) range = [" + porting::lexical_cast<porting::string>(a_range_new.start)
                + ", " + porting::lexical_cast<porting::string>(a_range_new.end) +"].");
        a_range = a_range_new;
        v_range = v_range_new;
    }

    DashSegmentRange a_range_ac3_eng = parser->getSegmentRange("Media/audio/eng/0/0/0/ac-3");
    LOG_LOW(l_testname + ": (audio) Media/audio/ac-3/eng = [" + porting::lexical_cast<porting::string>(a_range_ac3_eng.start)
            + ", " + porting::lexical_cast<porting::string>(a_range_ac3_eng.end) +"].");

    // Without fix the segments for mp4a-english adaptation set in
    // dying period from second to third mpd ends up mischaracterized
    // as ac-3. In that case, mp4a ghost AS would have too few (10)
    // and ac-3 would have too many (20) segments recorded, instead of
    // 15 each.
    EXPECT_EQ(15UL, a_range.start);
    EXPECT_EQ(36UL, a_range.end);
    EXPECT_EQ(15UL, a_range_ac3_eng.start);
    EXPECT_EQ(36UL, a_range_ac3_eng.end);
}

TEST_F(DashFileParserTest, testUSRCulling) {
    using namespace porting;

    const string l_testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ": ";
    string ldaiMpdPath = "TestData/mpd/ldai_set_6_usr/";

    vector<string> period_ids = list_of<string>
        ("2023-08-28T04:42:09.307Z"  )
        ("2023-08-28T04:53:28.107Z_0")
        ("2023-08-28T04:53:31.587Z_0")
        ("2023-08-28T04:53:58.107Z_0")
        ("2023-08-28T04:54:01.587Z"  );

    vector<pair<int, vector<int> > > test_cases =
        list_of<pair<int, vector<int> > >
        (make_pair<int, vector<int> >(  1000, list_of<int>(2) (1) (5) (1) (4)))
        (make_pair<int, vector<int> >(     0, list_of<int>(2) (1) (5) (1) (4)))
        (make_pair<int, vector<int> >(-12000, list_of<int>(2) (1) (5) (1) (2))) // This test encounters 3->2 culling.
        (make_pair<int, vector<int> >(-26000, list_of<int>(2) (1) (5) (1) (0)))
        (make_pair<int, vector<int> >(-30000, list_of<int>(2) (1) (5) (1) (0)))
        ;

    vector<string> labels = list_of<string>
        ("Bitrate/1")
        ("Media/audio/cmn/1/0/1027/mp4a.40.5")
        ("Media/audio/cmn/2/0/1026/ac-3")
        ("Media/audio/mul/3/0/1026/mp4a.40.5")
        ("Media/audio/mul/4/0/1026/ac-3")
        ("Media/subs/may/5/0/515/stpp")
        ("Media/subs/chi/6/0/514/stpp")
        ("Media/subs/eng/7/0/514/stpp");

    vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + "mpd.F1.0002.17676-17816.mpd");
    for (vector<pair<int, vector<int> > >::const_iterator test_case = test_cases.begin();
         test_case != test_cases.end(); test_case++) {
        auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
        UtcTimeInstant l_instant = abr::UtcTimeInstant("2023-08-28T04:54:24.027Z");
        l_instant += test_case->first;
        LOG_LOW(l_testname + l_instant.toString() + "/" + lexical_cast<string>(l_instant()))
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));

        for (vector<string>::iterator labelIter=labels.begin(); labelIter!=labels.end(); ++labelIter) {
            string& label = *labelIter;
            map<string, int> segCounts;

            DashSegmentRange range = parser->getSegmentRange(label);
            for (unsigned long i = range.start; i <= range.end; i++) {
                string period_id = parser->getPeriodIdForTheSegment(label, i, false);
                map<string, int>::iterator i_seg_count = segCounts.find(period_id);
                segCounts[period_id] = (i_seg_count != segCounts.end()) ? segCounts[period_id] + 1 : 1;
            }

            for (size_t i = 0; i < period_ids.size(); i++) {
                map<string, int>::iterator i_seg_count = segCounts.find(period_ids[i]);
                if (i_seg_count != segCounts.end()) {
                    LOG_LOW(l_testname + "[" + period_ids[i] + ", offs=" + lexical_cast<string>(test_case->first) + ", label="
                             + label + "]: " + lexical_cast<string>(i_seg_count->second));
                    EXPECT_EQ(i_seg_count->second, test_case->second[i]);
                } else {
                    LOG_LOW(l_testname + "[" + period_ids[i] + ", offs=" + lexical_cast<string>(test_case->first) + ", label="
                            + label + "]: vanished " + lexical_cast<string>(i_seg_count->second));
                    EXPECT_EQ(0, test_case->second[i]);
                }
            }
        }
    }
}

TEST_F(DashFileParserTest, testUSRCulling_NonFinalPeriod) {
    using namespace porting;
    const string l_testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ": ";
    string ldaiMpdPath = "TestData/mpd/ldai_set_6_usr/";

    vector<string> period_ids = list_of<string>
        ("2023-08-28T04:42:09.307Z"  )
        ("2023-08-28T04:53:28.107Z_0")
        ("2023-08-28T04:53:31.587Z_0")
        ("2023-08-28T04:53:58.107Z_0")
        ("2023-08-28T04:54:01.587Z"  );

    // The test case (param, result) holds the following meaning:
    // (Offset to shift the boudary between periods 4 and 5, segment
    // counts in the five periods)
    //                      8520    8680 (Offsets used below to shift
    //                        |       |   period end to these points)
    //                        V       V
    // A (ac-3)       -------]:[-------------
    // A (mp4a)       ---------------]:[-----
    // S (all)        -------]:[-------------
    // V              -------]:[-------------
    vector<pair<int, vector<int> > > test_cases =
        list_of<pair<int, vector<int> > >
        // No difference
        (make_pair<int, vector<int> >(     0, list_of<int>(2) (1) (5) (1) (4)))
        // Basic increment.
        (make_pair<int, vector<int> >(  6000, list_of<int>(2) (1) (5) (2) (4)))
        // Close to segment (but not at) boundary for most but 2 streams (mp4a)
        (make_pair<int, vector<int> >(  8500, list_of<int>(2) (1) (5) (2) (3)))
        // At segment boundary for most except 2 mp4a audio.
        (make_pair<int, vector<int> >(  8520, list_of<int>(2) (1) (5) (2) (3)))
        // Just past segment boundary for most except 2 mp4a audio.
        (make_pair<int, vector<int> >(  8550, list_of<int>(2) (1) (5) (2) (3)))
        // At segment boundary of 2 mp4a audio and way past others.
        (make_pair<int, vector<int> >(  8680, list_of<int>(2) (1) (5) (2) (3)))
        // Just past segment boundaries of all streams (by 10ms from end of mp4a segment).
        // This is where all streams have one segment added *together*.
        (make_pair<int, vector<int> >(  8690, list_of<int>(2) (1) (5) (3) (3)))
        ;

    vector<string> labels = list_of<string>
        ("Bitrate/1")
        ("Media/audio/cmn/1/0/1027/mp4a.40.5")
        ("Media/audio/cmn/2/0/1026/ac-3")
        ("Media/audio/mul/3/0/1026/mp4a.40.5")
        ("Media/audio/mul/4/0/1026/ac-3")
        ("Media/subs/may/5/0/515/stpp")
        ("Media/subs/chi/6/0/514/stpp")
        ("Media/subs/eng/7/0/514/stpp");

    vector<char> mpd = test::loadDocumentFromFile(ldaiMpdPath + "mpd.F1.0002.17676-17816.mpd");

    for (vector<pair<int, vector<int> > >::const_iterator test_case = test_cases.begin(); test_case != test_cases.end(); test_case++) {
        porting::string mpd_s(mpd.data(), mpd.size());

        // Splice new 'start' time for Period 5, changing end of period 4 as well.
        std::string p5spec = "start=\"PT1693198441.587S";
        DurationMs p5_start = 1693198441587LL;
        std::string p5repl = "start=\"" + porting::uint64ToXsdDuration(p5_start+test_case->first, 1000);
        size_t t = mpd_s.find(p5spec);
        ASSERT_NE(t, porting::string::npos);
        mpd_s = mpd_s.substr(0, t) + p5repl + mpd_s.substr(t+p5spec.size(), mpd_s.size()-(t+p5spec.size()));
        LOG_LOW("Overriding P5 start with " + p5repl)
        UtcTimeInstant l_instant = abr::UtcTimeInstant("2023-08-28T04:54:25.027Z");
        LOG_LOW(l_testname + l_instant.toString() + "/" + lexical_cast<string>(l_instant()));

        // Parse the modified mpd.
        auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));

        vector<char> updatedMpd(mpd_s.begin(), mpd_s.end());
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));
        ASSERT_TRUE(parser->isValid());

        for (vector<string>::iterator labelIter = labels.begin(); labelIter != labels.end(); ++labelIter) {
            string &label = *labelIter;
            map<string, int> segCounts;
            DashSegmentRange range = parser->getSegmentRange(label);
            for (unsigned long i = range.start; i <= range.end; i++) {
                string period_id = parser->getPeriodIdForTheSegment(label, i, false);
                map<string, int>::iterator i_seg_count = segCounts.find(period_id);
                segCounts[period_id] = (i_seg_count != segCounts.end()) ? segCounts[period_id] + 1 : 1;
            }

            // Use a list of 'string-ized' segment counts as basis of testverification.
            // For ease of reading the log or failure messages.
            std::ostringstream os, os_expected;
            for (size_t i = 0; i < period_ids.size(); i++) {
                map<string, int>::iterator i_seg_count = segCounts.find(period_ids[i]);
                os_expected << test_case->second[i];
                os << (i_seg_count != segCounts.end() ? i_seg_count->second : 0);
                if (i < (period_ids.size()-1)) {
                    os << ", ";
                    os_expected << ", ";
                }
            }
            LOG_LOW(l_testname + "offs=" + lexical_cast<string>(test_case->first) + ", label=" + label +":" + os.str());
            EXPECT_EQ(os_expected.str(), os.str());
        }
    }
}

TEST_F(DashFileParserTest, testMinimumUpdatePeriodModifications) {
    using namespace porting;
    const string l_testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ": ";

    // Test 1: MPD has an mup of 24s.
    vector<char> mpd = test::loadDocumentFromFile("TestData/mpd/hangover_reset/mpd.F1.0020.mpd");
    UtcTimeInstant l_instant = abr::UtcTimeInstant("2023-03-30T17:26:36.314Z");
    auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));

    // Median == 6s
    EXPECT_EQ(6000LL, parser->getMinimumUpdatePeriod("Bitrate/1"));

    // Average < 6s, Avg used since its marked as 'growing VOD'
    EXPECT_EQ(5563LL, parser->getMinimumUpdatePeriod("Bitrate/1", true));

    // Test 2: MPD does not have minimumUpdatePeriod, median and avg touch it only if non-zero.
    mpd = test::loadDocumentFromFile("TestData/mpd/restart_live_blank_screen.mpd");
    l_instant = abr::UtcTimeInstant("2021-09-24T13:41:02Z");
    parser = auto_ptr<dash::DashFileParser>(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    parser->parseDocument(mpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));

    // Config unset (VHM)
    EXPECT_EQ(0LL, parser->getMinimumUpdatePeriod("Bitrate/1"));

    // Config set (VHM)
    parser->setConfiguredMinimumUpdateDuration(1000);
    EXPECT_EQ(1000LL, parser->getMinimumUpdatePeriod("Bitrate/1"));
}

TEST_F(DashFileParserTest, testDashMPD_getSegmentInfoForSegmentIndexRange) {
    using namespace porting;
    const string l_testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ": ";

    // Take the sample mpd with way too many periods.
    vector<vector<char> > mpd_list = list_of<vector<char> > (test::loadDocumentFromFile("TestData/mpd/cDVR_multiperiod-astro.mpd"));
    UtcTimeInstant l_instant = abr::UtcTimeInstant("2019-04-03T12:04:55Z");

    // Splice in dynamic bits and add to the list
    string mpd_s(mpd_list[0].begin(), mpd_list[0].end());
    size_t tMPD_Start = mpd_s.find("<MPD");
    ASSERT_NE(tMPD_Start, string::npos);
    size_t tPeriod_Start = mpd_s.find("<Period");
    ASSERT_NE(tPeriod_Start, string::npos);
    string l_MPD_Dynamic =
        "<MPD timeShiftBufferDepth=\"PT30M54.003S\" maxSegmentDuration=\"PT8.00S\" minBufferTime=\"PT8.00S\" "
        "availabilityStartTime=\"2019-04-03T11:34:01.259237Z\" profiles=\"urn:mpeg:dash:profile:isoff-live:2011\" "
        "type=\"dynamic\" publishTime=\"2019-04-03T12:04:55Z\" xmlns=\"urn:mpeg:dash:schema:mpd:2011\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:schemaLocation=\"urn:mpeg:dash:schema:mpd:2011 "
        "http://standards.iso.org/ittf/PubliclyAvailableStandards/MPEG-DASH_schema_files/DASH-MPD.xsd\" "
        "xmlns:cenc=\"urn:mpeg:cenc:2013\">";
    mpd_s = mpd_s.substr(0, tMPD_Start) + l_MPD_Dynamic + mpd_s.substr(tPeriod_Start, mpd_s.size()-tPeriod_Start);
    mpd_list.push_back(vector<char>(mpd_s.begin(), mpd_s.end()));

    // Try 'segment info for range' call for static and dynamic mpds.
    for(vector<vector<char> >::const_iterator iter=mpd_list.begin(); iter != mpd_list.end(); ++iter) {
        std::cout << string((iter)->begin(), (iter)->end()) << "\n";
        shared_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd",
                                                                         MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
        parser->parseDocument(*iter, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(l_instant));

        string label = "Bitrate/1";
        DashSegmentRange range = parser->getSegmentRange(label);
        IndexToSegmentInfoMap segmentInfoMap;

        for (ssize_t limit = (range.end - range.start + 1); limit >= 0; limit--) {
            segmentInfoMap.clear();
            getSegmentInfoForSegmentIndexRange(parser, label, range.start, range.end, segmentInfoMap, limit);
            EXPECT_EQ(segmentInfoMap.size(), static_cast<size_t>(limit));
        }
    }
}

struct testDropOldMpdForLive_case {
    porting::string m_mpd;
    UtcTimeInstant m_pubTime;
    bool m_valid;
    testDropOldMpdForLive_case(porting::string mpd, porting::string resptime, bool valid)
        : m_mpd(mpd), m_pubTime(UtcTimeInstant(resptime)), m_valid(valid) {}
};

TEST_F(DashFileParserTest, testDropOldMpdForLive) {
    using namespace porting;
    const string l_testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ": ";
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_5_4cc/";
    auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("http://dashurl/", "manifest.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));

    vector<testDropOldMpdForLive_case> mpd_pubtimes = list_of<testDropOldMpdForLive_case>
        // Lead-in mpd
        (testDropOldMpdForLive_case("mpd.F1.0036.41589-41692.mpd", "2023-06-13T08:36:09.464Z", true))
        // New
        (testDropOldMpdForLive_case("mpd.F1.0058.76367-76460.mpd", "2023-06-13T08:37:03.437Z", true))
        // Stale is still valid.
        (testDropOldMpdForLive_case("mpd.F1.0058.76367-76460.mpd", "2023-06-13T08:37:03.437Z", true))
        // Old, fail parse.
        (testDropOldMpdForLive_case("mpd.F1.0036.41589-41692.mpd", "2023-06-13T08:37:09.464Z", false))
        // Previous old should not make the new old one 'not old'.
        (testDropOldMpdForLive_case("mpd.F1.0036.41589-41692.mpd", "2023-06-13T08:37:09.464Z", false));

    for(vector<testDropOldMpdForLive_case>::iterator i_mp = mpd_pubtimes.begin(); i_mp != mpd_pubtimes.end(); i_mp++)
    {
        vector<char> updatedMpd = test::loadDocumentFromFile(ldaiMpdPath + i_mp->m_mpd);
        parser->parseDocument(updatedMpd, "http://unittest/manifest.mpd", abr::utcTimeInstantToResponseTime(i_mp->m_pubTime));
        EXPECT_EQ(i_mp->m_valid, parser->isValid());
    }
}
} // namespace dash
} // namespace abr

#endif // ABR_ENABLE_DASH_MPD_SUPPORT
