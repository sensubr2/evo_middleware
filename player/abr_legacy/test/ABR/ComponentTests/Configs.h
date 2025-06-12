/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */


#ifndef CONFIGS_H
#define CONFIGS_H

static const unsigned int memoryPoolSize = 8999936; // divisible by 16 & 188
#define TEST_DELAY_START 400 // set a delay start value in milliseconds here
#define TEST_REVIEW_BUFFER_EXPIRATION 15000

namespace abr {

struct ConfigAndUri {
    ABR_SESSION_CONFIG config;
    porting::string uri;
    porting::vector<porting::string> mediaPlaylists;
    bool hasSeparateSubchannelManifests;
    porting::string subchannelUriLowest;
    porting::string subchannelUriHighest;
    porting::set<porting::string> subchannelUriOther;
    porting::string tsUriLowest;
    int lastSegmentPositionMs;
    int penultimateSegmentDurationMs;
    bool hasMasterIndexFile;
    bool isOddPolarity;
    porting::vector<unsigned long> seekPositions;

    ConfigAndUri() {
        memset(&config, 0, sizeof(config));
        lastSegmentPositionMs = 0;
        penultimateSegmentDurationMs = 0;
        hasMasterIndexFile = true;
        isOddPolarity = false;
        hasSeparateSubchannelManifests = false;
    }
};

struct NDSProtocolPlayback : public ConfigAndUri {
    NDSProtocolPlayback() {
        config._protocolType = ABR_PROTOCOL_TYPE_NDS;
        config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        config._ptsBurstAdaptationMs = 0;
        config._delayStartMs = TEST_DELAY_START;
        config._reviewBufferExpirationNoticeMs = TEST_REVIEW_BUFFER_EXPIRATION;
        config._maximumMemoryPoolSize = memoryPoolSize;
        config._maxDeliveryPerHandleData = 500000;
        config._decrypt._blockSizeMax = 16777215;
        config._decrypt._blockSizeMin = 1;
        config._decrypt._blockSizeStep = 16;
        config._decrypt._blockAddressAlignment = 0;
        config._decrypt._destBuff = 0;
        config._decrypt._destBuffLength = 0;
        config._decrypt._inPlace = 1;
        config._enableVirtualLivePoint = 1;
        config._maxConsecutiveRedirections = 10;
    }
};

// Make the buffer big enough to hold 3 IFrames of 8 Mbps data.
// This is calculated as (8 * 1024 * 1024) (for 8 Mb) multiplied by 3/4
// (since we expect 4 frames per second in trick modes) and divided by 8
// to convert to bytes.
unsigned char decrypt_buffer[786432];

struct SmoothStreamingProtocolPlayback : public ConfigAndUri {
    SmoothStreamingProtocolPlayback() {
        config._protocolType = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
        config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        config._maximumMemoryPoolSize = memoryPoolSize;
        config._maxDeliveryPerHandleData = 500000;
        config._decrypt._blockSizeMax = 65536;
        config._decrypt._blockSizeMin = 16;
        config._decrypt._blockSizeStep = 16;
        config._decrypt._blockAddressAlignment = 1;
        config._decrypt._destBuff = 0;
        config._decrypt._destBuffLength = 0;
        config._decrypt._inPlace = 1;

        config._decrypt._drm_decrypt_buffer = decrypt_buffer;
        config._decrypt._drm_decrypt_buffer_len = 786432;
        config._maxConsecutiveRedirections = 10;

    }

