/*
 * Copyright (c) Synamedia. All rights reserved
 */


#include "GtestHelper.h"
#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "AsyncNetworkFacingBase.h"
#include "AsyncNetworkFacingTestHelper.h"
#include "HlsTestHelper.h"
#include "AsyncCallbackHelper.h"
#include "PCR.h"
#include "ContentActions.h"
#include "PandaSettings.h"

using namespace abr;
using namespace abr::test;
using namespace abr::DurationHelpers;

/**
 * Creates a RestoreSessionEvent for the test
 */
struct RestoreSession : public abr::test::EventMaker
{
    abr::test::AsyncNetworkFacingBase* const m_f;
    const BitsPerSecond m_restoredBitrate;

    RestoreSession(abr::test::AsyncNetworkFacingBase* const f, BitsPerSecond restoredBitrate)
        : m_f(f)
        , m_restoredBitrate(restoredBitrate)
    {}

    virtual void makeEvent(const EventGenerator& generator) const;
};

/**
 * Calls BandwidthPolicy::restoreSessionStatus when the event is triggered
 */
struct RestoreSessionEvent : public abr::test::Event
{
    abr::test::AsyncNetworkFacingBase* const m_f;
    const BitsPerSecond m_restoredBitrate;

    RestoreSessionEvent(abr::test::AsyncNetworkFacingBase* const f, BitsPerSecond restoredBitrate, AbsoluteTimeValue eventTime)
        : abr::test::Event(eventTime)
        , m_f(f)
        , m_restoredBitrate(restoredBitrate)
    {}

    virtual void operator()() {
        m_f->restoreSession(m_restoredBitrate);
    }
};

void RestoreSession::makeEvent(const EventGenerator& generator) const {
    porting::shared_ptr<RestoreSessionEvent> e(new RestoreSessionEvent(m_f, m_restoredBitrate, generator.getEventTime()));
    generator.setEvent(e);
}

/**
 * Version of ConfigStruct that enables Panda by default
 */
struct PandaConfigStruct : ConfigStruct {

    PandaConfigStruct(const int startBehaviour = 0) : ConfigStruct(startBehaviour) {

        PandaSettings settings;
        // These are the current default PANDA settings, if they ever change
        // the tests would break so they are hardcoded here to defend against changes
        settings._probeBandwidth = 700000;
        settings._probeConvergenceRate = 0.7f;
        settings._smoothingConvergenceRate = 0.4f;
        settings._upshiftSafetyMargin = 0.1f;
        settings._bufferConvergenceRate = 0.3f;
        TestSetPandaSettings(abr::PANDA_APPLY_ALL, settings);
        config._cappedBufferLevelMs = 25000;
        config._selection._transitionPoints._maxBufferMs = 25000;
        config._strategyType = ABR_STRATEGY_COOPERATIVE;

        config._decrypt._blockSizeMax = 752000;
        config._decrypt._blockSizeMin = 752;
        config._decrypt._blockSizeStep = 752;
    }

    ~PandaConfigStruct() {
        TestSetPandaSettings(abr::PANDA_APPLY_VOD, PandaSettings::getDefaultVod());
        TestSetPandaSettings(abr::PANDA_APPLY_LIVE, PandaSettings::getDefaultLive());
    }
};

/**
 * Version of PandaConfigStruct that supports target channel change time and session restore
 */
struct PandaWithTargetTuneTimeConfigStruct : PandaConfigStruct {

    PandaWithTargetTuneTimeConfigStruct(const int startBehaviour = 0) : PandaConfigStruct(startBehaviour) {
        config._selection._tune._targetDeadlineMs = 2000;
        config._selection._seek._targetDeadlineMs = 2000;
        config._selection._underflow._targetDeadlineMs = 2000;
    }

    ~PandaWithTargetTuneTimeConfigStruct() {
    }
};

typedef AsyncNetworkFacingTemplate<ConfigStruct> AsyncNetworkFacingDefault;
typedef AsyncNetworkFacingTemplate<PandaConfigStruct> AsyncNetworkFacingPanda;
typedef AsyncNetworkFacingTemplate<PandaWithTargetTuneTimeConfigStruct> AsyncNetworkFacingPandaWithTargetTuneTime;

typedef ::testing::Types<ConfigStruct, PandaConfigStruct, PandaWithTargetTuneTimeConfigStruct> ConfigTypes;
TYPED_TEST_CASE(AsyncNetworkFacingTemplate, ConfigTypes);
TYPED_TEST_CASE(AsyncNetworkFacingTemplate_startFromFirst, ConfigTypes);

abr_uint64_t TsPacketRemainder(abr_uint64_t value) {
    return value % iso13818_1::TS_PACKET_SIZE;
}

/**
 * Simple class to record the maximum level seen for each entry used for statistics
 * Allows checking that entries get set, but not necessarily set to the right value at the right time
 */
class StatisticsAccumulator
{
    mutable ABR_FEEDBACK_DETAIL m_max_details;
public:
    StatisticsAccumulator() {
        memset(&m_max_details, 0, sizeof(ABR_FEEDBACK_DETAIL));
    }

    const ABR_FEEDBACK_DETAIL& maxDetails() const { return m_max_details; }

    void operator()(ABR_FEEDBACK_DETAIL& feedback) const {
        m_max_details._acquiredByteCount = porting::max(m_max_details._acquiredByteCount, feedback._acquiredByteCount);
        m_max_details._attainedPlaybackSpeed = porting::max(m_max_details._attainedPlaybackSpeed, feedback._attainedPlaybackSpeed);
        m_max_details._bufferDuration = porting::max(m_max_details._bufferDuration, feedback._bufferDuration);
        m_max_details._bufferFullnessPercentage = porting::max(m_max_details._bufferFullnessPercentage, feedback._bufferFullnessPercentage);
        m_max_details._bufferLevelBytes = porting::max(m_max_details._bufferLevelBytes, feedback._bufferLevelBytes);
        m_max_details._decoderChunkBitrate = porting::max(m_max_details._decoderChunkBitrate, feedback._decoderChunkBitrate);
        m_max_details._decoderChunkNo = porting::max(m_max_details._decoderChunkNo, feedback._decoderChunkNo);
        m_max_details._decoderChunkObservedBitrate = porting::max(m_max_details._decoderChunkObservedBitrate, feedback._decoderChunkObservedBitrate);
        m_max_details._decoderChunkSize = porting::max(m_max_details._decoderChunkSize, feedback._decoderChunkSize);
        m_max_details._downloadedChunkBitrate = porting::max(m_max_details._downloadedChunkBitrate, feedback._downloadedChunkBitrate);
        m_max_details._downloadedChunkNo = porting::max(m_max_details._downloadedChunkNo, feedback._downloadedChunkNo);
        m_max_details._downloadedChunkObservedBitrate = porting::max(m_max_details._downloadedChunkObservedBitrate, feedback._downloadedChunkObservedBitrate);
        m_max_details._downloadedChunkSize = porting::max(m_max_details._downloadedChunkSize, feedback._downloadedChunkSize);
        m_max_details._initialBufferingAmountMs = porting::max(m_max_details._initialBufferingAmountMs, feedback._initialBufferingAmountMs);
        m_max_details._observedBitrate = porting::max(m_max_details._observedBitrate, feedback._observedBitrate);
    }
};
/**
 * Validation class that checks PTS values jump backwards when a seek backwards is triggered
 * Assumes seek happens at expected time
 */
class PtsSeekValidator
{
    AbsoluteTimeValue m_expectSeekBackwardsAt;
    ABR_PTS_90_KHZ m_previousPts;
    AbsoluteTimeValue m_previousReceiveTime;
public:
    PtsSeekValidator(AbsoluteTimeValue expectSeekBackwardsAt)
        : m_expectSeekBackwardsAt(expectSeekBackwardsAt)
        , m_previousPts(ABR_PTS_90_KHZ_UNDEFINED)
        , m_previousReceiveTime(0)
    {}

    void operator()(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId, ABR_PTS_90_KHZ pts) {
        if (pts != ABR_PTS_90_KHZ_UNDEFINED) {
            if (now > m_expectSeekBackwardsAt - 100 && now < m_expectSeekBackwardsAt + 100) {
                // ignore values directly related to seek point
            } else {
                if (m_previousPts != ABR_PTS_90_KHZ_UNDEFINED) {
                    if (m_previousReceiveTime < m_expectSeekBackwardsAt && now > m_expectSeekBackwardsAt) {
                        EXPECT_LT(pts, m_previousPts);
                    } else {
                        EXPECT_GE(pts, m_previousPts);
                    }
                }

                m_previousPts = pts;
                m_previousReceiveTime = now;
            }
        }
    }
};

// Counts the number of video segments seen
class VideoChunkCounter
{
    int m_chunkCounter;
public:
    VideoChunkCounter()
        : m_chunkCounter(0)
    {}

    int value() const { return m_chunkCounter; }

    void operator()(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId, ABR_PTS_90_KHZ pts) {
        LOG_MESSAGE("see stream " + abr::to_string(type) + "seg id " + porting::lexical_cast<porting::string>(segmentId) + " pts is "
         + porting::lexical_cast<porting::string>(pts));
        if (pts != ABR_PTS_90_KHZ_UNDEFINED) {
            ++m_chunkCounter;
        }
    }
};

// Records if audio, video or subtitle version of a segment has been seen
// Assumes segments are synchronised by segment id across different content types
class AVChunkSync
{
    struct flavour {
        bool audio;
        bool video;
        bool subtitle;

        flavour() : audio(false), video(false), subtitle(false) {}
        flavour(bool video_, bool audio_, bool subtitle_) : audio(audio_), video(video_), subtitle(subtitle_) {}


        bool operator==(const flavour& other) const {
            return (audio == other.audio)
                && (video == other.video)
                && (subtitle == other.subtitle);
        }
        bool operator!=(const flavour& other) const {
            return !(*this == other);
        }
    };

    typedef std::map<abr_uint64_t, flavour> SegmentTracker;
    SegmentTracker m_segmentTracker;
public:
    AVChunkSync()
    {}

    void AllSegmentsHaveOnlyVideo() const {
        const flavour onlyVideo = flavour(true, false, false);
        for (SegmentTracker::const_iterator it = m_segmentTracker.begin(); it != m_segmentTracker.end(); ++it) {
            EXPECT_EQ(onlyVideo, it->second) << " Segment " << it->first << " not just video";
        }
    }
    void AllSegmentsHaveAudioAndVideo() const {
        const flavour audioAndVideo = flavour(true, true, false);
        for (SegmentTracker::const_iterator it = m_segmentTracker.begin(); it != m_segmentTracker.end(); ++it) {
            EXPECT_EQ(audioAndVideo, it->second) << " Segment " << it->first << " not synced";
        }
    }

    bool checkSegmentState(const abr_uint64_t segmentId, bool video, bool audio, bool subtitles) const {
        bool ok = false;
        SegmentTracker::const_iterator it = m_segmentTracker.find(segmentId);
        if (it != m_segmentTracker.end()) {
            ok = true;
            if (video && !(it->second.video)) {
                ok = false;
            }
            if (audio && !(it->second.audio)) {
                ok = false;
            }
            if (subtitles && !(it->second.subtitle)) {
                ok = false;
            }
        }
        return ok;
    }

