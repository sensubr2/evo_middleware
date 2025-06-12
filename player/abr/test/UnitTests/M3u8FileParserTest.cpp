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
#include "DeliveryMode.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "LabelStreams.h"
#include "M3u8DocumentBuilder.h"
#include "AsyncCallbackHelper.h"

namespace abr {

namespace m3u8 {

//--------------------- Tests ---------------------------

/*
    The object of this test is to check that the file parser is able to reposition itself correctly
    when reloading a (live) manifest after the bitrate has changed.
*/
TEST_F(M3u8FileParserTest, testManifestReload) {

    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {

        // Create the m3u8 file parser - this reads in the playlist for the lowest bitrate (1000000)
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 0,30000, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));
        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));

        // Get some playlist info
        unsigned long startSegment = 0xA, endSegment = 0x1A;
        fileParser->getSegmentRange(startSegment, endSegment, "Bitrate/1000000");

        // Position to segment number 0x16
        abr::porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(startSegment, endSegment - startSegment, endSegment));
        segmentCount->setPosition(0x16);

        // Get the uri at this segment
        porting::string manifestUri;
        ByteRangeUri uriDetails = fileParser->generateURI("TestData/m3u8/manifest_reload", Label::fromBitrate(1000000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);

        // Reload the manifest
        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
        ASSERT_FALSE(document.empty());

        porting::auto_ptr<FileParserBase> newParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 0,30000, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));
        
        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));

        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/2000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(newParser->parseDocument(document,"TestData/m3u8/manifest_reload/2000.m3u8", ""));


        // Now attempt to reposition at bitrate 2000000
        bool ok = newParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(2000000UL), segmentCount);
        EXPECT_TRUE(ok);

        // Test the uri is correct
        uriDetails = newParser->generateURI("TestData/m3u8/manifest_reload", Label::fromBitrate(2000000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);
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
            m_currentBufferDuration,
            true
        };
        AbsoluteTimeValue nextReloadTime;
        m_result = fileParser.isReloadRequired(context, nextReloadTime);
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
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {

        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));

        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));


        // the manifest file has #EXT-X-TARGETDURATION:8 = 8000 ms
        // all #EXTINF times are 4.80 = 4800 ms
        // ranage 10-26

        // nextReadTime is set to 500, which is equal to currentTime, we don't reload.
        porting::string subchanLabel =Label::fromBitrate(1000000UL);
        IsReloadRequired isReloadRequired( 500,  0,  false, subchanLabel,24,4500);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        // Next reload time is 8500. We don't reload until then.

        isReloadRequired = IsReloadRequired( 4199,  0,  false, subchanLabel,26,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 4200,  0,  false, subchanLabel,26,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        // this figures are not valid for the file read ..

        isReloadRequired = IsReloadRequired( 4799,  0,  true, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 4800,  0,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        // back-off policy 0.5x last segment durarion.
        isReloadRequired = IsReloadRequired( 5000,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 7199,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 7200,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        // Current time is equal to the next read time, so reload.
        isReloadRequired = IsReloadRequired( 8500,  4800,  false, subchanLabel,26,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_TRUE(isReloadRequired.m_result);

    }
}


/*
    The object of this test is to check that the file parser is able to switch Schedules
*/
TEST_F(M3u8FileParserTest, testSwitchSchedules) {
    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {

        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));

        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));


        // the manifest file has #EXT-X-TARGETDURATION:8 = 8000 ms
        // all #EXTINF times are 4.80 = 4800 ms
        // ranage 10-26

        // nextReadTime is set to 500, which is equal to currentTime
        // Set current segment to 26 to test switchSchedulers function
        porting::string subchanLabel =Label::fromBitrate(1000000UL);
        IsReloadRequired isReloadRequired( 500,  0,  false, subchanLabel,26,4500);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 4199,  0,  false, subchanLabel,26,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);

        isReloadRequired = IsReloadRequired( 4200,  0,  false, subchanLabel,28,4500*2);
        fileParser->accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);


        // Current time is equal to the next read time, so reload.
        isReloadRequired = IsReloadRequired( 8500,  4800,  false, subchanLabel,28,4800*3);
        fileParser->accept(isReloadRequired);
        EXPECT_TRUE(isReloadRequired.m_result);

    }
}
/*
    The object of this test is to check that the file parser is able to Override the distance for live for this session.
*/
TEST_F(M3u8FileParserTest, testOverrideDistance) {
    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {

        // Create the m3u8 file parser
        abr::m3u8::M3u8FileParser fileParser("TestData/m3u8/manifest_reload/", "backtothefuture.m3u8", 0 , 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser.parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));

        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser.parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));

        // the manifest file has #EXT-X-TARGETDURATION:8 = 8000 ms
        // all #EXTINF times are 4.80 = 4800 ms
        // ranage 10-26

        // nextReadTime is set to 500, which is equal to currentTime
        porting::string subchanLabel =Label::fromBitrate(1000000UL);
        IsReloadRequired isReloadRequired( 500,  0,  false, subchanLabel,26,4500);
        fileParser.accept(isReloadRequired);
        EXPECT_FALSE(isReloadRequired.m_result);
        fileParser.overrideDistanceFromLive(4800*3);

        // Current time is equal to the next read time, so reload.
        isReloadRequired = IsReloadRequired( 8500,  4800,  false, subchanLabel,28,4800*3);
        fileParser.accept(isReloadRequired);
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
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/noMedia.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {

        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/manifest_reload/", "noMedia.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));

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
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/live_point_guards/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/backtothefuture.m3u8", ""));

        // Test the 1000.m3u8
        document = test::loadDocumentFromFile("TestData/m3u8/manifest_reload/1000.m3u8");
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/manifest_reload/1000.m3u8", ""));
        DeliveryMode deliveryMode;
        deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);
    }
}

