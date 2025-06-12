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
#include "PointerFileParserTest.h"
#include "GtestHelper.h"

#include "AbrCommon.h"
#include "AssetDetail.h"
#include "BpfStructures.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "SeekRequest.h"
#include "SegmentRange.h"
#include "SeekResponse.h"
#include "StreamReferencePoint.h"
#include "LabelStreams.h"

#include <fstream>
#include <iostream>
#include <map>
#include <string>

namespace abr {

class ChunkCount;

DummyDownloadCallback PointerFileParserTest::dummyDownloadCallback;
DummyTimeoutPolicy PointerFileParserTest::dummyTimeoutPolicy;

void PointerFileParserTest::getFullSubChannelDetails(PointerFileParser * pfp, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChans) {
    pfp->getFullSubChannelDetails(subChans);
}

bool PointerFileParserTest::didParseSubChannelStructureSucceed(PointerFileParser * pfp) {
    return pfp->m_parseOk;
}

bool PointerFileParserTest::parseSubChannelStructure(PointerFileParser * pfp) {
    return pfp->parseSubChannelStructure();
}

int PointerFileParserTest::getSubChannelStructure(PointerFileParser * pfp) {
    return pfp->m_subChannelStructure;
}

void PointerFileParserTest::setSubChannelStructure(PointerFileParser * pfp, int value) {
    pfp->m_subChannelStructure = value;
}


porting::string PointerFileParserTest::generateSubChannelStructure(PointerFileParser * pfp, const unsigned long chunkNumber) const {
    return pfp->generateSubChannelStructure(chunkNumber);
}

bool PointerFileParserTest::readFile(const std::string &path, porting::vector<char> &doc) {

	std::ifstream file;
	file.open(path.c_str(),std::ios_base::binary);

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
    
    return !doc.empty();
}

TEST_F(PointerFileParserTest, testVod) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "VOD\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_STREQ("1.1", pfp.getVersionNumber().c_str());
    EXPECT_STREQ("Streamshaper/4876/0.0.0.0", pfp.getSessionId().c_str());
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, pfp.getAssetType());
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    pfp.getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0x10U, startChunk);
    EXPECT_EQ(0x100U, endChunk);
    EXPECT_EQ(5000, pfp.getSegmentLengthMs(""));
    EXPECT_EQ(10, pfp.getReviewBufferDepthInSegments(""));

    porting::vector<ABR_SUBCHANNEL_DETAIL> subChans;
    getFullSubChannelDetails(&pfp, subChans);
    EXPECT_EQ(static_cast<size_t>(3), subChans.size());
    EXPECT_EQ(1, subChans[0]._canBeSelected);
    EXPECT_EQ(1000U, subChans[0]._bitrate);
    EXPECT_EQ(640, subChans[0]._horizontalRes);
    EXPECT_EQ(480, subChans[0]._verticalRes);
    EXPECT_EQ(1, subChans[1]._canBeSelected);
    EXPECT_EQ(1500U, subChans[1]._bitrate);
    EXPECT_EQ(1024, subChans[1]._horizontalRes);
    EXPECT_EQ(768, subChans[1]._verticalRes);
    EXPECT_EQ(1, subChans[2]._canBeSelected);
    EXPECT_EQ(2000U, subChans[2]._bitrate);
    EXPECT_EQ(1280, subChans[2]._horizontalRes);
    EXPECT_EQ(1024, subChans[2]._verticalRes);

    EXPECT_FALSE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testLive) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_STREQ("1.1", pfp.getVersionNumber().c_str());
    EXPECT_STREQ("Streamshaper/4876/0.0.0.0", pfp.getSessionId().c_str());
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, pfp.getAssetType());
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    pfp.getSegmentRange(startChunk, endChunk, "");
    EXPECT_EQ(0x10U, startChunk);
    EXPECT_EQ(0x100U, endChunk);
    EXPECT_EQ(5000, pfp.getSegmentLengthMs(""));
    EXPECT_EQ(10, pfp.getReviewBufferDepthInSegments(""));

    porting::vector<ABR_SUBCHANNEL_DETAIL> subChans;
    getFullSubChannelDetails(&pfp, subChans);
    EXPECT_EQ(static_cast<size_t>(3), subChans.size());
    EXPECT_EQ(1, subChans[0]._canBeSelected);
    EXPECT_EQ(1000U, subChans[0]._bitrate);
    EXPECT_EQ(640, subChans[0]._horizontalRes);
    EXPECT_EQ(480, subChans[0]._verticalRes);
    EXPECT_EQ(1, subChans[1]._canBeSelected);
    EXPECT_EQ(1500U, subChans[1]._bitrate);
    EXPECT_EQ(1024, subChans[1]._horizontalRes);
    EXPECT_EQ(768, subChans[1]._verticalRes);
    EXPECT_EQ(1, subChans[2]._canBeSelected);
    EXPECT_EQ(2000U, subChans[2]._bitrate);
    EXPECT_EQ(1280, subChans[2]._horizontalRes);
    EXPECT_EQ(1024, subChans[2]._verticalRes);

    EXPECT_FALSE(pfp.binaryAttached());

    porting::string manifestUri;
    porting::shared_ptr<crypt::DecryptionKey> emptyDecryptionKey;
    // generate some content URIs
    ByteRangeUri uriDetails = pfp.generateURI("http://server/test", Label::fromBitrate(1000UL), 90, emptyDecryptionKey, manifestUri);
    EXPECT_EQ("http://server/test/1000/0000005A.ts", static_cast<porting::string>(uriDetails.getAbsoluteUri()));
    EXPECT_EQ("1000/0000005A.ts", static_cast<porting::string>(uriDetails.getRelativeUri()));
    
    // different bitrate, slash on end of baseUrl
    uriDetails = pfp.generateURI("http://server/test/", Label::fromBitrate(2000UL), 90, emptyDecryptionKey, manifestUri);
    EXPECT_EQ("http://server/test/2000/0000005A.ts", static_cast<porting::string>(uriDetails.getAbsoluteUri()));
    EXPECT_EQ("2000/0000005A.ts", static_cast<porting::string>(uriDetails.getRelativeUri()));
}

