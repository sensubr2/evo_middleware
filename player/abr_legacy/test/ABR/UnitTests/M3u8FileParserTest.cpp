/*
 * Copyright (c) 2013: NDS Limited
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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include <fstream>

#include "FileParserVistor.h"
#include "M3u8FileParserTest.h"

#include "FileParserBase.h"
#include "M3u8FileParser.h"
#include "SegmentCount.h"
#include "AssetDetail.h"
#include "AssetTimelineResolver.h"
#include "M3u8FileAssetDetail.h"
#include "DeliveryMode.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "SeekRequest.h"
#include "SegmentRange.h"
#include "SeekResponse.h"
#include "StreamReferencePoint.h"
#include "LabelStreams.h"

namespace abr {

// This function is named as a friend to the AssetTimelineResolver class
DurationMs getLivePointGuardsHelper(AssetTimelineResolver *asset_ptr) {
    return asset_ptr->getLivePointGuardMs();
}

namespace m3u8 {


struct M3u8DummyDownloadCallback : DummyDownloadCallback {
public:
    virtual ABR_HTTP_HANDLE createHttpContentDownload(const unsigned long maximumMemoryPoolSize);
    virtual int downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength);
};

static M3u8DummyDownloadCallback dummyDownloadCallback;
static DummyTimeoutPolicy dummyTimeoutPolicy;

//--------------------- Mock the required download callbacks ---------------------------


ABR_HTTP_HANDLE M3u8DummyDownloadCallback::createHttpContentDownload(const unsigned long maximumMemoryPoolSize) {
    return ABR_HTTP_HANDLE(1);
}

int M3u8DummyDownloadCallback::downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength) {

    *objectData = 0;
    *objectDataLength = 0;

    std::ifstream file;
    file.open(objectURI, std::ios_base::binary);

    if (!file.fail())
    {
        file.seekg(0, std::ios::end);
        std::streampos length(file.tellg());
        if (length) {
            file.seekg(0, std::ios::beg);

            *objectDataLength = length;
            *objectData = new char[length];

            file.read(*objectData, static_cast<std::size_t>(length));
        }
    }

    return *objectDataLength > 0 ? ABR_DOWNLOAD_COMPLETE : ABR_DOWNLOAD_OBJECT_NOT_FOUND;

}

//--------------------- Tests ---------------------------

/*
    The object of this test is to check that the file parser is able to reposition itself correctly
    when reloading a (live) manifest after the bitrate has changed.
*/
TEST_F(M3u8FileParserTest, testManifestReload) {

    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {

        // Create the m3u8 file parser - this reads in the playlist for the lowest bitrate (1000000)
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 0,30000);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8"));
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/1000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8"));

        // Get some playlist info
        unsigned long startSegment = 0xA, endSegment = 0x1A;
        fileParser->getSegmentRange(startSegment, endSegment, "Bitrate/1000");

        // Position to segment number 0x16
        abr::porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(startSegment, endSegment - startSegment, endSegment));
        segmentCount->setPosition(0x16);

        // Get the uri at this segment
        porting::string manifestUri;
        ByteRangeUri uriDetails = fileParser->generateURI("TestData/m3u8/manifest_reload", Label::fromBitrate(1000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);

        // Reload the manifest
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/backtothefuture.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> newParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 0, 30000);
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8"));
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/1000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8"));

        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/2000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/2000.m3u8"));


        // Now attempt to reposition at bitrate 2000000
        bool ok = newParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(2000UL), segmentCount);
        EXPECT_TRUE(ok);

        // Test the uri is correct
        uriDetails = newParser->generateURI("TestData/m3u8/manifest_reload", Label::fromBitrate(2000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);
        EXPECT_STREQ("http://172.20.102.1/~gpitt/abr/backtothefuture/2000/2000_00000016.ts", static_cast<porting::string>(uriDetails.getAbsoluteUri()).c_str());
        EXPECT_STREQ("http://172.20.102.1/~gpitt/abr/backtothefuture/2000/2000_00000016.ts", static_cast<porting::string>(uriDetails.getRelativeUri()).c_str());
        EXPECT_STREQ("TestData/m3u8/manifest_reload/2000.m3u8", manifestUri.c_str());
    }
}