TEST_F(M3u8FileParserTest, testLivePointGuardsWithLessThan3Segments) {
    // Read the main m3u8 manifest
    porting::string manifest("TestData/m3u8/live_point_guards/backtothefuture_short.m3u8");
    porting::string representation("TestData/m3u8/live_point_guards/1000_short.m3u8");

    porting::vector<char> document = test::loadDocumentFromFile(manifest);
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/live_point_guards/", "backtothefuture_short.m3u8", 2222, 0, ABR_SESSION_TYPE_PLAYBACK);
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document, manifest.c_str(), ""));
 
        // Test the 1000_short.m3u8 which contains only 1 segments
        document = test::loadDocumentFromFile(representation);
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document, representation.c_str(), ""));
        DeliveryMode deliveryMode;
        deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING, true);
    }
}

TEST_F(M3u8FileParserTest, CQ1819826HandleMultipleAttribVals) {

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/MultipleAttributeVals/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/MultipleAttributeVals/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/MultipleAttributeVals/backtothefuture.m3u8", ""));
    }
}

// Test for  CQ1833745
TEST_F(M3u8FileParserTest, RejectUnrecognizedAttributeValues) {

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/UnrecognizedAttributeValues/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/UnrecognizedAttributeValues/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_FALSE(fileParser->parseDocument(document,"TestData/m3u8/UnrecognizedAttributeValues/backtothefuture.m3u8", ""));
    }
}

// Test for  CQ1833745
TEST_F(M3u8FileParserTest, RecognizeCaAttributeValues) {

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/CaAttributeValues/backtothefuture.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/CaAttributeValues/", "backtothefuture.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/CaAttributeValues/backtothefuture.m3u8", ""));
    }
}

TEST_F(M3u8FileParserTest, TestMediaExtSubtitleParsing) {

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/WebVTTSubs/manifest.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/WebVTTSubs/", "manifest.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/WebVTTSubs/manifest.m3u8", ""));

        DeliveryMode mode;
        porting::vector<ExtMediaStreamData> streams;
        fileParser->populateStreamDetails(streams);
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

/**
 * This test is disabled because it tries to use audio codec selection in the parsing
 * This parsing is broken because it results in duplicate urls being used which breaks 
 * the internal representation tracking in M3u8FileParser
 */
TEST_F(M3u8FileParserTest, DISABLED_TestMediaExtAudioParsing) {

    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/ExtAudio/manifest.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/ExtAudio/", "manifest.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/ExtAudio/manifest.m3u8", ""));

        DeliveryMode mode;
        porting::vector<ExtMediaStreamData> streams;
        fileParser->populateStreamDetails(streams);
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
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/ExtAudio/AudioOnlyStreamDetection.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/ExtAudio/", "AudioOnlyStreamDetection.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_TRUE(fileParser->parseDocument(document,"TestData/m3u8/ExtAudio/AudioOnlyStreamDetection.m3u8", ""));

        DeliveryMode mode;
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = fileParser->getSubchannelDetails();
        // manifest has 3 main subchannels but one only has audio codec listed, should only get 2 here
        EXPECT_EQ(2U, subchannels.size());
    }
}

TEST_F(M3u8FileParserTest, TestIFrameSubchannelExtraction) {
    // Read the main m3u8 manifest
    porting::vector<char> document = test::loadDocumentFromFile("TestData/m3u8/IFrame/AudioOnlyStreamDetection.m3u8");
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        M3u8FileParser fileParser("TestData/m3u8/IFrame/", "AudioOnlyStreamDetection.m3u8", 2, 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        EXPECT_EQ(true, fileParser.parseDocument(document,"TestData/m3u8/IFrame/AudioOnlyStreamDetection.m3u8", ""));

        // Trick speed disabled
        DeliveryMode mode;
        fileParser.setTrickSpeedOption(false);
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = fileParser.getSubchannelDetails();
        EXPECT_STREQ("1000.m3u8", ((const abr::porting::string &)fileParser.getPlaylistUrl("Bitrate/1000000").relativeUri).c_str());
        // manifest has 3 main subchannels but one only has audio codec listed, should only get 2 here
        EXPECT_EQ(2U, subchannels.size());
        // there are 5 non I-Frame representations (2 ext media and 3 video)
        EXPECT_EQ(5, fileParser.getRepresentationsSize(false));

        // Trick speed enabled
        fileParser.setTrickSpeedOption(true);
        subchannels = fileParser.getSubchannelDetails();
        EXPECT_STREQ("1000_iframe.m3u8", ((const abr::porting::string &)fileParser.getPlaylistUrl("Bitrate/1000000").relativeUri).c_str());
        // 3 I-Frame subchannels
        EXPECT_EQ(3U, subchannels.size());
        // there are 3 I-Frame representations
        EXPECT_EQ(3, fileParser.getRepresentationsSize(true));
    }
}

TEST_F(M3u8FileParserTest, TestWeirdNASAManifest) {
    // Read the main m3u8 manifest
    porting::string manifest("TestData/m3u8/nasa/NTV-Public-IPS.m3u8");
    porting::string representation("TestData/m3u8/nasa/public_200.m3u8");

    porting::vector<char> document = test::loadDocumentFromFile(manifest);
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/nasa/", "NTV-Public-IPS.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document, manifest.c_str(), ""));

        // The manifest has 3 playlists, but two have the same URL - we expect
        // the library to ignore the duplicate
        DeliveryMode mode;
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = fileParser->getSubchannelDetails();
        EXPECT_EQ(2U, subchannels.size());

        // Test the public_200.m3u8
        document = test::loadDocumentFromFile(representation);
        ASSERT_FALSE(document.empty());
        EXPECT_TRUE(fileParser->parseDocument(document, "http://public.infozen.cshls.lldns.net/infozen/public/public/public_200.m3u8", ""));
        unsigned long start = 0;
        unsigned long end = 0;
        EXPECT_TRUE(fileParser->isPlaylistValid("Bitrate/200000"));
        fileParser->getSegmentRange(start, end, "Bitrate/200000");
        EXPECT_EQ(260303U, start);
        EXPECT_EQ(260310U, end);
    }
}

