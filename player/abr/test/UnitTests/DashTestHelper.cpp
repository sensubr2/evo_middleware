/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "DashTestHelper.h"

#include "DashConstants.h"
#include "UtcTimeInstant.h"

// General utilities for testing DASH capabilities

namespace abr {

    void DashPlaylistGenerator::addAdaptationSet(porting::XMLNode &period,
                                                 const porting::string& id,
                                                 const porting::string& contentType,
                                                 const porting::string& mimeType,
                                                 const porting::string& lang,
                                                 const porting::vector<BitsPerSecond>& bitrates,
                                                 unsigned int numberOfSegments,
                                                 const porting::vector<DurationNanos>& segmentDuration,
                                                 unsigned int segmentNumber,
                                                 bool hasInitSegment,
                                                 bool nameIncludesBandwidth) const
    {
#if defined(ABR_USE_PUGI_XML) || defined(ABR_ENABLE_DASH_MPD_SUPPORT)
        porting::XMLNode adaptationSet = period.appendChild(dash::constants::nodeNameAdaptationSet);

        if (!id.empty()) {
            adaptationSet.appendAttribute(dash::constants::attrNameId).setValue(id);
        }
        if (!contentType.empty()) {
            adaptationSet.appendAttribute(dash::constants::attrNameContentType).setValue(contentType);
        }
        if (!lang.empty()) {
            adaptationSet.appendAttribute(dash::constants::attrNameLang).setValue(lang);
        }
        if (!mimeType.empty()) {
            adaptationSet.appendAttribute(dash::constants::attrNameMimeType).setValue(mimeType);
        }
        DurationNanos totalDuration = 0;
        for (unsigned int segNum = 0; segNum != numberOfSegments; ++segNum) {
            totalDuration += segmentDuration[(segmentNumber + segNum) % segmentDuration.size()];
        }

        porting::XMLNode segmentTemplate = adaptationSet.appendChild(dash::constants::nodeNameSegmentTemplate);
        if (m_assetType == ABR_ASSET_TYPE_VOD) {
            segmentTemplate.appendAttribute(dash::constants::attrNameStartNumber).setValue(segmentNumber);
            segmentTemplate.appendAttribute(dash::constants::attrNameDuration).setValue(abr::DurationHelpers::nanosToMillis(totalDuration));
        } else {
            if (!m_useTimeInTemplate) {
                segmentTemplate.appendAttribute(dash::constants::attrNameStartNumber).setValue(segmentNumber);
            }
        }
        if (hasInitSegment) {
            segmentTemplate.appendAttribute(dash::constants::attrNameInitialization).setValue(contentType + (!lang.empty() ? (porting::string("_") + lang) : porting::string()) + "_$Bandwidth$/" + contentType + "_init.m4s");
        }
        if (m_useTimeInTemplate) {
            segmentTemplate.appendAttribute(dash::constants::attrNameMedia).setValue(contentType + (!lang.empty() ? (porting::string("_") + lang) : porting::string()) + (nameIncludesBandwidth ? porting::string("_$Bandwidth$/") : porting::string("/")) + contentType + "_segment_$Time$.m4s");
        } else {
            segmentTemplate.appendAttribute(dash::constants::attrNameMedia).setValue(contentType + (!lang.empty() ? (porting::string("_") + lang) : porting::string()) + (nameIncludesBandwidth ? porting::string("_$Bandwidth$/") : porting::string("/")) + contentType + "_segment_$Number$.m4s");
        }
        //Generate a SegmentTimeline node under this AdaptationSet
        segmentTemplate.appendAttribute(dash::constants::attrNameTimescale).setValue(MILLISECONDS_IN_SECOND);
        if (m_useTimeInTemplate) {
            // Add the timeline node
            porting::XMLNode segmentTimeline = segmentTemplate.appendChild(dash::constants::nodeNameSegmentTimeline);
            porting::uint64_t time = 0;
            for (unsigned int segNum = 0; segNum != segmentNumber + numberOfSegments; ++segNum) {
                DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                if (segNum >= segmentNumber || m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
                    porting::XMLNode segmentTimelineS = segmentTimeline.appendChild(dash::constants::nodeNameSegmentTimelineS);
                    segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineDuration).setValue(abr::DurationHelpers::nanosToMillis(duration));
                    segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineTime).setValue(time);
                }
                time += duration;
            }
        } else {
            if (m_assetType == ABR_ASSET_TYPE_VOD) {
                // Add the timeline node
                porting::XMLNode segmentTimeline = segmentTemplate.appendChild(dash::constants::nodeNameSegmentTimeline);

                // Create the timeline info
                if (segmentDuration.size() > 1) {
                    porting::uint64_t time = 0;
                    for (unsigned int segNum = 0; segNum != numberOfSegments; ++segNum) {
                        DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                        porting::XMLNode segmentTimelineS = segmentTimeline.appendChild(dash::constants::nodeNameSegmentTimelineS);
                        segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineDuration).setValue(abr::DurationHelpers::nanosToMillis(duration));
                        segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineTime).setValue(time);
                        time += duration;
                    }
                } else {
                    porting::XMLNode segmentTimelineS = segmentTimeline.appendChild(dash::constants::nodeNameSegmentTimelineS);
                    segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineDuration).setValue(abr::DurationHelpers::nanosToMillis(segmentDuration[0]));
                    segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineTime).setValue(0);
                    segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineRepeat).setValue(numberOfSegments - 1);
                }
            } else {

                if (segmentDuration.size() > 1) {
                    /// @todo: Use $Time$ instead of $Number$ in template?
                    LOG_WARNING("variable size segments in dash live doesn't work correctly");
                    // Add the timeline node
                    porting::XMLNode segmentTimeline = segmentTemplate.appendChild(dash::constants::nodeNameSegmentTimeline);
                    porting::uint64_t time = 0;
                    for (unsigned int segNum = 0; segNum != segmentNumber + numberOfSegments; ++segNum) {
                        DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                        if (segNum >= segmentNumber || m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
                            porting::XMLNode segmentTimelineS = segmentTimeline.appendChild(dash::constants::nodeNameSegmentTimelineS);
                            segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineDuration).setValue(abr::DurationHelpers::nanosToMillis(duration));
                            segmentTimelineS.appendAttribute(dash::constants::attrNameTimelineTime).setValue(time);
                        }
                        time += duration;
                    }
                } else {
                    segmentTemplate.appendAttribute(dash::constants::attrNameDuration).setValue(abr::DurationHelpers::nanosToMillis(segmentDuration[0]));
                }
            }
        }

        // Walk through all my representations
        for (porting::vector<BitsPerSecond>::const_iterator iter = bitrates.begin(); iter != bitrates.end(); ++iter) {
            porting::XMLNode representation = adaptationSet.appendChild(dash::constants::nodeNameRepresentation);

            porting::string id = contentType;
            if (!contentType.empty()) {
                id += "_";
            }
            id += porting::lexical_cast<porting::string>(*iter);
            if (!lang.empty()) {
                id += "_";
                id += lang;
            }

            // Add my mandatory attributes
            representation.appendAttribute(dash::constants::attrNameId).setValue(id);
            representation.appendAttribute(dash::constants::attrNameBandwidth).setValue(static_cast<porting::uint64_t>(*iter));

            int width = 0;
            int height = 0;
            // Add my optional attributes
            if (width > 0) {
                representation.appendAttribute(dash::constants::attrNameWidth).setValue(width);
            }
            if (height > 0) {
                representation.appendAttribute(dash::constants::attrNameHeight).setValue(height);
            }
        }