struct IsReloadRequired: IFileParserVisitor {
    IsReloadRequired(AbsoluteTimeValue currentTime, AbsoluteTimeValue lastReadTime, bool manifestHasChanged,
                     porting::string labelledBitrate, unsigned int segment,DurationMs bufferDuration,
                     bool allowUpdateNextReloadFactor = true):
        m_currentTime(currentTime),m_lastReadTime(lastReadTime),m_manifestHasChanged(manifestHasChanged),
        m_labelledBitrate(labelledBitrate),m_allowUpdateNextReloadFactor(allowUpdateNextReloadFactor),
        m_currentSegment(segment),m_currentBufferDuration(bufferDuration)
        {}

    IsReloadRequired& operator = (const IsReloadRequired& other) {
        m_currentTime = other.m_currentTime;
        m_lastReadTime = other.m_lastReadTime;
        m_manifestHasChanged  =  other.m_manifestHasChanged;
        m_labelledBitrate  = other.m_labelledBitrate;
        m_allowUpdateNextReloadFactor = other.m_allowUpdateNextReloadFactor;
        m_currentSegment = other.m_currentSegment;
        m_currentBufferDuration = other.m_currentBufferDuration;
        return *this;
    }

    virtual void visit(PointerFileParser& fileParser){
        EXPECT_TRUE(false) << "this is supposed to be DashFileParser not a PointerFileParser";
    }
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    virtual void visit(dash::DashFileParser& fileParser){
        EXPECT_TRUE(false) << "this is supposed to be M3u8FileParser not a DashFileParser";
    }
#endif
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    virtual void visit(m3u8::M3u8FileParser& fileParser){
        m3u8::M3u8FileParser::ReloadContext context = {
            m_currentTime,
            m_lastReadTime,
            m_manifestHasChanged,
            m_labelledBitrate,
            m_currentSegment,
            m_allowUpdateNextReloadFactor,
            m_currentBufferDuration
        };
        m_result = fileParser.isReloadRequired(context);
    }
#endif
    Primitive<AbsoluteTimeValue,0> m_currentTime;
    Primitive<AbsoluteTimeValue,0> m_lastReadTime;
    Primitive<bool,false> m_manifestHasChanged;
    porting::string m_labelledBitrate;
    Primitive<bool,false> m_allowUpdateNextReloadFactor;
    Primitive<bool, false> m_result;
    Primitive<unsigned int> m_currentSegment;
    Primitive<DurationMs> m_currentBufferDuration;
};