    void operator()(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId, ABR_PTS_90_KHZ pts) {
        if (pts != ABR_PTS_90_KHZ_UNDEFINED) {
            if (m_segmentTracker.find(segmentId) == m_segmentTracker.end()) {
                m_segmentTracker[segmentId] = flavour();
            }
            switch (type) {
            case ABR_STREAM_VIDEO:
                ASSERT_FALSE(m_segmentTracker[segmentId].video);
                m_segmentTracker[segmentId].video = true;
                break;
            case ABR_STREAM_AUDIO:
                ASSERT_FALSE(m_segmentTracker[segmentId].audio);
                m_segmentTracker[segmentId].audio = true;
                break;
            case ABR_STREAM_SUBTITLE:
                ASSERT_FALSE(m_segmentTracker[segmentId].subtitle);
                m_segmentTracker[segmentId].subtitle = true;
                break;
            default:
                break;
            };
        }
    }
};

class DownloadedSegmentStatusValidator {
    ABR_STATUS m_expectedStatus;
    ABR_DOWNLOADED_SEGMENT_STATUS *m_expectedSegmentStatus;
public:
    DownloadedSegmentStatusValidator(ABR_STATUS expectedStatus, ABR_DOWNLOADED_SEGMENT_STATUS *expectedSegmentStatus)
        : m_expectedStatus(expectedStatus), m_expectedSegmentStatus(expectedSegmentStatus)
    {}

    RETRIEVAL_ERROR_ACTION operator()(const ABR_STATUS receivedStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *receivedSegmentStatus) {
        EXPECT_STREQ(m_expectedSegmentStatus->_segmentURL, receivedSegmentStatus->_segmentURL);
        EXPECT_STREQ(m_expectedSegmentStatus->_manifestUri, receivedSegmentStatus->_manifestUri);
        EXPECT_EQ(m_expectedSegmentStatus->_streamType, receivedSegmentStatus->_streamType);
        EXPECT_EQ(m_expectedSegmentStatus->_sequenceNumber, receivedSegmentStatus->_sequenceNumber);
        EXPECT_EQ(m_expectedSegmentStatus->_segmentDuration, receivedSegmentStatus->_segmentDuration);
        EXPECT_EQ(m_expectedSegmentStatus->_programDateTime, receivedSegmentStatus->_programDateTime);
        EXPECT_EQ(m_expectedSegmentStatus->_statusCode, receivedSegmentStatus->_statusCode);
        EXPECT_EQ(m_expectedSegmentStatus->_countOfRetriesSoFar, receivedSegmentStatus->_countOfRetriesSoFar);
        EXPECT_EQ(m_expectedSegmentStatus->_startByteOffset, receivedSegmentStatus->_startByteOffset);
        EXPECT_EQ(m_expectedSegmentStatus->_segmentSize, receivedSegmentStatus->_segmentSize);
        EXPECT_EQ(m_expectedSegmentStatus->_dateRangeInfo, receivedSegmentStatus->_dateRangeInfo);
        EXPECT_EQ(m_expectedSegmentStatus->_dateRangeCount, receivedSegmentStatus->_dateRangeCount);
        EXPECT_EQ(m_expectedSegmentStatus->_bitrate, receivedSegmentStatus->_bitrate);
        EXPECT_EQ(m_expectedSegmentStatus->_mediaSegment, receivedSegmentStatus->_mediaSegment);

        EXPECT_EQ(m_expectedStatus, receivedStatus);
        return ABR_RETRY;
    }
};

class DownloadedIndexingStatusValidator {
    ABR_STATUS m_expectedStatus;
    ABR_DOWNLOADED_INDEXING_STATUS *m_expectedIndexingStatus;
    unsigned int m_previousRetries;
public:
    DownloadedIndexingStatusValidator(ABR_STATUS expectedStatus, ABR_DOWNLOADED_INDEXING_STATUS *expectedIndexingStatus)
        : m_expectedStatus(expectedStatus), m_expectedIndexingStatus(expectedIndexingStatus), m_previousRetries(0)
    {}

    RETRIEVAL_ERROR_ACTION operator()(const ABR_STATUS receivedStatus, const ABR_DOWNLOADED_INDEXING_STATUS *receivedIndexingStatus) {
        EXPECT_EQ(m_expectedStatus, receivedStatus);
        EXPECT_STREQ(m_expectedIndexingStatus->_manifestUri, receivedIndexingStatus->_manifestUri);
        EXPECT_EQ(m_expectedIndexingStatus->_statusCode, receivedIndexingStatus->_statusCode);
        EXPECT_EQ(m_expectedIndexingStatus->_httpClientResponse, receivedIndexingStatus->_httpClientResponse);
        EXPECT_EQ(m_previousRetries, receivedIndexingStatus->_countOfRetriesSoFar);
        ++m_previousRetries;
        return receivedIndexingStatus->_countOfRetriesSoFar > 0 ? ABR_DONT_RETRY : ABR_RETRY;
    }
};

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

TEST_F(AsyncNetworkFacingDefault, ValidateIndexingErrorEx) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    ABR_DOWNLOADED_INDEXING_STATUS firstFailure;
    firstFailure._documentType = ABR_DOCUMENT_TYPE_MEDIA;
    strncpy(firstFailure._manifestUri, "http://test/live/audio/eng/playlist.m3u8", ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    firstFailure._countOfRetriesSoFar = 0;
    firstFailure._streamType = ABR_STREAM_VIDEO;
    firstFailure._statusCode = 502;
    firstFailure._httpClientResponse = -1;

    // Only one is needed, as the first one being called will update the status for the 2nd
    DownloadedIndexingStatusValidator failureValidator(ABR_STATUS_POINTER_NOT_FOUND, &firstFailure);

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    strncpy(firstFailure._manifestUri, generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);

    WebServer << DownloadRate(Kbps(1000));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // network is disabled, all new downloads return 502
    Expectation << At(10000) << DisableDownloads(502, WebServer);

    using namespace testing;
    Sequence mainSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // not part of main sequence, can be interleaved with download attempts
    EXPECT_CALL(MockCallback, handleIndexingRetrievalErrorEx(_, _))
        .WillRepeatedly(Invoke(&failureValidator, &DownloadedIndexingStatusValidator::operator()));

    this->SetTestAssetType(test::HLS);

    this->runTest();
}


/**
 * Proof of playback working, with and without PANDA
 */
TYPED_TEST(AsyncNetworkFacingTemplate, MultiAudioVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // start with english
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // change language to french
    Expectation << At(60000) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.back(), true);

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(videoSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/vid/"), 0, 0))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[1], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[1]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is expected at change of audio language
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(1);

    // Should not download first french audio segment
    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioSegmentUriPair(firstSegmentId, audioStreamBitrate, audioLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .Times(0);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/**
* Proof of subtitle playback working
*/
TYPED_TEST(AsyncNetworkFacingTemplate, MultiSubtitlesVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng")("fra");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // start with no subtitles, english audio
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, std::string(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // enable english subtitles
    Expectation << At(60000) << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(0), true);
    // switch to french subtitles
    // time of switch choosen to induce crash due to DE5233, by switching to new subtitles during download of current subtitles
    Expectation <<
        At((this->config._strategyType == ABR_STRATEGY_SELFISH) ? 86600 : 83110)
        << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(1), true);

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq, subtitleSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq, subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq, subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/vid/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/audio/"), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleBaseUri(subtitleLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleBaseUri(subtitleLanguages[1]).toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    // Should not download first english or french subtitle segment
    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleSegmentUriPair(firstSegmentId, subtitleLanguages[0]).absoluteUri.toString().c_str()), 0, 0))
        .Times(0);
    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleSegmentUriPair(firstSegmentId, subtitleLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .Times(0);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/**
 * Test that turning on subtitles works correctly when they are much larger than the video segments
 * At start we will seek into the content and download some video
 * Soon we enable subtitles and the video is near the end of the subtitle segment we download
 * We should download another subtitle segment quickly, not wait the entire duration of the subtitle segment
 */
TYPED_TEST(AsyncNetworkFacingTemplate, VODSubtitlesLargeDuration) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng")("fra");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 400;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> subtitleSegmentDuration = porting::list_of<DurationNanos>(Secs(300));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, true, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, subtitleSegmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Mbps(20));

    // start with no subtitles, english audio
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, std::string(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    Expectation << At(0) << SeekTo(2040000, ABR_POSITION_REVIEW_BUFFER_START);

    // enable english subtitles
    Expectation << At(9000) << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(0), true);
    // Stop after a minute
    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, subtitleSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/vid/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleBaseUri(subtitleLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good))
        .WillOnce(Return(Good))
        .WillRepeatedly(Return(Good));
    // Implies Times(AtLEast(2)) due to two WillOnce entries plus WillRepeatedly

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected until end of test
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/**
 * Same as VODSubtitlesLargeDuration, but subtitles are enabled during a segment download
 */
TYPED_TEST(AsyncNetworkFacingTemplate, VODSubtitlesLargeDurationSwitchDuringDownload) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng")("fra");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 400;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> subtitleSegmentDuration = porting::list_of<DurationNanos>(Secs(300));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, true, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, subtitleSegmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Mbps(20));

    // start with no subtitles, english audio
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, std::string(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    Expectation << At(0) << SeekTo(2040000, ABR_POSITION_REVIEW_BUFFER_START);

    // enable english subtitles
    Expectation << At(12500) << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(0), true);
    // Stop after a minute
    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, subtitleSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/vid/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleBaseUri(subtitleLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good))
        .WillOnce(Return(Good))
        .WillRepeatedly(Return(Good));
    // Implies Times(AtLEast(2)) due to two WillOnce entries plus WillRepeatedly

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected until end of test
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}


/**
 * DE6110
 * Changing subtitles, then changing audio must forget about any special subtitle catch logic
 * We kept some state, then managed to crash!
 */
TYPED_TEST(AsyncNetworkFacingTemplate, VODSubtitlesSwitchFollowedByAudioSwitch) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(350))(Kbps(500))(Kbps(1000))(Kbps(1500));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng")("fra");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 400;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(6));
    const BitsPerSecond audioStreamBitrate = Kbps(300);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, true, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Mbps(1));

    // start with no subtitles, english audio
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.at(0), false);
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, std::string(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    Expectation << At(0) << SeekTo(0, ABR_POSITION_START_POINT);

    // enable frech subtitles
    Expectation << At(9900) << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(1), true);
    // switch to audio language
    Expectation << At(10000) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.at(1), true);
    // Stop after 20 seconds
    Expectation << At(20000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq, subtitleSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/vid/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(subtitleSeq, audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[1], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getSubtitlePlaylistUri(subtitleLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleBaseUri(subtitleLanguages[1]).toString().c_str()), 0, 0))
        .InSequence(subtitleSeq)
        .WillOnce(Return(Good))
        .WillOnce(Return(Good))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[1]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good))
        .WillOnce(Return(Good))
        .WillRepeatedly(Return(Good));
    // Implies Times(AtLEast(2)) due to two WillOnce entries plus WillRepeatedly

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is expected when changing audio and at end of test
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(2);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, SeekingInVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // Seek back 30 seconds
    Expectation << At(30000) << SeekTo(-30000, ABR_POSITION_RELATIVE);
    // Should be around the start again
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 0, 1500);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    // validator checks that PTS values go backward after a seek backward
    PtsSeekValidator ptsValidator(30000);
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&ptsValidator, &PtsSeekValidator::operator()));;

    this->SetTestAssetType(test::HLS);

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    //Check statistics get updated during playback
    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    //_bufferFullnessPercentage is updated by AsyncBridgeBase so we can't test it here - where the simulator framework bypasses the bridge
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);
}