// DE4261 - negative UTC gaps triggered overlarge duration calculations
TEST_F(M3u8FileParserTest, TestTCRwithDiscontinuities) {
    // Read the main m3u8 manifest
    porting::string manifest("TestData/m3u8/tcr/tcr.main.m3u8");
    porting::string shorterRepresentation("TestData/m3u8/tcr/rec.default_Variant_6370000_trimmed.m3u8");
    porting::string representation("TestData/m3u8/tcr/rec.default_Variant_6370000.m3u8");

    porting::vector<char> document = test::loadDocumentFromFile(manifest);
    ASSERT_FALSE(document.empty());

    if (!document.empty()) {
        // Create the m3u8 file parser
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/tcr/", "tcr.main.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
        M3u8FileParser* m3u8FileParser = reinterpret_cast<M3u8FileParser*>(fileParser.get());
        // Load the manifest
        EXPECT_TRUE(fileParser->parseDocument(document, manifest.c_str(), ""));

        // representation trimmed at point that induced overflow in duration calculations
        document = test::loadDocumentFromFile(shorterRepresentation);
        ASSERT_FALSE(document.empty());

        EXPECT_TRUE(fileParser->parseDocument(document, "TestData/m3u8/tcr/rec.default_Variant_6370000.m3u8", ""));
        porting::shared_ptr<DateRanges> dateRanges = m3u8FileParser->getDateRanges();
        ASSERT_TRUE(dateRanges);
        EXPECT_FALSE(dateRanges->empty());

        DurationMs totalDuration = m3u8FileParser->getTotalDuration("Bitrate/6370000");
        EXPECT_EQ(41748786, totalDuration);

        UtcTimeInstant first, last;
        m3u8FileParser->getUtcSegmentRange(first, last, "Bitrate/6370000");
        EXPECT_EQ("2018-04-13T00:44:36.843Z", first.toString());
        EXPECT_EQ("2018-04-13T12:18:41.615Z", last.toString());

        EXPECT_TRUE(fileParser->isPlaylistValid("Bitrate/6370000"));
        unsigned long start = 0;
        unsigned long end = 0;
        fileParser->getSegmentRange(start, end, "Bitrate/6370000");
        EXPECT_EQ(43930U, start);
        EXPECT_EQ(50870U, end);

        // longer version of playlist, overflows cancelled out to reasonable looking duration
        document = test::loadDocumentFromFile(representation);
        ASSERT_FALSE(document.empty());
        dateRanges->clear();
        EXPECT_TRUE(fileParser->parseDocument(document, "TestData/m3u8/tcr/rec.default_Variant_6370000.m3u8", ""));
        totalDuration = m3u8FileParser->getTotalDuration("Bitrate/6370000");
        EXPECT_EQ(43315786, totalDuration);

        EXPECT_TRUE(fileParser->isPlaylistValid("Bitrate/6370000"));

        m3u8FileParser->getUtcSegmentRange(first, last, "Bitrate/6370000");
        EXPECT_EQ("2018-04-13T00:44:36.843Z", first.toString());
        EXPECT_EQ("2018-04-13T12:44:37.615Z", last.toString());

        fileParser->getSegmentRange(start, end, "Bitrate/6370000");
        EXPECT_EQ(43930U, start);
        EXPECT_EQ(51129U, end);
    }
}

TEST_F(M3u8FileParserTest, TestMasterAndMediaStartTag) {

    struct StartOffsetMsVisitor : IFileParserVisitor {
        StartOffsetMsVisitor():
            startOffsetMs(0) {}

        // For PointeFileParser do nothing
        virtual void visit(PointerFileParser& fP) {}

        // For DashFileParser do nothing
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fP) {}
#endif

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fP) {
            DurationMs tempStartOffset = 0;
            if (fP.getStartOffsetMs(tempStartOffset) != m3u8::M3u8FileParser::NOT_SET) {
                startOffsetMs = tempStartOffset;
            }
        }
#endif

        DurationMs startOffsetMs;
    };

    M3u8DocumentBuilder masterDoc;
    M3u8DocumentBuilder mediaDoc;

    masterDoc
        ("#EXTM3U")
        ("#EXT-X-START:TIME-OFFSET=3")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720")
        ("1000.m3u8");
    mediaDoc
        ("#EXTM3U")
        ("#EXT-X-START:TIME-OFFSET=2")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXTINF:5.00,")
        ("1000/00002E6B.ts")
        ("#EXTINF:5.00,")
        ("1000/00002E6C.ts")
        ("#EXTINF:5.00,")
        ("1000/00002E6D.ts");

    
    porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/test/", "test.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
    // Load the manifest
    {
        EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/test/test.m3u8", ""));

        StartOffsetMsVisitor v;
        fileParser->accept(v);

        EXPECT_EQ(3000, v.startOffsetMs);
    }

    // load media playlist
    {
        EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/test/1000.m3u8", ""));

        StartOffsetMsVisitor v;
        fileParser->accept(v);

        // keep using value from master playlist, not from media playlist
        EXPECT_EQ(3000, v.startOffsetMs);
    }
}

