/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "SimOptions.h"

#include <iostream>

// OUTPUT OPTIONS CONFIG

template<typename T, int ScaleFactor>
class FormatSecondsHelper
{
    const T& target;
public:
    FormatSecondsHelper(const T& value) : target(value) {}

    void output(std::ostream& os) const {
        os << (target / (double)ScaleFactor) << "s";
    }
};

template<typename T, int ScaleFactor>
std::ostream& operator<<(std::ostream& os, const FormatSecondsHelper<T, ScaleFactor>& helper) {
    helper.output(os);
    return os;
}

class FormatBitrateHelper
{
    const BitsPerSecond& target;
public:
    FormatBitrateHelper(const BitsPerSecond& value) : target(value) {}

    void output(std::ostream& os) const {
        if(target >= 1000000) {
            os << (target / 1000000.0) << "M";
        } else if(target >= 1000) {
            os << (target / 1000.0) << "K";
        } else {
            os << target;
        }
    }
};

std::ostream& operator<<(std::ostream& os, const FormatBitrateHelper& helper) {
    helper.output(os);
    return os;
}

typedef FormatSecondsHelper<DurationMs, MILLISECONDS_IN_SECOND> dms_to_s;
typedef FormatSecondsHelper<DurationNanos, NANOSECONDS_IN_MILLISECOND * MILLISECONDS_IN_SECOND> dns_to_s;
typedef FormatSecondsHelper<AbsoluteTimeValue, MILLISECONDS_IN_SECOND> atv_to_s;
typedef FormatBitrateHelper bps;

std::ostream& operator<<(std::ostream& os, const ABR_POSITION_TYPE& type) {
    switch (type)
    {
    case ABR_POSITION_START_POINT:
        os << ">";
        break;
    case ABR_POSITION_END_POINT:
        os << "<";
        break;
    case ABR_POSITION_RELATIVE:
        os << "~";
        break;
    case ABR_POSITION_REVIEW_BUFFER_START:
        os << "^";
        break;
    case ABR_POSITION_RESTART:
        os << "!";
        break;
    case ABR_POSITION_EPOCH:
        os << "#";
        break;
    case ABR_POSITION_INVALID:
        break;
    }
    return os;
}