// Test for DE4289
// Desktop network unavailable 502 error, VOD does not advance position
TYPED_TEST(AsyncNetworkFacingTemplate, NetworkUnavailableVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, true, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(2500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // Want to trigger timeout during one segment download and then retryies see 502 error
    // replicates behaviour on Desktop
    // Want to drop to 0 bitrate here, but BandwidthPolicy doesn't trigger timeout because it doesn't think the lower bitrate will help.
    // possible issue with 32-bit DurationMs in timeout calculations?
    // network is going away, active downloads make no progress, forcing timeout
    Expectation << At(32000) << ChangeDownloadRateTo(Kbps(200), WebServer);
    // network is disabled, all new downloads return 502
    Expectation << At(32000) << DisableDownloads(502, WebServer);
    // network is disabled, but network bandwidth is restored so will be able to download
    Expectation << At(40000) << ChangeDownloadRateTo(Kbps(2500), WebServer);

    // all downloaded data should have been delivered, buffer is empty
    // should be stuck retrying segment 12
    Expectation << At(60000) << QueryPosition(ABR_POSITION_START_POINT, 55000, 2000);

    // position doesn't change while network is down
    Expectation << At(89000) << QueryPosition(ABR_POSITION_START_POINT, 55000, 2000);
    Expectation << At(90000) << EnableDownloads(WebServer);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    VideoChunkCounter counter;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&counter, &VideoChunkCounter::operator()));

    // no missing chunks during test, can not skip a chunk
    EXPECT_CALL(MockTest, missingChunkReceived(_, _, _)).Times(0);

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
 /*   EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);*/

    this->SetTestAssetType(test::HLS);

    this->runTest();

    // all 40 segments seen at deliverer
    EXPECT_EQ(numberOfSegments, static_cast<unsigned int>(counter.value()));
}


// Test for DE6528
// Desktop network unavailable 502 error, VOD does not advance position
// Desktop pauses the client
TYPED_TEST(AsyncNetworkFacingTemplate, NetworkUnavailableWithPauseVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(2500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // Want to trigger timeout during one segment download and then retryies see 502 error
    // replicates behaviour on Desktop
    // Want to drop to 0 bitrate here, but BandwidthPolicy doesn't trigger timeout because it doesn't think the lower bitrate will help.
    // possible issue with 32-bit DurationMs in timeout calculations?
    // network is going away, active downloads make no progress, forcing timeout
    Expectation << At(32000) << ChangeDownloadRateTo(Kbps(200), WebServer);
    // network is disabled, all new downloads return 502
    Expectation << At(32000) << DisableDownloads(502, WebServer);
    Expectation << At(40000) << Pause();
    // network is disabled, but network bandwidth is restored so will be able to download
    Expectation << At(40000) << ChangeDownloadRateTo(Kbps(2500), WebServer);

    // delivery is paused, so position should be frozen
    Expectation << At(60000) << QueryPosition(ABR_POSITION_START_POINT, 40000, 2000);

    // position doesn't change while network is down
    Expectation << At(89000) << QueryPosition(ABR_POSITION_START_POINT, 40000, 2000);
    Expectation << At(90000) << EnableDownloads(WebServer);
    Expectation << At(90000) << Resume();

    using namespace testing;
    Sequence mainSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    VideoChunkCounter counter;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&counter, &VideoChunkCounter::operator()));

    // no missing chunks during test, can not skip a chunk
    EXPECT_CALL(MockTest, missingChunkReceived(_, _, _)).Times(0);

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    /*   EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
           .Times(1);*/

    this->SetTestAssetType(test::HLS);

    this->runTest();

    // all 40 segments seen at deliverer
    // doubled because we have audio and video segments
    EXPECT_EQ(2*numberOfSegments, static_cast<unsigned int>(counter.value()));
}

// Test for DE5380
// Desktop network unavailable 502 error, Live gets confused in positioning mode
TYPED_TEST(AsyncNetworkFacingTemplate, NetworkUnavailableLive) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1000));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 27? seconds from start [25000, 29000]
    Expectation << At( 30000) << QueryPosition(ABR_POSITION_START_POINT, 27000, 2000);

    // network is disabled, all new downloads return 502
    Expectation << At( 90000) << DisableDownloads(502, WebServer);
    // network returns, recovers without issue
    Expectation << At(110000) << EnableDownloads(WebServer);
    // network goes away again
    Expectation << At(112500) << DisableDownloads(502, WebServer);
    // network returns, retune to live point
    Expectation << At(180000) << EnableDownloads(WebServer);

    // 210 seconds of playback, should be about 150? seconds from start [149000, 157000]
    // not sure fake delivery queue position tracking is working?
    Expectation << At(210000) << QueryPosition(ABR_POSITION_START_POINT, 153000, 4000);

    Expectation << At(220000) << StopAndFlush(MockCallback, true);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // extra refresh streams after network returns second time
    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    VideoChunkCounter counter;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&counter, &VideoChunkCounter::operator()));

    // no missing chunks during test, can not skip a chunk
    EXPECT_CALL(MockTest, missingChunkReceived(_, _, _)).Times(0);

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    /*   EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
           .Times(1);*/

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

// Desktop network unavailable 502 error, Live needs to avoid out of sync A/V because playlists are stale
TYPED_TEST(AsyncNetworkFacingTemplate, NetworkUnavailableLive_AVSync) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 27? seconds from start [25000, 29000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 27000, 2000);

    // 80.5 seconds is chosen as video segment download in progress
    // network is disabled, all new downloads return 502, all current downloads timeout
    Expectation << At((this->config._strategyType == ABR_STRATEGY_SELFISH) ? 83500 : 80500) << DisableDownloads(502, WebServer);
    Expectation << At((this->config._strategyType == ABR_STRATEGY_SELFISH) ? 83500 : 80500) << ChangeDownloadRateTo(0, WebServer);

    // network returns, retune to live point
    Expectation << At(180000) << EnableDownloads(WebServer);
    Expectation << At(180000) << ChangeDownloadRateTo(Kbps(1500), WebServer);

    Expectation << At(220000) << StopAndFlush(MockCallback, true);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // extra refresh streams after network returns
    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // no missing chunks during test, can not skip a chunk
    EXPECT_CALL(MockTest, missingChunkReceived(_, _, _)).Times(0);

    // Buffer underflow is expected as network is disabled
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // we expect each segment delivered to be synchronised by sequence number
    AVChunkSync avSyncCheck;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&avSyncCheck, &AVChunkSync::operator()));

    this->SetTestAssetType(test::HLS);

    this->runTest();

    // expect av sync to be maintained despite stale audio playlist after return of video
    avSyncCheck.AllSegmentsHaveAudioAndVideo();
}

// Desktop network unavailable 502 error, Live needs to avoid out of sync A/V because playlists are stale
TYPED_TEST(AsyncNetworkFacingTemplate, NetworkUnavailableLive_AVSync2) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 6;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 27? seconds from start [25000, 29000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 27000, 2000);

    // 35 seconds is chosen as video segment download in progress
    // network is disabled, all new downloads return 502, all current downloads timeout
    Expectation << At(35000) << DisableDownloads(502, WebServer);
    Expectation << At(35000) << ChangeDownloadRateTo(0, WebServer);

    // wait long enough for segment to no longer appear in playlist
    // network returns, retune to live point
    Expectation << At(195000) << EnableDownloads(WebServer);
    Expectation << At(195000) << ChangeDownloadRateTo(Kbps(1500), WebServer);

    Expectation << At(220000) << StopAndFlush(MockCallback, true);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // extra refresh streams after network returns
    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    // no missing chunks during test, can not skip a chunk
    EXPECT_CALL(MockTest, missingChunkReceived(_, _, _)).Times(0);

    // Buffer underflow is expected as network is disabled
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // we expect each segment delivered to be synchronised by sequence number
    AVChunkSync avSyncCheck;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&avSyncCheck, &AVChunkSync::operator()));

    this->SetTestAssetType(test::HLS);

    this->runTest();

    // expect av sync to be maintained despite stale audio playlist after return of video
    avSyncCheck.AllSegmentsHaveAudioAndVideo();
}

// VOD. handleContentRetrievalErrorEx callback is not provided.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_VODnoExtendedCallback) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/BasicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(3, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    // Respond to the download requests with a 404
    // 1
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET)); // status is OBJECT_IS_NOT_AVAILABLE, so we don't send the un-extended callback

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // Carry on trying segments
    // 2
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/2.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/2.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // 3
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/3.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

// LIVE. handleContentRetrievalErrorEx callback is not provided.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_LiveNoExtendedCallback) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsLive(WebServer, generator,bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

   EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // After getting an ABR_RETRIEVAL_ERROR_CALLBACK_UNSET the original code is followed
    // The original code forces a retry of the same segment 38 (it will only try to load this segment twice)
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // We have replied to the sencond attempt to download this segment with another 404
    // So now the code will try the NEXT segment 39 - twice.
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/39.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/39.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // And try the NEXT segment 40 twice ...
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/40.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/40.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // And now it will try for the next segment 41 which is not in the playlist it downloaded above
    // so it will wait for a target duration before it will try reloading the playlist
    // Use this event to mark the test complete at this point
    // (we could continue, but would need to change the playlist generator to stop the live window moving for this test)
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

// LIVE HLS. The first segment at the live position is missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we do not stop and try the next segment, which is available.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_LiveWithExtendedCallbackRetry_oneMissingSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Make the first segment at live point missing
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsLive(WebServer, generator,bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(220, "38.ts"));
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(10250, "39.ts")); // 38 not available, host requests ABR_RETRY, we add 10 seconds delay
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(11199, "40.ts")); // no delay as 39 was downloaded successfully

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

   EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    // Trying to download the first segment. We get 404 and the handleContentRetrievalErrorEx callback returns ABR_RETRY.
    // We do not stop and try the next segment.
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/39.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Now we need to reload the playlist
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/40.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/41.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();

    EXPECT_TRUE(WebServer.checkDownloadTimings());
}

// LIVE HLS. The first segment at the live position is missing.
// handleContentRetrievalErrorEx is provided and returns ABR_DONT_RETRY, so we give up and stop.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_LiveWithExtendedCallbackDontRetry) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Make the first segment at live point missing
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsLive(WebServer, generator,bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

   EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    // Trying to download the first segment. Get 404.
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_DONT_RETRY));


    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_OBJECT_NOT_AVAILABLE))
        .Times(1)
        .InSequence(mainSeq);


    // We were told to not retry, so we give up and stop.

    // ContentDirector dispatches a graceful stop
    // FakeDeliveryQueue simulates the ingest of an empty SEGMENT_VIDEO_END at buffer offset 0
    // we get a notification that we have data in the buffer.
    // Signal test completion here (and tear down the test)
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA))
        .Times(1)
        .InSequence(mainSeq)
        .WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

// LIVE HLS. All segments in the playlist are missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we try all the segments in the playlist.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_LiveWithExtendedCallbackRetry_allSegmentsMissing) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Make the first segment at live point missing
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsLive(WebServer, generator,bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(220, "38.ts"));
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(10250, "39.ts")); // 38 not available, host requests ABR_RETRY, we add 10 seconds delay
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(20280, "40.ts")); // 39 not available, host requests ABR_RETRY, we add 10 seconds delay

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

   EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    // Trying to download the first segment. We get 404 and the handleContentRetrievalErrorEx callback returns ABR_RETRY.
    // We do not stop and try the next segment.
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/39.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/40.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_RETRY)));

    this->SetTestAssetType(test::HLS);
    this->runTest();

    EXPECT_TRUE(WebServer.checkDownloadTimings());
}


