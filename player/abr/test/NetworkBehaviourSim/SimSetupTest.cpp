/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "SimOptions.h"

#include "AsyncNetworkFacingBase.h"
#include "AsyncNetworkFacingTestHelper.h"
#include "HlsTestHelper.h"
#include "DashTestHelper.h"
#include "AsyncCallbackHelper.h"

extern void BufferUnderflow(ABR_STATUS status);
extern void StartOfAssetDownload(ABR_ASSET_INFO assetInfo);
extern void EndOfAssetDownload();
extern void ReviewBufferExpiry(DurationMs duration);

void ConfigOptions::setupTestNetwork(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation) {
    using namespace abr;
    using namespace abr::test;
    using namespace testing;

    if (m_options.webServerUsesChunkedTransfer) {
        WebServer.setServerConfigNoContentLength();
    }

    WebServer << DownloadRate(m_options.networkBandwidth) << Latency(m_options.networkLatency);

    WebServer << make_pair(Uri(m_options.baseUri) / Uri("self_heal.html"), Uri("self_heal.html"))
        << StaticContent("<!DOCTYPE html>\n<html>\n<body><h1>Router problem fixed!</h1>\n</body>\n</html>");
    
    for (porting::list<RateChange>::const_iterator it = m_options.networkBandwidthChanges.begin(); it != m_options.networkBandwidthChanges.end(); ++it) {
        if (it->isInstant()) {
            Expectation << At(it->activationTime) << ChangeDownloadRateTo(it->targetBandwidth, WebServer);
        } else {
            Expectation << At(it->activationTime) << ChangeDownloadRateOver(it->durationOfChange, it->targetBandwidth, WebServer);
        }
    }

    for (porting::list<WebServerOverride>::const_iterator it = m_options.webServerOverrideChanges.begin(); it != m_options.webServerOverrideChanges.end(); ++it) {
        if (it->statusCode > 0) {
            Expectation << At(it->activationTime) << DisableDownloads(it->statusCode, WebServer);
        } else {
            Expectation << At(it->activationTime) << EnableDownloads(WebServer);
        }
    }

    for (porting::list<LatencyChange>::const_iterator it = m_options.networkLatencyChanges.begin(); it != m_options.networkLatencyChanges.end(); ++it) {
        Expectation << At(it->activationTime) << ChangeNetworkLatencyTo(it->latency, WebServer);
    }
}

