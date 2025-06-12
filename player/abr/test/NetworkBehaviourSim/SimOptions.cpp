/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "SimOptions.h"

#include <iostream>

ConfigOptions& ConfigOptions::get() {
    static ConfigOptions options;
    return options;
}

ConfigOptions::ConfigOptions() {
}

void ConfigOptions::setBaseUri(const std::string& baseUri) {
    m_options.baseUri = baseUri;
}
void ConfigOptions::setTimeOffset(DurationMs offset) {
    m_options.timeOffset = offset;
}

bool ConfigOptions::finalise(const Options& parsedOptions) {
    bool parsedOk = true;

    if (parsedOptions.useRealLocalContent) {
        if (parsedOptions.diskBaseDirectory.empty()) {
            std::cerr << "Can't have LocalContentManifest without LocalContentDirectory\n";
            parsedOk = false;
        }
        if (parsedOptions.diskManifestName.empty()) {
            std::cerr << "Can't have LocalContentDirectory without LocalContentManifest\n";
            parsedOk = false;
        }
    } else {
        if (!parsedOptions.audioLanguages.empty() && parsedOptions.audioStreamBitrate == 0) {
            std::cerr << "Audio languages configured, but audio stream bitrate is zero\n";
            parsedOk = false;
        }

        if (parsedOptions.bitrateProfile.empty()) {
            std::cerr << "No BitrateProfiles specified\n";
            parsedOk = false;
        }
        if (parsedOptions.extXStart.enableTag && !parsedOptions.extXStart.hasTimeOffset) {
            std::cerr << "Can't add EXT-X-START tag without a TIME-OFFSET\n";
            parsedOk = false;
        }

        for (abr::porting::vector<BitsPerSecond>::const_iterator bitrate = parsedOptions.bitrateProfile.begin(); bitrate != parsedOptions.bitrateProfile.end(); ++bitrate) {
            if (parsedOptions.audioStreamBitrate >= *bitrate) {
                std::cerr << "Audio stream bitrate must be less than video stream bitrate\n";
                parsedOk = false;
                break;
            }
        }
        if (parsedOptions.segmentDuration.empty()) {
            std::cerr << "No SegmentDuration specified\n";
            parsedOk = false;
        }
        if (parsedOptions.numberOfSegments == 0) {
            std::cerr << "NumberOfSegments not specified\n";
            parsedOk = false;
        }
    }

    if (!parsedOptions.pandaSettingsLive.validate() || !parsedOptions.pandaSettingsVod.validate()) {
        std::cerr << "Invalid PANDA settings provided\n";
        parsedOk = false;
    }

    if(parsedOk) {
        m_options = parsedOptions;
        // baseUri is not accessible from ini file, reset it here to reasonable value
        m_options.baseUri = "http://test/";

        if (parsedOptions.useRealLocalContent) {
            m_options.testTimeout = 999999999;
            m_options.bitrateProfile.clear();
            m_options.audioLanguages.clear();
            m_options.audioStreamBitrate = 0;
            m_options.firstVideoPts.invalidate();
            m_options.firstAudioPts.invalidate();
            m_options.firstSubtitlePts.invalidate();
            m_options.segmentDuration.clear();
            m_options.numberOfSegments = 0;
            m_options.extXStart = abr::ExtXStart();

            if (!(*m_options.diskBaseDirectory.rbegin() == '/' || *m_options.diskBaseDirectory.rbegin() == '\\')) {
                m_options.diskBaseDirectory.append(1, '/');
            }
        } else {
            if (m_options.audioLanguages.empty()) {
                m_options.audioStreamBitrate = 0;
            }

            if(m_options.useUnknownSegmentPTS) {
                // if not set, use invalid PTS values
            } else {
                if (!m_options.firstVideoPts.isValid()) {
                    m_options.firstVideoPts = iso13818_1::PCR(0);
                }
                if (!m_options.firstAudioPts.isValid()) {
                    m_options.firstAudioPts = m_options.firstVideoPts;
                }
                if (!m_options.firstSubtitlePts.isValid()) {
                    m_options.firstSubtitlePts = m_options.firstVideoPts;
                }
            }

            DurationMs totalDuration = 0;
            for (unsigned int counter = 0; counter < m_options.numberOfSegments; ++counter) {
                totalDuration += m_options.segmentDuration[counter % m_options.segmentDuration.size()];
            }

            // worst-case every seek returns to begining increase duration to match
            totalDuration *= 1 + m_options.seekCommands.size();

            if (m_options.testType == ABR_ASSET_TYPE_VOD) {
                AbsoluteTimeValue timeout = static_cast<AbsoluteTimeValue>(totalDuration * 1.2);
                m_options.testTimeout = timeout;
            } else {
                m_options.testTimeout = totalDuration;
            }

            if (m_options.testTimeout < static_cast<AbsoluteTimeValue>(m_options.stopSimulationAfter)) {
                m_options.testTimeout = static_cast<AbsoluteTimeValue>(m_options.stopSimulationAfter);
            }
        }
    }

    return parsedOk;
}

void ConfigOptions::setupConfig(ABR_SESSION_CONFIG& config) {

    config._selection = m_options.selection;
    config._strategyType = m_options.bandwidthStrategy;
    config._behaviourWithoutObservedThroughput = m_options.behaviourWithoutObservedThroughput;
    config._reviewBufferExpirationNoticeMs = static_cast<unsigned long>(m_options.reviewBufferExpirationNotice);
    config._enableVirtualLivePoint = m_options.enableVirtualLivePoint;
    config._livePointGuardMs = static_cast<unsigned long>(m_options.livePointGuard);
    config._networkUnavailableBackoffMs = static_cast<unsigned long>(m_options.networkUnavailableBackoff);
    config._defaultSegmentDurationMs = static_cast<unsigned long>(m_options.defaultSegmentDuration);
}

std::ostream& ConfigOptions::getLogger() {
    if(m_logToFile) {
        if(!m_logFile.is_open()) {
            m_logFile.open(m_logFilename.c_str(), std::ios::app);
        }
        return m_logFile;
    } else {
        return std::cout;
    }
}
