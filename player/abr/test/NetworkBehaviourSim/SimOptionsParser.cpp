/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "SimOptions.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>

// INPUT OPTIONS CONFIG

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

std::string& trim(std::string& str) {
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
    if(end != str.begin()) {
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
    str.swap(trimmed);
    return str;
}

std::string& toLower(std::string& str) {
    const int upperLowerDiff = 'Z' - 'z';
    for(std::string::iterator it = str.begin(); it != str.end(); ++it) {
        if(*it >= 'A' && *it <= 'Z') {
            *it -= upperLowerDiff;
        }
    }
    return str;
}

std::string toLower(const char* const constStr) {
    std::string str = constStr;
    toLower(str);
    return str;
}

template<typename T>
T getNumber(const std::string& str) {
    std::istringstream ss(str);
    T num = T();
    ss >> num;
    return num;
}

BitsPerSecond getBitrate(const std::string& str) {
    std::istringstream ss(str);
    double num = 0;
    ss >> num;
    char multiplier = ' ';
    ss >> multiplier;

    BitsPerSecond rate = static_cast<BitsPerSecond>(num);
    switch(multiplier)
    {
    case 'M':
    case 'm':
        rate = abr::Mbps(num);
        break;
    case 'K':
    case 'k':
        rate = abr::Kbps(num);
        break;
    default:
        break;
    };
    return rate;
}

DurationMs getDurationMs(const std::string& str) {
    std::istringstream ss(str);
    double num = 0;
    ss >> num;
    char multiplier = ' ';
    ss >> multiplier;

    std::string remaining;
    ss >> remaining;

    // value that is half the size of the smallest DurationMs, to ensure rounding works as expected
    static const double epsilon = (0.5 / 1000);
    DurationMs duration = static_cast<DurationMs>(num + epsilon);
    switch(multiplier)
    {
    case 'S':
    case 's':
        duration = static_cast<DurationMs>(num * 1000 + epsilon);
        break;
    case 'M':
    case 'm':
        duration = static_cast<DurationMs>(num * 60 * 1000 + epsilon);
        break;
    case 'H':
    case 'h':
        duration = static_cast<DurationMs>(num * 60 * 60 * 1000 + epsilon );
        break;
    default:
        break;
    };
    if (!remaining.empty()) {
        duration += getDurationMs(remaining);
    }
    return duration;
}

DurationNanos getDurationNanos(const std::string& str) {
    std::istringstream ss(str);
    double num = 0;
    ss >> num;
    char multiplier = ' ';
    ss >> multiplier;

    std::string remaining;
    ss >> remaining;

    // value that is half the size of the smallest DurationNanos, to ensure rounding works as expected
    static const double epsilon = (0.5 / 1000000000);
    DurationNanos duration = static_cast<DurationNanos>(num + epsilon);
    switch (multiplier)
    {
    case 'S':
    case 's':
        duration = abr::DurationHelpers::Secs(num + epsilon);
        break;
    case 'M':
    case 'm':
        duration = abr::DurationHelpers::Secs(num * 60 + epsilon);
        break;
    case 'H':
    case 'h':
        duration = abr::DurationHelpers::Secs(num * 60 * 60 + epsilon);
        break;
    default:
        break;
    };
    if (!remaining.empty()) {
        duration += getDurationNanos(remaining);
    }
    return duration;
}

AbsoluteTimeValue getAbsoluteTimeValue(const std::string& str) {
    std::istringstream ss(str);
    double num = 0;
    ss >> num;
    char multiplier = ' ';
    ss >> multiplier;

    AbsoluteTimeValue value = static_cast<AbsoluteTimeValue>(num);
    switch(multiplier)
    {
    case 'S':
    case 's':
        value = static_cast<AbsoluteTimeValue>(num * 1000);
        break;
    default:
        break;
    };
    return value;
}

bool parseBooleanValue(const std::string& name, const std::string& value, bool &parsedValue) {
    bool parsedOk = true;
    std::string lowerValue = value;
    toLower(lowerValue);

    if(lowerValue == "true") {
        parsedValue = true;
    } else if(lowerValue == "false") {
        parsedValue = false;
    } else {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseDurationMsValue(const std::string& name, const std::string& value, DurationMs &parsedValue) {
    bool parsedOk = true;
    parsedValue = getDurationMs(value);
    if(parsedValue < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

typedef bool(*OptionParserFunc)(Options& options, const std::string&, const std::string&);
typedef std::map<std::string, OptionParserFunc> OptionParserMap;

bool parseTestType(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    std::string lowerValue = value;
    toLower(lowerValue);

    if(lowerValue == "live") {
        options.testType = ABR_ASSET_TYPE_LIVE;
    } else if(lowerValue == "event") {
        options.testType = ABR_ASSET_TYPE_GROWING_VOD;
    } else if(lowerValue == "vod") {
        options.testType = ABR_ASSET_TYPE_VOD;
    } else {
        std::cerr << "Option '" << name << "' has Unknown value: " << value << "\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseContentType(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    std::string lowerValue = value;
    toLower(lowerValue);

    if(lowerValue == "hls") {
        options.contentType = abr::test::HLS;
    } else if(lowerValue == "dash") {
        options.contentType = abr::test::DASH;
    } else {
        std::cerr << "Option '" << name << "' has Unknown value: " << value << "\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseBandwidthPolicy(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    std::string lowerValue = value;
    toLower(lowerValue);

    if(lowerValue == "default") {
        options.bandwidthStrategy = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    } else if(lowerValue == "panda") {
        options.bandwidthStrategy = ABR_STRATEGY_COOPERATIVE;
    } else if (lowerValue == "selfish") {
        options.bandwidthStrategy = ABR_STRATEGY_SELFISH;
    } else {
        std::cerr << "Option '" << name << "' has Unknown value: " << value << "\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseBitrateProfiles(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.bitrateProfile.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() ) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        BitsPerSecond bitrate = getBitrate(substr);
        if(bitrate > 0) {
            options.bitrateProfile.push_back(bitrate);
        }
    }

    if(options.bitrateProfile.empty()) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseAudioLanguages(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.audioLanguages.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() ) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if (!substr.empty()) {
            options.audioLanguages.push_back(substr.c_str());
        }
    }

    return parsedOk;
}

bool parseAudioLanguageInMainStream(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.firstAudioInVideoStream);
}

bool parseAudioBitrate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.audioStreamBitrate = getBitrate(value);
    if(options.audioStreamBitrate < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSubtitleLanguages(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.subtitleLanguages.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() ) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if (!substr.empty()) {
            options.subtitleLanguages.push_back(substr.c_str());
        }
    }

    return parsedOk;
}

bool parseFirstVideoPts(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    if (value.empty()) {
        options.firstVideoPts.invalidate();
    } else {
        options.firstVideoPts = iso13818_1::PCR(getNumber<iso13818_1::PCR::PCR_BASE_TYPE>(value), 0);
    }
    return parsedOk;
}

bool parseFirstAudioPts(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    if (value.empty()) {
        options.firstAudioPts.invalidate();
    } else {
        options.firstAudioPts = iso13818_1::PCR(getNumber<iso13818_1::PCR::PCR_BASE_TYPE>(value), 0);
    }
    return parsedOk;
}

bool parseFirstSubtitlePts(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    if (value.empty()) {
        options.firstSubtitlePts.invalidate();
    } else {
        options.firstSubtitlePts = iso13818_1::PCR(getNumber<iso13818_1::PCR::PCR_BASE_TYPE>(value), 0);
    }
    return parsedOk;
}

bool parseUseUnknownSegmentPTS(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.useUnknownSegmentPTS);
}

bool parseSegmentDuration(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.segmentDuration.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() ) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if (!substr.empty()) {
            options.segmentDuration.push_back(getDurationNanos(substr));
        }
    }

    if(options.segmentDuration.empty()) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseAudioSegmentDuration(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.audioSegmentDuration.clear();

    std::stringstream parser(value, std::ios::in);
    while (parser.good()) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if (!substr.empty()) {
            options.audioSegmentDuration.push_back(getDurationNanos(substr));
        }
    }

    return parsedOk;
}

bool parseSubtitleSegmentDuration(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.subtitleSegmentDuration.clear();

    std::stringstream parser(value, std::ios::in);
    while (parser.good()) {
        std::string substr;
        std::getline(parser, substr, ',');
        trim(substr);
        if (!substr.empty()) {
            options.subtitleSegmentDuration.push_back(getDurationNanos(substr));
        }
    }

    return parsedOk;
}

bool parseNumberOfSegments(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.numberOfSegments = getNumber<unsigned int>(value);
    if(options.numberOfSegments <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

void getSeekCommand(const std::string& value, char &command, DurationMs &amount, AbsoluteTimeValue &triggerTime, std::string &newLang) {
    if(!value.empty()) {
        command = value[0];
        std::string::size_type at = value.find('@', 1);
        std::string::size_type amp = value.find('&', 1);
        if (amp == std::string::npos) {
            if (at == std::string::npos) {
                std::string amountStr = value.substr(1);
                amount = getDurationMs(amountStr);
                triggerTime = 0;
            } else {
                std::string amountStr = value.substr(1, at - 1);
                std::string triggerStr = value.substr(at + 1);
                amount = getDurationMs(amountStr);
                triggerTime = getAbsoluteTimeValue(triggerStr);
            }
        } else {
            if (at == std::string::npos || (amp > at)) {
                std::string langStr = value.substr(amp + 1);
                newLang = langStr;
                triggerTime = 0;
            } else {
                std::string langStr = value.substr(amp + 1, at - (amp + 1));
                std::string triggerStr = value.substr(at + 1);
                newLang = langStr;
                triggerTime = getAbsoluteTimeValue(triggerStr);
            }
        }
    }
}
void getQueryPositionCommand(const std::string& value, char &command, DurationMs &expectedPosition, DurationMs &tolerance, AbsoluteTimeValue &triggerTime) {
    if (!value.empty()) {
        command = value[0];
        std::string::size_type at = value.find('@', 1);
        std::string::size_type approx = value.find('~', 1);
        if (at == std::string::npos) {
            if (approx == std::string::npos) {
                std::string amountStr = value.substr(1);
                expectedPosition = getDurationMs(amountStr);
                tolerance = 0;
            } else {
                std::string amountStr = value.substr(1, approx-1);
                std::string toleranceStr = value.substr(approx+1);
                expectedPosition = getDurationMs(amountStr);
                tolerance = getDurationMs(toleranceStr);
            }
            triggerTime = 0;
        } else {
            if (approx == std::string::npos) {
                std::string amountStr = value.substr(1, at - 1);
                std::string triggerStr = value.substr(at + 1);
                expectedPosition = getDurationMs(amountStr);
                tolerance = 0;
                triggerTime = getAbsoluteTimeValue(triggerStr);
            } else {
                std::string amountStr = value.substr(1, at - 1);
                std::string triggerStr = value.substr(at + 1, approx - 1);
                std::string toleranceStr = value.substr(approx + 1);
                expectedPosition = getDurationMs(amountStr);
                tolerance = getDurationMs(toleranceStr);
                triggerTime = getAbsoluteTimeValue(triggerStr);
            }
        }
    }
}

bool getPositionModeFromCommand(char command, ABR_POSITION_TYPE &mode)
{
    bool parsedOk = true;
    switch(command)
    {
    case '>':
        mode = ABR_POSITION_START_POINT;
        break;
    case '<':
        mode = ABR_POSITION_END_POINT;
        break;
    case '~':
        mode = ABR_POSITION_RELATIVE;
        break;
    case '^':
        mode = ABR_POSITION_REVIEW_BUFFER_START;
        break;
    case '!':
        mode = ABR_POSITION_RESTART;
        break;
    default:
        parsedOk = false;
        break;
    }
    return parsedOk;
}

bool isTrickModeCommand(char command) {
    return command == '*';
}

bool isStreamSelectionCommand(char command) {
    return command == 'A' || command == 'S';
}

bool isPauseCommand(char command) {
    return command == 'P' || command == 'U';
}

bool parseTunePosition(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;

    options.tuneCommand = SeekCommand();

    char command = ' ';
    AbsoluteTimeValue triggerTime = 0;
    std::string lang;
    getSeekCommand(value, command, options.tuneCommand.position, triggerTime, lang);

    if(isTrickModeCommand(command) || isStreamSelectionCommand(command) || isPauseCommand(command) || !getPositionModeFromCommand(command, options.tuneCommand.mode) || options.tuneCommand.position < 0 || triggerTime != 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSeekCommands(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;

    options.seekCommands.clear();

    std::stringstream parser(value, std::ios::in);
    while( parser.good() && parsedOk) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);

        if(!substr.empty()) {
            char command = ' ';
            SeekCommand seekCommand;
            std::string lang;
            getSeekCommand(substr, command, seekCommand.position, seekCommand.triggerTime, lang);

            if (isTrickModeCommand(command)) {
                seekCommand.trickmodeChange = true;
                // mode doesn't matter for trick-modes, but switching to trickmodes is performed at the current position
                seekCommand.mode = ABR_POSITION_RELATIVE;
                options.seekCommands.push_back(seekCommand);
            } else if (isStreamSelectionCommand(command)) {
                seekCommand.streamChange = true;
                seekCommand.mode = ABR_POSITION_RELATIVE;
                seekCommand.language = lang;
                if (command == 'A') {
                    seekCommand.setAudioStream = true;
                    options.seekCommands.push_back(seekCommand);
                } else if (command == 'S') {
                    seekCommand.setAudioStream = false;
                    options.seekCommands.push_back(seekCommand);
                } else {
                    std::cerr << "Option '" << name << "' entry is invalid (" << substr << ")\n";
                    parsedOk = false;
                }
            } else if (isPauseCommand(command)) {
                seekCommand.deliveryChange = true;
                seekCommand.mode = ABR_POSITION_RELATIVE;
                if (command == 'P') {
                    seekCommand.setDeliveryPaused = true;
                } else if (command == 'U') {
                    seekCommand.setDeliveryPaused = false;
                }
                options.seekCommands.push_back(seekCommand);
            } else {
                if (!getPositionModeFromCommand(command, seekCommand.mode)) {
                    std::cerr << "Option '" << name << "' entry is invalid (" << substr << ")\n";
                    parsedOk = false;
                } else {
                    options.seekCommands.push_back(seekCommand);
                }
            }
        }
    }

    return parsedOk;
}

bool parseExpectPosition(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;

    options.queryPositionCommands.clear();

    std::stringstream parser(value, std::ios::in);
    while (parser.good() && parsedOk) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);

        if (!substr.empty()) {
            char command = ' ';
            QueryPositionCommand queryPosition;
            getQueryPositionCommand(substr, command, queryPosition.expectedPosition, queryPosition.tolerance, queryPosition.triggerTime);

            if (isTrickModeCommand(command) || !getPositionModeFromCommand(command, queryPosition.mode)) {
                std::cerr << "Option '" << name << "' entry is invalid (" << substr << ")\n";
                parsedOk = false;
            } else {
                options.queryPositionCommands.push_back(queryPosition);
            }
        }
    }

    return parsedOk;
}

bool parseNetworkLatency(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    std::stringstream parser(value, std::ios::in);
    bool seenStartingLatency = false;
    while (parser.good() && parsedOk) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);

        if (!substr.empty()) {
            if (substr[0] == '^') {
                std::string::size_type at = substr.find('@', 1);
                if (at == std::string::npos) {
                    parsedOk = false;
                    std::cerr << "Option '" << name << "' value is has no time to change latency (" << substr << ")\n";
                } else {
                    std::string amountStr = substr.substr(1, at - 1);
                    std::string triggerStr = substr.substr(at + 1);
                    LatencyChange change;
                    change.latency = getDurationMs(amountStr);
                    change.activationTime = getAbsoluteTimeValue(triggerStr);
                    options.networkLatencyChanges.push_back(change);
                }
            } else {
                if (!seenStartingLatency) {
                    seenStartingLatency = true;
                    const DurationMs valMs = getDurationMs(substr);
                    if (valMs >= 0) {
                        options.networkLatency = valMs;
                    }
                }
            }
        }
    }
    if (!seenStartingLatency) {
        parsedOk = false;
        std::cerr << "Option '" << name << "' value is has no initial latency (" << value << ")\n";
    }
    return parsedOk;
}