TEST_F(M3u8FileParserTest, TestDiscontinuityHandling) {

    M3u8DocumentBuilder masterDoc;
    M3u8DocumentBuilder mediaDoc1;
    M3u8DocumentBuilder mediaDoc2;
    M3u8DocumentBuilder mediaDoc3;
    M3u8DocumentBuilder mediaDoc4;

    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    masterDoc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=680x540")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8");
    // Make a playlist that contains some discontinuities
    mediaDoc1
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:11")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-DISCONTINUITY-SEQUENCE:0")
        ("#EXTINF:5.00,")
        ("1000/10002E6B.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("1000/10002E6C.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E6D.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E6E.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("1000/10002E6F.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E70.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E71.ts");
    // Make a second playlist that is time-shifted from the first
    // playlist and that also contains discontinuities
    mediaDoc2
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:11")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-DISCONTINUITY-SEQUENCE:1")
        ("#EXTINF:5.00,")
        ("2000/20002E6C.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E6D.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E6E.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("2000/20002E6F.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E70.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E71.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("2000/20002E6B.ts");
    
    porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("TestData/m3u8/test/", "test.m3u8", 30000, 0, ABR_SESSION_TYPE_PLAYBACK);
    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/test/test.m3u8", ""));

    // load 1st media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc1, "TestData/m3u8/test/1000.m3u8", ""));
    // load 2nd media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc2, "TestData/m3u8/test/2000.m3u8", ""));

    // Set position in the first playlist to the first common segment
    abr::porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 6, 6));
    segmentCount->setPosition(1);

    // Switch bitrate to the second playlist
    fileParser->adjustForDiscontinuities(Label::fromBitrate(1000000UL), Label::fromBitrate(2000000UL), segmentCount);
    // Check we adjust our segment count correctly
    EXPECT_EQ(0U, segmentCount->getNextSegmentNumber());
    // Set position in the second playlist to the last common segment
    segmentCount->setPosition(5);
    // Switch bitrate to the first playlist
    fileParser->adjustForDiscontinuities(Label::fromBitrate(2000000UL), Label::fromBitrate(1000000UL), segmentCount);
    // Check we adjust our segment count correctly
    EXPECT_EQ(6U, segmentCount->getNextSegmentNumber());
    // Set position in the first playlist somewhere in the middle
    segmentCount->setPosition(4);
    // Switch bitrate to the second playlist
    fileParser->adjustForDiscontinuities(Label::fromBitrate(1000000UL), Label::fromBitrate(2000000UL), segmentCount);
    // Check we adjust our segment count correctly
    EXPECT_EQ(3U, segmentCount->getNextSegmentNumber());
    // Get the uri at this segment
    porting::string manifestUri;
    ByteRangeUri uriDetails = fileParser->generateURI("TestData/m3u8/test", Label::fromBitrate(2000000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);
    EXPECT_STREQ("2000/20002E6F.ts", static_cast<const porting::string&>(uriDetails.getRelativeUri()).c_str());
    // Move the segment count on, as though we had downloaded the segment
    segmentCount->incrementNext();

    // Reload the second playlist with a new end point and check that
    // we correctly reposition
    mediaDoc3
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:11")
        ("#EXT-X-MEDIA-SEQUENCE:2")
        ("#EXT-X-DISCONTINUITY-SEQUENCE:1")
        ("#EXTINF:5.00,")
        ("2000/20002E6E.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("2000/20002E6F.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E70.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E71.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("2000/20002E6B.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("2000/20002E6C.ts")
        ("#EXTINF:5.00,")
        ("2000/20002E6D.ts");
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc3, "TestData/m3u8/test/2000.m3u8", ""));
    EXPECT_TRUE(fileParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(2000000UL), segmentCount));
    // Check we adjust our segment count correctly
    EXPECT_EQ(4U, segmentCount->getNextSegmentNumber());
    // Set the segment count beyond the end of the playlist
    segmentCount->setPosition(9);
    // Now reposition back to the first playlist - the segment count should not change since the 
    // segment is not available in the first playlist
    EXPECT_FALSE(fileParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(1000000UL), segmentCount));
    EXPECT_EQ(9U, segmentCount->getNextSegmentNumber());
    // Now update the first playlist to contain what would be segment 9
    mediaDoc4
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:11")
        ("#EXT-X-MEDIA-SEQUENCE:5")
        ("#EXT-X-DISCONTINUITY-SEQUENCE:2")
        ("#EXTINF:5.00,")
        ("1000/10002E70.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E71.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("1000/10002E6B.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXTINF:5.00,")
        ("1000/10002E6C.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E6D.ts")
        ("#EXTINF:5.00,")
        ("1000/10002E6E.ts");
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc4, "TestData/m3u8/test/1000.m3u8", ""));
    EXPECT_TRUE(fileParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(1000000UL), segmentCount));
    EXPECT_EQ(10U, segmentCount->getNextSegmentNumber());
 }

 TEST_F(M3u8FileParserTest, TestExtMapHandling) {

     M3u8DocumentBuilder masterDoc, mediaDoc;
     masterDoc
     ("#EXTM3U")
         ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
         ("1000.m3u8")
         ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,CODECS=\"avc1.640028,mp4a.40.5\"")
         ("2000.m3u8");
     mediaDoc
     ("#EXTM3U")
         ("#EXT-X-VERSION:6")
         ("#EXT-X-TARGETDURATION:8")
         ("#EXT-X-MEDIA-SEQUENCE:10")
         ("#EXT-X-MAP:URI=\"1000/00000001.ts\"")
         ("#EXTINF:4.80,")
         ("1000/0000000A.ts")
         ("#EXT-X-MAP:URI=\"1000/00000002.ts\"")
         ("#EXTINF:4.80,")
         ("1000/0000000B.ts")
         ("#EXT-X-MAP:URI=\"1000/00000003.ts\"")
         ("#EXTINF:4.80,")
         ("1000/0000000C.ts");

     porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/ExtMap/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
     
     // Load the manifest
     EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));

     // Load media playlist
     EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));

     porting::string manifestUri;
     porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
     DurationMs chunkDuration;
     int streamId;
     CurrentPosition currentPosition;
     ByteRangeUri chunkUri, mediaInitSectionUri;
     UtcTimeInstant utcAsEpochMs;
     
     fileParser->generateURI(Label::fromBitrate(1000000UL), 10, decryptionKey, manifestUri, chunkDuration, 
                            utcAsEpochMs, streamId, currentPosition, chunkUri, mediaInitSectionUri);
     EXPECT_STREQ("1000/0000000A.ts", static_cast<const porting::string&>(chunkUri.getRelativeUri()).c_str());
     EXPECT_STREQ("1000/00000001.ts", static_cast<const porting::string&>(mediaInitSectionUri.getRelativeUri()).c_str());
     EXPECT_FALSE(mediaInitSectionUri.getAbsoluteUri().empty());

     fileParser->generateURI(Label::fromBitrate(1000000UL), 11, decryptionKey, manifestUri, chunkDuration, 
                            utcAsEpochMs, streamId, currentPosition, chunkUri, mediaInitSectionUri);
     EXPECT_STREQ("1000/0000000B.ts", static_cast<const porting::string&>(chunkUri.getRelativeUri()).c_str());
     EXPECT_STREQ("1000/00000002.ts", static_cast<const porting::string&>(mediaInitSectionUri.getRelativeUri()).c_str());
     EXPECT_FALSE(mediaInitSectionUri.getAbsoluteUri().empty());
     
     fileParser->generateURI(Label::fromBitrate(1000000UL), 12, decryptionKey, manifestUri, chunkDuration, 
                            utcAsEpochMs, streamId, currentPosition, chunkUri, mediaInitSectionUri);
     EXPECT_STREQ("1000/0000000C.ts", static_cast<const porting::string&>(chunkUri.getRelativeUri()).c_str());
     EXPECT_STREQ("1000/00000003.ts", static_cast<const porting::string&>(mediaInitSectionUri.getRelativeUri()).c_str());
     EXPECT_FALSE(mediaInitSectionUri.getAbsoluteUri().empty());
  
 }

 TEST_F(M3u8FileParserTest, TestDistancebehindLive) {

     M3u8DocumentBuilder masterDoc, mediaDoc;
     masterDoc
         ("#EXTM3U")
         ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
         ("1000.m3u8");
     mediaDoc
         ("#EXTM3U")
         ("#EXT-X-TARGETDURATION:10")
         ("#EXT-X-VERSION:5")
         ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:00.000Z")
         ("#EXT-X-MEDIA-SEQUENCE:10")
         ("#EXTINF:5")
         ("1000/00000010.ts")
         ("#EXTINF:5")
         ("1000/00000011.ts")
         ("#EXTINF:5")
         ("1000/00000012.ts")
         ("#EXTINF:5")
         ("1000/00000013.ts")
         ("#EXTINF:5")
         ("1000/00000014.ts")
         ("#EXTINF:5")
         ("1000/00000015.ts")
         ("#EXTINF:7")
         ("1000/00000016.ts")
         ("#EXTINF:10")
         ("1000/00000017.ts")
         ("#EXTINF:9")
         ("1000/00000018.ts")
         ("#EXTINF:8")
         ("1000/00000019.ts")
         ("#EXTINF:7")
         ("1000/00000020.ts");

     porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
     // Load the manifest
     EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
     // Load media playlist
     EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));
    
     // check the live position calculations agree whatever way we approach it
     DurationMs livePos = 0;
     unsigned long liveSegNo = 0;
     NullBaseBandwidthPolicy dummyPolicy;
     fileParser->getLivePosition("Bitrate/1000000", livePos, dummyPolicy, &liveSegNo);
     DurationMs timeUntilLivePos = 0;
     fileParser->getTimeUntilSegment("Bitrate/1000000", liveSegNo, timeUntilLivePos); // after discontinuity
     // should round-trip through getTimeUntilSegment and getSegmentByTime

     DurationMs totalDuration = fileParser->getTotalDuration("Bitrate/1000000");
     EXPECT_EQ(41000, totalDuration); // Playlist is live so there is 30s taken off for live point guard

     porting::vector<DurationMs> chunksDurations;
     unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
     EXPECT_EQ(7000, chunksDurations[0]);
     EXPECT_EQ(8000, chunksDurations[1]);
     EXPECT_EQ(9000, chunksDurations[2]);
     EXPECT_EQ(10000, chunksDurations[3]);
     EXPECT_EQ(4, static_cast<int>(gapFromLive));
 }

 TEST_F(M3u8FileParserTest, TestDistancebehindLiveWrongTargetDuration) {

     M3u8DocumentBuilder masterDoc, mediaDoc;
     masterDoc
         ("#EXTM3U")
         ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
         ("1000.m3u8");
     mediaDoc
         ("#EXTM3U")
         ("#EXT-X-TARGETDURATION:10")
         ("#EXT-X-VERSION:5")
         ("#EXTINF:5")
         ("1000/00000018.ts")
         ("#EXTINF:11")
         ("1000/00000019.ts")
         ("#EXTINF:20")
         ("1000/00000020.ts");

     porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
     // Load the manifest
     EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
     // Load media playlist
     EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));

     // check the live position calculations agree whatever way we approach it
     DurationMs livePos = 0;
     unsigned long liveSegNo = 0;
     NullBaseBandwidthPolicy dummyPolicy;
     fileParser->getLivePosition("Bitrate/1000000", livePos, dummyPolicy, &liveSegNo);
     DurationMs timeUntilLivePos = 0;
     fileParser->getTimeUntilSegment("Bitrate/1000000", liveSegNo, timeUntilLivePos); // after discontinuity
     // should round-trip through getTimeUntilSegment and getSegmentByTime

     porting::vector<DurationMs> chunksDurations;
     unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
     EXPECT_EQ(20000, chunksDurations[0]);
     EXPECT_EQ(11000, chunksDurations[1]);
     EXPECT_EQ(2, static_cast<int>(gapFromLive));
 }

 TEST_F(M3u8FileParserTest, TestDistancebehindLive2) {

     M3u8DocumentBuilder masterDoc, mediaDoc;
     masterDoc
         ("#EXTM3U")
         ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
         ("1000.m3u8");
     mediaDoc
         ("#EXTM3U")
         ("#EXT-X-TARGETDURATION:10")
         ("#EXT-X-VERSION:5")
         ("#EXTINF:5")
         ("1000/00000018.ts")
         ("#EXTINF:8")
         ("1000/00000019.ts")
         ("#EXTINF:7")
         ("1000/00000020.ts");

     porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
     // Load the manifest
     EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
     // Load media playlist
     EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));

     // check the live position calculations agree whatever way we approach it
     DurationMs livePos = 0;
     unsigned long liveSegNo = 0;
     NullBaseBandwidthPolicy dummyPolicy;
     fileParser->getLivePosition("Bitrate/1000000", livePos, dummyPolicy, &liveSegNo);
     DurationMs timeUntilLivePos = 0;
     fileParser->getTimeUntilSegment("Bitrate/1000000", liveSegNo, timeUntilLivePos); // after discontinuity
     // should round-trip through getTimeUntilSegment and getSegmentByTime



     porting::vector<DurationMs> chunksDurations;
     unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
     EXPECT_EQ(7000, chunksDurations[0]);
     EXPECT_EQ(8000, chunksDurations[1]);
     EXPECT_EQ(5000, chunksDurations[2]);
     EXPECT_EQ(3, static_cast<int>(gapFromLive));
 }