void ConfigOptions::setupTestAfterNetwork(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback) {
    using namespace abr;
    using namespace abr::test;
    using namespace testing;

    if (!m_options.audioLanguages.empty()) {
        Expectation << At(0) << SetStreamSelection(ABR_STREAM_AUDIO, m_options.audioLanguages.front(), false);
    }
    if (!m_options.subtitleLanguages.empty()) {
        Expectation << At(0) << SetStreamSelection(ABR_STREAM_SUBTITLE, m_options.subtitleLanguages.front(), false);
    }

    if (m_options.useRealLocalContent) {
        Uri baseUri(m_options.baseUri);
        WebServer << baseUri << OnDiskContent(baseUri, m_options.diskBaseDirectory);
        Expectation << At(m_options.timeOffset) << TuneTo(baseUri / m_options.diskManifestName);

        ON_CALL(MockTest, expectedDownload(StartsWith(baseUri), _, _))
            .WillByDefault(Return(Good));

        EXPECT_CALL(MockTest, expectedDownload(_, _, _)).Times(AnyNumber());
    } else {
        switch (m_options.contentType.value())
        {
        case HLS:
            setupHlsTest(WebServer, Expectation, MockTest, MockCallback);
            break;
        case DASH:
            setupDashTest(WebServer, Expectation, MockTest, MockCallback);
            break;
        default:
            ASSERT_FALSE(true) << " ContentType Not Supported ";
            break;
        };
    }

    Expectation << At(m_options.timeOffset) << SeekTo(m_options.tuneCommand.position, m_options.tuneCommand.mode);

    for (porting::list<QueryPositionCommand>::const_iterator it = m_options.queryPositionCommands.begin(); it != m_options.queryPositionCommands.end(); ++it) {
        Expectation << At(it->triggerTime) << QueryPosition(it->mode, it->expectedPosition, it->tolerance);
    }

    for (porting::list<SeekCommand>::const_iterator it = m_options.seekCommands.begin(); it != m_options.seekCommands.end(); ++it) {
        if (it->trickmodeChange) {
            // trick mode changes the meaning of position, it is instead the trick speed (1x, 2x, 4x, etc)
            if (it->position == 1) {
                // switch to normal playback - pause / resume
                Expectation << At(it->triggerTime) << Pause();
                Expectation << At(it->triggerTime) << Resume();
            } else {
                // switch to trick mode - stop / set trick speed
                Expectation << At(it->triggerTime) << StopAndFlush(MockCallback);
                // Normally, AbrStop() would trigger a synchronous stop and block the seek until it finishes
                // We can't do that here, as we are inside the event loop
                // Taking action on the same trigger time fails as the seek gets stored while in the stopping state
                // and is never restarted, this might be a bug, but should be impossible via the ABR API?
                Expectation << At(it->triggerTime + 1) << SeekTo(0, ABR_POSITION_RELATIVE, 1000 * static_cast<int>(it->position));
            }
        } else if (it->streamChange) {
            Expectation << At(it->triggerTime) << SetStreamSelection(
                (it->setAudioStream ? ABR_STREAM_AUDIO : ABR_STREAM_SUBTITLE), 
                it->language,
                true);
        } else if (it->deliveryChange) {
            if (it->setDeliveryPaused) {
                Expectation << At(it->triggerTime) << Pause();
            } else {
                Expectation << At(it->triggerTime) << Resume();
            }
        } else {
            Expectation << At(it->triggerTime) << SeekTo(it->position, it->mode);
        }
    }

    // Buffer underflow is not expected
    EXPECT_CALL(MockCallback, handleStatusNotification(_)).Times(AnyNumber());
    EXPECT_CALL(MockCallback, handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY))
        .WillRepeatedly(Invoke(BufferUnderflow));


    ON_CALL(MockCallback, handleReviewBufferExpiring(_))
        .WillByDefault(Invoke(ReviewBufferExpiry));
    ON_CALL(MockCallback, handleStartOfAssetDownload(_))
        .WillByDefault(Invoke(StartOfAssetDownload));
    ON_CALL(MockCallback, handleEndOfAssetDownload())
        .WillByDefault(Invoke(EndOfAssetDownload));

    if (m_options.retryIndexDownloads) {
        ON_CALL(MockCallback, handleIndexingRetrievalError(_))
            .WillByDefault(Return(ABR_RETRY));
    }
    if (m_options.retryContentDownloads) {
        ON_CALL(MockCallback, handleContentRetrievalError(_))
            .WillByDefault(Return(ABR_RETRY));
    }
}

void ConfigOptions::setupTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback) {
    setupTestNetwork(WebServer, Expectation);
    setupTestAfterNetwork(WebServer, Expectation, MockTest, MockCallback);
}