TEST_F(PointerFileParserTest, testEmpty) {
    porting::vector<char> doc;

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");
    EXPECT_STREQ("", pfp.getVersionNumber().c_str());
    EXPECT_STREQ("", pfp.getSessionId().c_str());
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, pfp.getAssetType());
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    pfp.getSegmentRange(startChunk, endChunk, "");
    EXPECT_TRUE(startChunk == 0U);
    EXPECT_EQ(0U, endChunk);
    EXPECT_EQ(2000, pfp.getSegmentLengthMs("")); // Default.
    EXPECT_EQ(0, pfp.getReviewBufferDepthInSegments(""));

    porting::vector<ABR_SUBCHANNEL_DETAIL> subChans;
    getFullSubChannelDetails(&pfp, subChans);
    EXPECT_EQ(static_cast<size_t>(0), subChans.size());

    EXPECT_FALSE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testNoVersionNumber){

    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");
    //TODO rewire me ...
    //EXPECT_TRUE(forcePcrSegmentation(&pfp));

}

TEST_F(PointerFileParserTest, testWithBrokenVersionNumber){

    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4.1.2.3/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");
    //TODO rewire me ...
    //EXPECT_TRUE(forcePcrSegmentation(&pfp));
}

TEST_F(PointerFileParserTest, testWithGoodVersionNumber){

    const porting::string s =
        "1.1\r\n"
        "Streamshaper/5.8.0.37/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    //TODO rewire me ...
    //EXPECT_FALSE(forcePcrSegmentation(&pfp));
}