/*
    The object of this test is to check that the file parser is able to correctly determine if a reload should occur
*/
TEST_F(M3u8FileParserTest, testReloadConditions) {
    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {

        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8"));

        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/1000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8"));


        // the manifest file has #EXT-X-TARGETDURATION:8 = 8000 ms
        // all #EXTINF times are 4.80 = 4800 ms
        // ranage 10-26

        // notice that the reload is also taking into accoun the m_mediaSequenceNo, so if it is not bigger than the last one, 
        // it will not calculate the time for reloading, for this m3u8, 
        // next reload time will be lastReadTime + 4800 = 4800

        //
        // firts segment on the play list, so cushion will be currentBufferDuration instead (currentBufferDuration - targetDuration == 0)
        //
        porting::string subchanLabel =Label::fromBitrate(1000UL);
        IsReloadRequired isReloadRequired( 500,  0,  false, subchanLabel,24,4500);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        //
        // third segment, enough time in the buffer (9000 - 4800 = 4200 ) and current time lees than last segment duration (4000, 4800)
        //
        isReloadRequired = IsReloadRequired( 4199,  0,  false, subchanLabel,26,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        // not enough data in the buffer, reload

        isReloadRequired = IsReloadRequired( 4200,  0,  false, subchanLabel,26,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_TRUE(isReloadRequired.m_result);

        // this figures are not valid for the file read ..
        // we are just puting the values that we now that are taking the path we want.

        isReloadRequired = IsReloadRequired( 4799,  0,  true, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 4800,  0,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_TRUE(isReloadRequired.m_result);

        //
        // back-off policy 0.5x last segment durarion.
        //
        isReloadRequired = IsReloadRequired( 5000,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 7199,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 7200,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_TRUE(isReloadRequired.m_result);



    }
}

/*
    The object of this test is to check that the file parser can handle the absence of media content
*/
TEST_F(M3u8FileParserTest, testNoMediaContent) {
    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/noMedia.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {

        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "noMedia.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8"));

        AbsoluteTimeValue currentTime;
        AbsoluteTimeValue lastReadTime;
        bool manifestHasChanged;

        IsReloadRequired isReloadRequired(currentTime = 0, lastReadTime = 0, manifestHasChanged = false, "1000",0,0);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);
    }
}

TEST_F(M3u8FileParserTest, testLivePointGuards) {
    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/live_point_guards/", "backtothefuture.m3u8", 30000, 0);
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8"));

        // Test the 1000.m3u8
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/manifest_reload/1000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8"));
        DeliveryMode deliveryMode;
        deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);

        porting::auto_ptr<AssetDetail> assetDetail_auto = fileParser->getAssetDetail(deliveryMode, true);
        AssetDetail *assetDetail_ptr = assetDetail_auto.get();
        AssetTimelineResolver *assetTimelineResolver_ptr = static_cast<AssetTimelineResolver *>(assetDetail_ptr);

        // test assetTimelineResolver_ptr->getLivePointGuardMs() is equal to 3 x Target duration(8s) = 24000
        //EXPECT_EQ(24000, getLivePointGuardsHelper(assetTimelineResolver_ptr));
        // after making it the same as tune point it is now the duration of the second and 3rd segments from the end = 9600
        EXPECT_EQ(9600, getLivePointGuardsHelper(assetTimelineResolver_ptr));
    }
}

TEST_F(M3u8FileParserTest, testLivePointGuardsWithLessThan3Segments) {
    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    porting::string manifest("TestData/m3u8/live_point_guards/backtothefuture_short.m3u8");
    porting::string representation("TestData/m3u8/live_point_guards/1000_short.m3u8");

    dummyDownloadCallback.downloadObject(0, manifest.c_str(), &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/live_point_guards/", "backtothefuture_short.m3u8", 2222, 0);
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document, manifest.c_str()));
 
        // Test the 1000_short.m3u8 which contains only 1 segments
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, representation.c_str(), &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(fileParser->parseDocument(document, representation.c_str()));
        DeliveryMode deliveryMode;
        deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);

        porting::auto_ptr<AssetDetail> assetDetail_auto = fileParser->getAssetDetail(deliveryMode, true);
        AssetDetail *assetDetail_ptr = assetDetail_auto.get();
        AssetTimelineResolver *assetTimelineResolver_ptr = static_cast<AssetTimelineResolver *>(assetDetail_ptr);

        // Should fail to go 3 segments from the live point. Just stay to the initial livePointGuardMs
        EXPECT_EQ(2222, getLivePointGuardsHelper(assetTimelineResolver_ptr));
    }
}