// LIVE. handleContentRetrievalErrorEx callback is not provided.
// @todo Live DASH manifest generation and DASH live point selection not supported very well, improve?
TEST_F(AsyncNetworkFacingDefault, DashMissingSegmentsDuringPositioning_LiveNoExtendedCallback) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 34;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(41, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // After getting an ABR_RETRIEVAL_ERROR_CALLBACK_UNSET the original code is followed

        // So now the code will try the NEXT segment 39.
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(41, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));

    // And now it will try for the next segment 42 which is not in the playlist it downloaded above
    // so it will wait for a target duration before it will try reloading the playlist
    // Use this event to mark the test complete at this point
    // (we could continue, but would need to change the playlist generator to stop the live window moving for this test)
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->runTest();
}

// LIVE Dash. The first segment at the live position is missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we do not stop and try the next segment, which is available.
TEST_F(AsyncNetworkFacingDefault, DashMissingSegmentsDuringPositioning_LiveWithExtendedCallbackRetry_oneMissingSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 34;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Make the first segment at live point missing
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(232, generator.getVideoSegmentUriPair(38, bitrateProfile[0]).relativeUri));
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(272, generator.getVideoSegmentUriPair(39, bitrateProfile[0]).relativeUri)); // 38 not available, host requests ABR_RETRY, unlike HLS we retry immediately
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(2432, generator.getVideoSegmentUriPair(40, bitrateProfile[0]).relativeUri)); // no delay as 39 was downloaded successfully

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Trying to download the first segment. We get 404 and the handleContentRetrievalErrorEx callback returns ABR_RETRY.
    // We do not stop and try the next segment.
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->runTest();

    EXPECT_TRUE(WebServer.checkDownloadTimings());
}

// LIVE Dash. The first segment at the live position is missing.
// handleContentRetrievalErrorEx is provided and returns ABR_DONT_RETRY, so we give up and stop.
TEST_F(AsyncNetworkFacingDefault, DashMissingSegmentsDuringPositioning_LiveWithExtendedCallbackDontRetry) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 34;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Make the first segment at live point missing
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Trying to download the first segment. Get 404.
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_DONT_RETRY));


    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_OBJECT_NOT_AVAILABLE))
        .Times(1)
        .InSequence(mainSeq);


    // We were told to not retry, so we give up and stop.

    // ContentDirector dispatches a graceful stop
    // FakeDeliveryQueue simulates the ingest of an empty SEGMENT_VIDEO_END at buffer offset 0
    // we get a notification that we have data in the buffer.
    // Signal test completion here (and tear down the test)
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA))
        .Times(1)
        .InSequence(mainSeq)
        .WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    this->runTest();
}

// LIVE Dash. All segments in the playlist are missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we try all the segments in the playlist.
TEST_F(AsyncNetworkFacingDefault, DashMissingSegmentsDuringPositioning_LiveWithExtendedCallbackRetry_allSegmentsMissing) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 34;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(41, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(232, generator.getVideoSegmentUriPair(38, bitrateProfile[0]).relativeUri));
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(272, generator.getVideoSegmentUriPair(39, bitrateProfile[0]).relativeUri)); // 38 not available, host requests ABR_RETRY, unlike HLS we retry immediately
    WebServer.addDownloadTimingExpectation(DownloadTimingExpectation(312, generator.getVideoSegmentUriPair(40, bitrateProfile[0]).relativeUri)); // 38 not available, host requests ABR_RETRY, unlike HLS we retry immediately

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Trying to download the first segment. We get 404 and the handleContentRetrievalErrorEx callback returns ABR_RETRY.
    // We do not stop and try the next segment.
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(38, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(39, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return(ABR_RETRY));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_RETRY)));

    this->runTest();

    EXPECT_TRUE(WebServer.checkDownloadTimings());
}

// VOD HLS. The first three segments are missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we do not stop and continue trying next segments.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_VodWithExtendedCallbackRetry_movingToNextSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/BasicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(3, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatus;
    strncpy(expectedSegmentStatus._segmentURL, generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    strncpy(expectedSegmentStatus._manifestUri, generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatus._streamType = ABR_STREAM_VIDEO;
    expectedSegmentStatus._sequenceNumber = 1;
    expectedSegmentStatus._segmentDuration = 10000;
    expectedSegmentStatus._programDateTime = 0; // the program date time is not set in the playlist
    expectedSegmentStatus._statusCode = 404;
    expectedSegmentStatus._countOfRetriesSoFar = 0;
    expectedSegmentStatus._startByteOffset = 0;
    expectedSegmentStatus._segmentSize = 250000;
    expectedSegmentStatus._dateRangeInfo = NULL;
    expectedSegmentStatus._dateRangeCount = 0;
    expectedSegmentStatus._bitrate = 200000;
    expectedSegmentStatus._mediaSegment = 1;

    // This validator will check the data in the ABR_DOWNLOADED_SEGMENT_STATUS structure and return ABR_RETRY
    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatus);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusSeg2 = expectedSegmentStatus;
    strncpy(expectedSegmentStatusSeg2._segmentURL, generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatusSeg2._sequenceNumber = 2;

    // This validator will check the data in the ABR_DOWNLOADED_SEGMENT_STATUS structure and return ABR_RETRY
    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator1Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusSeg2);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_, _))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator1Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(3, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}


// VOD Dash. The first three segments are missing.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY, so we do not stop and continue trying next segments.
TEST_F(AsyncNetworkFacingDefault, DashMissingSegmentsDuringPositioning_VodWithExtendedCallbackRetry_movingToNextSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/BasicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri);
    missingSegs.insert(generator.getVideoSegmentUriPair(3, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatus;
    strncpy(expectedSegmentStatus._segmentURL, generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    strncpy(expectedSegmentStatus._manifestUri, generator.getManifestUri().absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatus._streamType = ABR_STREAM_VIDEO;
    expectedSegmentStatus._sequenceNumber = 0; // dash sequence numbers always start at 0!
    expectedSegmentStatus._segmentDuration = 10000;
    expectedSegmentStatus._programDateTime = 0; // the program date time is not set in the playlist
    expectedSegmentStatus._statusCode = 404;
    expectedSegmentStatus._countOfRetriesSoFar = 0;
    expectedSegmentStatus._startByteOffset = 0;
    expectedSegmentStatus._segmentSize = 250000;
    expectedSegmentStatus._dateRangeInfo = NULL;
    expectedSegmentStatus._dateRangeCount = 0;
    expectedSegmentStatus._bitrate = 200000;
    expectedSegmentStatus._mediaSegment = 1;

    // This validator will check the data in the ABR_DOWNLOADED_SEGMENT_STATUS structure and return ABR_RETRY
    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatus);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusSeg2 = expectedSegmentStatus;
    strncpy(expectedSegmentStatusSeg2._segmentURL, generator.getVideoSegmentUriPair(2, bitrateProfile[0]).absoluteUri.toString().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatusSeg2._sequenceNumber = 1;

    // This validator will check the data in the ABR_DOWNLOADED_SEGMENT_STATUS structure and return ABR_RETRY
    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator1Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusSeg2);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator1Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoSegmentUriPair(3, bitrateProfile[0]).absoluteUri.toString()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->runTest();
}

// VOD HLS. Retry and don't move to the next segment so the count of retries can be tested.
// handleContentRetrievalErrorEx is provided and returns ABR_RETRY.
TEST_F(AsyncNetworkFacingDefault, MissingSegmentsDuringPositioning_VodWithExtendedCallbackRetry_notMovingToNextSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/BasicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(1, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    Expectation << At(175) << DisableDownloads(502, WebServer); // 502 error for 1.ts download


    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatus;
    strncpy(expectedSegmentStatus._segmentURL, "http://test/BasicVod/vid/200/1.ts", ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    strncpy(expectedSegmentStatus._manifestUri, "http://test/BasicVod/vid/200/playlist.m3u8", ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatus._streamType = ABR_STREAM_VIDEO;
    expectedSegmentStatus._sequenceNumber = 1;
    expectedSegmentStatus._segmentDuration = 10000;
    expectedSegmentStatus._programDateTime = 0; // the program date time is not set in the playlst
    expectedSegmentStatus._statusCode = 502;
    expectedSegmentStatus._countOfRetriesSoFar = 0;
    expectedSegmentStatus._startByteOffset = 0;
    expectedSegmentStatus._segmentSize = 250000;
    expectedSegmentStatus._dateRangeInfo = NULL;
    expectedSegmentStatus._dateRangeCount = 0;
    expectedSegmentStatus._bitrate = 200000;
    expectedSegmentStatus._mediaSegment = 1;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatus);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusRetry = expectedSegmentStatus;
    expectedSegmentStatusRetry._countOfRetriesSoFar = 1;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator1Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusRetry);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator1Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusRetry2 = expectedSegmentStatus;
    expectedSegmentStatusRetry2._countOfRetriesSoFar = 2;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator2Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusRetry2);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator2Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/BasicVod/vid/200/1.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

// LIVE. ensure no PTS discontinuities in a recording from LIVE stream when performing a seekToDate to the Live Point
TEST_F(AsyncNetworkFacingDefault, VerifySeamlessTCR_PTS) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    const iso13818_1::PCR firstAudioPtsValue = iso13818_1::PCR();
    const iso13818_1::PCR firstSubtitlePtsValue = iso13818_1::PCR();
    const DurationMs updatePlaylistDuration = 0;
    const AbsoluteTimeValue playlistStartDateEpochTime = 1545220800; // 19/12/2018 12:00

    bool firstAudioLanguageinVideoStream = false;
    setupWebServerForHlsLive(WebServer, generator,bitrateProfile, audioStreamBitrate, audioLanguages, firstAudioLanguageinVideoStream, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue, firstAudioPtsValue, firstSubtitlePtsValue, updatePlaylistDuration, playlistStartDateEpochTime);
    WebServer << DownloadRate(Kbps(1000));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // set up events to trigger from expectation actions
    Expectation << At(TRIGGER_BY_CALL) << StopAndFlush(MockCallback); // graceful stop
    Expectation << At(TRIGGER_BY_CALL) << SeekToDate((abr_uint64_t)(playlistStartDateEpochTime + (41*10)) * 1000); // 41 segments of 10s since start

    // the live retune behaviour resets the first segment flag
    // this breaks the validation of first chunk flag in delivery queue
    // turn it off to allow test to pass
    this->SetDeliveryQueueFirstChunkValidation(false);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    // Allow the last three segments to be downloaded as normal
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/38.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/39.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/40.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Next ABR should try reloading the playlist - but here we should fail
    // This should also trigger the graceful stop then seek to date set up above
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::doTriggerEvent), // graceful stop
                        InvokeWithoutArgs(this, &AsyncNetworkFacingBase::doTriggerEvent), // seek to date
                        Return(Bad)));

    // Now a playlist reload and refresh subchannels
    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));
    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/200/41.ts"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/**
 * Test for DE3426
 * Check we handle session restore where the default segment duration != actual segment duration
 * After first playlist load, we will switch to a lower bitrate as we have a better idea of real segment durations
 * Need to make sure right playlist is loaded and segments are downloaded
 */