TEST_F(M3u8FileParserTest, TestUTCSeekDiscontinuityBigForward) {

    M3u8DocumentBuilder masterDoc, mediaDoc;
    masterDoc
    ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
        ("1000.m3u8");
    mediaDoc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-VERSION:5")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:00.000Z")
        ("#EXT-X-MEDIA-SEQUENCE:10")
        ("#EXTINF:5")
        ("1000/00000010.ts")
        ("#EXTINF:5")
        ("1000/00000011.ts")
        ("#EXTINF:5")
        ("1000/00000012.ts")
        ("#EXTINF:5")
        ("1000/00000013.ts")
        ("#EXTINF:5")
        ("1000/00000014.ts")
        ("#EXTINF:5")
        ("1000/00000015.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T04:02:30.000Z")  // 3 hour missing gap
        ("#EXTINF:5")
        ("1000/00000016.ts")
        ("#EXTINF:5")
        ("1000/00000017.ts")
        ("#EXTINF:5")
        ("1000/00000018.ts")
        ("#EXTINF:5")
        ("1000/00000019.ts")
        ("#EXTINF:5")
        ("1000/00000020.ts");

    porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
   // Load media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));
    DurationMs timeUntilSegment = -1;
    fileParser->getTimeUntilSegment("Bitrate/1000000", 10, timeUntilSegment);
    EXPECT_EQ(0, timeUntilSegment);    // first segment, 0 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 15, timeUntilSegment);
    EXPECT_EQ(25000, timeUntilSegment); // sixth segment, 25 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 16, timeUntilSegment);
    EXPECT_EQ(10830000, timeUntilSegment); // seventh segment segment, 3 hours 30 seconds from start

    DurationMs timeBetween = -1;
    fileParser->getTimeBetweenSegments("Bitrate/1000000", 10, 11, timeBetween);
    EXPECT_EQ(5000, timeBetween);

    fileParser->getTimeBetweenSegments("Bitrate/1000000", 15, 16, timeBetween);
    EXPECT_EQ(10805000, timeBetween); // the 3 hour gap + the actual 5 second segment

    unsigned long segNo = 0;
    fileParser->getSegmentByTime("Bitrate/1000000", 25000, segNo); // before discontinuity
    EXPECT_EQ(15UL, segNo);
    fileParser->getSegmentByTime("Bitrate/1000000", 60000, segNo); // after last seg, but before 1st seg after discontinuity
    EXPECT_EQ(16UL, segNo);  // previous seg is finished so must pick the one at the discontinuity
    fileParser->getSegmentByTime("Bitrate/1000000", 10803000, segNo); // after discontinuity
    EXPECT_EQ(16UL, segNo);

    // check the live position calculations agree whatever way we approach it
    DurationMs livePos = 0;
    unsigned long liveSegNo = 0;
    NullBaseBandwidthPolicy dummyPolicy;
    fileParser->getLivePosition("Bitrate/1000000", livePos, dummyPolicy, &liveSegNo);
    DurationMs timeUntilLivePos = 0;
    fileParser->getTimeUntilSegment("Bitrate/1000000", liveSegNo, timeUntilLivePos); // after discontinuity
    fileParser->getSegmentByTime("Bitrate/1000000", timeUntilLivePos, segNo); // after discontinuity
    // should round-trip through getTimeUntilSegment and getSegmentByTime
    EXPECT_EQ(liveSegNo, segNo);
    EXPECT_EQ(18UL, liveSegNo);
    EXPECT_EQ(timeUntilLivePos, livePos);
    EXPECT_EQ((3 * 60 * 60 + 40) * 1000, livePos);

    DurationMs totalDuration = fileParser->getTotalDuration("Bitrate/1000000");
    EXPECT_EQ(10825000, totalDuration); // Playlist is live so there is 30s taken off for live point guard

    porting::vector<DurationMs> chunksDurations;
    unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
    EXPECT_EQ(5000, chunksDurations[0]);
    EXPECT_EQ(5000, chunksDurations[1]);
    EXPECT_EQ(5000, chunksDurations[2]);
    EXPECT_EQ(3, static_cast<int>(gapFromLive));
}