TEST_F(PointerFileParserTest, testSubChannelStructureParsing) {
    const porting::string sTruncated =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n";
    const porting::string sZero =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0\r\n";
    const porting::string sMax =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "31\r\n";
    const porting::string sBad =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "0x\r\n";
    const porting::string sTrailing =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "5 someotherstuffhere\r\n";
    const porting::string sNegative =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "-1\r\n";
    const porting::string sOutOfRange =
        "1.1\r\n"
        "Streamshaper/5.7.0.275/4876\r\n"
        "Live\r\n"
        "10-100 5000 10\r\n"
        "32\r\n";

    std::map<porting::string, std::pair<bool, int> > tests;
    tests[sTruncated] = std::make_pair<bool, int>(false, 0);
    tests[sZero] = std::make_pair<bool, int>(true, 0);
    tests[sMax] = std::make_pair<bool, int>(true, 31);
    tests[sBad] = std::make_pair<bool, int>(false, 0);
    tests[sTrailing] = std::make_pair<bool, int>(true, 5);
    tests[sNegative] = std::make_pair<bool, int>(false, 0);
    tests[sOutOfRange] = std::make_pair<bool, int>(false, 0);


    for (std::map<porting::string, std::pair<bool, int> >::const_iterator i = tests.begin(); i != tests.end(); ++i) {
        porting::vector<char> doc;
        for (porting::string::const_iterator cI = i->first.begin(); cI != i->first.end(); ++cI) {
            doc.push_back(*cI);
        }
        
        SCOPED_TRACE(testing::Message() << "Pointer file : " << i->first.c_str());

        PointerFileParser pfp("", "", 0, 0, 0);
        pfp.parseDocument(doc, "");
        bool expectedSuccess = i->second.first;
        int expectedValue = i->second.second;

        EXPECT_EQ(expectedSuccess, didParseSubChannelStructureSucceed(&pfp));
        EXPECT_EQ(expectedValue, getSubChannelStructure(&pfp));

        // Second call should return success, even in error we have an assumed value
        // and we don't reparse.
        EXPECT_TRUE(parseSubChannelStructure(&pfp));
        EXPECT_EQ(expectedValue, getSubChannelStructure(&pfp));
    }

}

TEST_F(PointerFileParserTest, testSubChannelStructureGeneration) {

    porting::vector<char> doc;
    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    // Start with a value of 0.
    setSubChannelStructure(&pfp, 0);
    EXPECT_TRUE(generateSubChannelStructure(&pfp, 0x0).empty());
    EXPECT_TRUE(generateSubChannelStructure(&pfp, 0x12345).empty());

    setSubChannelStructure(&pfp, 1);

    EXPECT_STREQ("0/", generateSubChannelStructure(&pfp, 0x0).c_str());
    EXPECT_STREQ("0/", generateSubChannelStructure(&pfp, 0x1).c_str());
    EXPECT_STREQ("1/", generateSubChannelStructure(&pfp, 0x2).c_str());
    EXPECT_STREQ("1/", generateSubChannelStructure(&pfp, 0x3).c_str());
    EXPECT_STREQ("1/0/", generateSubChannelStructure(&pfp, 0x4).c_str());
    EXPECT_STREQ("1/0/", generateSubChannelStructure(&pfp, 0x5).c_str());
    EXPECT_STREQ("1/1/", generateSubChannelStructure(&pfp, 0x6).c_str());
    EXPECT_STREQ("1/1/", generateSubChannelStructure(&pfp, 0x7).c_str());
    EXPECT_STREQ("1/0/0/", generateSubChannelStructure(&pfp, 0x8).c_str());
    EXPECT_STREQ("1/0/0/", generateSubChannelStructure(&pfp, 0x9).c_str());
    EXPECT_STREQ("1/0/1/", generateSubChannelStructure(&pfp, 0xa).c_str());
    EXPECT_STREQ("1/0/1/", generateSubChannelStructure(&pfp, 0xb).c_str());
    EXPECT_STREQ("1/1/0/", generateSubChannelStructure(&pfp, 0xc).c_str());
    EXPECT_STREQ("1/1/0/", generateSubChannelStructure(&pfp, 0xd).c_str());
    EXPECT_STREQ("1/1/1/", generateSubChannelStructure(&pfp, 0xe).c_str());
    EXPECT_STREQ("1/1/1/", generateSubChannelStructure(&pfp, 0xf).c_str());
    EXPECT_STREQ("1/0/0/0/", generateSubChannelStructure(&pfp, 0x10).c_str());
    EXPECT_STREQ("1/0/0/0/", generateSubChannelStructure(&pfp, 0x11).c_str());


    typedef porting::map<porting::pair<int, int>, porting::string> ResultMap;

    setSubChannelStructure(&pfp, 4);

    ResultMap resultMap =
        porting::map_list_of<porting::pair<int, int>, porting::string>
            (porting::make_pair(0, 0), "0/")
            (porting::make_pair(0x200, 0x20f), "2/0/")
            (porting::make_pair(0x210, 0x21f), "2/1/")
            (porting::make_pair(0x220, 0x22f), "2/2/")
            (porting::make_pair(0x230, 0x23f), "2/3/")
            (porting::make_pair(0x240, 0x24f), "2/4/");

    for (ResultMap::const_iterator iter = resultMap.begin(); iter != resultMap.end(); ++iter) {
        ResultMap::key_type rangePair = iter->first;
        for (int i = rangePair.first; i <= rangePair.second; ++i) {
            SCOPED_TRACE(testing::Message() << "i = " << i);
            EXPECT_STREQ(iter->second.c_str(), generateSubChannelStructure(&pfp, i).c_str());
        }
    }

    setSubChannelStructure(&pfp, 9);

    resultMap = porting::map_list_of<porting::pair<int, int>, porting::string>
        (porting::make_pair(0, 0), "0/")
        (porting::make_pair(0x200000, 0x20004a), "8/0/");

    for (ResultMap::const_iterator iter = resultMap.begin(); iter != resultMap.end(); ++iter) {
        ResultMap::key_type rangePair = iter->first;
        for (int i = rangePair.first; i <= rangePair.second; ++i) {
            SCOPED_TRACE(testing::Message() << "i = " << i);
            EXPECT_STREQ(iter->second.c_str(), generateSubChannelStructure(&pfp, i).c_str());
        }
    }
}

