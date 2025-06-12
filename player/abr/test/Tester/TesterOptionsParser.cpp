/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "TesterOptions.h"

#include <string>
#include <map>
#include <iostream>
#include <sstream>

// anonymous namespace to hide internal functions with generic names from clashing
// toLower() is the main problem
namespace {

bool isWhitespace(char c) {
    switch(c)
    {
    case ' ':
    case '\t':
    case '\r':
    case '\n':
        return true;
    default:
        return false;
    };
}

std::string trim(const std::string& str) {
    std::string trimmed;
    std::string::const_iterator start = str.begin();
    std::string::const_iterator end = str.end();
    while(start != end) {
        if(isWhitespace(*start)) {
            ++start;
        } else {
            break;
        }
    }
    if(start != end) {
        --end;
        while(start != end) {
            if(isWhitespace(*end)) {
                --end;
            } else {
                break;
            }
        }
        ++end;
    }
    trimmed.assign(start, end);
    return trimmed;
}

std::string toLower(const std::string& str) {
    const int upperLowerDiff = 'Z' - 'z';
    std::string lowered;
    lowered.reserve(str.size());
    for(std::string::const_iterator it = str.begin(); it != str.end(); ++it) {
        if(*it >= 'A' && *it <= 'Z') {
            lowered.push_back(*it - upperLowerDiff);
        } else {
            lowered.push_back(*it);
        }
    }
    return lowered;
}

template<typename T>
T getNumber(const std::string& str) {
    std::istringstream ss(str);
    T num = T();
    ss >> num;
    return num;
}

bool parseBooleanValue(const std::string& name, const std::string& value, bool &parsedValue) {
    bool parsedOk = true;
    const std::string lowerValue = toLower(value);

    if(lowerValue == "true") {
        parsedValue = true;
    } else if(lowerValue == "false") {
        parsedValue = false;
    } else if(lowerValue == "1") {
        parsedValue = true;
    } else if(lowerValue == "0") {
        parsedValue = false;
    } else {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

template<typename T>
bool parseNumber(const std::string& name, const std::string& value, T &parsedValue) {
    Primitive<bool, true> parsedOk;
    if(!value.empty()) {
        parsedValue = getNumber<T>(value);
    } else {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

typedef bool(*OptionParserFunc)(Options& options, const std::string&, const std::string&, const uint16_t);
typedef std::map<std::string, OptionParserFunc> OptionParserMap;

bool parseUri(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.mUri[sessionId - 1] = value;
    if(value.empty()) {
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parseDump(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.mDump[sessionId - 1] = value;
    if(value.empty()) {
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parseLogLevel(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.lowestLogLevel);
}
bool parseLogLevelHost(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.lowestLogLevel_Host);
}
bool parseLogLevelHttp(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.lowestLogLevel_Http);
}
bool parseSeekPosition(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.seekPosition);
}
bool parseSeekRelativePosition(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.seekRelativePosition);
}
bool parseStopChunkCount(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.stopChunkCount);
}
bool parseFirstChunkAfterChangeTime(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.firstChunkAfterChangeTime);
}
bool parsePtsBurstAdaptationMs(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<short>(name, value, options.ptsBurstAdaptationMs);
}
bool parseTestAction(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.testAction = value;
    return parsedOk;
}
bool parseSessionType(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    switch(getNumber<int>(value))
    {
    case ABR_SESSION_TYPE_PLAYBACK:
        options.sessionType = ABR_SESSION_TYPE_PLAYBACK;
        break;
    case ABR_SESSION_TYPE_DOWNLOAD:
        options.sessionType = ABR_SESSION_TYPE_DOWNLOAD;
        break;
    case ABR_SESSION_TYPE_NRTRECORDING:
        options.sessionType = ABR_SESSION_TYPE_NRTRECORDING;
        break;
    default:
        parsedOk = false;
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        break;
    }
    return parsedOk;
}
bool parseRetryDownload(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    switch (getNumber<int>(value))
    {
    case ABR_DONT_RETRY:
        options.retryDownload = ABR_DONT_RETRY;
        break;
    case ABR_RETRY:
        options.retryDownload = ABR_RETRY;
        break;
    default:
        parsedOk = false;
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        break;
    }
    return parsedOk;
}
bool parseContentDownloadLocation(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.contentDownloadLocation = value;
    return parsedOk;
}
bool parseHandleProximityChange(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.handleProximityChange);
}
bool parsePreProcessType(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    switch (getNumber<int>(value))
    {
    case 0:
        options.preProcessType = 0;
        break;
    case 1:
        options.preProcessType = 1;
        break;
    default:
        parsedOk = false;
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        break;
    }
    return parsedOk;
}
bool parseDecryptKey(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.decryptKey = value;
    return parsedOk;
}
bool parseMemoryPoolSize(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.memoryPoolSize);
}
bool parseAudioMemoryPoolSize(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.audioMemoryPoolSize);
}
bool parseSubtitleMemoryPoolSize(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.subtitleMemoryPoolSize);
}
bool parsePayloadThreshold(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.payloadThresholdPercentage);
}
bool parsePrefferedThumbnailInterval(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.prefferedThumbnailInterval);
}
bool parseAbrLibSelection(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    switch(getNumber<int>(value))
    {
    case ABR_PROTOCOL_TYPE_NDS:
        options.abrLibSelection = ABR_PROTOCOL_TYPE_NDS;
        break;
    default:
        parsedOk = false;
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
        break;
    }
    return parsedOk;
}
bool parseLivePointGuard(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.livePointGuard);
}
bool parseVirtualLivePoint(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.virtualLivePoint);
}
bool parseStrategyType(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    if(value.compare("adaptive")) {
        options.strategy = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    } else if(value.compare("cooperative")) {
        options.strategy = ABR_STRATEGY_COOPERATIVE;
    } else {
        options.strategy = ABR_STRATEGY_SELFISH;
    }
    return true;
}
bool parsePandaProbeBandwidth(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    bool parsedOk = parseNumber<BitsPerSecond>(name, value, options.pandaSettings._probeBandwidth);
    if (options.pandaSettings._probeBandwidth <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePandaProbeConvergenceRate(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    bool parsedOk = parseNumber<float>(name, value, options.pandaSettings._probeConvergenceRate);
    if (options.pandaSettings._probeConvergenceRate < 0 || options.pandaSettings._probeConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePandaBufferConvergenceRate(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    bool parsedOk = parseNumber<float>(name, value, options.pandaSettings._bufferConvergenceRate);
    if (options.pandaSettings._bufferConvergenceRate < 0 || options.pandaSettings._bufferConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePandaSmoothingConvergenceRate(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    bool parsedOk = parseNumber<float>(name, value, options.pandaSettings._smoothingConvergenceRate);
    if (options.pandaSettings._smoothingConvergenceRate < 0 || options.pandaSettings._smoothingConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePandaUpshiftSafetyMargin(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    bool parsedOk = parseNumber<float>(name, value, options.pandaSettings._upshiftSafetyMargin);
    if (options.pandaSettings._upshiftSafetyMargin < 0 || options.pandaSettings._upshiftSafetyMargin > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePandaTargetBufferLevel(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    std::cerr << "Option '" << name << "' has been depricated, use 'UseAsyncBufferLimitMs' instead\n";
    return false;
}
bool parsePreferredLanguage(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.preferredLanguage = value;
    return parsedOk;
}
bool parseSecondPreferredLanguage(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.secondPreferredLanguage = value;
    return parsedOk;
}
bool parsePreferredAudioCodec(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    options.preferredAudioCodec = value;
    return parsedOk;
}
bool parseAudioPreferInternalStream(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.audioPreferInternalStreamAudio);
}
bool parseBulkLocalisation(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.simulateBulkLocalisation);
}
bool parseDecryptionCalculatesReferencePts(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.decryptionCalculatesReferencePTS);
}
bool parseDecryptionMinimumDelay(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.decryptionMinimumDelay);
}
bool parseDecryptBufferLength(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.decryptBufferLength);
}
bool parseDecryptBlockSizeMax(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.decryptBlockSizeMax);
}
bool parseDecryptBlockSizeMin(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.decryptBlockSizeMin);
}
bool parseDecryptBlockSizeStep(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.decryptBlockSizeStep);
}
bool parseUseAsyncInterface(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.useAsyncInterface);
}
bool parseUseAsyncHttpFrees(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.useAsyncHttpFrees);
}
bool parseUseAsyncCircularBuffer(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.useAsyncCircularBuffer);
}
bool parseUseAsyncBufferLimitMs(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.useAsyncBufferLimitMs);
}
bool parseClearLogFile(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.clearLogFile);
}
bool parseWebPort(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.webPort);
}
bool parseDelayStart(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.delayStart);
}
bool parseReviewBufferExpirationNotice(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.reviewBufferExpirationNotice);
}
bool parseTestScenario(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    const std::string lowerValue = toLower(value);

    if(lowerValue == toLower("NormalPlayback")) {
        options.testScenario = Options::normalPlayback;
    } else if(lowerValue == toLower("RetryingSeekAttempts")) {
        options.testScenario = Options::testRetryingSeekAttempts;
    } else if (lowerValue == toLower("RetryingRelativeSeekAttempts")) {
        options.testScenario = Options::testRetryingRelativeSeekAttempts;
    } else if(lowerValue == toLower("PauseResume")) {
        options.testScenario = Options::testPauseResume;
    } else if(lowerValue == toLower("FFwd")) {
        options.testScenario = Options::testFFwd;
    } else if(lowerValue == toLower("Rev")) {
        options.testScenario = Options::testRev;
    } else if(lowerValue == toLower("FFwdRev")) {
        options.testScenario = Options::testFFwdRev;
    } else if (lowerValue == toLower("Resync")) {
        options.testScenario = Options::testResync;
    } else if(lowerValue == toLower("TriggerRefreshStreams")) {
        options.testScenario = Options::testTriggeringRefreshStreams;
    }
    else {
        parsedOk = false;
        std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
    }
    return parsedOk;
}
bool parseFrequencyInMs(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.frequencyInMs);
}
bool parseRepetitions(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<int>(name, value, options.repetitions);
}
bool parseDisableSubtitlesAfterRetries(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.disableSubtitlesAfterRetries);
}
bool parseDisableAudioAfterRetries(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.disableAudioAfterRetries);
}
bool parseTrickModeSpeed(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    int speed = 0;
    parseNumber<int>(name, value, speed);
    if(speed > 500 || speed < -500) {
        options.trickModeSpeed = speed;
        return true;
    }
    std::cerr << "Option '" << name << "' has invalid value: " << value << "\n";
    return false;
}
bool parseCappedIframeToDeliver(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<long>(name, value, options.cappedIframeToDeliver);
}
bool parsePreviousSessionBandwidth(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<BitsPerSecond>(name, value, options.previousSessionBandwidth);
}