TEST_F(M3u8FileParserTest, TestUTCSeekDiscontinuityLeapSecondForward) {

    M3u8DocumentBuilder masterDoc, mediaDoc;
    masterDoc
    ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
        ("1000.m3u8");
    mediaDoc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-VERSION:5")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:00.000Z")
        ("#EXT-X-MEDIA-SEQUENCE:10")
        ("#EXTINF:5")
        ("1000/00000010.ts")
        ("#EXTINF:5")
        ("1000/00000011.ts")
        ("#EXTINF:5")
        ("1000/00000012.ts")
        ("#EXTINF:5")
        ("1000/00000013.ts")
        ("#EXTINF:5")
        ("1000/00000014.ts")
        ("#EXTINF:5")
        ("1000/00000015.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:31.000Z")  // 1 second missing gap
        ("#EXTINF:5")
        ("1000/00000016.ts")
        ("#EXTINF:5")
        ("1000/00000017.ts")
        ("#EXTINF:5")
        ("1000/00000018.ts")
        ("#EXTINF:5")
        ("1000/00000019.ts")
        ("#EXTINF:5")
        ("1000/00000020.ts");


    porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
    // Load media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));
    DurationMs timeUntilSegment = -1;
    fileParser->getTimeUntilSegment("Bitrate/1000000", 10, timeUntilSegment);
    EXPECT_EQ(0, timeUntilSegment);    // first segment, 0 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 15, timeUntilSegment);
    EXPECT_EQ(25000, timeUntilSegment); // sixth segment, 25 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 16, timeUntilSegment);
    EXPECT_EQ(31000, timeUntilSegment); // seventh segment segment, 30 seconds of content + 1second gap

    DurationMs timeBetween = -1;
    fileParser->getTimeBetweenSegments("Bitrate/1000000", 10, 11, timeBetween);
    EXPECT_EQ(5000, timeBetween);

    fileParser->getTimeBetweenSegments("Bitrate/1000000", 15, 16, timeBetween);
    EXPECT_EQ(6000, timeBetween); // the 1 second gap + the actual 5 second segment

    unsigned long segNo = 0;
    fileParser->getSegmentByTime("Bitrate/1000000", 25000, segNo); // before discontinuity
    EXPECT_EQ(15UL, segNo);
    fileParser->getSegmentByTime("Bitrate/1000000", 30500, segNo); // after last seg, but before 1st seg after discontinuity
    EXPECT_EQ(16UL, segNo);  // previous seg is finished so must pick the one at the discontinuity
    fileParser->getSegmentByTime("Bitrate/1000000", 33000, segNo); // after discontinuity
    EXPECT_EQ(16UL, segNo);

    DurationMs totalDuration = fileParser->getTotalDuration("Bitrate/1000000");
    EXPECT_EQ(26000, totalDuration); // Playlist is live so there is 30s taken off for live point guard

    porting::vector<DurationMs> chunksDurations;
    unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
    EXPECT_EQ(5000, chunksDurations[0]);
    EXPECT_EQ(5000, chunksDurations[1]);
    EXPECT_EQ(5000, chunksDurations[2]);
    EXPECT_EQ(3, static_cast<int>(gapFromLive));
}