bool parseNetworkBandwidth(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;

    options.networkBandwidth.initialise();
    options.networkBandwidthChanges.clear();

    bool first = true;
    std::stringstream parser(value, std::ios::in);
    while( parser.good() && parsedOk) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);

        if(!substr.empty()) {
            if(first) {
                options.networkBandwidth = getBitrate(substr);
                if(options.networkBandwidth <= 0) {
                    std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
                    parsedOk = false;
                }
                first = false;
            } else {
                char command = substr[0];
                std::string::size_type atPos = substr.find('@');
                if((command != '>' && command != '^') || atPos == std::string::npos) {
                    std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
                    parsedOk = false;
                } else {
                    RateChange rateChange;
                    if(command == '^') {
                        rateChange.targetBandwidth = getBitrate(substr.substr(1, atPos - 1));
                        rateChange.activationTime = getAbsoluteTimeValue(substr.substr(atPos + 1));
                        options.networkBandwidthChanges.push_back(rateChange);
                    } else {
                        std::string::size_type plusPos = substr.find('+', atPos);
                        if(plusPos == std::string::npos) {
                            std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
                            parsedOk = false;
                        } else {
                            rateChange.targetBandwidth = getBitrate(substr.substr(1, atPos - 1));
                            rateChange.activationTime = getAbsoluteTimeValue(substr.substr(atPos + 1, plusPos - atPos - 1));
                            rateChange.durationOfChange = getDurationMs(substr.substr(plusPos + 1));
                            options.networkBandwidthChanges.push_back(rateChange);
                        }
                    }
                }
            }
        }
    }
    return parsedOk;
}