void ConfigOptions::setupHlsTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback) {
    using namespace abr;
    using namespace abr::test;
    using namespace testing;

    const unsigned int firstSegmentId = 1;

    // Set up overall test parameters for web server
    HlsPlaylistGenerator generator(m_options.testType, Uri(m_options.baseUri), m_options.numberOfSegments);
    generator.configureExtXStartTag(m_options.extXStart);
    
    std::set<porting::string> missingSegs;
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegments.begin(); it != m_options.missingSegments.end(); ++it) {
        for (porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
            missingSegs.insert(generator.getVideoSegmentUriPair(*it, *bitrate).absoluteUri);
        }
        for (porting::vector<porting::string>::const_iterator language = m_options.audioLanguages.begin(); language != m_options.audioLanguages.end(); ++language) {
            missingSegs.insert(generator.getAudioSegmentUriPair(*it, m_options.audioStreamBitrate, *language).absoluteUri);
        }
        for (porting::vector<porting::string>::const_iterator language = m_options.subtitleLanguages.begin(); language != m_options.subtitleLanguages.end(); ++language) {
            missingSegs.insert(generator.getSubtitleSegmentUriPair(*it, *language).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsVideoOnly.begin(); it != m_options.missingSegmentsVideoOnly.end(); ++it) {
        for (porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
            missingSegs.insert(generator.getVideoSegmentUriPair(*it, *bitrate).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsAudioOnly.begin(); it != m_options.missingSegmentsAudioOnly.end(); ++it) {
        for (porting::vector<porting::string>::const_iterator language = m_options.audioLanguages.begin(); language != m_options.audioLanguages.end(); ++language) {
            missingSegs.insert(generator.getAudioSegmentUriPair(*it, m_options.audioStreamBitrate, *language).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsSubtitlesOnly.begin(); it != m_options.missingSegmentsSubtitlesOnly.end(); ++it) {
        for (porting::vector<porting::string>::const_iterator language = m_options.subtitleLanguages.begin(); language != m_options.subtitleLanguages.end(); ++language) {
            missingSegs.insert(generator.getSubtitleSegmentUriPair(*it, *language).absoluteUri);
        }
    }
    WebServer.setMissingSegments(missingSegs);

    switch(m_options.testType.value())
    {
    case ABR_ASSET_TYPE_LIVE:
        setupWebServerForHlsLive(
            WebServer,
            generator,
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.firstAudioInVideoStream,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.reviewBufferNumberOfSegments,
            m_options.segmentDuration,
            m_options.audioSegmentDuration.empty() ? m_options.segmentDuration : m_options.audioSegmentDuration,
            m_options.subtitleSegmentDuration.empty() ? m_options.segmentDuration : m_options.subtitleSegmentDuration,
            m_options.useSameTargetDurationForAllStreams,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts,
            m_options.updatePlaylistDuration);
        break;
    case ABR_ASSET_TYPE_GROWING_VOD:
        setupWebServerForHlsGrowingVod(
            WebServer,
            generator,
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.firstAudioInVideoStream,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.reviewBufferNumberOfSegments,
            m_options.segmentDuration,
            m_options.audioSegmentDuration.empty() ? m_options.segmentDuration : m_options.audioSegmentDuration,
            m_options.subtitleSegmentDuration.empty() ? m_options.segmentDuration : m_options.subtitleSegmentDuration,
            m_options.useSameTargetDurationForAllStreams,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts,
            m_options.updatePlaylistDuration);
        break;
    case ABR_ASSET_TYPE_VOD:
        setupWebServerForHlsVOD(
            WebServer,
            generator,
            HlsPlaylistGenerator::UnencryptedAsset,
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.firstAudioInVideoStream,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.numberOfSegments,
            m_options.segmentDuration,
            m_options.audioSegmentDuration.empty() ? m_options.segmentDuration : m_options.audioSegmentDuration,
            m_options.subtitleSegmentDuration.empty() ? m_options.segmentDuration : m_options.subtitleSegmentDuration,
            m_options.useSameTargetDurationForAllStreams,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts);
        break;
    }

    Expectation << At(m_options.timeOffset) << TuneTo(generator.getMasterPlaylistUri().absoluteUri);
    
    ON_CALL(MockTest, expectedDownload(StartsWith(m_options.baseUri), _, _))
            .WillByDefault(Return(Good));
    
    EXPECT_CALL(MockTest, expectedDownload(_,_,_)).Times(AnyNumber());
    if(m_options.testType == ABR_ASSET_TYPE_VOD) {
        // VOD - only download each playlist once
        porting::string masterUrl = generator.getMasterPlaylistUri().absoluteUri.toString();
        EXPECT_CALL(MockTest, expectedDownload(std::string(masterUrl.c_str()), 0, 0))
            .WillOnce(Return(Good));

        for(porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
            porting::string url = generator.getVideoPlaylistUri(*bitrate).absoluteUri.toString();
            EXPECT_CALL(MockTest, expectedDownload(std::string(url.c_str()), 0, 0))
                .Times(AtMost(1));
        }
    }
    
}

void ConfigOptions::setupDashTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback) {
    using namespace abr;
    using namespace abr::test;
    using namespace testing;

    const unsigned int firstSegmentId = 1;

    ASSERT_FALSE(m_options.audioLanguages.empty()) << " Dash needs audio language";

    // Set up overall test parameters for web server
    DashPlaylistGenerator generator(m_options.testType, Uri(m_options.baseUri));
    generator.enableTimeBasedTemplate(m_options.segmentDuration);

    std::set<porting::string> missingSegs;
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegments.begin(); it != m_options.missingSegments.end(); ++it) {
        for (porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
            missingSegs.insert(generator.getVideoSegmentUriPair(*it, *bitrate).absoluteUri);
        }
        for (porting::vector<porting::string>::const_iterator language = m_options.audioLanguages.begin(); language != m_options.audioLanguages.end(); ++language) {
            missingSegs.insert(generator.getAudioSegmentUriPair(*it, m_options.audioStreamBitrate, *language).absoluteUri);
        }
        for (porting::vector<porting::string>::const_iterator language = m_options.subtitleLanguages.begin(); language != m_options.subtitleLanguages.end(); ++language) {
            missingSegs.insert(generator.getSubtitleSegmentUriPair(*it, *language).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsVideoOnly.begin(); it != m_options.missingSegmentsVideoOnly.end(); ++it) {
        for (porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
            missingSegs.insert(generator.getVideoSegmentUriPair(*it, *bitrate).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsAudioOnly.begin(); it != m_options.missingSegmentsAudioOnly.end(); ++it) {
        for (porting::vector<porting::string>::const_iterator language = m_options.audioLanguages.begin(); language != m_options.audioLanguages.end(); ++language) {
            missingSegs.insert(generator.getAudioSegmentUriPair(*it, m_options.audioStreamBitrate, *language).absoluteUri);
        }
    }
    for (porting::list<unsigned long>::const_iterator it = m_options.missingSegmentsSubtitlesOnly.begin(); it != m_options.missingSegmentsSubtitlesOnly.end(); ++it) {
        for (porting::vector<porting::string>::const_iterator language = m_options.subtitleLanguages.begin(); language != m_options.subtitleLanguages.end(); ++language) {
            missingSegs.insert(generator.getSubtitleSegmentUriPair(*it, *language).absoluteUri);
        }
    }
    WebServer.setMissingSegments(missingSegs);

    switch(m_options.testType.value())
    {
    case ABR_ASSET_TYPE_LIVE:
        setupWebServerForDashLive(
            WebServer,
            generator,
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.reviewBufferNumberOfSegments,
            m_options.segmentDuration,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts);
        break;
    case ABR_ASSET_TYPE_GROWING_VOD:
        setupWebServerForDashLive(
            WebServer,
            generator,
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.reviewBufferNumberOfSegments,
            m_options.segmentDuration,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts);
        break;
    case ABR_ASSET_TYPE_VOD:
        setupWebServerForDashVOD(
            WebServer,
            generator, 
            m_options.bitrateProfile,
            m_options.audioStreamBitrate,
            m_options.audioLanguages,
            m_options.subtitleLanguages,
            firstSegmentId,
            m_options.numberOfSegments,
            m_options.segmentDuration,
            m_options.firstVideoPts,
            m_options.firstAudioPts,
            m_options.firstSubtitlePts);
        break;
    }

    Expectation << At(m_options.timeOffset) << TuneTo(generator.getManifestUri().absoluteUri);
    
    ON_CALL(MockTest, expectedDownload(StartsWith(m_options.baseUri), _, _))
            .WillByDefault(Return(Good));
    
    EXPECT_CALL(MockTest, expectedDownload(_, _, _)).Times(AnyNumber());
    if(m_options.testType == ABR_ASSET_TYPE_VOD) {
        // VOD - only download each playlist once
        porting::string masterUrl = generator.getManifestUri().absoluteUri.toString();
        EXPECT_CALL(MockTest, expectedDownload(std::string(masterUrl.c_str()), 0, 0))
            .WillOnce(Return(Good));
    }
}