TEST_F(AsyncNetworkFacingPandaWithTargetTuneTime, VODWithSessionRestore) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(420))(Kbps(600))(Kbps(900))(Kbps(1200))(Kbps(1500))(Kbps(2000))(Kbps(2750))(Kbps(3500))(Kbps(4500))(Kbps(8000))(Kbps(10000))(Kbps(12000))(Kbps(15000));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(4));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Mbps(1));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << RestoreSession(this, Mbps(20));
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    //Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[12]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/audio/"), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[9]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));


    // Stop as soon as a chunk is delivered - can only occur if HlsProtocol is in the right state to download segments
    // only video chunks should be used here, audio chunks are delivered first
    EXPECT_CALL(MockTest, chunkReceived(_, ABR_STREAM_VIDEO, _, _)).Times(1).InSequence(mainSeq);

    EXPECT_CALL(MockTest, chunkReceived(_, ABR_STREAM_VIDEO, _, _)).Times(AnyNumber()).InSequence(mainSeq).WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::HLS);

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    //Check statistics get updated during playback
    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
}

/**
 * Test for DE605 - before fixes this test timed out as positioning failed
 * and the protocol stopped processing
 */
TYPED_TEST(AsyncNetworkFacingTemplate, SeekingToEndInVODWithMissingVideoSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getVideoSegmentUriPair(40, bitrateProfile[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);
    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // Seek to last segment
    Expectation << At(20000) << SeekTo(0, ABR_POSITION_END_POINT);
    // Start a query for the position, it should be cancelled
    Expectation << At(20000) << QueryPosition(ABR_POSITION_END_POINT, 0, 1500);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->SetTestAssetType(test::HLS);

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    //Check statistics get updated during playback
    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);
}

/**
 * Test for DE605 - before fixes this test timed out as positioning failed
 * and the protocol stopped processing
 */
TYPED_TEST(AsyncNetworkFacingTemplate, SeekingToEndInVODWithMissingAudioSegment) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    std::set<porting::string> missingSegs;
    missingSegs.insert(generator.getAudioSegmentUriPair(40, audioStreamBitrate, audioLanguages[0]).absoluteUri);
    WebServer.setMissingSegments(missingSegs);
    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // Seek to last segment
    Expectation << At(20000) << SeekTo(0, ABR_POSITION_END_POINT);
    // Start a query for the position, it should be cancelled
    Expectation << At(20000) << QueryPosition(ABR_POSITION_END_POINT, 0, 1500);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->SetTestAssetType(test::HLS);

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    //Check statistics get updated during playback
    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);
}

/**
 * Test for DE590 / CSCuz92370 - seek while pause results with stuck in buffering
 *
 * If we are paused while downloading positioning playlists we need to continue with
 * segment downloads to allow positioning to complete.
 */
TYPED_TEST(AsyncNetworkFacingTemplate, SeekingWhilePaused) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 10;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    Expectation << At(1) << Pause();    // ensure we are paused before the first subchannel playlist is downloaded
    Expectation << At(2) << SeekTo(10000, ABR_POSITION_START_POINT);
    Expectation << At(3000) << Resume();

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/**
 * Test for DE5709 - Crash on unpause
 *
 * Failing to cancel pending playlist reloads can lead to surprising slot handling
 * Attempting to deliver the same slot twice triggers a crash, as the downloadable segment is empty
 * Test is tuned to trigger a crash before this DE was fixed
 */
TYPED_TEST(AsyncNetworkFacingTemplate, UnpausingWithDeferredPlaylistReloads) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/basicLive/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(350))(Kbps(500))(Kbps(1000))(Kbps(1500));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 300;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(4));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(20000000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    Expectation << At(2) << SeekTo(0, ABR_POSITION_REVIEW_BUFFER_START);
    // selfish strategy is at right buffer level to trigger this 3 seconds earlier
    const AbsoluteTimeValue offset = (this->config._strategyType == ABR_STRATEGY_SELFISH) ? 35000 : 39000;
    Expectation << At(offset + ((this->config._strategyType == ABR_STRATEGY_SELFISH) ? 1000 : 0)) << Pause();
    Expectation << At(offset + 1000) << Resume();
    Expectation << At(offset + 1900) << Pause();
    Expectation << At(offset + 2300) << Resume();
    Expectation << At(offset + 4000) << Pause();
    Expectation << At(offset + 5000) << Resume();

    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicLive/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected, until end of stream
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

#ifdef ABR_INTERNAL_DRM_HANDLING
// this test case is testing part of the external DRM handling
#else
/**
 * Helper class to check if a preprocess call has a particular CSM license
 * The functor will return true if we get an ABR_PREPROCESS_INFO structure with the CSM License
 */
class CsmLicenseMatcher
{
    porting::string m_matchingLicense;
public:
    CsmLicenseMatcher(const porting::string& license) : m_matchingLicense(license) {}

    const porting::string& getLicense() const { return m_matchingLicense; }

    bool operator()(const ABR_PREPROCESS_INFO *const preProcessInfo) const {
        bool matched = false;
        if(preProcessInfo != NULL) {
            if(preProcessInfo->drmMetadataEntriesCount > 0) {
                for(int i = 0; i < preProcessInfo->drmMetadataEntriesCount; ++i) {
                    if(strstr(preProcessInfo->drmMetadataEntries[i], "X-VGDRM-License:") != NULL) {
                        porting::string license(preProcessInfo->drmMetadataEntries[i] + strlen("X-VGDRM-License:"));
                        LOG_MILESTONE("Found CSM License in Preprocessing structure: " + license);
                        matched = (license == m_matchingLicense);
                    }
                }
            }
        }
        return matched;
    }

    bool operator()(const ABR_CHUNK_INFO *const chunkInfo) const {
        bool matched = false;
        if(chunkInfo != NULL) {
            matched = (*this)(&(chunkInfo->_info));
        }
        return matched;
    }
};

/**
 * Proof of license being passed from Http header to preprocess callback
 * Does not simulate case where download with license is cancelled
 */
TYPED_TEST(AsyncNetworkFacingTemplate, EncryptedVodWithCsmLicense) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    CsmLicenseMatcher matcher("TestLicense");
    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"), -1, HlsPlaylistGenerator::MultiFileAsset, matcher.getLicense());
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 5;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = 0;
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::EncryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(videoSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(0);

    // We expect to get lots of preProcessAsync calls
    EXPECT_CALL(MockCallback, preProcessAsync(_, _, _, _, _, _)).Times(AnyNumber());
    // We expect to get lots of handleStartOfChunk calls
    EXPECT_CALL(MockCallback, handleStartOfChunk(_)).Times(AnyNumber());
    // At least one call should include the license information
    EXPECT_CALL(MockCallback, handleStartOfChunk(Truly(matcher))).Times(AtLeast(1));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}
#endif // not ABR_INTERNAL_DRM_HANDLING

/**
 * Proof of playback working, with and without PANDA
 */
TYPED_TEST(AsyncNetworkFacingTemplate, EncryptedSingleFileVod) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"), -1, HlsPlaylistGenerator::SingleFileAsset);
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::EncryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    porting::string s = generator.getMasterPlaylistUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(videoSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), ResultOf(TsPacketRemainder, 0), ResultOf(TsPacketRemainder, 0)))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(0);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

/*
 * Simulates real-world VOD session, full playback
 * Disabled because it doesn't teach anything new, useful to test bitrate selection
 */
TYPED_TEST(AsyncNetworkFacingTemplate, DISABLED_FullAssetVODPlaybackWithNetworkChanges) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(120))(Kbps(620))(Kbps(1200))(Kbps(1800))(Kbps(3200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 1080;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // Test is playing 90 minute VOD session, increase test timeout
    this->SetTestTimeout(6000000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, 0, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Mbps(1.5));

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    Expectation << At(60000) << ChangeDownloadRateTo(Mbps(6), WebServer);
    Expectation << At(120000) << ChangeDownloadRateTo(Kbps(200), WebServer);
    Expectation << At(120000) << ChangeDownloadRateTo(Kbps(200), WebServer);
    Expectation << At(150000) << ChangeDownloadRateOver(10000, Kbps(2200), WebServer);
    Expectation << At(240000) << ChangeDownloadRateOver(60000, Kbps(900), WebServer);
    Expectation << At(600000) << ChangeDownloadRateOver(60000, Kbps(3000), WebServer);
    Expectation << At(1800000) << ChangeDownloadRateOver(60000, Kbps(3600), WebServer);
    Expectation << At(2400000) << ChangeDownloadRateOver(420000, Kbps(800), WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq, audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(0);

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

TEST_F(AsyncNetworkFacingDefault, DashSeekingInVOD) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // Seek back 30 seconds
    Expectation << At(30000) << SeekTo(-30000, ABR_POSITION_RELATIVE);
    // Should be around the start again
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 0, 1500);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    // validator checks that PTS values go backward after a seek backward
    PtsSeekValidator ptsValidator(30000);
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&ptsValidator, &PtsSeekValidator::operator()));

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);
}

TYPED_TEST(AsyncNetworkFacingTemplate, DashMultiSubtitlesVOD) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages = porting::list_of<porting::string>("eng")("fra");
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // start with no subtitles, english audio
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, std::string(), false);

    // enable english subtitles
    Expectation << At(60000) << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(0), true);
    // switch to french subtitles
    // time of switch choosen to induce crash due to DE5233, by switching to new subtitles during download of current subtitles
    Expectation <<
        At((this->config._strategyType == ABR_STRATEGY_SELFISH) ? 84000 : 82417)
        << SetStreamSelection(ABR_STREAM_SUBTITLE, subtitleLanguages.at(1), true);

    Expectation << At(100000) << ChangeDownloadRateTo(Mbps(3), WebServer);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    // Should not download first english or french subtitle segment
    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleSegmentUriPair(firstSegmentId, subtitleLanguages[0]).absoluteUri.toString().c_str()), 0, 0))
        .Times(0);
    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getSubtitleSegmentUriPair(firstSegmentId, subtitleLanguages[1]).absoluteUri.toString().c_str()), 0, 0))
        .Times(0);

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

TEST_F(AsyncNetworkFacingDefault, DashMissingVideoSegments) {
     // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    porting::string tmp[] = { "http://test/basicVod/video_600000/video_segment_2.m4s","http://test/basicVod/video_1800000/video_segment_2.m4s" };
    const std::set<porting::string> missingSegs(tmp, tmp + 2);
    WebServer.setMissingSegments(missingSegs);
    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, iso13818_1::PCR(), iso13818_1::PCR());

    WebServer << DownloadRate(Mbps(3));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/video_600000/video_segment_2.m4s"), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(notFound));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // we expect each segment delivered to be synchronised by sequence number
    AVChunkSync avSyncCheck;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&avSyncCheck, &AVChunkSync::operator()));

    EXPECT_CALL(MockCallback, handleStartOfChunk(IsNull())).Times(1);
    EXPECT_CALL(MockCallback, handleStartOfChunk(NotNull())).Times(AtLeast(1));

    this->runTest();

#ifdef ABR_DISCARD_AUDIO_ON_MISSING_VIDEO
    // if we discard audio on missing video then all delivered segments will be synchronised, both audio and video for each segment id
    avSyncCheck.AllSegmentsHaveAudioAndVideo();
#else
    // not discarding audio when video is missing, so segment 2 only has audio data
    EXPECT_TRUE(avSyncCheck.checkSegmentState(2, false, true, false));
#endif
}

TEST_F(AsyncNetworkFacingDefault, DashMissingInitSegment) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(600000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    porting::string tmp[] = { "http://test/basicVod/video_1800000/video_init.m4s" };
    const std::set<porting::string> missingSegs(tmp, tmp + 1);
    WebServer.setMissingSegments(missingSegs);
    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, iso13818_1::PCR(), iso13818_1::PCR());

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    WebServer << DownloadRate(Mbps(6));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
        .InSequence(sq);


    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/video_1800000/video_init.m4s"), 0, 0))
        .WillOnce(Return(notFound));

    this->runTest();
}

