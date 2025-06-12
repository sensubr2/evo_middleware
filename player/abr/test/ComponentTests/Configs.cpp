/*
 * Copyright (c) Synamedia. All rights reserved
 */


#include "ComponentTests.h"

namespace abr {

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ContentConfigType contentType3, ContentConfigType contentType4, ABR_HTTP_API_TYPE type) {
    abr::porting::vector<ConfigAndUri> totalConfigsAndUris = getConfigsAndUris(contentType1, type);
    abr::porting::vector<ConfigAndUri> configsAndUris2     = getConfigsAndUris(contentType2, type);
    abr::porting::vector<ConfigAndUri> configsAndUris3     = getConfigsAndUris(contentType3, type);
    abr::porting::vector<ConfigAndUri> configsAndUris4     = getConfigsAndUris(contentType4, type);
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris2.begin(), configsAndUris2.end());
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris3.begin(), configsAndUris3.end());
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris4.begin(), configsAndUris4.end());

    return totalConfigsAndUris;
}

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ContentConfigType contentType3, ABR_HTTP_API_TYPE type) {
    abr::porting::vector<ConfigAndUri> totalConfigsAndUris = getConfigsAndUris(contentType1, type);
    abr::porting::vector<ConfigAndUri> configsAndUris2     = getConfigsAndUris(contentType2, type);
    abr::porting::vector<ConfigAndUri> configsAndUris3     = getConfigsAndUris(contentType3, type);
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris2.begin(), configsAndUris2.end());
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris3.begin(), configsAndUris3.end());

    return totalConfigsAndUris;
}

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ABR_HTTP_API_TYPE type) {
    abr::porting::vector<ConfigAndUri> totalConfigsAndUris = getConfigsAndUris(contentType1, type);
    abr::porting::vector<ConfigAndUri> configsAndUris2 = getConfigsAndUris(contentType2, type);
    totalConfigsAndUris.insert(totalConfigsAndUris.end(), configsAndUris2.begin(), configsAndUris2.end());

    return totalConfigsAndUris;
}

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType, ABR_HTTP_API_TYPE type) {
    abr::porting::vector<ConfigAndUri> configsAndUris;

    switch (contentType) {
        case SHORT_FILE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("128/test.m3u8")("256/test.m3u8")("512/test.m3u8")("1000/test.m3u8")("2000/test.m3u8");
            configsAndUris.push_back(playbackConfig);

            // No master playlist
            playbackConfig.uri = porting::string("file://TestSource/1000/test.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            /// @TODO use live point guards and ptsBurstAdaptationMs in M3U8 getTuneDistanceFromLive calculation - then test it here

            playbackConfig.config._ptsBurstAdaptationMs = 0;
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_M3U8 : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case LIVE_M3U8_REDIRECTED: {
            NDSProtocolPlayback playbackConfig;

            // will really download from http://redirector.invalid/B/backtothefuture.m3u8
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("1000.m3u8")("1500.m3u8")("2000.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            // http://redirector.invalid/B will be redirected to http://redirector.invalid/A
            playbackConfig.subchannelUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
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
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            // http://redirector.invalid/B will be redirected to http://redirector.invalid/A
            playbackConfig.subchannelUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            playbackConfig.tsUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000/00000003.ts";
            configsAndUris.push_back(playbackConfig);

            playbackConfig = NDSProtocolPlayback();

            // file url, but rewritten so client thinks it is http
            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "file://TestSource/128/test.m3u8";
            playbackConfig.subchannelUriHighest = "file://TestSource/2000/test.m3u8";
            playbackConfig.tsUriLowest = "file://TestSource/128/00000003.ts";
            configsAndUris.push_back(playbackConfig);
        } break;
        case VOD_DASH_REDIRECTED : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.mpd");
            playbackConfig.tsUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000/00000005.ts";
            configsAndUris.push_back(playbackConfig);
        } break;
        case SCRAMBLED_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            // Need to add some scrambled content here - for now just a fake scrambled asset
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefutureScrambled.m3u8");
            playbackConfig.isOddPolarity = true;
            configsAndUris.push_back(playbackConfig);
        } break;
        case DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT_DOWNLOAD :
        case DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT : {
            NDSProtocolPlayback playbackConfig;
            // try to limit the amount of content that is downloaded at once, since the entire asset is not on hex
            playbackConfig.config._maximumMemoryPoolSize = 2999728;
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/dash_iso/basevod.mpd");

            // The only difference for the DOWNLOAD test is the session type
            if (DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT_DOWNLOAD == contentType) {
                playbackConfig.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;
            }
            configsAndUris.push_back(playbackConfig);
        } break;
        case DASH_ISOBMFF_H265_DEMUX_VOD_CONTENT : {
            NDSProtocolPlayback playbackConfig;
            // try to limit the amount of content that is downloaded at once, since the entire asset is not on hex
            playbackConfig.config._maximumMemoryPoolSize = 2999728;
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/dash_iso/HEVC/HeatCelticsGame7_AC_HEVC_DASH_2s_seg_1280x720_5000kbps.mpd");
            configsAndUris.push_back(playbackConfig);
        } break;
        case DASH_ISOBMFF_VOD_CONTENT:
        {
            NDSProtocolPlayback playbackConfig;
            // try to limit the amount of content that is downloaded at once, since the entire asset is not on hex
            playbackConfig.config._maximumMemoryPoolSize = 2999728;
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/dash_iso/basevod-short-invlaid-duration.mpd");
            configsAndUris.push_back(playbackConfig);
        } break;
        case ONLY_FOR_HLS : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("file://TestSource/extmap.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case ONLY_FOR_HLS_CORRUPTED : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/cannot_parse.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case NOT_EXISTING_MANIFEST : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test_notExisting.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case VOD_WEBVTT : { // subtitles, no audio
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testWebVTT/one_subtitle.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case VOD_MULTI_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testMultiAudio/index.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case VOD_SUBTITLES_MULTI_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testSubtitlesAndAudio/index.m3u8");
            configsAndUris.push_back(playbackConfig);

        } break;
        case ENCRYPT_FAKE_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/encrypt.m3u8");
            playbackConfig.mediaPlaylists = porting::list_of<porting::string>("1000/encrypt.m3u8")("2000/encrypt.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case IFRAME_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/IFramesContent/latest.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case IFRAME_CONTENT_REAL_ASSET : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/dashif/dash/vod/qualcomm/MultiRes.mpd");
            configsAndUris.push_back(playbackConfig);

            playbackConfig.uri = porting::string("file://TestSource/IFramesContent/latest.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case ENCRYPTED_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/encrypted/manifest.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case SHORT_FILE_DISCONTINUITY_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/discontinuity.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case AUDIO_DISCONTINUITY_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testMultiAudio/indexWithDiscontinuity.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case NRT_CONTENT : {
            NDSProtocolPlayback playbackConfig;
            playbackConfig.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;
            playbackConfig.config._enableVirtualLivePoint = 0;

            playbackConfig.config._ptsBurstAdaptationMs = 0;
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.hasSeparateSubchannelManifests = true;
            playbackConfig.subchannelUriLowest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1000.m3u8";
            playbackConfig.subchannelUriOther.insert("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/1500.m3u8");
            playbackConfig.subchannelUriHighest = "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";
            configsAndUris.push_back(playbackConfig);
        } break;
        case INCORRECT_FILE_TYPE : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/assets/5min_mpeg1video_ac3_S202_1000000.mp4");
            configsAndUris.push_back(playbackConfig);
        } break;
        case VOD_IN_AND_OUT_OF_BAND_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/in_and_out_of_band_audio/in_and_out_of_band.m3u8");
            configsAndUris.push_back(playbackConfig);
        } break;
        case CHANGE_MASTER_IDENTICAL_URL : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.newBase = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams");
            playbackConfig.newToken = porting::string("");
            playbackConfig.urlBaseChangeOnPlaylist = true;

            configsAndUris.push_back(playbackConfig);
        } break;
        case CHANGE_MASTER_IDENTICAL_CONTENT : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.newBase = porting::string("file://TestSource2");
            playbackConfig.newToken = porting::string("");

            configsAndUris.push_back(playbackConfig);
        } break;
        case CHANGE_MASTER_SUBCHANNEL_DELETED : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("file://TestSource/test.m3u8");
            playbackConfig.newBase = porting::string("file://TestSource/lowestSubchannelRemoved");
            playbackConfig.newToken = porting::string("");

            configsAndUris.push_back(playbackConfig);
        } break;
        case CHANGE_MASTER_MULTI_AUDIO : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testMultiAudio/index.m3u8");
            playbackConfig.newBase = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams");
            playbackConfig.newToken = porting::string("");

            configsAndUris.push_back(playbackConfig);
        } break;
        case NORMAL_HTTP_CONTENT : // fallthrough
        default : {
            NDSProtocolPlayback playbackConfig;

            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8");
            playbackConfig.lastSegmentPositionMs = 6670000;
            playbackConfig.penultimateSegmentDurationMs = 4800;
            playbackConfig.seekPositions = porting::list_of<unsigned long>(0)(148800)(0)(895360)(0);
            configsAndUris.push_back(playbackConfig);

            // To test content with no master index file with only a single bit rate
            playbackConfig.uri = porting::string("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/2000.m3u8");
            playbackConfig.lastSegmentPositionMs = 6670000;
            playbackConfig.penultimateSegmentDurationMs = 4800;
            playbackConfig.hasMasterIndexFile = false;
            playbackConfig.seekPositions = porting::list_of<unsigned long>(0)(30000*5)(0)(60000*15)(0);
            configsAndUris.push_back(playbackConfig);
        } break;

    }

    // Adjust Http type to match requested type
    // Note that not all combinations produce a valid config, eg Async HttpClient with SmoothStreaming is not supported
    for(abr::porting::vector<ConfigAndUri>::iterator config = configsAndUris.begin(); config != configsAndUris.end(); ++config) {
        config->httpType = type;
    }

    return configsAndUris;
}


} // namespace abr

