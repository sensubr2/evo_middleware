/*
 * Copyright (c) 2014: NDS Limited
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
#include "DownloadM3u8FileParserTest.h"

#include "FileParserBase.h"
#include "DownloadM3u8FileParser.h"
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


#include "DummyDownloadCallback.h"

#include "GtestHelper.h"

namespace abr {

namespace m3u8 {


/******************************/
//
// Files stored in the remote server:
//

// MainManifests

const porting::string basic_manifest = porting::string(
    "#EXTM3U\n"
    "#EXT-X-VERSION:3\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1000000\n"
    "1000.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=2000000\n"
    "2000.m3u8\n");


struct ProcessTextReprWithoutMapping: public  ProcessTextRepr {
public:
    ProcessTextReprWithoutMapping():ProcessTextRepr(m_dummy) {}
     ProcessTextRepr::hostUrlMapping m_dummy;
};

struct CheckBasicManifest: public  ProcessTextReprWithoutMapping {
public:
    void operator ()(const porting::string&  m3u8file,const porting::string& path) {
        const porting::string expected_manifest = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-SOURCE:\"http://www.server.com/Movies/XXX/backtothefuture.m3u8\"\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=1000000\n"
            "1000.m3u8\n");
        const porting::string expected_path = porting::string ("http://www.server.com/Movies/XXX/backtothefuture.m3u8");

        EXPECT_EQ(expected_manifest,m3u8file);
        EXPECT_EQ(expected_path,path);
    }
 };

const porting::string ext_media_manifest = porting::string(
"#EXTM3U\n"
"#EXT-X-VERSION:4\n"
"#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"eng\",DEFAULT=\"YES\",AUTOSELECT=\"YES\",LANGUAGE=\"eng\",URI=\"stream2/streamPlaylist.m3u8\"\n"
"#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"rus\",DEFAULT=\"NO\",AUTOSELECT=\"YES\",LANGUAGE=\"rus\",URI=\"stream3/streamPlaylist.m3u8\"\n"
"#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=122032,CODECS=\"mp4a.40.5\",AUDIO=\"audio\"\n"
"stream2/streamPlaylist.m3u8\n"
"#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=694663,RESOLUTION=320x180,AUDIO=\"audio\"\n"
"stream1/streamPlaylist.m3u8\n"
"#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1205533,RESOLUTION=640x360,AUDIO=\"audio\"\n"
"stream4/streamPlaylist.m3u8\n"
"#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1716403,RESOLUTION=864x486,AUDIO=\"audio\"\n"
"stream5/streamPlaylist.m3u8\n"
"#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3759881,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
"stream6/streamPlaylist.m3u8\n");

const porting::string serialized_ext_manifest = porting::string(
    "#EXTM3U\n"
    "#EXT-X-VERSION:4\n"
    "#EXT-X-SOURCE:\"http://www.server.com/Movies/XXX/backtothefuture.m3u8\"\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"eng\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"stream2/streamPlaylist.m3u8\"\n"
    "stream2/streamPlaylist.m3u8\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"rus\",AUTOSELECT=YES,LANGUAGE=\"rus\",URI=\"stream3/streamPlaylist.m3u8\"\n"
    "stream3/streamPlaylist.m3u8\n");



const porting::string serialized_ext_manifest2 = porting::string(
    "#EXTM3U\n"
    "#EXT-X-VERSION:4\n"
    "#EXT-X-SOURCE:\"http://www.server.com/Movies/XXX/backtothefuture.m3u8\"\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"eng\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"streams/stream2/streamPlaylist.m3u8\"\n"
    "streams/stream2/streamPlaylist.m3u8\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"rus\",AUTOSELECT=YES,LANGUAGE=\"rus\",URI=\"streams/stream3/streamPlaylist.m3u8\"\n"
    "streams/stream3/streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=122000,AUDIO=\"audio\",CODECS=\"mp4a.40.5\"\n"
    "streams/stream2/streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=694000,RESOLUTION=320x320,AUDIO=\"audio\"\n"
    "streams/stream1/streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1205000,RESOLUTION=640x640,AUDIO=\"audio\"\n"
    "streams/stream4/streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1716000,RESOLUTION=864x864,AUDIO=\"audio\"\n"
    "streams/stream5/streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=3759000,RESOLUTION=1280x1280,AUDIO=\"audio\"\n"
    "streams/stream6/streamPlaylist.m3u8\n");