TEST_F(AsyncNetworkFacingDefault, DashSingleFileVOD) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    WebServer << Uri("http://test/basicVod/") << OnDiskContent("http://test/basicVod/", "TestData/dash-isobmff/singleFile/");

    WebServer << DownloadRate(Mbps(6));

    using namespace testing;
    Sequence sq;
    porting::string s = "http://test/basicVod/Dash_Out_Min.mpd";
    Expectation << At(0) << TuneTo(s);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    // IPDTH-17295 (82522 @ gerrit-chf01): The 'default' stream and subchannel selection would cause 'default' index (portion)
    // download before position and the stream and subchannel callbacks are made.
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    // Any more downloads post stream+subchannel selection (segments, that is)
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    VideoChunkCounter counter;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&counter, &VideoChunkCounter::operator()));

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);

    EXPECT_EQ(counter.value(), 59);
}

TEST_F(AsyncNetworkFacingDefault, DashSingleFileVODTimeoutDropToLowerRate) {
    // Test for DE744 - getting index segments for lower bitrate after timeout
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    WebServer << Uri("http://test/basicVod/") << OnDiskContent("http://test/basicVod/", "TestData/dash-isobmff/singleFile/");

    WebServer << DownloadRate(Mbps(6));
    Expectation << At(0) << RestoreSession(this, Mbps(6));
    Expectation << At(20000) << ChangeDownloadRateTo(Kbps(30), WebServer);
    Expectation << At(30000) << ChangeDownloadRateTo(Kbps(300), WebServer);

    using namespace testing;
    Sequence sq;
    porting::string s = "http://test/basicVod/Dash_Out_Min.mpd";
    Expectation << At(0) << TuneTo(s);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(sq)
        .WillOnce(Return(Good));

    // Since: Change#: The 'default' stream and subchannel selection would cause 'default' index (portion)
    // download before position and the stream and subchannel callbacks are made.
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    // Any more downloads post stream+subchannel selection (segments, that is)
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    VideoChunkCounter counter;
    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).WillRepeatedly(Invoke(&counter, &VideoChunkCounter::operator()));

    StatisticsAccumulator accumulator;
    EXPECT_CALL(MockCallback, handleStatistics(_)).WillRepeatedly(Invoke(&accumulator, &StatisticsAccumulator::operator()));

    this->runTest();

    EXPECT_GT(accumulator.maxDetails()._acquiredByteCount, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferDuration, 0u);
    EXPECT_GT(accumulator.maxDetails()._bufferLevelBytes, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkNo, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkObservedBitrate, 0u);
    EXPECT_GT(accumulator.maxDetails()._downloadedChunkSize, 0u);
    EXPECT_GT(accumulator.maxDetails()._observedBitrate, 0u);

    EXPECT_EQ(counter.value(), 59);
}

TEST_F(AsyncNetworkFacingDefault, DashTrickSpeed_Live) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // 5 seconds of playback, should be about 5 seconds from start
    Expectation << At(5000) << QueryPosition(ABR_POSITION_START_POINT, 5000, 3000);

    // Seek to 30 seconds from the start and switch into trick speed
    // This does not match the behaviour of the real STB, that will call AbrStop(ABR_STOP_MOSTLY) and AbrSetTrickSpeed() - this does a seek relative to the current position instead of a seek from the start point.
    // Should be good enough for the test though.
    Expectation << At(5000) << SeekTo(30000, ABR_POSITION_REVIEW_BUFFER_START, -3000);
    Expectation << At(6000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 30000, 1000);
    Expectation << At(7000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 30000, 1000); // pacing doesn't seem right here?
    Expectation << At(8000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 24000, 1000);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), _, _))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->runTest();

    // Now let's check that we saw an end of stream because we fell off the end of the buffer while in trick speed
    EXPECT_TRUE(reachedEndOfStream());
    // Should have accessed manifest 2 times - tune, when we fell off the end, & for timed reload (after DE3378 fix)
    EXPECT_GE(WebServer.getHitCount(generator.getManifestUri().absoluteUri), 2u);
}

// DE2436 - Incorrect relative position reporting in DASH Live during segment download
TEST_F(AsyncNetworkFacingDefault, DashTrickSpeed_Live_RelativePosition) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(5000) << SeekTo(30000, ABR_POSITION_REVIEW_BUFFER_START, 1000);
    Expectation << At(6000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 30000, 1000);

    Expectation << At(7000) << SeekTo(40000, ABR_POSITION_REVIEW_BUFFER_START, 1000);
    Expectation << At(8000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 30000, 1000); // if we don't start playing, we continue reporting latest achieved position.

    Expectation << At(9000) << SeekTo(20000, ABR_POSITION_REVIEW_BUFFER_START, -2000);
    Expectation << At(10000) << QueryPosition(ABR_POSITION_REVIEW_BUFFER_START, 25000, 2000); // we started trick speed and position got updated

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), _, _))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->runTest();
}

TEST_F(AsyncNetworkFacingDefault, DashTrickSpeed_VOD) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // 5 seconds of playback, should be about 5 seconds from start
    Expectation << At(5000) << QueryPosition(ABR_POSITION_START_POINT, 3000, 2000);
    // Seek to 30 seconds from the end and enter trick modes at 30x forward
    Expectation << At(5000) << SeekTo(-30000, ABR_POSITION_END_POINT, 30000);
    // Should be around the start again
    Expectation << At(5000) << QueryPosition(ABR_POSITION_END_POINT, -30000, 1500);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), _, _))
        .InSequence(sq)
        .WillOnce(Return(Good)); // Adding this expectation makes the test crash

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->runTest();

    // Now let's check that we saw an end of stream because we fell off the end of the buffer while in trick speed
    EXPECT_TRUE(reachedEndOfStream());
}

TEST_F(AsyncNetworkFacingPanda, DashTrickSpeed_VOD) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // 5 seconds of playback, should be about 5 seconds from start
    Expectation << At(5000) << QueryPosition(ABR_POSITION_START_POINT, 3000, 2000);
    // Seek to 30 seconds from the end and enter trick modes at 30x forward
    Expectation << At(5000) << SeekTo(-50000, ABR_POSITION_END_POINT, 4000);
    // Should be around the start again
    Expectation << At(5000) << QueryPosition(ABR_POSITION_END_POINT, -50000, 1500);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), _, _))
        .InSequence(sq)
        .WillOnce(Return(Good)); // Adding this expectation makes the test crash

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
        .InSequence(sq)
        .WillRepeatedly(Return(Good));

    // Buffer underflow is expected when we seek - due to flush
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    this->runTest();

    // Now let's check that we saw an end of stream because we fell off the end of the buffer while in trick speed
    EXPECT_TRUE(reachedEndOfStream());
}

TEST_F(AsyncNetworkFacingDefault, VODwithLatency) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800))(Kbps(2500))(Kbps(4000))(Kbps(6000))(Kbps(8000));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, firstPtsValue, firstPtsValue);

    WebServer << DownloadRate(2700000) << Latency(300);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // In both instances there should be no underflow.
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(0);

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

TEST_F(AsyncNetworkFacingPanda, VODwithLatencyPanda) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800))(Kbps(2500))(Kbps(4000))(Kbps(6000))(Kbps(8000));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, firstPtsValue, firstPtsValue);

    WebServer << DownloadRate(2700000) << Latency(300);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

    // Dispite the throughput being just above the 2.5mbps representation, due to the latency, panda will not attempt to fetch it
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/video_2500000"), 0, 0))
            .Times(0);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // In both instances there should be no underflow.
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(0);

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

/**
 * Sending ExGracefulStop event followed by ExSeekRequest while it's in StoppingState.
 * The ExSeekRequest event will be queued and only handled when it's in SeekableIdleState.
 */
TYPED_TEST(AsyncNetworkFacingTemplate, SeekingWhileInStoppingState) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800))(Kbps(2500))(Kbps(4000))(Kbps(6000))(Kbps(8000));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, firstPtsValue, firstPtsValue);

    WebServer << DownloadRate(2700000) << Latency(300);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    Expectation << At(9990) << QueryPosition(ABR_POSITION_START_POINT, 7500, 500); // got to 7.5 seconds from start after 10 seconds
    Expectation << At(10000) << SeekTo(0, ABR_POSITION_RELATIVE, 4000);

    Expectation << At(19990) << QueryPosition(ABR_POSITION_START_POINT, 45000, 1000); // 4x for 10 seconds + previous position = approx 45s
    // Seek while in stopping state before going to SeekableIdleState
    Expectation << At(20000) << StopAndFlush(MockCallback, false); // StoppingState and then SeekableIdleState
    Expectation << At(20001) << SeekTo(6000, ABR_POSITION_START_POINT, 2000);
    // next QueryPosition will be executed after it's gone to SeekableIdleState but the attained position is still 5000
    Expectation << At(20010) << QueryPosition(ABR_POSITION_START_POINT, 5000, 1000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

        // neither should attempt to download from the 2.5mbps representation
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/video_2500000"), 0, 0))
            .Times(0);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // In both instances there should be 1 underflow due to the flush.
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(1);

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, LatencyImpactTrickmodes_VOD) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800))(Kbps(2500))(Kbps(4000))(Kbps(6000))(Kbps(8000));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue, firstPtsValue, firstPtsValue);

    WebServer << DownloadRate(2700000) << Latency(300);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    Expectation << At(10000) << SeekTo(0, ABR_POSITION_RELATIVE, 4000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
            .InSequence(mainSeq, videoSeq, audioSeq)
            .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
            .Times(1)
            .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
            .InSequence(audioSeq);

        // neither should attempt to download from the 2.5mbps representation
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/video_2500000"), 0, 0))
            .Times(0);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), _, _))
            .InSequence(videoSeq)
            .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    // In both instances there should be 1 underflow due to the flush.
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
            .Times(1);

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

// redirection tests
// Has vod and a few live tests
// Has both DASH and HLS tests
// master playlist redirected - all subchannel playlists and segments come from new location
// redirection to same location - detect infinite loop
// more than max redirects - detect loop
// single subchannel playlist redirected - one playlist and segments come from new location, others from original (in live, change of bitrate resets position)
// single file redirect - not stored, other requests from original location

// Test for DE4323
// Redirected from playlist to webpage, broken document parsing
TYPED_TEST(AsyncNetworkFacingTemplate, HlsRedirectToRouterHelpLive) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/basicLive/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, true, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(Kbps(1500));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // next download will be redirected to html web page
    // redirection must be cleared before retrying download
    Expectation << At(30000) << DisableDownloads(302, WebServer);

    WebServer << make_pair(Uri("http://test/") / Uri("self_heal.html"), Uri("self_heal.html"))
        << StaticContent("<!DOCTYPE html>\n<html>\n<body><h1>Router problem fixed!</h1>\n</body>\n</html>");

    Expectation << At(60000) << QueryPosition(ABR_POSITION_START_POINT, 59000, 2000);

    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getVideoPlaylistUri(bitrateProfile[0]).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicLive/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/self_heal.html"), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    // notified at end of test as buffer is flushed
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    EXPECT_CALL(MockCallback, handleEndOfData()).WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TEST_F(AsyncNetworkFacingDefault, DashRedirectToRouterHelpVod) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/vod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);
    // next download will be redirected to html web page
    // redirection must be cleared before retrying download
    Expectation << At(30000) << DisableDownloads(302, WebServer);

    WebServer << make_pair(Uri("http://test/") / Uri("self_heal.html"), Uri("self_heal.html"))
        << StaticContent("<!DOCTYPE html>\n<html>\n<body><h1>Router problem fixed!</h1>\n</body>\n</html>");

    Expectation << At(60000) << QueryPosition(ABR_POSITION_START_POINT, 59000, 2000);

    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/vod/"), _, _))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/self_heal.html"), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);
    EXPECT_CALL(MockCallback,
            handleContentRetrievalErrorEx(ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE,
                                          Pointee(Field(&ABR_DOWNLOADED_SEGMENT_STATUS::_statusCode, 200)))).Times(1);

    EXPECT_CALL(MockCallback, handleEndOfData()).WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    this->runTest();
}