TEST_F(M3u8FileParserTest, testTuneAndSeekPositionConsistent) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/live_point_guards/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/live_point_guards/", "backtothefuture.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/live_point_guards/backtothefuture.m3u8"));
        objectDataLength = 0;
        dummyDownloadCallback.downloadObject(0, "TestData/m3u8/live_point_guards/1000.m3u8", &objectData, &objectDataLength);
        EXPECT_TRUE(objectDataLength > 0);
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/live_point_guards/1000.m3u8"));

        // Get the position we would tune to...
        unsigned long start = 0xA;
        unsigned long end = 0x1A;
        fileParser->getSegmentRange(start, end, "Bitrate/1000");
                                                // Direct copy from receiver of logic.
        unsigned long tunePosition = end - fileParser->getTuneDistanceFromLive() + 1;



        // Get the position we would seek to, if we requested a seek to live with offset 0.
        DeliveryMode deliveryMode;
        porting::auto_ptr<AssetDetail> assetDetail = fileParser->getAssetDetail(deliveryMode, true);
        SegmentRange segRange(3, 0, true, false, start, end, 5000, end - start + 1);    // Only 3 segments in memory for m3u8 live
        SystemCounter sc(0);
        deliverer::DeliveryClock dc(sc);
        StreamReferencePoint srp;
        SeekRequest::TimeLineMsSeekPosition tlsp(0U);
        SeekRequest sr(tlsp, ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 0, iso13818_1::PCR(0), 0, ABR_SESSION_TYPE_PLAYBACK);
        SeekResponse response = assetDetail->getSeekPosition(sr);
        unsigned long seekPosition = response.getSegmentId();

        // Check we tuned to the correct position
        EXPECT_EQ(24U, tunePosition);
        // Check that we seeked to the same position
        EXPECT_EQ(tunePosition, seekPosition);


        // Check the current possition
        int position = -1;

        PositionResolutionData prData0(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 23, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData0);
        EXPECT_EQ(position, -4800);

        // next segment to be deliver 25 curent tune position 24, expected position: duration of one segment 4800
        PositionResolutionData prData1(ABR_POSITION_START_POINT, segRange, tunePosition, srp, dc, 25, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData1);
        EXPECT_EQ(position, 4800);

        // in live we expected to be always 0.
        PositionResolutionData prData2(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 24, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData2);
        EXPECT_EQ(position, 0);
        // in live we expected to be always 0.
        PositionResolutionData prData3(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 25, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData3);
        EXPECT_EQ(position, 0);
        // in live we expected to be always 0.
        PositionResolutionData prData4(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 26, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData4);
        EXPECT_EQ(position, 0);

        PositionResolutionData prData5(ABR_POSITION_END_POINT, segRange, tunePosition, srp, dc, 23, iso13818_1::PCR(0), 0);
        position = assetDetail->getCurrentPosition(prData5);
        EXPECT_EQ(position, 0);

    }
}

TEST_F(M3u8FileParserTest, CQ1819826HandleMultipleAttribVals) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/MultipleAttributeVals/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/MultipleAttributeVals/", "backtothefuture.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/MultipleAttributeVals/backtothefuture.m3u8"));
    }
}

// Test for  CQ1833745
TEST_F(M3u8FileParserTest, RejectUnrecognizedAttributeValues) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/UnrecognizedAttributeValues/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/UnrecognizedAttributeValues/", "backtothefuture.m3u8", 30000, 0);
        EXPECT_FALSE(fileParser->parseDocument(document,"TestData/m3u8/UnrecognizedAttributeValues/backtothefuture.m3u8"));
    }
}

// Test for  CQ1833745
TEST_F(M3u8FileParserTest, RecognizeCaAttributeValues) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/CaAttributeValues/backtothefuture.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/CaAttributeValues/", "backtothefuture.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/CaAttributeValues/backtothefuture.m3u8"));
    }
}

