/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "FakeDynamicWebContent.h"
#include "AsyncNetworkFacingInterface.h"
#include "UtcTimeInstant.h"

namespace abr {
    namespace test {

        DurationNanos SumSegmentDurations(const porting::vector<DurationNanos>& segmentDurations) {
            DurationNanos totalListedDurations = 0;
            for(porting::vector<DurationNanos>::const_iterator duration = segmentDurations.begin(); duration != segmentDurations.end(); ++duration) {
                totalListedDurations += *duration;
            }
            return totalListedDurations;
        }

        std::pair<unsigned int, AbsoluteTimeValue> GetDynamicSegmentNumberAndStartTime(AbsoluteTimeValue now, unsigned int startingSegmentNumber, const porting::vector<DurationNanos>& initialSegmentDurations)
        {
            unsigned int segmentNumber = startingSegmentNumber;
            DurationNanos counter = 0;
            AbsoluteTimeValue firstSegmentTime = 0;
            int permutation = 0;
            while (static_cast<AbsoluteTimeValue>(abr::DurationHelpers::nanosToMillis(counter)) < now) {
                counter += initialSegmentDurations[permutation];
                if (static_cast<AbsoluteTimeValue>(abr::DurationHelpers::nanosToMillis(counter)) < now) {
                    firstSegmentTime = abr::DurationHelpers::nanosToMillis(counter);
                    ++segmentNumber;
                    permutation = (permutation + 1) % initialSegmentDurations.size();
                }
            }
            return std::make_pair(segmentNumber, firstSegmentTime);
        }

        unsigned int GetDynamicSegmentNumber(AbsoluteTimeValue now, unsigned int startingSegmentNumber, const porting::vector<DurationNanos>& initialSegmentDurations)
        {
            return GetDynamicSegmentNumberAndStartTime(now, startingSegmentNumber, initialSegmentDurations).first;
        }

        porting::vector<DurationNanos> GetDynamicSegmentDurations(const unsigned int startingSegmentNumber, const porting::vector<DurationNanos>& initialSegmentDurations, const unsigned int currentSegmentNumber) {
            int permutation = (currentSegmentNumber - startingSegmentNumber) % initialSegmentDurations.size();
            porting::vector<DurationNanos> segmentDuration;
            for(size_t i = 0; i < initialSegmentDurations.size(); ++i) {
                segmentDuration.push_back(initialSegmentDurations[permutation]);
                permutation = (permutation + 1) % initialSegmentDurations.size();
            }
            return segmentDuration;
        }

        ABR_PTS_90_KHZ GetDynamicSegmentPts(const iso13818_1::PCR& startingPts, const unsigned int startingSegmentNumber, const porting::vector<DurationNanos>& segmentDurations, const unsigned int currentSegmentNumber) {
            const int completeLoops = (currentSegmentNumber - startingSegmentNumber) / segmentDurations.size();
            DurationNanos totalDuration = completeLoops * SumSegmentDurations(segmentDurations);
            int permutation = 0;
            for(unsigned int segmentNumber = startingSegmentNumber + (completeLoops * segmentDurations.size()); segmentNumber < currentSegmentNumber; ++segmentNumber) {
                totalDuration += segmentDurations[permutation];
                permutation = (permutation + 1) % segmentDurations.size();
            }
            return (startingPts + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(totalDuration))).getBase();
        }

        porting::shared_ptr<IContentProvider> DynamicPlaylistBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            // get segment number to start playlist at
            // if we are simulating sticky updates / bad caches, the current time is clamped to nearest update duration
            const unsigned int segmentNumber = (m_updatePlaylistDuration == 0) ?
                GetDynamicSegmentNumber(now, m_startingSegmentNumber, m_segmentDurations) :
                GetDynamicSegmentNumber((now / m_updatePlaylistDuration) * m_updatePlaylistDuration, m_startingSegmentNumber, m_segmentDurations);
            const porting::vector<DurationNanos> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

            porting::shared_ptr<StaticContentProvider> provider;
            porting::string playlistDateTimeString = "";