const porting::string serialized_ext_manifest3 = porting::string(
    "#EXTM3U\n"
    "#EXT-X-VERSION:4\n"
    "#EXT-X-SOURCE:\"http://www.server.com/Movies/XXX/backtothefuture.m3u8\"\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"eng\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"stream2_streamPlaylist.m3u8\"\n"
    "stream2_streamPlaylist.m3u8\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"rus\",AUTOSELECT=YES,LANGUAGE=\"rus\",URI=\"stream3_streamPlaylist.m3u8\"\n"
    "stream3_streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=122000,AUDIO=\"audio\",CODECS=\"mp4a.40.5\"\n"
    "stream2_streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=694000,RESOLUTION=320x320,AUDIO=\"audio\"\n"
    "stream1_streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1205000,RESOLUTION=640x640,AUDIO=\"audio\"\n"
    "stream4_streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1716000,RESOLUTION=864x864,AUDIO=\"audio\"\n"
    "stream5_streamPlaylist.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=3759000,RESOLUTION=1280x1280,AUDIO=\"audio\"\n"
    "stream6_streamPlaylist.m3u8\n");



struct CheckExtMediaManifest: public  ProcessTextReprWithoutMapping {
public:
    void operator ()(const porting::string&  m3u8file,const porting::string& path) {

        const porting::string expected_path = porting::string ("http://www.server.com/Movies/XXX/backtothefuture.m3u8");

        EXPECT_EQ(serialized_ext_manifest,m3u8file);
        EXPECT_EQ(expected_path,path);
    }
 };




//PlayLists

const porting::string PlayList_1000 = porting::string(
"#EXTM3U\n"
"#EXT-X-VERSION:3\n"
"#EXT-X-TARGETDURATION:8\n"
"#EXT-X-MEDIA-SEQUENCE:10\n"
"#EXT-X-PLAYLIST-TYPE:VOD\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000A.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000B.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000C.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000D.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000E.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000000F.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000010.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000011.ts\n"
"#EXTINF:7.20,\n"
"1000/1000_00000012.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000013.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000014.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000015.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000016.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000017.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000018.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_00000019.ts\n"
"#EXTINF:4.80,\n"
"1000/1000_0000001A.ts\n"
"#EXT-X-ENDLIST\n");


const porting::string PlayList_2000 = porting::string(
"#EXTM3U\n"
"#EXT-X-VERSION:3\n"
"#EXT-X-TARGETDURATION:8.00\n"
"#EXT-X-MEDIA-SEQUENCE:10\n"
"#EXT-X-PLAYLIST-TYPE:VOD\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000A.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000B.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000C.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000D.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000E.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000000F.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000010.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000011.ts\n"
"#EXTINF:7.20,\n"
"2000/1000_00000012.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000013.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000014.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000015.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000016.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000017.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000018.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_00000019.ts\n"
"#EXTINF:4.80,\n"
"2000/1000_0000001A.ts\n"
"#EXT-X-ENDLIST\n");

const porting::string ext_playList_stream_2 = porting::string(
"#EXTM3U\n"
"#EXT-X-TARGETDURATION:10\n"
"#EXT-X-MEDIA-SEQUENCE:139823791\n"
"#EXT-X-VERSION:2\n"
"#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x44f727afd9c609d15b5c747f8c11098c\n"
"#EXTINF:10,\n"
"#EXT-X-PROGRAM-DATE-TIME:2014-04-23T07:25:09Z\n"
"1398159701402/ts/69911/sequence139823791.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823792.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823793.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823794.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823795.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823796.ts\n"
"#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x74213964d9fdfe83ddf3df0d77a50ab0\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823797.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823798.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823799.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823800.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823801.ts\n"
"#EXTINF:10,\n"
"1398159701402/ts/69911/sequence139823802.ts\n"
"#EXT-X-ENDLIST\n");