TEST_F(M3u8FileParserTest, TestMediaExtSubtitleParsing) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/WebVTTSubs/manifest.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/WebVTTSubs/", "manifest.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/WebVTTSubs/manifest.m3u8"));

        DeliveryMode mode;
        porting::auto_ptr<AssetDetail> asset = fileParser->getAssetDetail(mode,false);
        porting::vector<ExtMediaStreamData> streams = asset->getExtMediaList();
        EXPECT_EQ(3U,streams.size());

        porting::vector<ExtMediaStreamData>::const_iterator iter = streams.begin();
        int i = 0;
        while (iter != streams.end()) {
            EXPECT_EQ(ABR_STREAM_SUBTITLE,iter->getStreamType());
            EXPECT_STREQ("subs",iter->getGroupId().c_str());

            switch (i) {
            case 0:
                EXPECT_STREQ("eng",iter->getLang().c_str());
                EXPECT_STREQ("English",iter->getName().c_str());
                EXPECT_EQ(ABR_MEDIA_SELECTION_DEFAULT|ABR_MEDIA_SELECTION_AUTOSELECT|ABR_MEDIA_SELECTION_FORCE,iter->getMediaSelectionFlags());
                EXPECT_STREQ("TestData/m3u8/WebVTTSubs/eng/subs.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                EXPECT_STREQ("eng/subs.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                break;
            case 1:
                EXPECT_STREQ("fra",iter->getLang().c_str());
                EXPECT_STREQ("French",iter->getName().c_str());
                EXPECT_EQ(ABR_MEDIA_SELECTION_AUTOSELECT,iter->getMediaSelectionFlags());
                EXPECT_STREQ("TestData/m3u8/WebVTTSubs/fra/subs.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                EXPECT_STREQ("fra/subs.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());

                break;
            case 2:
                EXPECT_STREQ("deu",iter->getLang().c_str());
                EXPECT_STREQ("German",iter->getName().c_str());
                EXPECT_EQ(ABR_MEDIA_SELECTION_AUTOSELECT,iter->getMediaSelectionFlags());
                EXPECT_STREQ("TestData/m3u8/WebVTTSubs/dau/subs.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                EXPECT_STREQ("dau/subs.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                break;
            }
            iter++;
            i++;
        }
    }
}