bool parseStaticKeyIdTable(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    std::string::size_type comma = value.find(',');
    std::vector<std::string> entries;
    // split based on commas - assume no commas within quotes!
    if (comma == std::string::npos) {
        entries.push_back(value);
    } else {
        std::string::size_type prev = 0;
        do {
            if (comma == std::string::npos) {
                entries.push_back(value.substr(prev, std::string::npos));
                prev = comma;
            } else {
                entries.push_back(value.substr(prev, comma - prev));
                prev = comma + 1;
                comma = value.find(',', prev);
            }
        } while (prev != std::string::npos && prev != value.size());
    }

    for (std::vector<std::string>::const_iterator it = entries.begin(); it != entries.end(); ++it) {
        std::string key;
        std::string value;
        std::string::size_type colon = it->find(':');
        if (colon == std::string::npos) {
            key = trim(*it);
        } else {
            key = trim(it->substr(0, colon));
            value = trim(it->substr(colon + 1));
        }
        if(key.size() >= 2 && key[0] == '"' && key[key.size()-1] == '"') {
            key = key.substr(1, key.size() - 2);
        }
        if (value.size() >= 2 && value[0] == '"' && value[value.size() - 1] == '"') {
            value = value.substr(1, value.size() - 2);
        }
        options.staticKeyIdTable[key] = value;
    }
    return true;
}
bool parseKeystoreHost(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    Primitive<bool, true> parsedOk;
    if (value.find(":/") != std::string::npos) {
        // trying to use http url for host and port ?
        parsedOk = false;
    }
    options.keystoreHost = value;
    return parsedOk;
}
bool parseGetLastDisplayPtsCallbackAvailable(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.getLastDisplayPtsCallbackAvailable);
}
bool parseUseUnpacedDeliverer(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.useUnpacedDeliverer);
}