/******************************/
//
// Files stored locally:
//

// MainManifests


// PlayLists

TEST_F(DownloadM3u8FileParserTest, testLocalDownloadedManifest) {

    porting::vector<char> document;
    document.assign(basic_manifest.begin(), basic_manifest.end());
    porting::auto_ptr<FileParserBase> fileParser = porting::auto_ptr<FileParserBase> (new DownloadM3u8FileParser("TestData/m3u8/download/local", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"TestData/m3u8/download/local/backtothefuture.m3u8"));


    document.assign(PlayList_1000.begin(), PlayList_1000.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"TestData/m3u8/download/local/1000.m3u8"));

    // Get some playlist info
    unsigned long startSegment = 0 , endSegment = 0 ;
    fileParser->getSegmentRange(startSegment, endSegment, Label::fromBitrate("1000"));
    EXPECT_EQ(10u,startSegment);
    EXPECT_EQ(26u,endSegment);

}


TEST_F(DownloadM3u8FileParserTest, testSerializeMasterManifest) {

    porting::vector<char> document;
    document.assign(basic_manifest.begin(), basic_manifest.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("http://www.server.com/Movies/XXX/", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/backtothefuture.m3u8"));

    document.assign(PlayList_1000.begin(), PlayList_1000.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/1000.m3u8"));

    CheckBasicManifest checkBasicManifest;

    fileParser->toTextFile(checkBasicManifest,DownloadM3u8FileParser::MAIN_MANIFEST);

}

TEST_F(DownloadM3u8FileParserTest, testSerializePlayListManifest) {

    porting::vector<char> document;
    document.assign(basic_manifest.begin(), basic_manifest.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("http://www.server.com/Movies/XXX/", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/backtothefuture.m3u8"));


    document.assign(PlayList_1000.begin(), PlayList_1000.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/1000.m3u8"));

    struct CheckProcessor13: public  ProcessTextReprWithoutMapping {
     public:
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_playlist = porting::string(
                        "#EXTM3U\n"
                        "#EXT-X-VERSION:3\n"
                        "#EXT-X-TARGETDURATION:8\n"
                        "#EXT-X-MEDIA-SEQUENCE:10\n"
                        "#EXT-X-PLAYLIST-TYPE:EVENT\n"
                        "#EXTINF:4.80,\n"
                        "1000/1000_0000000A.ts\n"
                        "#EXTINF:4.80,\n"
                        "1000/1000_0000000B.ts\n"
                        "#EXTINF:4.80,\n"
                        "1000/1000_0000000C.ts\n"
                        "#EXTINF:4.80,\n"
                        "1000/1000_0000000D.ts\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_0000000E.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_0000000F.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000010.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000011.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=7.20,URI=\"1000/1000_00000012.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000013.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000014.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000015.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000016.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000017.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000018.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_00000019.ts\"\n"
                        "#EXT-X-REMOTE:DURATION=4.80,URI=\"1000/1000_0000001A.ts\"\n");
            const porting::string expected_path = porting::string ("http://www.server.com/Movies/XXX/1000.m3u8");

            EXPECT_EQ(expected_playlist,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
     }checkProcessor13;

    porting::string playlist=Label::fromBitrate("1000");
    fileParser->toTextFile(checkProcessor13,playlist,13);

    struct checkProcessorAll: public  ProcessTextReprWithoutMapping {
     public:
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_path = porting::string ("http://www.server.com/Movies/XXX/1000.m3u8");

            EXPECT_EQ(PlayList_1000,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
     }checkProcessorAll;
    fileParser->toTextFile(checkProcessorAll,playlist,26);



}

TEST_F(DownloadM3u8FileParserTest, testSerializeExtMediaMasterManifest) {

    porting::vector<char> document;
    document.assign(ext_media_manifest.begin(), ext_media_manifest.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("http://www.server.com/Movies/XXX/", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/backtothefuture.m3u8"));

    document.assign(ext_playList_stream_2.begin(), ext_playList_stream_2.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/stream2/streamPlaylist.m3u8"));

    CheckExtMediaManifest checkExtMediaManifest;
    fileParser->toTextFile(checkExtMediaManifest,DownloadM3u8FileParser::MAIN_MANIFEST);



}


TEST_F(DownloadM3u8FileParserTest, testSerializeExtMediaPlayListManifest) {

    porting::vector<char> document;
    document.assign(ext_media_manifest.begin(), ext_media_manifest.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("http://www.server.com/Movies/XXX/", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/backtothefuture.m3u8"));

    document.assign(ext_playList_stream_2.begin(), ext_playList_stream_2.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"http://www.server.com/Movies/XXX/stream2/streamPlaylist.m3u8"));

    struct checkProcessor: public  ProcessTextReprWithoutMapping {
     public:
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_path = porting::string ("http://www.server.com/Movies/XXX/stream2/streamPlaylist.m3u8");
            const porting::string expected_playlist = porting::string(
                "#EXTM3U\n"
                "#EXT-X-VERSION:2\n"
                "#EXT-X-TARGETDURATION:10\n"
                "#EXT-X-MEDIA-SEQUENCE:139823791\n"
                "#EXT-X-PLAYLIST-TYPE:EVENT\n"
                "#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x44f727afd9c609d15b5c747f8c11098c\n"
                "#EXTINF:10,\n"
                "1398159701402/ts/69911/sequence139823791.ts\n"
                "#EXT-X-PROGRAM-DATE-TIME:2014-04-23T07:25:09Z\n"
                "#EXTINF:10,\n"
                "1398159701402/ts/69911/sequence139823792.ts\n"
                "#EXTINF:10,\n"
                "1398159701402/ts/69911/sequence139823793.ts\n"
                "#EXTINF:10,\n"
                "1398159701402/ts/69911/sequence139823794.ts\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823795.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823796.ts\"\n"
                "#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x74213964d9fdfe83ddf3df0d77a50ab0\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823797.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823798.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823799.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823800.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823801.ts\"\n"
                "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823802.ts\"\n"
            );


            EXPECT_EQ(expected_playlist,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
     }checkProcessor;
    porting::string playlist=Label::fromAudio("eng",16384);
    fileParser->toTextFile(checkProcessor,playlist,139823791+3);


}

TEST_F(DownloadM3u8FileParserTest, testSerializeExtMediaPlayListManifestAlreadySerialized) {

    const porting::string playlist = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:2\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:139823791\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x74213964d9fdfe83ddf3df0d77a50ab0\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823791.ts\n"
            "#EXT-X-PROGRAM-DATE-TIME:2014-04-23T07:25:09Z\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823792.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823793.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823794.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823795.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823796.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823797.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823798.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823799.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823800.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823801.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823802.ts\"\n"
             );


    porting::vector<char> document;
    document.assign(serialized_ext_manifest.begin(), serialized_ext_manifest.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("/media/movies/XXX", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/backtothefuture.m3u8"));

    document.assign(playlist.begin(), playlist.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/stream2/streamPlaylist.m3u8"));

    struct checkProcessor: public  ProcessTextReprWithoutMapping {
     public:
        checkProcessor(const porting::string& playlist): m_playlist(playlist){
        }
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_path = porting::string ("/media/movies/XXX/stream2/streamPlaylist.m3u8");

            EXPECT_EQ(m_playlist,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
         const porting::string& m_playlist;
    }checkProcessor(playlist);
    porting::string streamLabel=Label::fromAudio("eng",16384);
    fileParser->toTextFile(checkProcessor,streamLabel,139823791+3);
    EXPECT_EQ(139823791+3,fileParser->getLastDownloadedSegment(Label::fromAudio("eng",16384)));
    const porting::string baseURL;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri URIDetails =fileParser->generateURI(baseURL,Label::fromAudio("eng",16384),139823791+4 ,decryptionKey ,manifestUri );

    // let's see if the urls conversion form local to remote is working
    // local manifest url : /media/movies/XXX/backtothefuture.m3u8
    // local playlist url : /media/movies/XXX/stream2/streamPlaylist.m3u8
    //
    // remote playlist url has to be http://www.server.com/Movies/XXX/stream2/streamPlaylist.m3u8 instead of
    //                               /media/movies/XXX/stream2/streamPlaylist.m3u8
    // remote url for the segment has to be http://www.server.com/Movies/XXX/stream2/1398159701402/ts/69911/sequence139823795.ts instead of
    //                              /media/movies/XXX/stream2/1398159701402/ts/69911/sequence139823795.ts
    //

    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/stream2/streamPlaylist.m3u8"),manifestUri);
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/stream2/8170110000080cad79ab9b7f28949851597feb00"),porting::string(decryptionKey->m_keyUri));
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/stream2/1398159701402/ts/69911/sequence139823795.ts"), porting::string(URIDetails.getAbsoluteUri()));
    EXPECT_EQ(porting::string("1398159701402/ts/69911/sequence139823795.ts"),porting::string(URIDetails.getRelativeUri()));


}



TEST_F(DownloadM3u8FileParserTest, testRemoteUrlsNextedLevels) {

    const porting::string playlist = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:2\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:139823791\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x74213964d9fdfe83ddf3df0d77a50ab0\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823791.ts\n"
            "#EXT-X-PROGRAM-DATE-TIME:2014-04-23T07:25:09Z\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823792.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823793.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823794.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823795.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823796.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823797.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823798.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823799.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823800.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823801.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823802.ts\"\n"
             );


    porting::vector<char> document;
    document.assign(serialized_ext_manifest2.begin(), serialized_ext_manifest2.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("/media/movies/XXX", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/backtothefuture.m3u8"));

    document.assign(playlist.begin(), playlist.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/streams/stream2/streamPlaylist.m3u8"));

    struct checkProcessor: public  ProcessTextReprWithoutMapping {
     public:
        checkProcessor(const porting::string& playlist): m_playlist(playlist){
        }
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_path = porting::string ("/media/movies/XXX/streams/stream2/streamPlaylist.m3u8");

            EXPECT_EQ(m_playlist,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
         const porting::string& m_playlist;
    }checkProcessor(playlist);
    porting::string streamLabel=Label::fromAudio("eng",16384);
    fileParser->toTextFile(checkProcessor,streamLabel,139823791+3);
    EXPECT_EQ(139823791+3,fileParser->getLastDownloadedSegment("Media/audio/eng/16384"));
    const porting::string baseURL;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri URIDetails =fileParser->generateURI(baseURL,Label::fromAudio("eng",16384),139823791+4 ,decryptionKey ,manifestUri );

    // let's see if the urls conversion form local to remote is working
    // local manifest url : /media/movies/XXX/backtothefuture.m3u8
    // local playlist url : /media/movies/XXX/streams/stream2/streamPlaylist.m3u8
    //
    // remote playlist url has to be http://www.server.com/Movies/XXX/streams/stream2/streamPlaylist.m3u8 instead of
    //                               /media/movies/XXX/streams/stream2/streamPlaylist.m3u8
    // remote url for the segment has to be http://www.server.com/Movies/XXX/streams/stream2/1398159701402/ts/69911/sequence139823795.ts instead of
    //                              /media/movies/XXX/streams/stream2/1398159701402/ts/69911/sequence139823795.ts
    //

    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/streams/stream2/streamPlaylist.m3u8"),manifestUri);
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/streams/stream2/8170110000080cad79ab9b7f28949851597feb00"),porting::string(decryptionKey->m_keyUri));
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/streams/stream2/1398159701402/ts/69911/sequence139823795.ts"), porting::string(URIDetails.getAbsoluteUri()));
    EXPECT_EQ(porting::string("1398159701402/ts/69911/sequence139823795.ts"),porting::string(URIDetails.getRelativeUri()));


}


TEST_F(DownloadM3u8FileParserTest, testRemoteUrlsSameLevel) {

    const porting::string playlist = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:2\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:139823791\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"8170110000080cad79ab9b7f28949851597feb00\",IV=0x74213964d9fdfe83ddf3df0d77a50ab0\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823791.ts\n"
            "#EXT-X-PROGRAM-DATE-TIME:2014-04-23T07:25:09Z\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823792.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823793.ts\n"
            "#EXTINF:10,\n"
            "1398159701402/ts/69911/sequence139823794.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823795.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823796.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823797.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823798.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823799.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823800.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823801.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"1398159701402/ts/69911/sequence139823802.ts\"\n"
             );


    porting::vector<char> document;
    document.assign(serialized_ext_manifest3.begin(), serialized_ext_manifest3.end());

    porting::auto_ptr<DownloadM3u8FileParser> fileParser = porting::auto_ptr<DownloadM3u8FileParser> (new DownloadM3u8FileParser("/media/movies/XXX", "backtothefuture.m3u8",0, 0,30000));
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/backtothefuture.m3u8"));

    document.assign(playlist.begin(), playlist.end());
    EXPECT_EQ(true, fileParser->parseDocument(document,"/media/movies/XXX/stream2_streamPlaylist.m3u8"));

    struct checkProcessor: public  ProcessTextReprWithoutMapping {
     public:
        checkProcessor(const porting::string& playlist): m_playlist(playlist){
        }
        void operator ()(const porting::string&  m3u8file,const porting::string& path) {
            const porting::string expected_path = porting::string ("/media/movies/XXX/stream2_streamPlaylist.m3u8");

            EXPECT_EQ(m_playlist,m3u8file);
            EXPECT_EQ(expected_path,path);

        }
         const porting::string& m_playlist;
    }checkProcessor(playlist);
    porting::string streamLabel=Label::fromAudio("eng",16384);
    fileParser->toTextFile(checkProcessor,streamLabel,139823791+3);
    EXPECT_EQ(139823791+3,fileParser->getLastDownloadedSegment(Label::fromAudio("eng",16384)));
    const porting::string baseURL;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    ByteRangeUri URIDetails =fileParser->generateURI(baseURL,Label::fromAudio("eng",16384),139823791+4 ,decryptionKey ,manifestUri );

    // let's see if the urls conversion form local to remote is working
    // local manifest url : /media/movies/XXX/backtothefuture.m3u8
    // local playlist url : /media/movies/XXX/stream2_streamPlaylist.m3u8
    //
    // remote playlist url has to be http://www.server.com/Movies/XXX/stream2_streamPlaylist.m3u8 instead of
    //                               /media/movies/XXX/stream2_streamPlaylist.m3u8
    // remote url for the segment has to be http://www.server.com/Movies/XXX/stream2_1398159701402/ts/69911/sequence139823795.ts instead of
    //                              /media/movies/XXX/stream2_1398159701402/ts/69911/sequence139823795.ts
    //

    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/stream2_streamPlaylist.m3u8"),manifestUri);
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/8170110000080cad79ab9b7f28949851597feb00"),porting::string(decryptionKey->m_keyUri));
    EXPECT_EQ(porting::string("http://www.server.com/Movies/XXX/1398159701402/ts/69911/sequence139823795.ts"), porting::string(URIDetails.getAbsoluteUri()));
    EXPECT_EQ(porting::string("1398159701402/ts/69911/sequence139823795.ts"),porting::string(URIDetails.getRelativeUri()));


}





} // namespace m3u8

} // namespace abr

#endif