TEST_F(M3u8FileParserTest, TestMediaExtAudioParsing) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/ExtAudio/manifest.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/ExtAudio/", "manifest.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/ExtAudio/manifest.m3u8"));

        DeliveryMode mode;
        porting::auto_ptr<AssetDetail> asset = fileParser->getAssetDetail(mode,false);
        porting::vector<ExtMediaStreamData> streams = asset->getExtMediaList();
        EXPECT_EQ(5U,streams.size());

        porting::vector<ExtMediaStreamData>::const_iterator iter = streams.begin();
        int i = 0;	
        while (iter != streams.end())
        {
            EXPECT_EQ(ABR_STREAM_AUDIO,iter->getStreamType());
             switch (i) {
                case 0:
                    EXPECT_STREQ("eng",iter->getLang().c_str());
                    EXPECT_STREQ("English Audio 1",iter->getName().c_str());
                    EXPECT_EQ(ABR_MEDIA_SELECTION_DEFAULT|ABR_MEDIA_SELECTION_AUTOSELECT,iter->getMediaSelectionFlags());
                    EXPECT_STREQ("",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                    EXPECT_STREQ("",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                    EXPECT_STREQ("mp4a.40.5",iter->getCodec().c_str());
                    EXPECT_STREQ("audio",iter->getGroupId().c_str());

                    break;
                case 1:
                    EXPECT_STREQ("eng",iter->getLang().c_str());
                    EXPECT_STREQ("English Audio 2 AAC",iter->getName().c_str());
                    EXPECT_EQ(0,iter->getMediaSelectionFlags());
                    EXPECT_STREQ("TestData/m3u8/ExtAudio/alternate_audio_aac/prog_index.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                    EXPECT_STREQ("alternate_audio_aac/prog_index.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                    EXPECT_STREQ("mp4a.40.5",iter->getCodec().c_str());
                    EXPECT_STREQ("audio",iter->getGroupId().c_str());

                    break;
                case 2:
                    EXPECT_STREQ("eng",iter->getLang().c_str());
                    EXPECT_STREQ("English Audio 2 AAC2",iter->getName().c_str());
                    EXPECT_EQ(0,iter->getMediaSelectionFlags());
                    EXPECT_STREQ("TestData/m3u8/ExtAudio/alternate_audio_aac/prog_index1.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                    EXPECT_STREQ("alternate_audio_aac/prog_index1.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                    EXPECT_STREQ("mp4a.40.2",iter->getCodec().c_str());
                    EXPECT_STREQ("audio 1",iter->getGroupId().c_str());

                    break;

                case 3:
                    EXPECT_STREQ("fra",iter->getLang().c_str());
                    EXPECT_STREQ("Français Audio",iter->getName().c_str());
                    EXPECT_EQ(ABR_MEDIA_SELECTION_AUTOSELECT,iter->getMediaSelectionFlags());
                    EXPECT_STREQ("TestData/m3u8/ExtAudio/franch_audio_aac/prog_index.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                    EXPECT_STREQ("franch_audio_aac/prog_index.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                    EXPECT_STREQ("mp4a.40.5",iter->getCodec().c_str());
                    EXPECT_STREQ("audio",iter->getGroupId().c_str());

                    break;
                case 4:
                    EXPECT_STREQ("fra",iter->getLang().c_str());
                    EXPECT_STREQ("Français Audio 1",iter->getName().c_str());
                    EXPECT_EQ(ABR_MEDIA_SELECTION_AUTOSELECT,iter->getMediaSelectionFlags());
                    EXPECT_STREQ("TestData/m3u8/ExtAudio/franch_audio_aac/prog_index1.m3u8",((const abr::porting::string &)(iter->getUri().absoluteUri)).c_str());
                    EXPECT_STREQ("franch_audio_aac/prog_index1.m3u8",((const abr::porting::string &)(iter->getUri().relativeUri)).c_str());
                    EXPECT_STREQ("mp4a.40.2",iter->getCodec().c_str());
                    EXPECT_STREQ("audio 1",iter->getGroupId().c_str());

                    break;

            }
           iter++;
           i++;
       }
    }
}

TEST_F(M3u8FileParserTest, TestCodecParsingAndAudioOnlyStreamDetection) {

    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/ExtAudio/AudioOnlyStreamDetection.m3u8", &objectData, &objectDataLength);
    EXPECT_TRUE(objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/ExtAudio/", "AudioOnlyStreamDetection.m3u8", 30000, 0);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/ExtAudio/AudioOnlyStreamDetection.m3u8"));

        DeliveryMode mode;
        porting::auto_ptr<AssetDetail> asset = fileParser->getAssetDetail(mode,false);
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = asset->getSubchannelDetails();
        // manifest has 3 main subchannels but one only has audio codec listed, should only get 2 here
        EXPECT_EQ(2U, subchannels.size());
    }
}

TEST_F(M3u8FileParserTest, TestIFrameSubchannelExtraction) {
    // Read the main m3u8 manifest
    char *objectData = 0;
    unsigned long objectDataLength = 0;
    dummyDownloadCallback.downloadObject(0, "TestData/m3u8/IFrame/AudioOnlyStreamDetection.m3u8", &objectData, &objectDataLength);
    EXPECT_EQ(true, objectDataLength > 0);

    if (objectDataLength > 0) {
        // Create the m3u8 file parser
        porting::vector<char> document;
        document.assign(objectData, objectData + objectDataLength);
        delete[] objectData;
        objectData = 0;
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/IFrame/", "AudioOnlyStreamDetection.m3u8", 30000, 0);
        EXPECT_EQ(true, fileParser->parseDocument(document,"TestData/m3u8/IFrame/AudioOnlyStreamDetection.m3u8"));

        DeliveryMode mode;
        porting::auto_ptr<AssetDetail> asset = fileParser->getAssetDetail(mode,false);
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = asset->getSubchannelDetails();
        // manifest has 3 main subchannels but one only has audio codec listed, should only get 2 here
        EXPECT_EQ(2U, subchannels.size());
        // check the I-Frame representations size
        EXPECT_EQ(2, static_cast<M3u8FileParser*>(fileParser.get())->getRepresentationsSize(true));
    }
}

} // namespace m3u8

} // namespace abr

#endif