bool parseSetHandleStatistics(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.setHandleStatistics);
}

bool parseNumberOfSessions(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.numberOfSessions);
}

bool parseWaitMsBeforeStreamingReady(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<unsigned int>(name, value, options.waitMsBeforeStreamingReady);
}

bool parseMaximumManifestDownloadSize(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseNumber<long>(name, value, options.maximumManifestDownloadSize);
}

bool commaSeperatedToVector(abr::porting::vector<abr::porting::string> &items, const std::string& value) {
    bool parsedOk = true;
    items.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() ) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if((!substr.empty()) && (substr.length() > 0)) {
            items.push_back(substr);
        }
    }

    return parsedOk;
}

bool parsePrivateHeaders(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return commaSeperatedToVector(options.privateHeaders, value);
}

bool parseDashPeriodSkipList(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return commaSeperatedToVector(options.dashPeriodSkipList, value);
}

bool parseProductionOnlyLogs(Options& options, const std::string& name, const std::string& value, const uint16_t sessionId) {
    return parseBooleanValue(name, value, options.productionOnlyLogs);
}

OptionParserMap getOptionParser()
{
    OptionParserMap optionParser;
    optionParser[toLower("Uri")] = parseUri;
    optionParser[toLower("Dump")] = parseDump;
    optionParser[toLower("LogLevel")] = parseLogLevel;
    optionParser[toLower("LogLevel.Host")] = parseLogLevelHost;
    optionParser[toLower("LogLevel.Http")] = parseLogLevelHttp;
    optionParser[toLower("SeekPosition")] = parseSeekPosition;
    optionParser[toLower("seekRelativePosition")] = parseSeekRelativePosition;
    optionParser[toLower("StopChunkCount")] = parseStopChunkCount;
    optionParser[toLower("FirstChunkAfterChangeTime")] = parseFirstChunkAfterChangeTime;
    optionParser[toLower("PtsBurstAdaptationMs")] = parsePtsBurstAdaptationMs;
    optionParser[toLower("TestAction")] = parseTestAction;
    optionParser[toLower("SessionType")] = parseSessionType;
    optionParser[toLower("RetryDownload")] = parseRetryDownload;
    optionParser[toLower("ContentDownloadLocation")] = parseContentDownloadLocation;
    optionParser[toLower("HandleProximityChange")] = parseHandleProximityChange;
    optionParser[toLower("PreProcessType")] = parsePreProcessType;
    optionParser[toLower("DecryptKey")] = parseDecryptKey;
    optionParser[toLower("MemoryPoolSize")] = parseMemoryPoolSize;
    optionParser[toLower("AudioMemoryPoolSize")] = parseAudioMemoryPoolSize;
    optionParser[toLower("SubtitleMemoryPoolSize")] = parseSubtitleMemoryPoolSize;
    optionParser[toLower("AbrLibSelection")] = parseAbrLibSelection;
    optionParser[toLower("LivePointGuard")] = parseLivePointGuard;
    optionParser[toLower("VirtualLivePoint")] = parseVirtualLivePoint;
    optionParser[toLower("StrategyType")] = parseStrategyType;
    optionParser[toLower("Panda.probeBandwidth")] = parsePandaProbeBandwidth;
    optionParser[toLower("Panda.probeConvergenceRate")] = parsePandaProbeConvergenceRate;
    optionParser[toLower("Panda.bufferConvergenceRate")] = parsePandaBufferConvergenceRate;
    optionParser[toLower("Panda.smoothingConvergenceRate")] = parsePandaSmoothingConvergenceRate;
    optionParser[toLower("Panda.upshiftSafetyMargin")] = parsePandaUpshiftSafetyMargin;
    optionParser[toLower("Panda.targetBufferLevel")] = parsePandaTargetBufferLevel;
    optionParser[toLower("PreferredLanguage")] = parsePreferredLanguage;
    optionParser[toLower("SecondPreferredLanguage")] = parseSecondPreferredLanguage;
    optionParser[toLower("PreferredAudioCodec")] = parsePreferredAudioCodec;
    optionParser[toLower("AudioPreferInternalStream")] = parseAudioPreferInternalStream;
    optionParser[toLower("BulkLocalisation")] = parseBulkLocalisation;
    optionParser[toLower("DecryptionCalculatesReferencePts")] = parseDecryptionCalculatesReferencePts;
    optionParser[toLower("DecryptionMinimumDelay")] = parseDecryptionMinimumDelay;
    optionParser[toLower("DecryptBufferLength")] = parseDecryptBufferLength;
    optionParser[toLower("DecryptBlockSizeMax")] = parseDecryptBlockSizeMax;
    optionParser[toLower("DecryptBlockSizeMin")] = parseDecryptBlockSizeMin;
    optionParser[toLower("DecryptBlockSizeStep")] = parseDecryptBlockSizeStep;
    optionParser[toLower("UseAsyncInterface")] = parseUseAsyncInterface;
    optionParser[toLower("UseAsyncHttpFrees")] = parseUseAsyncHttpFrees;
    optionParser[toLower("UseAsyncCircularBuffer")] = parseUseAsyncCircularBuffer;
    optionParser[toLower("UseAsyncBufferLimitMs")] = parseUseAsyncBufferLimitMs;
    optionParser[toLower("ClearLogFile")] = parseClearLogFile;
    optionParser[toLower("ProductionOnlyLogs")] = parseProductionOnlyLogs;
    // old option names
    optionParser[toLower("temp.testasyncinterface")] = parseUseAsyncInterface;
    optionParser[toLower("temp.testasynchttpfrees")] = parseUseAsyncHttpFrees;
    optionParser[toLower("temp.testasynccircularbuffer")] = parseUseAsyncCircularBuffer;
    optionParser[toLower("temp.testasyncbufferlimitms")] = parseUseAsyncBufferLimitMs;
    optionParser[toLower("temp.clearlogfile")] = parseClearLogFile;
    
    optionParser[toLower("WebPort")] = parseWebPort;
    
    optionParser[toLower("DelayStart")] = parseDelayStart;
    optionParser[toLower("ReviewBufferExpirationNotice")] = parseReviewBufferExpirationNotice;
    
    optionParser[toLower("TestScenario")] = parseTestScenario;
    optionParser[toLower("FrequencyInMs")] = parseFrequencyInMs;
    optionParser[toLower("Repetitions")] = parseRepetitions;
    optionParser[toLower("DisableSubtitlesAfterRetries")] = parseDisableSubtitlesAfterRetries;
    optionParser[toLower("DisableAudioAfterRetries")] = parseDisableAudioAfterRetries;
    optionParser[toLower("TrickModeSpeed")] = parseTrickModeSpeed;
    optionParser[toLower("cappedIframeToDeliver")] = parseCappedIframeToDeliver;
    
    optionParser[toLower("PreviousSessionBandwidth")] = parsePreviousSessionBandwidth;

    optionParser[toLower("StaticKeyIdTable")] = parseStaticKeyIdTable;
    optionParser[toLower("KeystoreHost")] = parseKeystoreHost;
    
    optionParser[toLower("getLastDisplayPtsCallbackAvailable")] = parseGetLastDisplayPtsCallbackAvailable;
    optionParser[toLower("useUnpacedDeliverer")] = parseUseUnpacedDeliverer;
    optionParser[toLower("SetHandleStatistics")] = parseSetHandleStatistics;

    optionParser[toLower("NumberOfSessions")] = parseNumberOfSessions;

    optionParser[toLower("WaitMsBeforeStreamingReady")] = parseWaitMsBeforeStreamingReady;

    optionParser[toLower("MaximumManifestDownloadSize")] = parseMaximumManifestDownloadSize;

    optionParser[toLower("PrivateHeaders")] = parsePrivateHeaders;
    optionParser[toLower("DashPeriodSkipList")] = parseDashPeriodSkipList;
    optionParser[toLower("PayloadThreshold")] = parsePayloadThreshold;
    optionParser[toLower("PrefferedThumbnailInterval")] = parsePrefferedThumbnailInterval;

    return optionParser;
};

} // namespace