void ConfigOptions::reportOptions(std::ostream& stream) {
    stream << "Configured options:\n";

    switch(m_options.testType.value())
    {
    case ABR_ASSET_TYPE_LIVE:
        stream << "  TestType = LIVE\n";
        break;
    case ABR_ASSET_TYPE_VOD:
        stream << "  TestType = VOD\n";
        break;
    case ABR_ASSET_TYPE_GROWING_VOD:
        stream << "  TestType = EVENT\n";
        break;
    default:
        break;
    };

    switch(m_options.contentType.value())
    {
    case abr::test::HLS:
        stream << "  ContentType = HLS\n";
        break;
    case abr::test::DASH:
        stream << "  ContentType = DASH\n";
        break;
    default:
        break;
    };

    switch (m_options.bandwidthStrategy.value())
    {
    case ABR_STRATEGY_DEFAULT_ADAPTIVE:
        stream << "  BandwidthPolicy = DEFAULT\n";
        break;
    case ABR_STRATEGY_COOPERATIVE:
        stream << "  BandwidthPolicy = PANDA\n";
        if (m_options.pandaSettingsLive._probeBandwidth == m_options.pandaSettingsVod._probeBandwidth) {
            stream << "    Panda.ProbeBandwidth = " << bps(m_options.pandaSettingsLive._probeBandwidth) << "\n";
        } else {
            stream << "    Panda.Live.ProbeBandwidth = " << bps(m_options.pandaSettingsLive._probeBandwidth) << "\n";
            stream << "    Panda.Vod.ProbeBandwidth = " << bps(m_options.pandaSettingsVod._probeBandwidth) << "\n";
        }
        if (m_options.pandaSettingsLive._probeBandwidth == m_options.pandaSettingsVod._probeBandwidth) {
            stream << "    Panda.ProbeConvergenceRate = " << m_options.pandaSettingsLive._probeConvergenceRate << "\n";
        } else {
            stream << "    Panda.Live.ProbeConvergenceRate = " << m_options.pandaSettingsLive._probeConvergenceRate << "\n";
            stream << "    Panda.Vod.ProbeConvergenceRate = " << m_options.pandaSettingsVod._probeConvergenceRate << "\n";
        }
        if (m_options.pandaSettingsLive._bufferConvergenceRate == m_options.pandaSettingsVod._bufferConvergenceRate) {
            stream << "    Panda.BufferConvergenceRate = " << m_options.pandaSettingsLive._bufferConvergenceRate << "\n";
        } else {
            stream << "    Panda.Live.BufferConvergenceRate = " << m_options.pandaSettingsLive._bufferConvergenceRate << "\n";
            stream << "    Panda.Vod.BufferConvergenceRate = " << m_options.pandaSettingsVod._bufferConvergenceRate << "\n";
        }
        if (m_options.pandaSettingsLive._upshiftSafetyMargin == m_options.pandaSettingsVod._upshiftSafetyMargin) {
            stream << "    Panda.UpshiftSafetyMargin = " << m_options.pandaSettingsLive._upshiftSafetyMargin << "\n";
        } else {
            stream << "    Panda.Live.UpshiftSafetyMargin = " << m_options.pandaSettingsLive._upshiftSafetyMargin << "\n";
            stream << "    Panda.Vod.UpshiftSafetyMargin = " << m_options.pandaSettingsVod._upshiftSafetyMargin << "\n";
        }
        if (m_options.pandaSettingsLive._smoothingConvergenceRate == m_options.pandaSettingsVod._smoothingConvergenceRate) {
            stream << "    Panda.SmoothingConvergenceRate = " << m_options.pandaSettingsLive._smoothingConvergenceRate << "\n";
        } else {
            stream << "    Panda.Live.SmoothingConvergenceRate = " << m_options.pandaSettingsLive._smoothingConvergenceRate << "\n";
            stream << "    Panda.Vod.SmoothingConvergenceRate = " << m_options.pandaSettingsVod._smoothingConvergenceRate << "\n";
        }
        break;
    case ABR_STRATEGY_SELFISH:
        stream << "  BandwidthPolicy = SELFISH\n";
        break;
    default:
        break;
    };

    stream << "  ReviewBufferExpirationNotice = " << dms_to_s(m_options.reviewBufferExpirationNotice) << "\n";
    stream << "  EnableVirtualLivePoint = " << (m_options.enableVirtualLivePoint ? "True" : "False") << "\n";
    stream << "  LivePointGuard = " << dms_to_s(m_options.livePointGuard) << "\n";
    stream << "  NetworkUnavailableBackoff = " << dms_to_s(m_options.networkUnavailableBackoff) << "\n";
    stream << "  DefaultSegmentDuration = " << dms_to_s(m_options.defaultSegmentDuration) << "\n";

    stream << "  StartTimeOffset = " << dms_to_s(m_options.timeOffset) << "\n";
    stream << "  NextClientTimeOffset = " << dms_to_s(m_options.nextClientTimeOffset) << "\n";

    if(m_options.previousSessionBandwidth > 0) {
        stream << "  PreviousSessionBandwidth = " << bps(m_options.previousSessionBandwidth) << "\n";
    }
    if(m_options.useRealLocalContent) {
        stream << "  LocalContentDirectory = " << m_options.diskBaseDirectory << "\n";
        stream << "  LocalContentManifest = " << m_options.diskManifestName << "\n";
    } else {

        if (!m_options.bitrateProfile.empty()) {
            stream << "  BitrateProfiles = ";
            for (abr::porting::vector<BitsPerSecond>::const_iterator bitrate = m_options.bitrateProfile.begin(); bitrate != m_options.bitrateProfile.end(); ++bitrate) {
                stream << bps(*bitrate) << " ";
            }
            stream << "\n";
        }

        stream << "  UseFirstBitrateForTuning = " << ((m_options.behaviourWithoutObservedThroughput == ABR_CHOOSE_FIRST_BITRATE) ? "True" : "False") << "\n";

        if (!m_options.audioLanguages.empty()) {
            stream << "  AudioLanguages = ";
            for (abr::porting::vector<abr::porting::string>::const_iterator language = m_options.audioLanguages.begin(); language != m_options.audioLanguages.end(); ++language) {
                stream << language->c_str() << " ";
            }
            stream << "\n";

            stream << "  AudioLanguageInMainStream = " << (m_options.firstAudioInVideoStream ? "True" : "False") << "\n";

            stream << "  AudioBitrate = " << bps(m_options.audioStreamBitrate) << "\n";
        }

        if (!m_options.subtitleLanguages.empty()) {
            stream << "  SubtitleLanguages = ";
            for (abr::porting::vector<abr::porting::string>::const_iterator language = m_options.subtitleLanguages.begin(); language != m_options.subtitleLanguages.end(); ++language) {
                stream << language->c_str() << " ";
            }
            stream << "\n";
        }

        if (!m_options.updatePlaylistDuration.isDefault()) {
            stream << "  UpdatePlaylistDuration = " << dms_to_s(m_options.updatePlaylistDuration) << "\n";
        }

        if (m_options.firstVideoPts.isValid()) {
            stream << "  FirstVideoPts = " << m_options.firstVideoPts.getBase() << "\n";
        }
        if (m_options.firstAudioPts.isValid()) {
            stream << "  FirstAudioPts = " << m_options.firstAudioPts.getBase() << "\n";
        }
        if (m_options.firstSubtitlePts.isValid()) {
            stream << "  FirstSubtitlePts = " << m_options.firstSubtitlePts.getBase() << "\n";
        }
        if (m_options.useUnknownSegmentPTS) {
            stream << "  UseUnknownSegmentPTS = " << (m_options.useUnknownSegmentPTS ? "True" : "False") << "\n";
        }


        if (!m_options.segmentDuration.empty()) {
            stream << "  SegmentDuration = ";
            for (abr::porting::vector<DurationNanos>::const_iterator duration = m_options.segmentDuration.begin(); duration != m_options.segmentDuration.end(); ++duration) {
                stream << dns_to_s(*duration) << " ";
            }
            stream << "\n";
        }

        if (!m_options.audioSegmentDuration.empty()) {
            stream << "  AudioSegmentDuration = ";
            for (abr::porting::vector<DurationNanos>::const_iterator duration = m_options.audioSegmentDuration.begin(); duration != m_options.audioSegmentDuration.end(); ++duration) {
                stream << dns_to_s(*duration) << " ";
            }
            stream << "\n";
        }

        if (!m_options.subtitleSegmentDuration.empty()) {
            stream << "  SubtitleSegmentDuration = ";
            for (abr::porting::vector<DurationNanos>::const_iterator duration = m_options.subtitleSegmentDuration.begin(); duration != m_options.subtitleSegmentDuration.end(); ++duration) {
                stream << dns_to_s(*duration) << " ";
            }
            stream << "\n";
        }

        stream << "  UseSameTargetDurationForAllStreams = " << (m_options.useSameTargetDurationForAllStreams ? "True" : "False") << "\n";

        stream << "  NumberOfSegments = " << m_options.numberOfSegments << "\n";

        if (m_options.testType == ABR_ASSET_TYPE_LIVE) {
            stream << "  ReviewBufferNumberOfSegments = " << m_options.reviewBufferNumberOfSegments << "\n";
        }
        if (m_options.stopSimulationAfter > 0) {
            stream << "  StopSimulationAfter = " << dms_to_s(m_options.stopSimulationAfter) << "\n";
        }

        if (m_options.extXStart.enableTag) {
            stream << "  ExtXStart_InMasterPlaylist = " << (m_options.extXStart.inMasterPlaylist ? "True" : "False") << "\n";
            if (m_options.extXStart.hasTimeOffset) {
                stream << "  ExtXStart_TimeOffset = " << dms_to_s(m_options.extXStart.timeOffset) << "\n";
            }
            if (m_options.extXStart.hasCiscoTargetTuningTime) {
                stream << "  ExtXStart_CiscoTargetTuningTime = " << dms_to_s(m_options.extXStart.ciscoTargetTuningTime) << "\n";
            }
        }
    }

    if(!m_options.seekCommands.empty()) {
        stream << "  SeekCommands = ";
        for(abr::porting::list<SeekCommand>::const_iterator command = m_options.seekCommands.begin(); command != m_options.seekCommands.end(); ++command) {
            if (command->trickmodeChange) {
                stream << "*" << command->position << "@" << atv_to_s(command->triggerTime) << " ";
            } else if (command->streamChange) {
                stream << (command->setAudioStream ? "A&" : "S&") << command->language << "@" << atv_to_s(command->triggerTime) << " ";
            } else if (command->deliveryChange) {
                stream << (command->setDeliveryPaused ? "P" : "U") << "@" << atv_to_s(command->triggerTime) << " ";
            } else {
                stream << command->mode.value() << dms_to_s(command->position) << "@" << atv_to_s(command->triggerTime) << " ";
            }
        }
        stream << "\n";
    }

    if (!m_options.queryPositionCommands.empty()) {
        stream << "  ExpectPosition = ";
        for (abr::porting::list<QueryPositionCommand>::const_iterator command = m_options.queryPositionCommands.begin(); command != m_options.queryPositionCommands.end(); ++command) {
            stream << command->mode.value() << dms_to_s(command->expectedPosition) << "@" << atv_to_s(command->triggerTime) << "~" << dms_to_s(command->tolerance) << " ";
        }
        stream << "\n";
    }

    stream << "  TunePosition = " << m_options.tuneCommand.mode.value() << dms_to_s(m_options.tuneCommand.position) << "\n";

    stream << "  NetworkLatency = " << m_options.networkLatency;
    if (!m_options.networkLatencyChanges.empty()) {
        for (abr::porting::list<LatencyChange>::const_iterator lc = m_options.networkLatencyChanges.begin(); lc != m_options.networkLatencyChanges.end(); ++lc) {
            stream << "^" << dms_to_s(lc->latency) << "@" << atv_to_s(lc->activationTime) << " ";
        }
    }
    stream << "\n";

    stream << "  NetworkWebServerUsesChunkedTransfer = " << (m_options.webServerUsesChunkedTransfer ? "True" : "False") << "\n";

    if (!m_options.missingSegments.empty()) {
        stream << "  MissingSegments = ";
        for (abr::porting::list<unsigned long>::const_iterator seg = m_options.missingSegments.begin(); seg != m_options.missingSegments.end(); ++seg) {
            stream << *seg << " ";
        }
        stream << "\n";
    }
    if (!m_options.missingSegmentsVideoOnly.empty()) {
        stream << "  MissingSegments.VideoOnly = ";
        for (abr::porting::list<unsigned long>::const_iterator seg = m_options.missingSegmentsVideoOnly.begin(); seg != m_options.missingSegmentsVideoOnly.end(); ++seg) {
            stream << *seg << " ";
        }
        stream << "\n";
    }
    if (!m_options.missingSegmentsAudioOnly.empty()) {
        stream << "  MissingSegments.AudioOnly = ";
        for (abr::porting::list<unsigned long>::const_iterator seg = m_options.missingSegmentsAudioOnly.begin(); seg != m_options.missingSegmentsAudioOnly.end(); ++seg) {
            stream << *seg << " ";
        }
        stream << "\n";
    }
    if (!m_options.missingSegmentsSubtitlesOnly.empty()) {
        stream << "  MissingSegments.SubtitleOnly = ";
        for (abr::porting::list<unsigned long>::const_iterator seg = m_options.missingSegmentsSubtitlesOnly.begin(); seg != m_options.missingSegmentsSubtitlesOnly.end(); ++seg) {
            stream << *seg << " ";
        }
        stream << "\n";
    }

    if (!m_options.webServerOverrideChanges.empty()) {
        stream << "  OverrideWebServer = ";
        for (abr::porting::list<WebServerOverride>::const_iterator command = m_options.webServerOverrideChanges.begin(); command != m_options.webServerOverrideChanges.end(); ++command) {
            stream << command->statusCode << "@" << atv_to_s(command->activationTime) << " ";
        }
        stream << "\n";
    }

    stream << "  RetryIndexDownloads = " << (m_options.retryIndexDownloads ? "True" : "False") << "\n";
    stream << "  RetryContentDownloads = " << (m_options.retryContentDownloads ? "True" : "False") << "\n";

    stream << "  NetworkBandwidth = " << bps(m_options.networkBandwidth) << " ";
    for(abr::porting::list<RateChange>::const_iterator command = m_options.networkBandwidthChanges.begin(); command != m_options.networkBandwidthChanges.end(); ++command) {
        if(command->isInstant()) {
            stream << "^" << bps(command->targetBandwidth) << "@" << atv_to_s(command->activationTime) << " ";
        } else {
            stream << ">" << bps(command->targetBandwidth) << "@" << atv_to_s(command->activationTime) << "+" << dms_to_s(command->durationOfChange) << " ";
        }
    }
    stream << "\n";

    stream << "  Selection.tune.lowerBound = " << bps(m_options.selection._tune._lowerBoundBps) << "\n";
    stream << "  Selection.tune.minBufferedMs = " << bps(m_options.selection._tune._minContentBufferedMs) << "\n";
    stream << "  Selection.tune.targetDeadlineMs = " << bps(m_options.selection._tune._targetDeadlineMs) << "\n";

    stream << "  Selection.seek.lowerBound = " << bps(m_options.selection._seek._lowerBoundBps) << "\n";
    stream << "  Selection.seek.minBufferedMs = " << bps(m_options.selection._seek._minContentBufferedMs) << "\n";
    stream << "  Selection.seek.targetDeadlineMs = " << bps(m_options.selection._seek._targetDeadlineMs) << "\n";

    stream << "  Selection.underflow.lowerBound = " << bps(m_options.selection._underflow._lowerBoundBps) << "\n";
    stream << "  Selection.underflow.minBufferedMs = " << bps(m_options.selection._underflow._minContentBufferedMs) << "\n";
    stream << "  Selection.underflow.targetDeadlineMs = " << bps(m_options.selection._underflow._targetDeadlineMs) << "\n";

    stream << "  Selection.transition.fillToLookaheadMs = " << bps(m_options.selection._transitionPoints._fillToLookaheadMs) << "\n";
    stream << "  Selection.transition.lookaheadToFillMs = " << bps(m_options.selection._transitionPoints._lookaheadToFillMs) << "\n";
    stream << "  Selection.transition.maxBufferLevelMs = " << bps(m_options.selection._transitionPoints._maxBufferMs) << "\n";

}