TEST_F(M3u8FileParserTest, TestUTCSeekDiscontinuityLeapSecondBack) {

    M3u8DocumentBuilder masterDoc, mediaDoc;
    masterDoc
    ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,CODECS=\"mp4a.40.5,avc1.640028\"")
        ("1000.m3u8");
    mediaDoc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-VERSION:5")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:00.000Z")
        ("#EXT-X-MEDIA-SEQUENCE:10")
        ("#EXTINF:5")
        ("1000/00000010.ts")
        ("#EXTINF:5")
        ("1000/00000011.ts")
        ("#EXTINF:5")
        ("1000/00000012.ts")
        ("#EXTINF:5")
        ("1000/00000013.ts")
        ("#EXTINF:5")
        ("1000/00000014.ts")
        ("#EXTINF:5")
        ("1000/00000015.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2014-01-01T01:02:29.000Z")  // 1 second backwards
        ("#EXTINF:5")
        ("1000/00000016.ts")
        ("#EXTINF:5")
        ("1000/00000017.ts")
        ("#EXTINF:5")
        ("1000/00000018.ts")
        ("#EXTINF:5")
        ("1000/00000019.ts")
        ("#EXTINF:5")
        ("1000/00000020.ts");


    porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/UtcGaps/", "manifest.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));
    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/ExtMap/manifest.m3u8", ""));
    // Load media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/ExtMap/1000.m3u8", ""));
    DurationMs timeUntilSegment = -1;
    fileParser->getTimeUntilSegment("Bitrate/1000000", 10, timeUntilSegment);
    EXPECT_EQ(0, timeUntilSegment);    // first segment, 0 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 15, timeUntilSegment);
    EXPECT_EQ(25000, timeUntilSegment); // sixth segment, 25 seconds from start

    fileParser->getTimeUntilSegment("Bitrate/1000000", 16, timeUntilSegment);
    EXPECT_EQ(29000, timeUntilSegment); // seventh segment segment, 30 seconds of content - 1second gap

    DurationMs timeBetween = -1;
    fileParser->getTimeBetweenSegments("Bitrate/1000000", 10, 11, timeBetween);
    EXPECT_EQ(5000, timeBetween);

    fileParser->getTimeBetweenSegments("Bitrate/1000000", 15, 16, timeBetween);
    EXPECT_EQ(4000, timeBetween); // the 1 second negative gap + the actual 5 second segment

    unsigned long segNo = 0;
    fileParser->getSegmentByTime("Bitrate/1000000", 25000, segNo); // before discontinuity
    EXPECT_EQ(15UL, segNo);
    fileParser->getSegmentByTime("Bitrate/1000000", 30000, segNo); // after discontinuity
    EXPECT_EQ(16UL, segNo);

    DurationMs totalDuration = fileParser->getTotalDuration("Bitrate/1000000");
    EXPECT_EQ(24000, totalDuration); // Playlist is live so there is 30s taken off for live point guard


    porting::vector<DurationMs> chunksDurations;
    unsigned long  gapFromLive = fileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);
    EXPECT_EQ(5000, chunksDurations[0]);
    EXPECT_EQ(5000, chunksDurations[1]);
    EXPECT_EQ(5000, chunksDurations[2]);
    EXPECT_EQ(3, static_cast<int>(gapFromLive));
}


