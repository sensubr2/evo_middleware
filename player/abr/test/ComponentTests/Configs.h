/*
 * Copyright (c) Synamedia. All rights reserved
 */


#ifndef CONFIGS_H
#define CONFIGS_H

#include "ABR.h"
#include "AbrCommon.h"

static const unsigned int memoryPoolSize = 8999936; // divisible by 16 & 188


#define TEST_DELAY_START 400 // set a delay start value in milliseconds here
#define TEST_REVIEW_BUFFER_EXPIRATION 15000

enum ContentConfigType
{
    NORMAL_HTTP_CONTENT,
    SHORT_FILE_CONTENT,
    LIVE_CONTENT,
    SCRAMBLED_CONTENT,
    MS_SMOOTH_STREAMING_CONTENT,
    MS_SMOOTH_STREAMING_LIVE_CONTENT,
    MS_SMOOTH_STREAMING_DOWNLOAD_CONTENT,
    DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT,
    DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT_DOWNLOAD,
    DASH_ISOBMFF_H265_DEMUX_VOD_CONTENT,
    DASH_ISOBMFF_VOD_CONTENT,
    ONLY_FOR_HLS,
    ONLY_FOR_HLS_CORRUPTED,
    LIVE_M3U8,
    LIVE_M3U8_REDIRECTED,
    LIVE_REDIRECTED,
    VOD_DASH_REDIRECTED,
    NOT_EXISTING_MANIFEST,
    VOD_WEBVTT,
    VOD_MULTI_AUDIO,
    VOD_SUBTITLES_MULTI_AUDIO,
    ENCRYPT_FAKE_CONTENT,
    IFRAME_CONTENT,
    IFRAME_CONTENT_REAL_ASSET,
    SHORT_FILE_DISCONTINUITY_CONTENT,
    AUDIO_DISCONTINUITY_CONTENT,
    MS_SMOOTH_STREAMING_CONTENT_MULTIPLE_BITRATES_WITH_TUNE_TIME,
    MS_SMOOTH_STREAMING_CONTENT_MULTIPLE_BITRATES_WITH_8S_FRAGMENTS,
    ENCRYPTED_CONTENT,
    NRT_CONTENT,
    INCORRECT_FILE_TYPE,
    VOD_IN_AND_OUT_OF_BAND_AUDIO,
    CHANGE_MASTER_IDENTICAL_URL,
    CHANGE_MASTER_IDENTICAL_CONTENT,
    CHANGE_MASTER_SUBCHANNEL_DELETED,
    CHANGE_MASTER_MULTI_AUDIO
};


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
    porting::string newBase;
    porting::string newToken;
    bool urlBaseChangeOnPlaylist;

    ABR_HTTP_API_TYPE httpType;

    ConfigAndUri() {
        memset(&config, 0, sizeof(config));
        config._strategyType = ABR_STRATEGY_SELFISH;
        lastSegmentPositionMs = 0;
        penultimateSegmentDurationMs = 0;
        hasMasterIndexFile = true;
        isOddPolarity = false;
        hasSeparateSubchannelManifests = false;
        httpType = ABR_HTTP_ASYNC_TYPE;
        urlBaseChangeOnPlaylist = false;
        newBase = "";
        newToken = "";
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
        config._maximumAudioMemoryPoolSize = memoryPoolSize / 4;
        config._maximumSubtitleMemoryPoolSize = memoryPoolSize / 8;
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


abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType = NORMAL_HTTP_CONTENT, ABR_HTTP_API_TYPE type = ABR_HTTP_ASYNC_TYPE);

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ABR_HTTP_API_TYPE type = ABR_HTTP_ASYNC_TYPE);

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ContentConfigType contentType3, ABR_HTTP_API_TYPE type = ABR_HTTP_ASYNC_TYPE);

abr::porting::vector<ConfigAndUri> getConfigsAndUris(ContentConfigType contentType1, ContentConfigType contentType2, ContentConfigType contentType3, ContentConfigType contentType4, ABR_HTTP_API_TYPE type = ABR_HTTP_ASYNC_TYPE);

} // namespace abr

#endif