            if (m_generator.getAssetType() == ABR_ASSET_TYPE_LIVE) {
                if (m_playlistStartDateTime != (AbsoluteTimeValue)(-1)) {
                    AbsoluteTimeValue currentDateTime = m_playlistStartDateTime + segmentNumber * (abr::DurationHelpers::nanosToMillis(*(segmentDuration.begin())) / 1000);
                    UtcTimeInstant playlistDateTime = UtcTimeInstant("1970-01-01T00:00:00Z") + (const abr::porting::uint64_t)currentDateTime*1000;
                    playlistDateTimeString = playlistDateTime.toString();
                }

                LOG_LOW("Generating playlist for " + url + " from segment " + porting::lexical_cast<porting::string>(segmentNumber) + " to " + porting::lexical_cast<porting::string>(segmentNumber + m_numberOfSegments - 1));
                provider.reset(new StaticContentProvider(m_generator.makePlaylist(m_streamType, m_numberOfSegments, segmentDuration, m_bitrate, m_targetDuration, m_encryptionState, segmentNumber, playlistDateTimeString)));
            } else {
                unsigned int endSegment = segmentNumber + m_numberOfSegments - 1;
                if (m_generator.isAtMaximumSize(endSegment)) {
                    endSegment = m_generator.getMaximumSize();
                }
                LOG_LOW("Generating playlist for " + url + " from segment 1 to " + porting::lexical_cast<porting::string>(endSegment));
                provider.reset(new StaticContentProvider(m_generator.makePlaylist(m_streamType, endSegment, segmentDuration, m_bitrate, m_targetDuration, m_encryptionState, 1)));
            }
            return provider;
        }

        porting::shared_ptr<IContentProvider> DynamicManifestBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            const std::pair<unsigned int, AbsoluteTimeValue> segmentNumberAndStartTime = GetDynamicSegmentNumberAndStartTime(now, m_startingSegmentNumber, m_segmentDurations);
            const unsigned int segmentNumber = segmentNumberAndStartTime.first;
            const AbsoluteTimeValue startTime = segmentNumberAndStartTime.second;
            //const porting::vector<DurationMs> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

            tm testEpochTm;
            memset(&testEpochTm, 0, sizeof(testEpochTm));
            testEpochTm.tm_year = 116; // 2016
            testEpochTm.tm_mon = 0; // Jan
            testEpochTm.tm_mday = 1; // 1th
            testEpochTm.tm_hour = 8; // 8
            testEpochTm.tm_min = 0; // 0
            testEpochTm.tm_sec = 0; // 0

            time_t testEpoch = mktime(&testEpochTm);

            LOG_LOW("Generating manifest for " + url + " from segment " + porting::lexical_cast<porting::string>(segmentNumber) + " to " + porting::lexical_cast<porting::string>(segmentNumber + m_numberOfSegments - 1));
            porting::shared_ptr<StaticContentProvider> provider(
                new StaticContentProvider(m_generator.makeManifest(m_bitrates, m_audioLanguages, m_audioBitrates, m_subtitleLanguages, m_numberOfSegments, m_segmentDurations, segmentNumber, testEpoch)));

            time_t manifestTime = static_cast<time_t>(testEpoch + startTime/1000.0 + 0.5);
            char dateValue[100]; //"Fri, 08 Jan 2016 11:06:21 GMT"
            strftime(dateValue, 100, "%a, %d %b %Y %X %Z", gmtime(&manifestTime));
            provider->addCustomHeader("Date", dateValue);

            LOG_LOW("Date header: " + porting::string(dateValue));
            LOG_LOW("Manifest: " + provider->m_content);
            return provider;
        }

        porting::shared_ptr<IContentProvider> DynamicTSBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            const unsigned int initialSegmentNumber = GetDynamicSegmentNumber(now, m_startingSegmentNumber, m_segmentDurations);

            bool validSegment = false;
            unsigned int segmentNumber = initialSegmentNumber;
            for(unsigned int testSegment = initialSegmentNumber-2; testSegment != initialSegmentNumber + m_numberOfSegments; ++testSegment) {
                if(m_generator->getVideoSegmentUriPair(testSegment, m_bitrate).absoluteUri == Uri(url)) {
                    validSegment = true;
                    segmentNumber = testSegment;
                    break;
                }
            }
            if(validSegment) {
                const porting::vector<DurationNanos> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

                LOG_LOW("Generating segment for " + url + " with number " + porting::lexical_cast<porting::string>(segmentNumber));
                ABR_PTS_90_KHZ segmentPts = GetDynamicSegmentPts(m_firstPts, m_startingSegmentNumber, m_segmentDurations, segmentNumber);
                porting::shared_ptr<TsContentProvider> provider(
                    new TsContentProvider(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), m_bitrate - m_audioBitrate), ABR_STREAM_VIDEO, segmentPts));
                return provider;
            } else {
                LOG_LOW("NOT Generating segment for " + url);
                porting::shared_ptr<ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED> > provider(
                    new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(404));
                return provider;

            }
        }

        porting::shared_ptr<IContentProvider> DynamicAacBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            const unsigned int initialSegmentNumber = GetDynamicSegmentNumber(now, m_startingSegmentNumber, m_segmentDurations);

            bool validSegment = false;
            unsigned int segmentNumber = initialSegmentNumber;
            for(unsigned int testSegment = initialSegmentNumber-2; testSegment != initialSegmentNumber + m_numberOfSegments; ++testSegment) {
                if(m_generator->getAudioSegmentUriPair(testSegment, m_audioBitrate, m_language).absoluteUri == Uri(url)) {
                    validSegment = true;
                    segmentNumber = testSegment;
                    break;
                }
            }
            if(validSegment) {
                const porting::vector<DurationNanos> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

                LOG_LOW("Generating segment for " + url + " with number " + porting::lexical_cast<porting::string>(segmentNumber));
                ABR_PTS_90_KHZ segmentPts = GetDynamicSegmentPts(m_firstPts, m_startingSegmentNumber, m_segmentDurations, segmentNumber);
                porting::shared_ptr<TsContentProvider> provider(
                    new TsContentProvider(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), m_audioBitrate), ABR_STREAM_AUDIO, segmentPts));
                return provider;
            } else {
                LOG_LOW("NOT Generating segment for " + url);
                porting::shared_ptr<ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED> > provider(
                    new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(404));
                return provider;

            }
        }

        porting::shared_ptr<IContentProvider> DynamicWebVTTBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            const unsigned int initialSegmentNumber = GetDynamicSegmentNumber(now, m_startingSegmentNumber, m_segmentDurations);

            bool validSegment = false;
            unsigned int segmentNumber = initialSegmentNumber;
            for(unsigned int testSegment = initialSegmentNumber-2; testSegment != initialSegmentNumber + m_numberOfSegments; ++testSegment) {
                if(m_generator->getSubtitleSegmentUriPair(testSegment, m_language).absoluteUri == Uri(url)) {
                    validSegment = true;
                    segmentNumber = testSegment;
                    break;
                }
            }
            if(validSegment) {
                const porting::vector<DurationNanos> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

                LOG_LOW("Generating segment for " + url + " with number " + porting::lexical_cast<porting::string>(segmentNumber));
                ABR_PTS_90_KHZ segmentPts = GetDynamicSegmentPts(m_firstPts, m_startingSegmentNumber, m_segmentDurations, segmentNumber);
                DurationMs startAdjustment = 20 + 10 * (segmentNumber % 6); // provide some wobble to the subtitle caption times
                // calculate the caption timestamp value for the first caption in the webvtt file
                DurationMs timestamp = static_cast<DurationMs>((segmentPts - m_firstPts.getBase()) * 90) + startAdjustment;
                porting::shared_ptr<WebVTTContentProvider> provider(
                    new WebVTTContentProvider(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), m_firstPts.getBase(), timestamp));
                return provider;
            } else {
                LOG_LOW("NOT Generating segment for " + url);
                porting::shared_ptr<ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED> > provider(
                    new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(404));
                return provider;

            }
        }

        porting::shared_ptr<IContentProvider> DynamicIsoBmffSegBlob::getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) {
            const unsigned int initialSegmentNumber = GetDynamicSegmentNumber(now, m_startingSegmentNumber, m_segmentDurations);

            bool validSegment = false;
            unsigned int segmentNumber = initialSegmentNumber;
            for (unsigned int testSegment = initialSegmentNumber-2; testSegment != initialSegmentNumber + m_numberOfSegments; ++testSegment) {
                bool match = false;
                switch (m_streamType)
                {
                case ABR_STREAM_VIDEO:
                    if (m_generator->getVideoSegmentUriPair(testSegment, m_bitrate).absoluteUri == Uri(url)) {
                        match = true;
                    }
                    break;
                case ABR_STREAM_AUDIO:
                    if (m_generator->getAudioSegmentUriPair(testSegment, m_bitrate, m_language).absoluteUri == Uri(url)) {
                        match = true;
                    }
                    break;
                case ABR_STREAM_SUBTITLE:
                    if (m_generator->getSubtitleSegmentUriPair(testSegment, m_language).absoluteUri == Uri(url)) {
                        match = true;
                    }
                    break;
                case ABR_STREAM_TYPE_MAX:
                default:
                    LOG_ASSERT_ALWAYS("Unknown stream type: " + porting::lexical_cast<porting::string>(m_streamType));
                    break;
                }
                if (match) {
                    validSegment = true;
                    segmentNumber = testSegment;
                    break;
                }
            }
            if (validSegment) {
                const porting::vector<DurationNanos> segmentDuration = GetDynamicSegmentDurations(m_startingSegmentNumber, m_segmentDurations, segmentNumber);

                LOG_LOW("Generating segment for " + url + " with number " + porting::lexical_cast<porting::string>(segmentNumber));
                ABR_PTS_90_KHZ segmentPts = GetDynamicSegmentPts(m_firstPts, m_startingSegmentNumber, m_segmentDurations, segmentNumber);
                porting::shared_ptr<IsoBmffSegContentProvider> provider(
                    new IsoBmffSegContentProvider(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(segmentDuration[0]), m_bitrate), m_streamType, segmentPts));
                // we defer creation of box data until startingDownloadRequest(), but that call is happening now in dynamic case, trigger manually
                provider->startingDownloadRequest(now, url);
                return provider;
            } else {
                LOG_LOW("NOT Generating segment for " + url);
                porting::shared_ptr<ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED> > provider(
                    new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(404));
                return provider;

            }
        }
    } // namespace test
}// namespace abr