TEST_F(M3u8FileParserTest, TestGrowingVodTransition) {

    M3u8DocumentBuilder masterDoc;
    M3u8DocumentBuilder mediaDoc1;
    M3u8DocumentBuilder mediaDoc2;
    M3u8DocumentBuilder mediaDoc3;
    M3u8DocumentBuilder mediaDoc4;

    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    masterDoc
    ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=680x540")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8");
    mediaDoc1
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-PLAYLIST-TYPE:EVENT")
        ("#EXTINF:5.00,")
        ("1000/0.ts")
        ("#EXTINF:5.00,")
        ("1000/1.ts")
        ("#EXTINF:5.00,")
        ("1000/2.ts")
        ("#EXTINF:5.00,")
        ("1000/3.ts")
        ("#EXTINF:5.00,")
        ("1000/4.ts")
        ("#EXTINF:5.00,")
        ("1000/5.ts")
        ("#EXTINF:5.00,")
        ("1000/6.ts");
    mediaDoc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-PLAYLIST-TYPE:EVENT")
        ("#EXTINF:5.00,")
        ("2000/0.ts")
        ("#EXTINF:5.00,")
        ("2000/1.ts")
        ("#EXTINF:5.00,")
        ("2000/2.ts")
        ("#EXTINF:5.00,")
        ("2000/3.ts")
        ("#EXTINF:5.00,")
        ("2000/4.ts")
        ("#EXTINF:5.00,")
        ("2000/5.ts")
        ("#EXTINF:5.00,")
        ("2000/6.ts");

    porting::auto_ptr<m3u8::M3u8FileParser> fileParser(new m3u8::M3u8FileParser("TestData/m3u8/test/", "test.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));

    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/test/test.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, fileParser->getAssetType());

    EXPECT_FALSE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));
    EXPECT_FALSE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(2000000UL)));
    // load 1st media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc1, "TestData/m3u8/test/1000.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_GROWING_VOD, fileParser->getAssetType());
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));
    EXPECT_FALSE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(2000000UL)));
    // load 2nd media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc2, "TestData/m3u8/test/2000.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_GROWING_VOD, fileParser->getAssetType());
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(2000000UL)));


    // Reload the second playlist with an end point
    mediaDoc3
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-PLAYLIST-TYPE:EVENT")
        ("#EXTINF:5.00,")
        ("2000/0.ts")
        ("#EXTINF:5.00,")
        ("2000/1.ts")
        ("#EXTINF:5.00,")
        ("2000/2.ts")
        ("#EXTINF:5.00,")
        ("2000/3.ts")
        ("#EXTINF:5.00,")
        ("2000/4.ts")
        ("#EXTINF:5.00,")
        ("2000/5.ts")
        ("#EXTINF:5.00,")
        ("2000/6.ts")
        ("#EXTINF:5.00,")
        ("2000/7.ts")
        ("#EXT-X-ENDLIST");
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc3, "TestData/m3u8/test/2000.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, fileParser->getAssetType());
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(2000000UL)));
    // mark any growing VOD playlists as needing reload
    fileParser->forceReloadAfterSwitchToVod();
    EXPECT_FALSE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(2000000UL)));
}

const M3u8Representation* M3u8FileParserTest::getRepresentation(m3u8::M3u8FileParser& parser) {
    const M3u8Representation* foundRep = parser.m_representations.getFirstNonEmptyRepresentation(false);
    return foundRep;
}


TEST_F(M3u8FileParserTest, testMediaSourceRetrieval) {

    M3u8DocumentBuilder masterDoc;
    M3u8DocumentBuilder mediaDoc;

    // Set up the necessary auxilliary objects
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

    masterDoc
    ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=680x540")
        ("1000.m3u8");

    mediaDoc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:0")
        ("#EXT-X-PLAYLIST-TYPE:EVENT")
        ("#EXTINF:5.00,")
        ("1000/0.ts")
        ("#EXTINF:5.00,")
        ("1000/1.ts")
        ("#EXTINF:5.00,")
        ("1000/2.ts")
        ("#EXTINF:5.00,")
        ("1000/3.ts")
        ("#EXTINF:5.00,")
        ("1000/4.ts")
        ("#EXTINF:5.00,")
        ("1000/5.ts")
        ("#EXTINF:5.00,")
        ("1000/6.ts")
        ("#EXTINF:5.00,")
        ("1000/7.ts")
        ("#EXTINF:5.00,")
        ("1000/8.ts")
        ("#EXTINF:5.00,")
        ("1000/9.ts")
        ("#EXT-X-ENDLIST");

    porting::auto_ptr<M3u8FileParser> fileParser(new M3u8FileParser("TestData/m3u8/test/", "test.m3u8", MANIFEST_M3U8, 30000, 0, ABR_SESSION_TYPE_PLAYBACK));

    // Load the manifest
    EXPECT_TRUE(fileParser->parseDocument(masterDoc, "TestData/m3u8/test/test.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, fileParser->getAssetType());
    // load media playlist
    EXPECT_TRUE(fileParser->parseDocument(mediaDoc, "TestData/m3u8/test/1000.m3u8", ""));
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, fileParser->getAssetType());
    EXPECT_TRUE(fileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL)));


    const M3u8Representation* rep = getRepresentation(*fileParser);

    EXPECT_EQ(10, fileParser->getReviewBufferDepthInSegments("Bitrate/1000000"));

    EXPECT_FALSE(fileParser->mediaPlaylistIsIFrameOnly("Bitrate/1000000"));

    Uri uri7("1000/7.ts");
    DurationMs currentPosition = 0;
    const M3u8MediaSource* source = rep->getMediaSourceByRelativeUri(uri7, currentPosition);
    EXPECT_EQ(7ul, source->m_mediaSequenceNo);

    source = rep->getMediaSourceByDirection(currentPosition, DIRECTION_NEXT);
    EXPECT_EQ(8ul, source->m_mediaSequenceNo);

    source = rep->getMediaSourceByDirection(currentPosition, DIRECTION_PREVIOUS);
    EXPECT_EQ(7ul, source->m_mediaSequenceNo);

    source = rep->getMediaSourceByDirection(currentPosition, DIRECTION_NONE);
    EXPECT_EQ(7ul, source->m_mediaSequenceNo);

    CurrentPosition cp;
    porting::string s;
    DurationMs durMs;
    int sId;
    unsigned long sNo;
    // Pass in empty cp, so get first segment
    ByteRangeUri uri = fileParser->generateURI(rep->getLabel(), cp, DIRECTION_NEXT, decryptionKey, s, sNo, durMs, sId);

    EXPECT_EQ("TestData/m3u8/test/1000.m3u8", s);
    EXPECT_EQ(16384, sId);
    EXPECT_EQ(0ul, sNo);
    EXPECT_EQ("1000/0.ts", cp.currentFragmentUri.toString());

}

} // namespace m3u8

} // namespace abr

#endif