// Test for DE4323
// Redirected from playlist to webpage, broken document parsing
TEST_F(AsyncNetworkFacingDefault, DashRedirectToRouterHelpLive) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();
    this->SetTestTimeout(6000000);
    this->SetTestAssetType(test::DASH);

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    //  Added few more bandwidths as enhanced logic will retry on available bandwidth variants
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200))(Kbps(600))(Kbps(1100));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 20;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);
    setupWebServerForDashLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(Mbps(6));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // Retry logic for HTTP status 404 on live has been enhanced
    // Now ABR will not keep retrying if segment not found on available bandwidth variants
    // So there will be less retry as compare to previous retry logic
    // HTTP 302 error at 21th sec instead of 30th sec
    // next download will be redirected to html web page
    // redirection must be cleared before retrying download
    Expectation << At(21000) << DisableDownloads(302, WebServer);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    WebServer << make_pair(Uri("http://test/") / Uri("self_heal.html"), Uri("self_heal.html"))
        << StaticContent("<!DOCTYPE html>\n<html>\n<body><h1>Router problem fixed!</h1>\n</body>\n</html>");

    Expectation << At(60000) << QueryPosition(ABR_POSITION_START_POINT, 59000, 2000);

    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence sq;
    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(sq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(sq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/"), _, _))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/self_heal.html"), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);
    EXPECT_CALL(MockCallback,
            handleContentRetrievalErrorEx(ABR_STATUS_OBJECT_NOT_AVAILABLE,
                                          Pointee(Field(&ABR_DOWNLOADED_SEGMENT_STATUS::_statusCode, 404)))).Times(AnyNumber());
    EXPECT_CALL(MockCallback,
            handleContentRetrievalErrorEx(ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE,
                                          Pointee(Field(&ABR_DOWNLOADED_SEGMENT_STATUS::_statusCode, 200)))).Times(1);

    EXPECT_CALL(MockCallback, handleEndOfData()).WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, HlsMasterPlaylistRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - master playlist is redirected to real content, all other requests are not supported
    WebServer << Uri("http://redirector/main/")  / generator.getMasterPlaylistUri().relativeUri << RedirectTo(generator.getMasterPlaylistUri().absoluteUri);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // Initial request will be redirected
    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::HLS);

    this->runTest();
}


TYPED_TEST(AsyncNetworkFacingTemplate, DashMasterManifestRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - master playlist is redirected to real content, all other requests are not supported
    WebServer << (Uri("http://redirector/main/") / generator.getManifestUri().relativeUri) << RedirectTo(generator.getManifestUri().absoluteUri);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    // Initial request will be redirected
    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getManifestUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getManifestUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getManifestUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq)
        .WillOnce(Return());

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq)
        .WillOnce(Return());

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::DASH);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, HlsMasterPlaylistRedirectLoop) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - all requests result in infinite redirection loop main -> loop/1 -> loop/2 -> loop/3 -> loop/1 -> ...

    WebServer << Uri("http://redirector/main/") << RedirectTo(Uri("http://redirector/loop/1/"));

    WebServer << Uri("http://redirector/loop/1/") << RedirectTo(Uri("http://redirector/loop/2/"));
    WebServer << Uri("http://redirector/loop/2/") << RedirectTo(Uri("http://redirector/loop/3/"));
    WebServer << Uri("http://redirector/loop/3/") << RedirectTo(Uri("http://redirector/loop/1/"));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri);

    using namespace testing;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(Uri("http://redirector/loop/")), 0, 0))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(0);

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_MALFORMED_URI))
        .Times(AtLeast(1));

    EXPECT_CALL(MockCallback, handleIndexingRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, DashMasterPlaylistRedirectLoop) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - all requests result in infinite redirection loop main -> loop/1 -> loop/2 -> loop/3 -> loop/1 -> ...

    WebServer << Uri("http://redirector/main/") << RedirectTo(Uri("http://redirector/loop/1/"));

    WebServer << Uri("http://redirector/loop/1/") << RedirectTo(Uri("http://redirector/loop/2/"));
    WebServer << Uri("http://redirector/loop/2/") << RedirectTo(Uri("http://redirector/loop/3/"));
    WebServer << Uri("http://redirector/loop/3/") << RedirectTo(Uri("http://redirector/loop/1/"));

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getManifestUri().relativeUri);

    using namespace testing;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getManifestUri().relativeUri).toString().c_str()), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(Uri("http://redirector/loop/")), 0, 0))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(0);

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_MALFORMED_URI))
        .Times(AtLeast(1));

    EXPECT_CALL(MockCallback, handleIndexingRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::DASH);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, SubchannelPlaylistRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - master playlist is available in main target, subchannel playlists are redirected to real content

    WebServer << Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri << StaticContent(generator.makeMasterPlaylist(bitrateProfile, audioLanguages, subtitleLanguages, false));
    for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfile.begin(); bitrate != bitrateProfile.end(); ++bitrate) {
        WebServer << Uri("http://redirector/main/") / generator.getVideoPlaylistUri(*bitrate).relativeUri << RedirectTo(Uri("http://test/basicVod/") / generator.getVideoPlaylistUri(*bitrate).relativeUri);
    }
    for (porting::vector<porting::string>::const_iterator audio = audioLanguages.begin(); audio != audioLanguages.end(); ++audio) {
        WebServer << Uri("http://redirector/main/") / generator.getAudioPlaylistUri(*audio, false).relativeUri << RedirectTo(Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(*audio, false).relativeUri);
    }

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, SubchannelPlaylistRedirectLoop) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - master playlist is available in main target, subchannel playlists are redirected to real content
    // Video playlist redirects to a loop

    WebServer << Uri("http://redirector/loop/1/") << RedirectTo(Uri("http://redirector/loop/2/"));
    WebServer << Uri("http://redirector/loop/2/") << RedirectTo(Uri("http://redirector/loop/3/"));
    WebServer << Uri("http://redirector/loop/3/") << RedirectTo(Uri("http://redirector/loop/1/"));

    WebServer << Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri << StaticContent(generator.makeMasterPlaylist(bitrateProfile, audioLanguages, subtitleLanguages, false));
    for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfile.begin(); bitrate != bitrateProfile.end(); ++bitrate) {
        WebServer << Uri("http://redirector/main/") / generator.getVideoPlaylistUri(*bitrate).relativeUri << RedirectTo(Uri("http://redirector/loop/1/") / generator.getVideoPlaylistUri(*bitrate).relativeUri);
    }
    for (porting::vector<porting::string>::const_iterator audio = audioLanguages.begin(); audio != audioLanguages.end(); ++audio) {
        WebServer << Uri("http://redirector/main/") / generator.getAudioPlaylistUri(*audio, false).relativeUri << RedirectTo(Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(*audio, false).relativeUri);
    }

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);
    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(Uri("http://redirector/loop/")), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(0);

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_MALFORMED_URI))
        .Times(AtLeast(1));

    EXPECT_CALL(MockCallback, handleIndexingRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, LiveSubchannelPlaylistRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/basicLive/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(300))(Kbps(600));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    // CDN setup - master playlist is available in main target, subchannel playlists are redirected to real content

    WebServer << Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri << StaticContent(generator.makeMasterPlaylist(bitrateProfile, audioLanguages, subtitleLanguages, false));
    for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfile.begin(); bitrate != bitrateProfile.end(); ++bitrate) {
        WebServer << Uri("http://redirector/main/") / generator.getVideoPlaylistUri(*bitrate).relativeUri << RedirectTo(Uri("http://test/basicLive/") / generator.getVideoPlaylistUri(*bitrate).relativeUri);
    }
    for (porting::vector<porting::string>::const_iterator audio = audioLanguages.begin(); audio != audioLanguages.end(); ++audio) {
        WebServer << Uri("http://redirector/main/") / generator.getAudioPlaylistUri(*audio, false).relativeUri << RedirectTo(Uri("http://test/basicLive/") / generator.getAudioPlaylistUri(*audio, false).relativeUri);
    }

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    Expectation << At(60000) << StopAndFlush(MockCallback, true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicLive/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicLive/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicLive/"), 0, 0))
        .InSequence(videoSeq, audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://redirector/main/") / generator.getVideoPlaylistUri(bitrateProfile[1]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicLive/") / generator.getVideoPlaylistUri(bitrateProfile[1]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicLive/"), 0, 0))
        .InSequence(videoSeq, audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    // notified at end of test as buffer is flushed
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(1);

    EXPECT_CALL(MockCallback, handleEndOfData()).WillOnce(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete));


    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, HlsSegmentRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // CDN setup - one TS segment is redirected
    // Webserver uses first defined download so we need to do this before the setupWebServerForHlsVOD() call
    WebServer << generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).absoluteUri << RedirectTo(Uri("http://redirected/basicVod/")  / generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).relativeUri);
    WebServer << Uri("http://redirected/basicVod/") / generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).relativeUri << TsContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), bitrateProfile[0]), firstPtsValue.getBase());

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://test/basicVod/") / generator.getMasterPlaylistUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://redirected/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, HlsSegmentRedirectLoop) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // CDN setup - one TS segment is redirected
    // Webserver uses first defined download so we need to do this before the setupWebServerForHlsVOD() call
    WebServer << generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).absoluteUri << RedirectTo(Uri("http://redirector/loop/1/")  / generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).relativeUri);

    WebServer << Uri("http://redirector/loop/1/") << RedirectTo(Uri("http://redirector/loop/2/"));
    WebServer << Uri("http://redirector/loop/2/") << RedirectTo(Uri("http://redirector/loop/3/"));
    WebServer << Uri("http://redirector/loop/3/") << RedirectTo(Uri("http://redirector/loop/1/"));

    setupWebServerForHlsVOD(WebServer, generator, HlsPlaylistGenerator::UnencryptedAsset, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, segmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://test/basicVod/") / generator.getMasterPlaylistUri().relativeUri);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getMasterPlaylistUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getVideoPlaylistUri(bitrateProfile[0]).relativeUri).toString().c_str()), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(videoSeq, audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://redirector/loop/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_MALFORMED_URI))
        .Times(AtLeast(1));

    EXPECT_CALL(MockCallback, handleContentRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::HLS);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, DashSegmentRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600))(Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // CDN setup - one TS segment is redirected
    // Webserver uses first defined download so we need to do this before the setupWebServerForHlsVOD() call
    WebServer << generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).absoluteUri << RedirectTo(Uri("http://redirected/basicVod/")  / generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).relativeUri);
    WebServer << Uri("http://redirected/basicVod/") / generator.getVideoSegmentUriPair(firstSegmentId, bitrateProfile[0]).relativeUri << TsContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), bitrateProfile[0]), firstPtsValue.getBase());

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri);

    // Downloaded segment is not proper Bmff file. So we treat this download as failure.
    // Since there is no retry, ABR Client will wait for
    // user to seek or channel change. So there will not be any progress on position
    Expectation << At(5000) << QueryPosition(ABR_POSITION_START_POINT, 0, 2000);


    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq, audioSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq, videoSeq, audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://redirected/basicVod/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, handleContentRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::DASH);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, DashInitSegmentRedirected) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));// (Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // CDN setup - one Init segment is redirected
    // Webserver uses first defined download so we need to do this before the setupWebServerForHlsVOD() call
    WebServer << generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri << RedirectTo(Uri("http://redirected/basicVod/")  / generator.getInitUriPair("video_", "", bitrateProfile[0]).relativeUri);
    WebServer << Uri("http://redirected/basicVod/") / generator.getInitUriPair("video_", "", bitrateProfile[0]).relativeUri << IsoBmffInitContent(ABR_STREAM_VIDEO);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));


    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://redirected/basicVod/"), 0, 0))
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    this->SetTestAssetType(test::DASH);

    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate, DashInitSegmentRedirectLoop) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(600));// (Kbps(1800));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 15;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(5));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    // CDN setup - one Init segment is redirected
    // Webserver uses first defined download so we need to do this before the setupWebServerForHlsVOD() call
    WebServer << generator.getInitUriPair("video_", "", bitrateProfile[0]).absoluteUri << RedirectTo(Uri("http://redirector/loop/1/")  / generator.getInitUriPair("video_", "", bitrateProfile[0]).relativeUri);

    WebServer << Uri("http://redirector/loop/1/") << RedirectTo(Uri("http://redirector/loop/2/"));
    WebServer << Uri("http://redirector/loop/2/") << RedirectTo(Uri("http://redirector/loop/3/"));
    WebServer << Uri("http://redirector/loop/3/") << RedirectTo(Uri("http://redirector/loop/1/"));

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);

    WebServer << DownloadRate(1500000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);

    Expectation << At(0) << TuneTo(Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri);

    // 30 seconds of playback, should be about 30 seconds from start [27000, 31000]
    Expectation << At(30000) << QueryPosition(ABR_POSITION_START_POINT, 29000, 2000);

    using namespace testing;
    Sequence mainSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq((Uri("http://test/basicVod/") / generator.getManifestUri().relativeUri).toString().c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/basicVod/"), 0, 0))
        .InSequence(mainSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://redirector/loop/"), 0, 0))
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, chunkReceived(_, _, _, _)).Times(AnyNumber());

    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .Times(0);

    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_MALFORMED_URI))
        .Times(AtLeast(1));

    EXPECT_CALL(MockCallback, handleContentRetrievalError(_)).WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(ABR_DONT_RETRY)));

    this->SetTestAssetType(test::DASH);

    this->runTest();
}