struct ReadFileWithoutComments
{
private:
    // safe bool idiom
    typedef void (ReadFileWithoutComments::*bool_type)() const;
    void this_type_does_not_support_comparisons() const {}

    std::ifstream m_file;
public:
    // Value that can be used in boolean contexts but can not be mistaken for a bool type
    operator bool_type() const {
        return (m_file) ? &ReadFileWithoutComments::this_type_does_not_support_comparisons : 0;
    }

    ReadFileWithoutComments(const std::string& filename)
        : m_file(filename.c_str())
    {}

    /**
     * @returns the next non-blank, non-comment line
     */
    std::string getline() {
        std::string line;
        do {
            std::getline(m_file, line);
            std::string trimmed = trim(line);
            if (trimmed.compare(0, 2, "//") == 0) {
                // ignore comments
                line.clear();
            }
        } while (line.empty() && m_file);
        return line;
    }
};

bool Config::parseIniFile(const std::string& filename, Options& initOptions) {

    bool parsedOk = false;

    ReadFileWithoutComments reader(filename);
    if(reader) {
        Options parsedOptions = initOptions;
        const OptionParserMap optionParser = getOptionParser();

        parsedOk = true;
        int braceCounter = 0;
        std::string multiLineName;
        std::string multiLineValue;
        while(reader && parsedOk) {
            std::string line = reader.getline();
            if (braceCounter == 0) {
                std::string::size_type equals = line.find('=');
                if (equals != std::string::npos) {
                    std::string name = trim(line.substr(0, equals));
                    std::string::size_type dot = name.find('.');
                    uint16_t sessionId = 0;
                    if (dot != std::string::npos) {
                        sessionId = getNumber<uint16_t>(name.substr(dot + 1));
                        if (sessionId != 0) {
                            name = name.substr(0, dot);
                        }
                    }

                    std::string value = line.substr(equals + 1);
                    std::string::size_type pos = value.find('{');
                    if (pos != std::string::npos) {
                        braceCounter = 1;
                        multiLineName = name;
                        ++pos;
                        while (pos != value.size()) {
                            if (value[pos] == '{') {
                                ++braceCounter;
                            }
                            if (value[pos] == '}') {
                                --braceCounter;
                            }
                            if (braceCounter == 0) {
                                value = multiLineValue;
                                multiLineValue.clear();
                                break;
                            }
                            multiLineValue.push_back(value[pos]);
                            ++pos;
                        }
                    }

                    if (braceCounter == 0) {
                        std::string lowerName = toLower(name);
                        OptionParserMap::const_iterator parser = optionParser.find(lowerName);
                        if (parser == optionParser.end()) {
                            std::cerr << "Unknown option: " << name << "\n";
                        } else {
                            parsedOk = parser->second(parsedOptions, name, trim(value), sessionId);
                        }
                    }
                }
            } else {
                std::string::size_type pos = 0;
                while (pos != line.size()) {
                    if (line[pos] == '{') {
                        ++braceCounter;
                    }
                    if (line[pos] == '}') {
                        --braceCounter;
                    }
                    if (braceCounter == 0) {
                        break;
                    }
                    multiLineValue.push_back(line[pos]);
                    ++pos;
                }

                if (braceCounter == 0) {
                    std::string lowerName = toLower(multiLineName);
                    OptionParserMap::const_iterator parser = optionParser.find(lowerName);
                    if (parser == optionParser.end()) {
                        std::cerr << "Unknown option: " << multiLineName << "\n";
                    } else {
                        parsedOk = parser->second(parsedOptions, multiLineName, trim(multiLineValue), 1);
                    }
                }
            }
        }
        if(parsedOk) {
            parsedOk = finalise(parsedOptions);
        }
    } else {
        // no file, use defaults
        Options defaultOptions = initOptions;
        parsedOk = finalise(defaultOptions);
    }
    return parsedOk;
}
