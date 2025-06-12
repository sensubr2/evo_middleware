/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "TesterOptions.h"
#include "PandaSettings.h"

#include <iostream>

Config& Config::get() {
    static Config options;
    return options;
}

int Config::munchCLOptions(int argc, char* argv[]) {
    abr::porting::vector<abr::porting::string> args;
    for (int i=1; i<argc; ++i)
        args.push_back(abr::porting::string(argv[i]));
    abr::porting::vector<abr::porting::string>::const_iterator i = args.begin();
    const char *defConfig = "tester.ini";
    for(; i != args.end(); ++i) {
        if (*i == "--no-color") {
            m_options.colorOption = 0;
        } else if (*i == "--color") {
            m_options.colorOption = 2;
        } else if (i->find("--") == 0) {
            std::cerr << "Unknown option: " << *i << std::endl;
            return EXIT_FAILURE;
        } else {
            if(!Config::get().parseIniFile(*i, m_options)) {
                std::cerr << "Invalid configuration file: %s\n" << *i << std::endl;
                return EXIT_FAILURE;
            } else {
                return 0;
            }
        }
    }
    if(!Config::get().parseIniFile(defConfig, m_options)) {
        ::printf("Invalid configuration file: %s\n", defConfig);
        return EXIT_FAILURE;
    }
    return 0;
}

bool Config::finalise(const Options& parsedOptions) {
    bool parsedOk = true;

    for (abr::porting::map<unsigned int, std::string>::const_iterator it = m_options.mUri.begin(); it != m_options.mUri.end(); ++it) {
        if (it->second.empty()) {
            std::cerr << "Audio languages configured, but audio stream bitrate is zero\n";
            parsedOk &= false;
        }
    }
    
    if (parsedOptions.webPort < -1 || parsedOptions.webPort > 65535) {
        std::cerr << "Audio languages configured, but audio stream bitrate is zero\n";
        parsedOk = false;
    }

    if(parsedOk) {
        m_options = parsedOptions;
        
        m_options.lowestLogLevel_Host = (!parsedOptions.lowestLogLevel_Host.isDefault()) ? parsedOptions.lowestLogLevel_Host.value() : parsedOptions.lowestLogLevel.value();
        m_options.lowestLogLevel_Http = (!parsedOptions.lowestLogLevel_Http.isDefault()) ? parsedOptions.lowestLogLevel_Http.value() : parsedOptions.lowestLogLevel.value();
    }
    return parsedOk;
}

void Config::setupConfig(ABR_SESSION_CONFIG& config) {
    memset(&config, 0, sizeof(ABR_SESSION_CONFIG));

    // Setup the session and protocol type
    config._sessionType = m_options.sessionType;
    config._protocolType = m_options.abrLibSelection;

    // Set other session parameters
    config._afterChangeTuneTimeMs = m_options.firstChunkAfterChangeTime;
    config._ptsBurstAdaptationMs = m_options.ptsBurstAdaptationMs;
    config._delayStartMs = m_options.delayStart;
    config._reviewBufferExpirationNoticeMs = m_options.reviewBufferExpirationNotice;
    config._maximumMemoryPoolSize = m_options.memoryPoolSize;
    config._maxDeliveryPerHandleData = 500000;
    config._livePointGuardMs = m_options.livePointGuard;
    config._enableVirtualLivePoint = m_options.virtualLivePoint;

    config._cappedBufferLevelMs = m_options.useAsyncBufferLimitMs;
    config._selection._transitionPoints._maxBufferMs = m_options.useAsyncBufferLimitMs;

    // Set decrytion parameters - these are the setting used by MS
    // The value _blockSizeMin == 1 is meaningless since it can never be smaller than _blockSizeStep.
    config._decrypt._blockSizeMax = m_options.decryptBlockSizeMax;
    config._decrypt._blockSizeMin = m_options.decryptBlockSizeMin;
    config._decrypt._blockSizeStep = m_options.decryptBlockSizeStep;
    config._decrypt._blockAddressAlignment = 0;
    config._decrypt._destBuff = 0;
    config._decrypt._destBuffLength = 0;
    config._decrypt._inPlace = 1;
    config._selection._tune._targetDeadlineMs = 2500;
    config._selection._seek._targetDeadlineMs = 2500;
    config._selection._underflow._targetDeadlineMs = 2500;
    config._selection._tune._minContentBufferedMs = 1;
    config._selection._seek._minContentBufferedMs = 1;
    config._selection._underflow._minContentBufferedMs = 1;

    //enable PANDA
    config._strategyType = m_options.strategy;
    TestSetPandaSettings(abr::PANDA_APPLY_ALL, m_options.pandaSettings);

    // memory pool
    config._maximumAudioMemoryPoolSize = m_options.audioMemoryPoolSize;
    config._maximumSubtitleMemoryPoolSize = m_options.subtitleMemoryPoolSize;

    config._maximumDownloadManifestSize = static_cast<unsigned long>(m_options.maximumManifestDownloadSize);

    config._flushCapabilities = ABR_SESSION_CONFIG::FlushPartialMedia; //FlushAllMedia;

    config._cappedIframeToDeliver = m_options.cappedIframeToDeliver;
    config._payloadThresholdPercentage = m_options.payloadThresholdPercentage;
    config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    config._thumbnailPreferredIntervalMs = m_options.prefferedThumbnailInterval;
}