bool parseNumberOfClients(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    //parsedOk = false;
    /// @TODO: implement multiple clients
    /*
     * Multiple clients would allow testing of behaviour in crowded networks and better test PANDA
     * Ideally we could have X clients with default BandwidthPolicy and Y clients with PANDA
     * Available network bandwidth will be split between all clients equally
     * Needs some way to collate logs from all clients and display in some way
     */
    return parsedOk;
}

bool parseReviewBufferNumberOfSegments(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.reviewBufferNumberOfSegments = getNumber<unsigned int>(value);
    if(options.reviewBufferNumberOfSegments <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseStopSimulationAfter(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.stopSimulationAfter = getDurationMs(value);
    if (options.stopSimulationAfter < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseReviewBufferExpirationNotice(Options& options, const std::string& name, const std::string& value) {
    return parseDurationMsValue(name, value, options.reviewBufferExpirationNotice);
}

bool parseEnableVirtualLivePoint(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.enableVirtualLivePoint);
}

bool parseLivePointGuard(Options& options, const std::string& name, const std::string& value) {
    return parseDurationMsValue(name, value, options.livePointGuard);
}

bool parseNetworkUnavailableBackoff(Options& options, const std::string& name, const std::string& value) {
    return parseDurationMsValue(name, value, options.networkUnavailableBackoff);
}

bool parseDefaultSegmentDuration(Options& options, const std::string& name, const std::string& value) {
    return parseDurationMsValue(name, value, options.defaultSegmentDuration);
}

bool parsePreviousSessionBandwidth(Options& options, const std::string& name, const std::string& value) {
     bool parsedOk = true;
    options.previousSessionBandwidth = getBitrate(value);
    if(options.previousSessionBandwidth < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseExtXStart_InMasterPlaylist(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.extXStart.inMasterPlaylist);
}

bool parseExtXStart_TimeOffset(Options& options, const std::string& name, const std::string& value) {
    options.extXStart.enableTag = true;
    options.extXStart.hasTimeOffset = true;
    options.extXStart.timeOffset = getDurationMs(value);
    return true;
}

bool parseExtXStart_CiscoTargetTuningTime(Options& options, const std::string& name, const std::string& value) {
    options.extXStart.enableTag = true;
    options.extXStart.hasCiscoTargetTuningTime = true;
    return parseDurationMsValue(name, value, options.extXStart.ciscoTargetTuningTime);
}

bool parseLocalContentDirectory(Options& options, const std::string& name, const std::string& value) {
    options.useRealLocalContent = true;
    options.diskBaseDirectory = value;
    return true;
}

bool parseLocalContentManifest(Options& options, const std::string& name, const std::string& value) {
    options.useRealLocalContent = true;
    options.diskManifestName = value;
    return true;
}

bool parseNetworkWebServerUsesChunkedTransfer(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.webServerUsesChunkedTransfer);
}

bool parseUseSameTargetDurationForAllStreams(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.useSameTargetDurationForAllStreams);
}

bool parseUpdatePlaylistDuration(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.updatePlaylistDuration = getDurationMs(value);
    if (options.updatePlaylistDuration <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}



bool parseMissingSegments(abr::porting::list<unsigned long>& targetList, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    targetList.clear();

    std::stringstream parser(value, std::ios::in);
    while (parser.good()) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);
        int segment = abr::porting::lexical_cast<int>(substr);
        targetList.push_back(segment);
    }

    if (targetList.empty()) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseMissingSegmentsAllStreams(Options& options, const std::string& name, const std::string& value) {
    return parseMissingSegments(options.missingSegments, name, value);
}

bool parseMissingSegmentsVideoOnly(Options& options, const std::string& name, const std::string& value) {
    return parseMissingSegments(options.missingSegmentsVideoOnly, name, value);
}

bool parseMissingSegmentsAudioOnly(Options& options, const std::string& name, const std::string& value) {
    return parseMissingSegments(options.missingSegmentsAudioOnly, name, value);
}

bool parseMissingSegmentsSubtitlesOnly(Options& options, const std::string& name, const std::string& value) {
    return parseMissingSegments(options.missingSegmentsSubtitlesOnly, name, value);
}

bool parseStartTimeOffset(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.timeOffset = getDurationMs(value);
    if (options.timeOffset < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseNextClientTimeOffset(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.nextClientTimeOffset = getDurationMs(value);
    if (options.nextClientTimeOffset < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseOverrideWebServer(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.webServerOverrideChanges.clear();
    std::stringstream parser(value, std::ios::in);
    while (parser.good() && parsedOk) {
        std::string substr;
        std::getline(parser, substr, ' ');
        trim(substr);

        if (!substr.empty()) {
            std::string::size_type atPos = substr.find('@');
            if (atPos == std::string::npos) {
                std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
                parsedOk = false;
            } else {
                WebServerOverride wsOverride;
                wsOverride.statusCode = getNumber<int>(substr.substr(0, atPos));
                wsOverride.activationTime = getAbsoluteTimeValue(substr.substr(atPos + 1));
                options.webServerOverrideChanges.push_back(wsOverride);
            }
        }
    }
    return parsedOk;
}

bool parseRetryIndexDownloads(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.retryIndexDownloads);
}

bool parseRetryContentDownloads(Options& options, const std::string& name, const std::string& value) {
    return parseBooleanValue(name, value, options.retryContentDownloads);
}

bool parsePanda_Live_ProbeBandwidth(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsLive._probeBandwidth = getBitrate(value);
    if (options.pandaSettingsLive._probeBandwidth <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Live_ProbeConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsLive._probeConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsLive._probeConvergenceRate < 0 || options.pandaSettingsLive._probeConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Live_BufferConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsLive._bufferConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsLive._bufferConvergenceRate < 0 || options.pandaSettingsLive._bufferConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Live_UpshiftSafetyMargin(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsLive._upshiftSafetyMargin = getNumber<float>(value);
    if (options.pandaSettingsLive._upshiftSafetyMargin < 0 || options.pandaSettingsLive._upshiftSafetyMargin > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Live_SmoothingConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsLive._smoothingConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsLive._smoothingConvergenceRate < 0 || options.pandaSettingsLive._smoothingConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}
bool parsePanda_Vod_ProbeBandwidth(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsVod._probeBandwidth = getBitrate(value);
    if (options.pandaSettingsVod._probeBandwidth <= 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Vod_ProbeConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsVod._probeConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsVod._probeConvergenceRate < 0 || options.pandaSettingsVod._probeConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Vod_BufferConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsVod._bufferConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsVod._bufferConvergenceRate < 0 || options.pandaSettingsVod._bufferConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Vod_UpshiftSafetyMargin(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsVod._upshiftSafetyMargin = getNumber<float>(value);
    if (options.pandaSettingsVod._upshiftSafetyMargin < 0 || options.pandaSettingsVod._upshiftSafetyMargin > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_Vod_SmoothingConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.pandaSettingsVod._smoothingConvergenceRate = getNumber<float>(value);
    if (options.pandaSettingsVod._smoothingConvergenceRate < 0 || options.pandaSettingsVod._smoothingConvergenceRate > 1) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parsePanda_ProbeBandwidth(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = parsePanda_Live_ProbeBandwidth(options, name, value);
    options.pandaSettingsVod._probeBandwidth = options.pandaSettingsLive._probeBandwidth;
    return parsedOk;
}

bool parsePanda_ProbeConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = parsePanda_Live_ProbeConvergenceRate(options, name, value);
    options.pandaSettingsVod._probeConvergenceRate = options.pandaSettingsLive._probeConvergenceRate;
    return parsedOk;
}

bool parsePanda_BufferConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = parsePanda_Live_BufferConvergenceRate(options, name, value);
    options.pandaSettingsVod._bufferConvergenceRate = options.pandaSettingsLive._bufferConvergenceRate;
    return parsedOk;
}

bool parsePanda_UpshiftSafetyMargin(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = parsePanda_Live_UpshiftSafetyMargin(options, name, value);
    options.pandaSettingsVod._upshiftSafetyMargin = options.pandaSettingsLive._upshiftSafetyMargin;
    return parsedOk;
}

bool parsePanda_SmoothingConvergenceRate(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = parsePanda_Live_SmoothingConvergenceRate(options, name, value);
    options.pandaSettingsVod._smoothingConvergenceRate = options.pandaSettingsLive._smoothingConvergenceRate;
    return parsedOk;
}

bool parseSelection_tune_lowerBound(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._tune._lowerBoundBps = static_cast<int>(getBitrate(value));
    if (options.selection._tune._lowerBoundBps < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_tune_minBuffered(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._tune._minContentBufferedMs = static_cast<int>(getDurationMs(value));
    if (options.selection._tune._minContentBufferedMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_tune_targetDeadline(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._tune._targetDeadlineMs = static_cast<int>(getDurationMs(value));
    if (options.selection._tune._targetDeadlineMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_seek_lowerBound(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._seek._lowerBoundBps = static_cast<int>(getBitrate(value));
    if (options.selection._seek._lowerBoundBps < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_seek_minBuffered(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._seek._minContentBufferedMs = static_cast<int>(getDurationMs(value));
    if (options.selection._seek._minContentBufferedMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_seek_targetDeadline(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._seek._targetDeadlineMs = static_cast<int>(getDurationMs(value));
    if (options.selection._seek._targetDeadlineMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_underflow_lowerBound(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._underflow._lowerBoundBps = static_cast<int>(getBitrate(value));
    if (options.selection._underflow._lowerBoundBps < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_underflow_minBuffered(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._underflow._minContentBufferedMs = static_cast<int>(getDurationMs(value));
    if (options.selection._underflow._minContentBufferedMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_underflow_targetDeadline(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._underflow._targetDeadlineMs = static_cast<int>(getDurationMs(value));
    if (options.selection._underflow._targetDeadlineMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_transition_fillToLookahead(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._transitionPoints._fillToLookaheadMs = static_cast<int>(getDurationMs(value));
    if (options.selection._transitionPoints._fillToLookaheadMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_transition_lookaheadToFill(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._transitionPoints._lookaheadToFillMs = static_cast<int>(getDurationMs(value));
    if (options.selection._transitionPoints._lookaheadToFillMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseSelection_transition_maxBuffer(Options& options, const std::string& name, const std::string& value) {
    bool parsedOk = true;
    options.selection._transitionPoints._maxBufferMs = static_cast<int>(getDurationMs(value));
    if (options.selection._transitionPoints._maxBufferMs < 0) {
        std::cerr << "Option '" << name << "' value is invalid (" << value << ")\n";
        parsedOk = false;
    }
    return parsedOk;
}

bool parseUseFirstBitrateForTuning(Options& options, const std::string& name, const std::string& value) {
    bool useFirstBitrate = false;
    bool parsedOk = parseBooleanValue(name, value, useFirstBitrate);
    options.behaviourWithoutObservedThroughput = (useFirstBitrate ? ABR_CHOOSE_FIRST_BITRATE : ABR_DROP_TO_LOWEST_BITRATE);
    return parsedOk;
}

OptionParserMap getOptionParser()
{
    OptionParserMap optionParser;
    optionParser[toLower("TestType")] = parseTestType;
    optionParser[toLower("ContentType")] = parseContentType;
    optionParser[toLower("BandwidthPolicy")] = parseBandwidthPolicy;
    optionParser[toLower("BitrateProfiles")] = parseBitrateProfiles;
    optionParser[toLower("AudioLanguages")] = parseAudioLanguages;
    optionParser[toLower("AudioLanguageInMainStream")] = parseAudioLanguageInMainStream;
    optionParser[toLower("AudioBitrate")] = parseAudioBitrate;
    optionParser[toLower("SubtitleLanguages")] = parseSubtitleLanguages;
    optionParser[toLower("FirstVideoPts")] = parseFirstVideoPts;
    optionParser[toLower("FirstAudioPts")] = parseFirstAudioPts;
    optionParser[toLower("FirstSubtitlePts")] = parseFirstSubtitlePts;
    optionParser[toLower("UseUnknownSegmentPTS")] = parseUseUnknownSegmentPTS;
    optionParser[toLower("SegmentDuration")] = parseSegmentDuration;
    optionParser[toLower("AudioSegmentDuration")] = parseAudioSegmentDuration;
    optionParser[toLower("SubtitleSegmentDuration")] = parseSubtitleSegmentDuration;
    optionParser[toLower("NumberOfSegments")] = parseNumberOfSegments;
    optionParser[toLower("UseSameTargetDurationForAllStreams")] = parseUseSameTargetDurationForAllStreams;
    optionParser[toLower("TunePosition")] = parseTunePosition;
    optionParser[toLower("SeekCommands")] = parseSeekCommands;
    optionParser[toLower("NetworkLatency")] = parseNetworkLatency;
    optionParser[toLower("NetworkBandwidth")] = parseNetworkBandwidth;
    optionParser[toLower("NumberOfClients")] = parseNumberOfClients;
    optionParser[toLower("ReviewBufferNumberOfSegments")] = parseReviewBufferNumberOfSegments;
    optionParser[toLower("StopSimulationAfter")] = parseStopSimulationAfter;
    optionParser[toLower("ReviewBufferExpirationNotice")] = parseReviewBufferExpirationNotice;
    optionParser[toLower("EnableVirtualLivePoint")] = parseEnableVirtualLivePoint;
    optionParser[toLower("LivePointGuard")] = parseLivePointGuard;
    optionParser[toLower("NetworkUnavailableBackoff")] = parseNetworkUnavailableBackoff;
    optionParser[toLower("DefaultSegmentDuration")] = parseDefaultSegmentDuration;
    optionParser[toLower("UseFirstBitrateForTuning")] = parseUseFirstBitrateForTuning;

    optionParser[toLower("PreviousSessionBandwidth")] = parsePreviousSessionBandwidth;

    optionParser[toLower("ExtXStart_InMasterPlaylist")] = parseExtXStart_InMasterPlaylist;
    optionParser[toLower("ExtXStart_TimeOffset")] = parseExtXStart_TimeOffset;
    optionParser[toLower("ExtXStart_CiscoTargetTuningTime")] = parseExtXStart_CiscoTargetTuningTime;

    optionParser[toLower("ExpectPosition")] = parseExpectPosition;

    optionParser[toLower("LocalContentDirectory")] = parseLocalContentDirectory;
    optionParser[toLower("LocalContentManifest")] = parseLocalContentManifest;

    optionParser[toLower("NetworkWebServerUsesChunkedTransfer")] = parseNetworkWebServerUsesChunkedTransfer;

    optionParser[toLower("UpdatePlaylistDuration")] = parseUpdatePlaylistDuration;
    optionParser[toLower("MissingSegments")] = parseMissingSegmentsAllStreams;
    optionParser[toLower("MissingSegments.VideoOnly")] = parseMissingSegmentsVideoOnly;
    optionParser[toLower("MissingSegments.AudioOnly")] = parseMissingSegmentsAudioOnly;
    optionParser[toLower("MissingSegments.SubtitleOnly")] = parseMissingSegmentsSubtitlesOnly;

    optionParser[toLower("StartTimeOffset")] = parseStartTimeOffset;
    optionParser[toLower("NextClientTimeOffset")] = parseNextClientTimeOffset;

    optionParser[toLower("OverrideWebServer")] = parseOverrideWebServer;

    optionParser[toLower("RetryIndexDownloads")] = parseRetryIndexDownloads;
    optionParser[toLower("RetryContentDownloads")] = parseRetryContentDownloads;

    optionParser[toLower("Panda.ProbeBandwidth")] = parsePanda_ProbeBandwidth;
    optionParser[toLower("Panda.ProbeConvergenceRate")] = parsePanda_ProbeConvergenceRate;
    optionParser[toLower("Panda.BufferConvergenceRate")] = parsePanda_BufferConvergenceRate;
    optionParser[toLower("Panda.UpshiftSafetyMargin")] = parsePanda_UpshiftSafetyMargin;
    optionParser[toLower("Panda.SmoothingConvergenceRate")] = parsePanda_SmoothingConvergenceRate;

    optionParser[toLower("Panda.Live.ProbeBandwidth")] = parsePanda_Live_ProbeBandwidth;
    optionParser[toLower("Panda.Live.ProbeConvergenceRate")] = parsePanda_Live_ProbeConvergenceRate;
    optionParser[toLower("Panda.Live.BufferConvergenceRate")] = parsePanda_Live_BufferConvergenceRate;
    optionParser[toLower("Panda.Live.UpshiftSafetyMargin")] = parsePanda_Live_UpshiftSafetyMargin;
    optionParser[toLower("Panda.Live.SmoothingConvergenceRate")] = parsePanda_Live_SmoothingConvergenceRate;

    optionParser[toLower("Panda.Vod.ProbeBandwidth")] = parsePanda_Vod_ProbeBandwidth;
    optionParser[toLower("Panda.Vod.ProbeConvergenceRate")] = parsePanda_Vod_ProbeConvergenceRate;
    optionParser[toLower("Panda.Vod.BufferConvergenceRate")] = parsePanda_Vod_BufferConvergenceRate;
    optionParser[toLower("Panda.Vod.UpshiftSafetyMargin")] = parsePanda_Vod_UpshiftSafetyMargin;
    optionParser[toLower("Panda.Vod.SmoothingConvergenceRate")] = parsePanda_Vod_SmoothingConvergenceRate;

    optionParser[toLower("Selection.tune.lowerBoundBps")] = parseSelection_tune_lowerBound;
    optionParser[toLower("Selection.tune.minBufferedMs")] = parseSelection_tune_minBuffered;
    optionParser[toLower("Selection.tune.targetDeadlineMs")] = parseSelection_tune_targetDeadline;
    optionParser[toLower("Selection.seek.lowerBoundBps")] = parseSelection_seek_lowerBound;
    optionParser[toLower("Selection.seek.minBufferedMs")] = parseSelection_seek_minBuffered;
    optionParser[toLower("Selection.seek.targetDeadlineMs")] = parseSelection_seek_targetDeadline;
    optionParser[toLower("Selection.underflow.lowerBoundBps")] = parseSelection_underflow_lowerBound;
    optionParser[toLower("Selection.underflow.minBufferedMs")] = parseSelection_underflow_minBuffered;
    optionParser[toLower("Selection.underflow.targetDeadlineMs")] = parseSelection_underflow_targetDeadline;
    optionParser[toLower("Selection.transition.fillToLookahead")] = parseSelection_transition_fillToLookahead;
    optionParser[toLower("Selection.transition.lookaheadToFill")] = parseSelection_transition_lookaheadToFill;
    optionParser[toLower("Selection.transition.maxBuffer")] = parseSelection_transition_maxBuffer;

    return optionParser;
};

bool ConfigOptions::parseIniFile(const std::string& filename) {

    bool parsedOk = false;
    std::ifstream file(filename.c_str());
    if(file) {
        Options parsedOptions;
        OptionParserMap optionParser = getOptionParser();

        parsedOk = true;
        while(file && parsedOk) {
            std::string line;
            std::getline(file, line);
            std::string::size_type equals = line.find('=');
            if(equals != std::string::npos) {
                std::string name = line.substr(0, equals);
                std::string value = line.substr(equals+1);
                trim(name);
                std::string lowerName = name;
                OptionParserMap::iterator parser = optionParser.find(toLower(lowerName));
                if(parser == optionParser.end()) {
                    if(lowerName.compare(0, 2, "//") == 0) {
                        //comment
                    } else {
                        std::cerr << "Unknown option: " << name << "\n";
                    }
                } else {
                    parsedOk = parser->second(parsedOptions, name, trim(value));
                }
            }
        }
        if(parsedOk) {
            parsedOk = finalise(parsedOptions);
        }
    } else {
        std::cerr << "Failed to read file: " << filename << "\n";
    }
    return parsedOk;
}