TEST_F(PointerFileParserTest, testExtraBlankLinesAfterSubChannel) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "VOD\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n"
        "\r\n"
        "\r\n"
        "\r\n"
        "\r\n"
        "\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_FALSE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testBinaryLoopZeroSize) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "VOD\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n"
        "\r\n"
        "0\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_FALSE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testBinaryLoopMissing) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "VOD\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n"
        "\r\n"
        "12345\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_FALSE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testBinaryLoopRead) {

	porting::vector<char> doc;
    readFile("TestData/ptr/ptr_with_binary_loop.ptr", doc);

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    EXPECT_TRUE(pfp.binaryAttached());
}

TEST_F(PointerFileParserTest, testTuneAndSeekPositionConsistent) {

    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "Live\r\n"
        "10-64 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc;
    for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
        doc.push_back(*i);
    }

    PointerFileParser pfp("", "", 0, 0, 0);
    pfp.parseDocument(doc, "");

    // Get the position we would tune to...
    unsigned long start = 0;
    unsigned long end = 0;
    pfp.getSegmentRange(start, end, "");
                                            // Direct copy from receiver of logic.
    unsigned long pointerFileTunPosition = end - pfp.getTuneDistanceFromLive() + 1;
    
    // Get the position we would seek to, if we requested a seek to live with offset 0.
    DeliveryMode deliveryMode;
    porting::auto_ptr<AssetDetail> assetDetail = pfp.getAssetDetail(deliveryMode, true);
    SegmentRange segRange(4, 0, true, false, start, end, 5000, end - start + 1);
    SystemCounter sc(0);
    deliverer::DeliveryClock dc(sc);
    StreamReferencePoint srp;
    SeekRequest::TimeLineMsSeekPosition tlsp(0);
    SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, pointerFileTunPosition, srp, dc, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
    SeekResponse response = assetDetail->getSeekPosition(sr);
    unsigned long seekPosition = response.getSegmentId();

    // Check we tuned to the correct position
    EXPECT_EQ(95U, pointerFileTunPosition);
    // Check that we seeked to the same position
    EXPECT_EQ(pointerFileTunPosition, seekPosition);

}

}
