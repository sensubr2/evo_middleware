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
 * $Id: BitrateSelectionRequirements.cpp 8732 2014-03-11 14:29:17Z angavrie $
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "BitrateSelectionRequirements.h"

namespace abr {
namespace network_tests {

static const char masterPlaylistName[] = "http://unittest/master.m3u8";
static const char segmentNameBase[] = "http://unittest/";

///Controls the number of segments in each asset
static const int segmentNameCount = 6;
static const BitsPerSecond contentRates[] = { 1000000, 2000000, 5000000 };
static const int contentRateCount = sizeof(contentRates) / sizeof(contentRates[0]);

/**
 * Placeholder used in arrays to specify which rate is expected.
 * RateEnd is used as a cheap check on mismatch between contentRates and this enum though it doesn't catch everything.
 */
enum Rate { 
    Rate0 = 0, 
    Rate1 = 1, 
    Rate2 = 2,
    RateEnd = contentRateCount
};

/**
 * Build a media playlist URL from the parameters specified.
 *
 * The result is of the form [segmentNameBase][playlistPrefix]variant.m3u8?{contentDateRateAsB/s}.
 * Items in [] are optional.
 *
 * @param[in] contentRateIndex The index of the content rate which this media playlist is to describe
 * @param[in] playlistPrefix Can be 0, if not it will be used as the prefix for the playlist filename
 * @param[in] asAbsoluteUrl Indicates whether to generate absolute or relative URL
 */
porting::string buildMediaPlaylistUrl(const Rate contentRateIndex, const char *playlistPrefix, const bool asAbsoluteUrl) {
    porting::string full;
    if(asAbsoluteUrl) {
        full = segmentNameBase;
    }
    if(playlistPrefix) {
        full += playlistPrefix;
    }
    full += "variant.m3u8?";
    full += porting::lexical_cast<porting::string>(contentRates[contentRateIndex]);
    return full;
}

/**
 * Build a master playlist that references media given the (optional) playlistPrefix specified.
 * All media playlists are generated here as relative paths.
 */
porting::string buildMasterPlaylist(const char *playlistPrefix) {
    porting::string playlist("#EXTM3U\n");
    for(int x=0;x<contentRateCount;++x) {
        playlist += "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=";
        playlist += porting::lexical_cast<porting::string>(contentRates[x]);
        playlist += ",RESOLUTION=1280x720\n";
        playlist += buildMediaPlaylistUrl(static_cast<Rate>(x), playlistPrefix, false);
        playlist += "\n";
    }
    return playlist;
}

/** 
 * Build a relative segment URL from the parameters specified.
 * 
 * The result is in the form: {nameIndex}.segment?{contentRateAsB/s}
 *
 * @param[in] nameIndex becomes the filename.
 * @param[in] contentRate is appended as a query string
 */
porting::string buildMediaSegmentUrl(const int nameIndex, const BitsPerSecond contentRate) {
    porting::string url(segmentNameBase);
    url += porting::lexical_cast<porting::string>(nameIndex);
    url += ".segment?";
    url += porting::lexical_cast<porting::string>(contentRate);
    return url;
}

/**
 * Build a complete media playlist from the parameters specified.
 */
porting::string buildMediaPlaylist(const int baseSegmentIndex, const DurationMs targetDuration, const BitsPerSecond contentRate) {
    porting::string playlist;
    //assume integer duration
    const porting::string targetAsString(porting::lexical_cast<porting::string>(targetDuration / 1000));
    playlist += "#EXTM3U\n";
    playlist += "#EXT-X-TARGETDURATION:";
    playlist += targetAsString;
    playlist += "\n";
    playlist += "#EXT-X-MEDIA-SEQUENCE:0\n";
    for(int x=0;x<segmentNameCount;++x) {
        playlist += "#EXTINF:";
        playlist += targetAsString;
        playlist += ",\n";
        playlist += buildMediaSegmentUrl(x + baseSegmentIndex, contentRate);
        playlist += "\n";
    }
    playlist += "#EXT-X-ENDLIST\n";
    return playlist;
}

/**
 * This structure contains the expectations for a complete asset acquisition.
 */
struct AbrReq016Scenario3_1_Data {
    const DurationMs targetSegmentDuration; ///< Specifies the maximum (and indeed actual) duration of each segment.
    const BitsPerSecond observedTransferRate; ///< Specifies the observed transfer rate for the duration of the asset.
    const DurationMs additionalBurstSize; ///< Specifies the value of the burst size in the configuration.
    const Rate selectedRepresentation[segmentNameCount]; ///< Specifies which segments will be downloaded (in terms of expected content rate).
};

void AbrReq016Scenario3_1::SetUp() {
    //First setup the base.
    BufferReceiverNetworkInteractionTest::SetUp();
    using namespace abr::mocks;
    //Record expectations ... VOD always pulls the master then the variant ... the test itself will determine which representation / media.
    *m_testDownloaderType << 
        DownloadRate(GetParam()->observedTransferRate) <<
        ExpectationDetail(masterPlaylistName, Playlist) << buildMasterPlaylist(0);
}

void AbrReq016Scenario3_1::initialiseConfiguration(ABR_SESSION_CONFIG &config) {
    config._ptsBurstAdaptationMs = GetParam()->additionalBurstSize;
    //If the configuration sets a value of zero, assume it is to be disabled.
    if(config._ptsBurstAdaptationMs == 0) {
        config._ptsBurstAdaptationMs = ABR_DISABLE_BURST;
    }
}

TEST_P(AbrReq016Scenario3_1, initialTune) {
    //Regardless of available bandwidth, when tuning for the very first time the policy shall always:
    //1) select the lowest bitrate
    //2) not timeout
    using namespace abr::mocks;
    porting::vector<int> representations;
    bool representationSeen;
    static const int pieceCount = 4;
    bool hasBurst = false;
    //Finish recording expectations ... this will play the entire asset
    for(int x=0;x<segmentNameCount;++x) {
        representationSeen = false;
        for (porting::vector<int>::iterator it = representations.begin(); it != representations.end(); ++it) {
            if (*it == GetParam()->selectedRepresentation[x]) {
                representationSeen = true;
            }
        }
        if (!representationSeen) {
            //change of playlist so need to reload
            *m_testDownloaderType << ExpectationDetail(
                buildMediaPlaylistUrl(GetParam()->selectedRepresentation[x], 0, true).c_str(), Playlist) << 
                buildMediaPlaylist(0, GetParam()->targetSegmentDuration, contentRates[GetParam()->selectedRepresentation[x]]).c_str();
            representations.push_back(GetParam()->selectedRepresentation[x]);
        }
        *m_testDownloaderType << 
            ExpectationDetail(buildMediaSegmentUrl(x, contentRates[GetParam()->selectedRepresentation[x]]).c_str(), Segment);
        for(int y=0;y<pieceCount;++y) {
            *m_testDownloaderType << RepresentativeSegmentData(contentRates[GetParam()->selectedRepresentation[x]], GetParam()->targetSegmentDuration / pieceCount);
        }
        if(!hasBurst) {
            if((x + 1) * GetParam()->targetSegmentDuration > GetParam()->additionalBurstSize) {
                *m_testDownloaderType << DelivererBurstPoint(GetParam()->additionalBurstSize);
                hasBurst = true;
            }
        }
    }
    *m_testDownloaderType <<
        DownloadFromExpectations::End();

    if(HasFatalFailure()) return; // abort test if there is a fatal error setting up expectations

    EXPECT_TRUE(hasBurst) << "the deliverer was not started";

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string(masterPlaylistName), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    //The attained seek position will still be valid even after consumption has stopped so check it is as expected.
    EXPECT_EQ(0, m_bufferReceiver->getAttainedSeekPosition(clipping));
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}

static const DurationMs typicalHlsDefaultTargetDuration = 10000;
static const DurationMs shortestPossibleDuration = 2000;

const AbrReq016Scenario3_1_Data hlsDefaultNoBurstCases[] = {
    { typicalHlsDefaultTargetDuration, 1000000, 0, { Rate0, Rate0, Rate0, Rate0, Rate0, Rate0 }} ,
    { typicalHlsDefaultTargetDuration, 2500000, 0, { Rate0, Rate0, Rate1, Rate1, Rate1, Rate1 }} ,
    { typicalHlsDefaultTargetDuration, 5000000, 0, { Rate0, Rate1, Rate1, Rate2, Rate2, Rate2 }} ,
    { typicalHlsDefaultTargetDuration, 10000000, 0, { Rate0, Rate2, Rate2, Rate2, Rate2, Rate2 }}
};

// Burst expectations might look a bit strange, but they are actually OK: CQ1826712
const AbrReq016Scenario3_1_Data hlsDefaultBurstCases[] = {
    { typicalHlsDefaultTargetDuration, 2500000, 2000, { Rate0, Rate0, Rate1, Rate0, Rate1, Rate1 }} ,
    { typicalHlsDefaultTargetDuration, 10000000, 2000, { Rate0, Rate2, Rate2, Rate2, Rate2, Rate2 }}
};

const AbrReq016Scenario3_1_Data shortestDefaultNoBurstCases[] = {
    { shortestPossibleDuration, 2500000, 0, { Rate0, Rate0, Rate1, Rate1, Rate1, Rate1 }} ,
    { shortestPossibleDuration, 10000000, 0, { Rate0, Rate2, Rate2, Rate2, Rate2, Rate2 }}
};

const AbrReq016Scenario3_1_Data shortestDefaultBurstCases[] = {
    { shortestPossibleDuration, 2500000, 2000, { Rate0, Rate0, Rate1, Rate1, Rate1, Rate1 }} ,
    { shortestPossibleDuration, 10000000, 2000, { Rate0, Rate2, Rate2, Rate2, Rate2, Rate2 }}
};

///To here --------------------------

///Helper macro to instantiate tuning test cases; each item in x (an array) will be tested
#define INSTANTIATE_TUNE_CASE_P(x) INSTANTIATE_TEST_CASE_P(x, AbrReq016Scenario3_1, ::testing::Range(x##Cases, x##Cases + (sizeof(x##Cases) / sizeof(x##Cases[0]))))

INSTANTIATE_TUNE_CASE_P(hlsDefaultNoBurst);
INSTANTIATE_TUNE_CASE_P(hlsDefaultBurst);
INSTANTIATE_TUNE_CASE_P(shortestDefaultNoBurst);
INSTANTIATE_TUNE_CASE_P(shortestDefaultBurst);

//Only with tuple
#if GTEST_HAS_TR1_TUPLE

void AbrReq016Scenario3_2::initialiseConfiguration(ABR_SESSION_CONFIG &config) {
    //A limitation of the library today is that the burst size is set globally so this reflects that limitation.
    config._ptsBurstAdaptationMs = std::tr1::get<0>(GetParam())->additionalBurstSize;
    if(config._ptsBurstAdaptationMs == 0) {
        config._ptsBurstAdaptationMs = ABR_DISABLE_BURST;
    }
    config._afterChangeTuneTimeMs = std::tr1::get<2>(GetParam());
}

void AbrReq016Scenario3_2::recordExpectation(const AbrReq016Scenario3_1_Data *scenario, const bool isFirst) {
    using namespace abr::mocks;
    static const int pieceCount = 4;
    bool playlistSeen[contentRateCount];
    //As this is VOD content spanning the same range, each media playlist will only be acquired once.
    for(int x=0;x<contentRateCount;++x) {
        playlistSeen[x] = false;
    }
    //For the second asset, indicate that the channel must be changed.
    if(!isFirst) {
        *m_testDownloaderType << ExpectationDetail(masterPlaylistName, SetUrl);
    }
    //For ease of debugging, distinguish between the two assets in the playlist naming
    const char *playlistPrefix = isFirst ? "First_" : "Second_";
    const AbrReq016Scenario3_1_Data &data = *scenario;
    *m_testDownloaderType << DownloadRate(data.observedTransferRate) << ExpectationDetail(masterPlaylistName, Playlist) << buildMasterPlaylist(playlistPrefix);
    int lastRepresentation = -1;
    bool hasBurst = false;
    //Finish recording expectations ... this will play the entire asset
    for(int x=0;x<segmentNameCount;++x) {
        if(lastRepresentation != data.selectedRepresentation[x]) {
            //change of playlist so need to reload if not previously seen
            if(!playlistSeen[data.selectedRepresentation[x]]) {
                *m_testDownloaderType << 
                    ExpectationDetail(buildMediaPlaylistUrl(data.selectedRepresentation[x], playlistPrefix, true).c_str(), Playlist) << 
                    buildMediaPlaylist(m_baseSegmentIndex, data.targetSegmentDuration, contentRates[data.selectedRepresentation[x]]).c_str();
                playlistSeen[data.selectedRepresentation[x]] = true;
            }
            lastRepresentation = data.selectedRepresentation[x];
        }
        *m_testDownloaderType << 
            ExpectationDetail(buildMediaSegmentUrl(x + m_baseSegmentIndex, contentRates[data.selectedRepresentation[x]]).c_str(), Segment);
        for(int y=0;y<pieceCount;++y) {
            *m_testDownloaderType << RepresentativeSegmentData(contentRates[data.selectedRepresentation[x]], data.targetSegmentDuration / pieceCount);
        }
        if(!hasBurst) {
            if((x + 1) * data.targetSegmentDuration > data.additionalBurstSize) {
                *m_testDownloaderType << DelivererBurstPoint(data.additionalBurstSize);
                hasBurst = true;
            }
        }
    }
    m_baseSegmentIndex.value() += segmentNameCount;
    EXPECT_TRUE(hasBurst) << "the deliverer was not started";
}

void AbrReq016Scenario3_2::executeThisThenThatTest() {
    using namespace abr::mocks;
    //First asset ...
    recordExpectation(std::tr1::get<0>(GetParam()), true);
    //Second asset
    recordExpectation(std::tr1::get<1>(GetParam()), false);
    //End
    *m_testDownloaderType <<
        DownloadFromExpectations::End();

    if(HasFatalFailure()) {
        return; // abort test if there is a fatal error setting up expectations
    }

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    m_bufferReceiver->setChannel(abr::porting::string(masterPlaylistName), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
}

TEST_P(AbrReq016Scenario3_2_InitialTuneMode, sameRates) {
    //Regardless of available bandwidth, when tuning for the very first time the policy shall always:
    //1) select the lowest bitrate
    //2) not timeout
    executeThisThenThatTest();
}

//Helper to instantiate parameterised channel change tests
#define INSTANTIATE_CHANNEL_CHANGE_CASE_P(fixture, sourceScenarios) \
                    INSTANTIATE_TEST_CASE_P( \
                    channelChange, \
                    fixture, \
                    sourceScenarios \
                    )

//Helper to specify first, second asset along with target channel change config
#define FIRST_THEN_SECOND(first, second, target) std::tr1::make_tuple(first, second, static_cast<long>(target))
//Helper to play the same asset twice
#define WITH_ITSELF(x, target) FIRST_THEN_SECOND(x, x, target)

//Check all cases where bandwidth remains constant
INSTANTIATE_CHANNEL_CHANGE_CASE_P(AbrReq016Scenario3_2_InitialTuneMode, ::testing::Values(
    WITH_ITSELF(hlsDefaultNoBurstCases + 0, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE), 
    WITH_ITSELF(hlsDefaultNoBurstCases + 1, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE),
    WITH_ITSELF(hlsDefaultNoBurstCases + 2, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE),
    WITH_ITSELF(hlsDefaultNoBurstCases + 3, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE),
    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 1, shortestDefaultNoBurstCases + 0, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE), 
    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, shortestDefaultNoBurstCases + 1, ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE)
    ));

static const AbrReq016Scenario3_1_Data hlsStayAtTopRate[] = {
    { typicalHlsDefaultTargetDuration, 10000000, 0, { Rate2, Rate2, Rate2, Rate2, Rate2, Rate2 } } ,
    { typicalHlsDefaultTargetDuration, 5000000, 0, { Rate2, Rate1, Rate1, Rate2, Rate2, Rate2 } }
};

static const AbrReq016Scenario3_1_Data hlsLowestForOneThenRestAtTopRate[] = {
    { typicalHlsDefaultTargetDuration, 10000000, 0, { Rate0, Rate2, Rate2, Rate2, Rate2, Rate2 } } ,
    { typicalHlsDefaultTargetDuration, 5000000, 0, { Rate0, Rate1, Rate2, Rate2, Rate2, Rate1 } }
};

static const AbrReq016Scenario3_1_Data hlsMidForOneThenRestAtTopRate[] = {
    { typicalHlsDefaultTargetDuration, 10000000, 0, { Rate1, Rate2, Rate2, Rate2, Rate2, Rate2 } } ,
    { typicalHlsDefaultTargetDuration, 5000000, 0, { Rate1, Rate1, Rate2, Rate2, Rate2, Rate1 } }
};

TEST_P(AbrReq016Scenario3_2_TargetChannelChangeMode, tests) {
    //Use observed bandwidth to try to select the best available rate given buffer level and ongoing conditions
    executeThisThenThatTest();
}

INSTANTIATE_CHANNEL_CHANGE_CASE_P(AbrReq016Scenario3_2_TargetChannelChangeMode, ::testing::Values(
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, hlsStayAtTopRate + 0, 10000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, hlsMidForOneThenRestAtTopRate + 0, 3000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, hlsLowestForOneThenRestAtTopRate + 0, 1000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 2, hlsStayAtTopRate + 0, 10000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 2, hlsMidForOneThenRestAtTopRate + 0, 5000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, hlsLowestForOneThenRestAtTopRate + 0, 1000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 2, hlsStayAtTopRate + 1, 10000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 2, hlsMidForOneThenRestAtTopRate + 1, 5000),
                                    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 2, hlsLowestForOneThenRestAtTopRate + 1, 1000)
                                    ));
/*
 * Disabled because library is broken: see ULive01813672.
 */
TEST_P(AbrReq016Scenario3_2_UsePreviousMode, DISABLED_tests) {
    //Regardless of available bandwidth, when tuning for the very first time the policy shall always:
    //1) select the previous bitrate
    executeThisThenThatTest();
}

INSTANTIATE_CHANNEL_CHANGE_CASE_P(AbrReq016Scenario3_2_UsePreviousMode, ::testing::Values(
    FIRST_THEN_SECOND(hlsDefaultNoBurstCases + 3, hlsStayAtTopRate + 0, ABR_AFTER_CHANGE_TUNE_TIME_USE_PREVIOUS_BITRATE)
    ));
    
#endif

} //namespace network_tests
} //namespace abr

#endif