// VOD with DASH. This test checks handleContentRetrievalErrorEx callback.
TEST_F(AsyncNetworkFacingDefault, DASH_MissingSegmentsDuringPositioning_VodWithExtendedCallback) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const DashPlaylistGenerator generator(ABR_ASSET_TYPE_VOD, Uri("http://test/basicVod/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(200));
    const porting::vector<porting::string> audioLanguages;
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    std::set<porting::string> missingSegs;
    missingSegs.insert("http://test/basicVod/video_200000/video_init.m4s");
    WebServer.setMissingSegments(missingSegs);

    setupWebServerForDashVOD(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, firstPtsValue);
    WebServer << DownloadRate(Kbps(1000));

    using namespace testing;
    Sequence mainSeq;

    porting::string s = generator.getManifestUri().absoluteUri.toString();
    Expectation << At(0) << TuneTo(generator.getManifestUri().absoluteUri);
    EXPECT_CALL(MockTest, expectedDownload(StrEq(s.c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(mainSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/basicVod/video_200000/video_init.m4s"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatus;
    strncpy(expectedSegmentStatus._segmentURL, "http://test/basicVod/video_200000/video_init.m4s", ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    strncpy(expectedSegmentStatus._manifestUri, "http://test/basicVod/Manifest.mpd", ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    expectedSegmentStatus._streamType = ABR_STREAM_VIDEO;
    expectedSegmentStatus._sequenceNumber = 0;
    expectedSegmentStatus._segmentDuration = 0;
    expectedSegmentStatus._programDateTime = 0; // the program date time is not set in the playlst
    expectedSegmentStatus._statusCode = 404;
    expectedSegmentStatus._countOfRetriesSoFar = 0;
    expectedSegmentStatus._startByteOffset = 0;
    expectedSegmentStatus._segmentSize = 0;
    expectedSegmentStatus._dateRangeInfo = NULL;
    expectedSegmentStatus._dateRangeCount = 0;
    expectedSegmentStatus._bitrate = 0;
    expectedSegmentStatus._mediaSegment = 0;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatus);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/basicVod/video_200000/video_init.m4s"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // First retry
    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusRetry = expectedSegmentStatus;
    expectedSegmentStatusRetry._countOfRetriesSoFar = 1;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator1Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusRetry);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator1Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/basicVod/video_200000/video_init.m4s"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // Second retry
    ABR_DOWNLOADED_SEGMENT_STATUS expectedSegmentStatusRetry2 = expectedSegmentStatus;
    expectedSegmentStatusRetry2._countOfRetriesSoFar = 2;

    DownloadedSegmentStatusValidator downloadedSegmentStatusValidator2Retry(ABR_STATUS_OBJECT_NOT_AVAILABLE, &expectedSegmentStatusRetry2);
    EXPECT_CALL(MockCallback, handleContentRetrievalErrorEx(_,_))
        .InSequence(mainSeq)
        .WillOnce(Invoke(&downloadedSegmentStatusValidator2Retry, &DownloadedSegmentStatusValidator::operator()));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/basicVod/video_200000/video_init.m4s"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate_startFromFirst, changeChannel_startFromFirstBitrate) {
    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(500))(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));;
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    WebServer << DownloadRate(6000000);

    // start with english
    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    // change language to french
    Expectation << At(10000) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.back(), true);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/500/playlist.m3u8"), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_,_))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/vid/500/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    // We go to the first bitrate after refresh streams
    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/500/playlist.m3u8"), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/audio/fra/playlist.m3u8"), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_,_,_))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[1]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/vid/500/"), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();
}

TYPED_TEST(AsyncNetworkFacingTemplate_startFromFirst, changeChannel_internalResyncStartsFromLowest) {

    // Templated tests mean these functions can't be found without 'this' qualification
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    // Set up overall test parameters for web server
    const HlsPlaylistGenerator generator(ABR_ASSET_TYPE_LIVE, Uri("http://test/live/"));
    const porting::vector<BitsPerSecond> bitrateProfile = porting::list_of<BitsPerSecond>(Kbps(500))(Kbps(200));
    const porting::vector<porting::string> audioLanguages = porting::list_of<porting::string>("eng")("fra");
    const porting::vector<porting::string> subtitleLanguages;
    const unsigned int firstSegmentId = 1;
    const unsigned int numberOfSegments = 40;
    const abr::porting::vector<DurationNanos> segmentDuration = porting::list_of<DurationNanos>(Secs(10));
    const abr::porting::vector<DurationNanos> audioSegmentDuration = porting::list_of<DurationNanos>(Ms(10005))(Ms(10005))(Ms(10005))(Ms(9985));;
    const BitsPerSecond audioStreamBitrate = Kbps(128);
    const iso13818_1::PCR firstPtsValue = iso13818_1::PCR().fromMilliseconds(1000);

    setupWebServerForHlsLive(WebServer, generator, bitrateProfile, audioStreamBitrate, audioLanguages, false, subtitleLanguages, firstSegmentId, numberOfSegments, segmentDuration, audioSegmentDuration, segmentDuration, false, firstPtsValue);

    // High bw as i want the netowrk problem to hit before playlists, should be less flakey if video downloads happen very quickly!
    WebServer << DownloadRate(20000000);

    Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, audioLanguages.front(), false);
    Expectation << At(0) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);

    Expectation << At(10000) << DisableDownloads(502, WebServer);
    // turn the network back on, should be empty buffer by now
    Expectation << At(45000) << EnableDownloads(WebServer);

    using namespace testing;
    Sequence mainSeq;
    Sequence videoSeq, audioSeq;

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getMasterPlaylistUri().absoluteUri.toString().c_str()), 0, 0))
        .InSequence(mainSeq, videoSeq, audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq, videoSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq("http://test/live/vid/500/playlist.m3u8"), 0, 0))
        .InSequence(videoSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StrEq(generator.getAudioPlaylistUri(audioLanguages[0], false).absoluteUri.toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillOnce(Return(Good));

    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .InSequence(audioSeq);

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/vid/500/"), 0, 0))
        .InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith(generator.getAudioBaseUri(audioLanguages[0]).toString().c_str()), 0, 0))
        .InSequence(audioSeq)
        .WillRepeatedly(Return(Good));

    // Post internal retune we'll start at the bottom representation this time.
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/vid/200"), 0, 0)).InSequence(videoSeq)
        .WillRepeatedly(Return(Good));

    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://test/live/vid"), 0, 0)).InSequence(videoSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::HLS);
    this->runTest();

}

// IPDTH-17295: VOD with DASH, This test checks for appropriate number of refreshStreams and refreshSubchannels
// callbacks when SetSourceUri() is invoked with a seek offset into a non-first period.
TEST_F(AsyncNetworkFacingDefault, DASH_TuneToNonFirstPeriod) {
    WebServerBase& WebServer = this->WebServer();
    EventExecutor& Expectation = this->Expectation();
    MockTestCallbacks& MockTest = this->MockTest();
    MockAbrCallbacks& MockCallback = this->MockCallback();

    WebServer << Uri("http://test/basicVod/") << OnDiskContent("http://test/basicVod/", "TestData/mpd/");
    WebServer << DownloadRate(Kbps(1000));

    using namespace testing;
    Sequence mainSeq;
    // TODO: add multi period support in DashPlaylistGenerator, right now using one of those MPDs BBB-ED sample MPDs
    // (used by other tests in DashProtocolTests.* suite).
    porting::string manifestUrl = "http://test/basicVod/test_MultiPeriodSeekDirectlyToSecondPeriodWithAudioFirstInMPD.mpd";

    // Two of the following (test) events simulate call to AsyncBridgeBase::setSource (and ultimately AbrSetSourceUri())
    // i.e. the ExSetUrl (content director) event followed closely by a seek().
    Expectation << At(0) << TuneTo(manifestUrl);
    // First period is 20s, seek(30s) to land on second period.
    Expectation << At(1) << SeekTo(30000, ABR_POSITION_REVIEW_BUFFER_START);

    // Manifest download
    EXPECT_CALL(MockTest, expectedDownload(StrEq(manifestUrl.c_str()), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(Return(Good));

    // One set of refreshSubchannels and refreshStreams callback
    EXPECT_CALL(MockCallback, refreshSubchannelsCallback(_, _, _))
        .Times(1)
        .InSequence(mainSeq);
    EXPECT_CALL(MockCallback, refreshStreamsCallback(_, _))
        .Times(1)
        .InSequence(mainSeq);

    // Stop test at first init segment download
    EXPECT_CALL(MockTest, expectedDownload(StartsWith("http://dash.akamaized.net/dash264/TestCases/5a/nomor/"), 0, 0))
        .InSequence(mainSeq)
        .WillOnce(DoAll(InvokeWithoutArgs(this, &AsyncNetworkFacingBase::markTestComplete), Return(Good)));

    this->SetTestAssetType(test::DASH);
    this->runTest();
}

#endif // ABR_ENABLE_DASH_MPD_SUPPORT