    ~SmoothStreamingProtocolPlayback() {
    }

};

struct NDSProtocolDownload : public ConfigAndUri {
    NDSProtocolDownload() {
        config._protocolType = ABR_PROTOCOL_TYPE_NDS;
        config._sessionType = ABR_SESSION_TYPE_DOWNLOAD;
        config._ptsBurstAdaptationMs = 0;
        config._delayStartMs = TEST_DELAY_START;
        config._reviewBufferExpirationNoticeMs = TEST_REVIEW_BUFFER_EXPIRATION;
        config._maximumMemoryPoolSize = memoryPoolSize;
        config._maxDeliveryPerHandleData = 500000;
        config._decrypt._blockSizeMax = 16777215;
        config._decrypt._blockSizeMin = 1;
        config._decrypt._blockSizeStep = 16;
        config._decrypt._blockAddressAlignment = 0;
        config._decrypt._destBuff = 0;
        config._decrypt._destBuffLength = 0;
        config._decrypt._inPlace = 1;
        config._enableVirtualLivePoint = 1;
        config._maxConsecutiveRedirections = 10;
    }
};

struct SmoothStreamingProtocolDownload : public ConfigAndUri {
    SmoothStreamingProtocolDownload() {
        config._protocolType = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
        config._sessionType = ABR_SESSION_TYPE_DOWNLOAD;
        config._maximumMemoryPoolSize = memoryPoolSize;
        config._maxDeliveryPerHandleData = 500000;
        config._decrypt._blockSizeMax = 65536;
        config._decrypt._blockSizeMin = 16;
        config._decrypt._blockSizeStep = 16;
        config._decrypt._blockAddressAlignment = 1;
        config._decrypt._destBuff = 0;
        config._decrypt._destBuffLength = 0;
        config._decrypt._inPlace = 1;
        config._maxConsecutiveRedirections = 10;
    }
};

abr::porting::vector<ConfigAndUri> getConfigsAndUris(int contentType = NORMAL_HTTP_CONTENT) {
    abr::porting::vector<ConfigAndUri> configsAndUris;


    switch (contentType) {
        case SHORT_FILE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.ptr");
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("128/test.m3u8")("256/test.m3u8")("512/test.m3u8")("1000/test.m3u8")("2000/test.m3u8");
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("file://TestSource/test.mpd");
            configsAndUris.push_back(playbackConfig);

            // No master playlist
            playbackConfig.uri = porting::string("file://TestSource/1000/test.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/latest.ptr");
            playbackConfig.config._ptsBurstAdaptationMs = 0;
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/latest.ptr");
            playbackConfig.config._ptsBurstAdaptationMs = 2000;
            configsAndUris.push_back(playbackConfig);

            // TODO use live point guards and ptsBurstAdaptationMs in M3U8 getTuneDistanceFromLive calculation - then test it here
            
            playbackConfig.config._ptsBurstAdaptationMs = 0;
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_M3U8 : {
            NDSProtocolPlayback playbackConfig;
            
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_M3U8_REDIRECTED: {
            NDSProtocolPlayback playbackConfig;
            
            // will really download from http://redirector.invalid/B/backtothefuture.m3u8
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("1000.m3u8")("1500.m3u8")("2000.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            // http://redirector.invalid/B will be redirected to http://redirector.invalid/A
            playbackConfig.subchannelUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
            
            playbackConfig = NDSProtocolPlayback();
            // file url, but rewritten so client thinks it is http
            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("128/test.m3u8")("256/test.m3u8")("512/test.m3u8")("1000/test.m3u8")("2000/test.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "file://TestSource/128/test.m3u8";
            playbackConfig.subchannelUriHighest = "file://TestSource/2000/test.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_REDIRECTED: {
            NDSProtocolPlayback playbackConfig;
            
            // will really download from http://redirector.invalid/B/backtothefuture.m3u8
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            // http://redirector.invalid/B will be redirected to http://redirector.invalid/A
            playbackConfig.subchannelUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            playbackConfig.tsUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000/00000003.ts";
            configsAndUris.push_back(playbackConfig);
            
            playbackConfig = NDSProtocolPlayback();
            // file url, but rewritten so client thinks it is http
            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "file://TestSource/128/test.m3u8";
            playbackConfig.subchannelUriHighest = "file://TestSource/2000/test.m3u8";
            playbackConfig.tsUriLowest = "file://TestSource/128/00000003.ts";
            configsAndUris.push_back(playbackConfig);
            
            playbackConfig = NDSProtocolPlayback();
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/latest.ptr");
            playbackConfig.tsUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000/00000005.ts";
            configsAndUris.push_back(playbackConfig);
        } break;
        case VOD_DASH_REDIRECTED : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.mpd");
            playbackConfig.tsUriLowest = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/1000/00000005.ts";
            configsAndUris.push_back(playbackConfig);
        } break;
        case SCRAMBLED_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            // Need to add some scrambled content here - for now just a fake scrambled asset
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefutureScrambled.m3u8");
            playbackConfig.isOddPolarity = true;
            configsAndUris.push_back(playbackConfig);
        } break;
        case MS_SMOOTH_STREAMING_CONTENT : {
            SmoothStreamingProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://172.19.64.21/DMS-1/DMS-1.ism/manifest");
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("http://172.20.113.16/pr/asset_pr_np/asset_pr_np.ism/Manifest");
            configsAndUris.push_back(playbackConfig);
        } break;
        case DOWNLOAD_CONTENT : {
            NDSProtocolDownload downloadConfig;

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT 
            downloadConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            configsAndUris.push_back(downloadConfig);
#endif

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
            SmoothStreamingProtocolDownload downloadConfig2;
            downloadConfig2.uri = porting::string("http://172.19.64.21/DMS-1/DMS-1.ism/manifest");
            configsAndUris.push_back(downloadConfig2);
#endif
        } break;
        case MS_SMOOTH_STREAMING_LIVE_CONTENT : {
            SmoothStreamingProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://172.19.64.21/Live/102/LiveSmoothStream.isml/manifest");
            configsAndUris.push_back(playbackConfig);
        } break;
        case DASH_ISOBMFF_VOD_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.config._protocolType = ABR_PROTOCOL_TYPE_ISOBMFF_FILE;
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/dash_iso/basevod.mpd");
            configsAndUris.push_back(playbackConfig);
        } break;
        case ONLY_FOR_HLS : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case FOUR_INSTANCES : {
            NDSProtocolPlayback playbackConfig;
            configsAndUris.push_back(playbackConfig); // uri is not used in FourSimultaneousInstances, so it is not set here.
        } break;
        case NOT_EXISTING_MANIFEST : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test_notExisting.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case VOD_WEBVTT : { // subtitles, no audio
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/testWebVTT/one_subtitle.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case VOD_MULTI_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/testMultiAudio/index.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case VOD_SUBTITLES_MULTI_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/testSubtitlesAndAudio/index.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case LONG_BURST : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.ptr");
            playbackConfig.config._ptsBurstAdaptationMs = 10000;
            configsAndUris.push_back(playbackConfig);
        } break;
        case ENCRYPT_FAKE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/encrypt.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("1000/encrypt.m3u8")("2000/encrypt.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case NORMAL_HTTP_CONTENT : // fallthrough
        default : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.ptr");
            playbackConfig.lastSegmentPositionMs = 6675000;
            playbackConfig.penultimateSegmentDurationMs = 5000;
            playbackConfig.seekPositions = porting::list_of<unsigned long>(0)(30000*5)(0)(60000*15)(0);
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.lastSegmentPositionMs = 6670000;
            playbackConfig.penultimateSegmentDurationMs = 4800;
            playbackConfig.seekPositions = porting::list_of<unsigned long>(0)(148800)(0)(895360)(0);
            configsAndUris.push_back(playbackConfig);

            // To test content with no master index file with only a single bit rate
            playbackConfig.uri = porting::string("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8");
            playbackConfig.lastSegmentPositionMs = 6670000;
            playbackConfig.penultimateSegmentDurationMs = 4800;
            playbackConfig.hasMasterIndexFile = false;
            playbackConfig.seekPositions = porting::list_of<unsigned long>(0)(30000*5)(0)(60000*15)(0);
            configsAndUris.push_back(playbackConfig);
        } break;
        
    }


    return configsAndUris;
}

} // namespace abr

#endif