#endif // defined(ABR_USE_PUGI_XML) || defined(ABR_ENABLE_DASH_MPD_SUPPORT)
    }


    Uri DashPlaylistGenerator::getSegmentUri(ABR_STREAM_TYPE type, unsigned int sequenceNumber) const {
        Uri uri;
        porting::string segId;
        if (m_useTimeInTemplate) {
            DurationMs offsetFromZero = 0;
            if (m_segmentDurations.size() > 1) {
                for (unsigned int segNum = 0; segNum != sequenceNumber; ++segNum) {
                    offsetFromZero += m_segmentDurations[segNum % m_segmentDurations.size()];
                }
            } else {
                offsetFromZero = m_segmentDurations[0] * sequenceNumber;
            }
            segId = porting::lexical_cast<porting::string>(offsetFromZero);
        } else {
            segId = porting::lexical_cast<porting::string>(sequenceNumber);
        }
        switch (type) {
        case ABR_STREAM_VIDEO:
            uri = Uri(porting::string("video_segment_") + segId + ".m4s");
            break;
        case ABR_STREAM_AUDIO:
            uri = Uri(porting::string("audio_segment_") + segId + ".m4s");
            break;
        case ABR_STREAM_SUBTITLE:
            uri = Uri(porting::string("text_segment_") + segId + ".m4s");
            break;
        default:
            LOG_ERROR("Unsupported stream type");
            break;
        }
        return uri;
    }

    UriPair DashPlaylistGenerator::getVideoSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate) const {
        Uri uri = getSegmentUri(ABR_STREAM_VIDEO, sequenceNumber);
        return make_pair(m_baseUri / (porting::string("video_") + porting::lexical_cast<porting::string>(bitrate)) / uri, uri);
    }

    UriPair DashPlaylistGenerator::getAudioSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate, const porting::string& language) const {
        Uri uri = getSegmentUri(ABR_STREAM_AUDIO, sequenceNumber);
        return make_pair(m_baseUri / (porting::string("audio_") + language + porting::string("_") + porting::lexical_cast<porting::string>(bitrate)) / uri, uri);
    }

    UriPair DashPlaylistGenerator::getSubtitleSegmentUriPair(unsigned int sequenceNumber, const porting::string& language) const {
        Uri uri = getSegmentUri(ABR_STREAM_SUBTITLE, sequenceNumber);
        return make_pair(m_baseUri / (porting::string("text_") + language) / uri, uri);
    }

    UriPair DashPlaylistGenerator::getInitUriPair(const porting::string& contentType, const porting::string& lang, BitsPerSecond bitrate) const {
        Uri uri(contentType + porting::string("init.m4s"));
        return make_pair(m_baseUri / (contentType + (!lang.empty() ? (lang + porting::string("_")) : porting::string()) + porting::lexical_cast<porting::string>(bitrate)) / uri, uri);
    }

    porting::string DashPlaylistGenerator::makeManifest(
        const porting::vector<BitsPerSecond>& bitrates,
        const porting::vector<porting::string>& audioLanguages,
        const porting::vector<BitsPerSecond>& audioBitrates,
        const porting::vector<porting::string>& subtitleLanguages,
        unsigned int numberOfSegments,
        const porting::vector<DurationNanos>& segmentDuration,
        unsigned int segmentNumber,
        time_t epochStartTime) const
    {
#if defined(ABR_USE_PUGI_XML) || defined(ABR_ENABLE_DASH_MPD_SUPPORT)
        porting::XMLDocument manifest;
        manifest.load(dash::constants::xmlHeader);
        porting::XMLNode mpd = manifest.appendChild(dash::constants::nodeNameMPD);
        mpd.appendAttribute("xmlns").setValue(porting::string(dash::constants::xmlns));
        mpd.appendAttribute("xmlns:xsi").setValue(porting::string(dash::constants::xmlnsXsi));
        mpd.appendAttribute("xmlns:schemaLocation").setValue(porting::string(dash::constants::xsiSchemaLocation));

        mpd.appendAttribute(dash::constants::attrNameType).setValue(porting::string(m_assetType != ABR_ASSET_TYPE_VOD ? dash::constants::attrValueDynamic : dash::constants::attrValueStatic));
        mpd.appendAttribute(dash::constants::attrNameMinBufferTime).setValue(porting::uint64ToXsdDuration(5000, MILLISECONDS_IN_SECOND));
        mpd.appendAttribute(dash::constants::attrNameProfiles).setValue(porting::string(dash::constants::attrValueIsoffLiveProfile));

        DurationNanos totalDuration = 0;
        for (unsigned int segNum = 0; segNum != numberOfSegments; ++segNum) {
            totalDuration += segmentDuration[(segmentNumber + segNum) % segmentDuration.size()];
        }
        DurationNanos minDuration = abr::DurationHelpers::Secs(5);
        for (unsigned int segNum = 0; segNum != segmentDuration.size(); ++segNum) {
            minDuration = porting::min(segmentDuration[segNum], minDuration);
        }

        if (m_assetType == ABR_ASSET_TYPE_LIVE || m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
            mpd.appendAttribute(dash::constants::attrNameMinimumUpdatePeriod).setValue(porting::uint64ToXsdDuration(minDuration, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND));
            mpd.appendAttribute(dash::constants::attrNameTimeShiftBufferDepth).setValue(porting::uint64ToXsdDuration(totalDuration, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND));
            mpd.appendAttribute(dash::constants::attrNameAvailabilityStartTime).setValue(UtcTimeInstant((static_cast<uint64_t>(epochStartTime) * MILLISECONDS_IN_SECOND) - abr::DurationHelpers::nanosToMillis(totalDuration)).toString());
        } else {
            if (totalDuration > 0) {
                mpd.appendAttribute(dash::constants::attrNameMediaPresentationDuration).setValue(porting::uint64ToXsdDuration(totalDuration, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND));
            }
        }

        porting::XMLNode period = mpd.appendChild(dash::constants::nodeNamePeriod);

        addAdaptationSet(period, "0", "video", "video/mp4", "", bitrates, numberOfSegments, segmentDuration, segmentNumber, true, true);

        int id = 1;
        for (porting::vector<porting::string>::const_iterator lang = audioLanguages.begin(); lang != audioLanguages.end(); ++lang) {
            addAdaptationSet(period, porting::lexical_cast<porting::string>(id++), "audio", "audio/mp4", *lang, audioBitrates, numberOfSegments, segmentDuration, segmentNumber, true, true);
        }
        for (porting::vector<porting::string>::const_iterator lang = subtitleLanguages.begin(); lang != subtitleLanguages.end(); ++lang) {
            addAdaptationSet(period, porting::lexical_cast<porting::string>(id++), "text", "application/ttml+xml", *lang, porting::vector<BitsPerSecond>(1,1000), numberOfSegments, segmentDuration, segmentNumber, false, false);
        }

        return manifest.getDocumentAsString();
#else
        LOG_ASSERT_ALWAYS("XML support required");
        return porting::string();
#endif // defined(ABR_USE_PUGI_XML) || defined(ABR_ENABLE_DASH_MPD_SUPPORT)
    }

} // namespace abr

