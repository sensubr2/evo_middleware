/*
 * Copyright (c) 2012: NDS Limited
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
 * $Id: $
 */

#include "ABR.h"
#include "ABRBridgeFactory.h"
#include "ABRBridgeBase.h"
#include "ABRBridgeCommon.h"
#include "AbrCommon.h"
#include "AbrVersion.h"
#include "Casts.h"
#include "ParserRegister.h"
#include "UserCallLogger.h"
#include "SessionLogGuard.h"

ABR_LOGGER abrLogger = 0;

static ABR_HTTP_API_TYPE abrHttpClientType = ABR_HTTP_SYNC_TYPE;

namespace abr {
    namespace DurationHelpers {
        DurationTraits getDurationNanosTraits() {
            DurationTraits nanoTraits;
            nanoTraits.OneSecond = 1000000000;
            nanoTraits.NumDecimalDigits = 9;
            return nanoTraits;
        }
        DurationTraits getDurationMsTraits() {
            DurationTraits msTraits;
            msTraits.OneSecond = 1000;
            msTraits.NumDecimalDigits = 3;
            return msTraits;
        }

        porting::string toString(abr::porting::int64_t duration, DurationTraits traits, unsigned int minDecimalDigits, unsigned int maxDecimalDigits) {
            // calculate number of seconds
            porting::int64_t wholeSeconds = (duration / traits.OneSecond);
            // calculate remaining fractional part (ignoring negative values)
            porting::int64_t fractionalSeconds = duration - traits.OneSecond * wholeSeconds;
            if (fractionalSeconds < 0) {
                fractionalSeconds = -fractionalSeconds;
            }
            porting::string output;
            // are we are allowed to include decimal digits
            if (maxDecimalDigits > 0) {
                // work out rounding
                if (maxDecimalDigits < traits.NumDecimalDigits) {
                    // work out size of value to use for rounding
                    // rounding will be set to power of ten that we can divide by to
                    // remove all values smaller than target number of digits
                    unsigned int rounding = 1;
                    unsigned int n = traits.NumDecimalDigits - maxDecimalDigits;
                    while (n > 0) {
                        rounding *= 10;
                        --n;
                    }
                    // round to nearest instead of default round to zero behaviour
                    // eg. with millisecond value 9985, fractional seconds is 985
                    // for 2 digits we have rounding = 10
                    // result is 10 * ((985 + 5) / 10) = 990
                    // for 1 digit we have rounding = 100
                    // result is 100 * ((985 + 50) / 100) = 1000 -> need to round whole seconds up
                    fractionalSeconds = rounding * ((fractionalSeconds + rounding / 2) / rounding);
                    if (fractionalSeconds >= traits.OneSecond) {
                        if (wholeSeconds >= 0) {
                            wholeSeconds += 1;
                        } else {
                            wholeSeconds -= 1;
                        }
                        fractionalSeconds -= traits.OneSecond;
                    }
                }
                // convert fractional seconds to a string, and pad the front with zeros
                porting::string fraction = porting::lexical_cast<porting::string>(fractionalSeconds);
                if (fraction.length() < traits.NumDecimalDigits) {
                    size_t pad = traits.NumDecimalDigits - fraction.length();
                    fraction = porting::string(pad, '0') + fraction;
                }
                // trim extra digits (already rounded so should be zeros)
                fraction.resize(porting::min(traits.NumDecimalDigits, porting::max(minDecimalDigits, maxDecimalDigits)));
                // trim trailing zeros
                while ((fraction.size() > 0) && (fraction.size() > minDecimalDigits) && (*fraction.rbegin() == '0')) {
                    fraction.resize(fraction.size() - 1);
                }
                // if requested extra digits, extend string
                if (minDecimalDigits > fraction.size()) {
                    fraction += porting::string(minDecimalDigits - fraction.size(), '0');
                }
                // generate resulting string
                output = porting::lexical_cast<porting::string>(wholeSeconds);
                if (fraction.size() > 0) {
                    output += porting::string(".");
                    output += fraction;
                }
            } else {
                const porting::int64_t halfRound = ((duration >= 0) ? traits.OneSecond : -traits.OneSecond) / 2;
                // round to nearest
                output = porting::lexical_cast<porting::string>((duration + halfRound) / traits.OneSecond);
                // if requested extra digits, extend string
                if (minDecimalDigits > 0) {
                    output += porting::string(".");
                    output += porting::string(minDecimalDigits, '0');
                }
            }
            return output;
        }
    }

    porting::string durationNanosToStringSeconds(DurationNanos duration, unsigned int minDecimalDigits, unsigned int maxDecimalDigits) {
        return DurationHelpers::toString(duration, DurationHelpers::getDurationNanosTraits(), minDecimalDigits, maxDecimalDigits);
    }

    porting::string durationMsToStringSeconds(DurationMs duration, unsigned int minDecimalDigits, unsigned int maxDecimalDigits) {
        return DurationHelpers::toString(duration, DurationHelpers::getDurationMsTraits(), minDecimalDigits, maxDecimalDigits);
    }
}

#ifdef ABR_ENABLE_LOGGING
namespace abr {
    /**
     * Checks for string from a Git archive export-subst placeholder
     * Returns an empty string if the placeholder has not been replaced, ie not an exported source
     * @param[in] str String like "$Format:%x$" or "abcded..."
     * @returns empty string or the original string, eg "" or "abcdef..."
     */
    const char* RemoveGitFormatPlaceholder(const char* const str);
    /**
     * @returns a string for logging which version of code this is
     * If code is exported via git archive, uses values embedded during export,
     * Otherwise uses values passed to compiler at build time,
     * Otherwise unknown version
     */
    porting::string GetVersionString();

    const char* RemoveGitFormatPlaceholder(const char* const str) {

        static const char * const EmptyStr = "";
        if(strstr(str, "$Format:") != NULL) {
            // not exported
            return EmptyStr;
        } else {
            // not a placeholder, passthrough
            return str;
        }
    }

    porting::string GetVersionString() {
        const porting::string exportBranch = RemoveGitFormatPlaceholder(ABR_VERSION_EXPORT_BRANCH);
        const porting::string exportHash = RemoveGitFormatPlaceholder(ABR_VERSION_EXPORT_HASH);
        // If set, we will prefer exported version
        if(exportBranch.empty() || exportHash.empty()) {
#ifdef ABR_VERSION_HASH
            // passed in to build
#ifdef ABR_VERSION_BRANCH
            return porting::string("Git commit ") + ABR_VERSION_HASH_STR + " branch " + ABR_VERSION_BRANCH_STR;
#else
            return porting::string("Git commit ") + ABR_VERSION_HASH_STR;
#endif
#else
            // nothing passed in, not exported
            return porting::string("Git [unknown source version]");
#endif
        } else {
            // exported by git archive command
            return porting::string("Git commit ") + exportHash + " branch " + exportBranch + " [archive]";
        }
    }


    void logWithLimit(const char *const filename, int line, int level, const porting::string& message, porting::uint32_t maxLength) {
        static const porting::uint32_t minLength = 100;
        if (abrLogger != 0) {
            const char *const baseName = basenamePtr(filename);
            porting::string::size_type processed = 0;
            while (processed < message.size()) {
                porting::string::size_type nextCount = porting::min<porting::string::size_type>(message.size() - processed, maxLength);
                if (processed == 0 && nextCount == message.size()) {
                    // no clipping needed
                    abrLogger(baseName, line, level, (message + "\n").c_str());
                } else {
                    // clipped
                    if (processed + nextCount < message.size()) {
                        // scan for better split point
                        while (nextCount > minLength && message[processed + nextCount - 1] != ' ') {
                            --nextCount;
                        }
                    }
                    if (processed == 0) {
                        // first line
                        abrLogger(baseName, line, level, (message.substr(processed, nextCount) + "\n").c_str());
                    } else {
                        // trailing lines
                        abrLogger(baseName, line, level, ("... " + message.substr(processed, nextCount) + "\n").c_str());
                    }
                }
                processed += nextCount;
            }
        }
    }

    // Default cap of 300, can be configured by AbrSetLoggerEx
    static const int MaxLogLengthDefault = 300;
    int MaxLogLength = MaxLogLengthDefault;
}
#endif

void AbrSetLoggerEx(ABR_LOGGER_EX logger, unsigned int maxLineLength) {
#ifdef ABR_ENABLE_LOGGING
    abr::setupLoggingManager(logger);
    const UserCallLogger logCall("AbrSetLoggerEx", abr::union_cast<void*>(logger), maxLineLength);
    if (maxLineLength > 0) {
        abr::MaxLogLength = maxLineLength;
    } else {
        // reset to default
        abr::MaxLogLength = abr::MaxLogLengthDefault;
    }
    static const abr::porting::string versionStr = abr::GetVersionString();
    LOG_MILESTONE("ABR Version: " + versionStr);
    abr::ParserRegister::instance().logSupportedFormats();
#endif
}

void AbrSetLogger(ABR_LOGGER logger) {
#ifdef ABR_ENABLE_LOGGING
    abrLogger = logger;
    const UserCallLogger logCall("AbrSetLogger", abr::union_cast<void*>(logger));
    static const abr::porting::string versionStr = abr::GetVersionString();
    LOG_MILESTONE("ABR Version: " + versionStr);
    abr::ParserRegister::instance().logSupportedFormats();
#endif
}

abr_uint8_t AbrLoggerExtractLogLevel(const int level) {
    return static_cast<uint8_t>(level & 0x000000FF);
}

abr_uint8_t AbrLoggerExtractPriority(const int level) {
    return static_cast<uint8_t>((level & 0xFF000000) >> 24);
}


void AbrSetHttpApiType(ABR_HTTP_API_TYPE httpClientType) {
    abrHttpClientType = httpClientType;
}

ABR_HTTP_API_TYPE AbrGetHttpApiType() {
    return abrHttpClientType;
}

void setDefaultSelectionValues(ABR_SELECTION_CRITERIA sc, const long tuneTime);

void setDefaultSelectionValues(ABR_SELECTION_CRITERIA sc, const long tuneTime) {
    sc._lowerBoundBps = 0;
    sc._minContentBufferedMs = 1;
    sc._targetDeadlineMs = static_cast<int>(tuneTime);
}

ABR_SESSION AbrCreateSession(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config) {
    abr::SessionLogGuard logGuard(abr::LoggerInvalidSession);
    UserCallLogger logCall("AbrCreateSession", callbacks, config);

    ABR_SESSION session = 0;

    if (config._afterChangeTuneTimeMs < 0) {
        LOG_WARNING("Negative values for after change tune time are not supported. The value will be set to ABR_CONFIG_PARAMETER_NOT_SET.");
        config._afterChangeTuneTimeMs = ABR_CONFIG_PARAMETER_NOT_SET;
    }
    else if (config._afterChangeTuneTimeMs) {
        LOG_WARNING("_afterChangeTuneTime is deprecated. Please use Selection config options.");
    }


    if (config._behaviourWithoutObservedThroughput != ABR_CHOOSE_FIRST_BITRATE && config._behaviourWithoutObservedThroughput != ABR_DROP_TO_LOWEST_BITRATE) {
        LOG_WARNING("The value of _behaviourWithoutObservedThroughput is not supported. The value will be set to ABR_DROP_TO_LOWEST_BITRATE.");
        config._behaviourWithoutObservedThroughput = ABR_DROP_TO_LOWEST_BITRATE;
    }

    if (config._decrypt._blockSizeMin == 0) {
        applyDefault(config._decrypt._blockSizeMin, abr::porting::numeric_limits<unsigned long>::max());
    }
    else if (config._decrypt._blockSizeMin < 752) {
        LOG_MESSAGE("Block size min being overriden to 752 for efficiency");
        config._decrypt._blockSizeMin = 752;
    }
    else {
        //misra
    }

    if (applyDefault(config._decrypt._blockSizeMax, abr::porting::numeric_limits<unsigned long>::max())) {
        config._decrypt._inPlace = 1;
    }
    else if (config._decrypt._blockSizeMax < 752) {
        LOG_ERROR("Session Creation failed: Decryption maximum block size is smaller than the minimum supported size (752)");
        return NULL;
    }
    else {
        // misra
    }

    switch (config._strategyType)
    {
    case ABR_STRATEGY_DEFAULT_ADAPTIVE:
    case ABR_STRATEGY_COOPERATIVE:
    case ABR_STRATEGY_SELFISH:
        // known strategy
        break;
    default:
        // unknown strategy
        LOG_MESSAGE("Unknown ABR_STRATEGY_TYPE (" + abr::porting::lexical_cast<abr::porting::string>(config._strategyType) + "), assuming ABR_STRATEGY_DEFAULT_ADAPTIVE");
        config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        break;
    }
    if (config._cappedBufferLevelMs < 0) {
        LOG_WARNING("_cappedBufferLevelMs is deprecated.  Please use Selection config section.");
    }

    applyDefault(config._cappedBufferLevelMs, 30UL * MILLISECONDS_IN_SECOND);

    ABR_SESSION_CONFIG::Selection _blankSelection;
    memset(&_blankSelection, 0, sizeof(ABR_SESSION_CONFIG::Selection));
    if (memcmp(&config._selection, &_blankSelection, sizeof(ABR_SESSION_CONFIG::Selection)) == 0) {
        // generate one
        config._selection._transitionPoints._maxBufferMs = static_cast<int>(config._cappedBufferLevelMs);
        setDefaultSelectionValues(config._selection._tune, config._afterChangeTuneTimeMs);
        setDefaultSelectionValues(config._selection._seek, config._afterChangeTuneTimeMs);
        setDefaultSelectionValues(config._selection._underflow, config._afterChangeTuneTimeMs);
    }
    else {
        // validate the values provided.
        abr::checkIsGreater(config._selection._transitionPoints._fillToLookaheadMs, config._selection._transitionPoints._lookaheadToFillMs,
            "Transition out of lookahead should be lower than transition into lookahead");
        abr::checkIsGreater(config._selection._transitionPoints._maxBufferMs, config._selection._transitionPoints._fillToLookaheadMs,
            "Transition to lookahead should be lower than the maximum buffer level, this will disable lookahead mode!");
        abr::checkIsGreater(config._selection._transitionPoints._fillToLookaheadMs, config._selection._tune._minContentBufferedMs,
            "tune's min content buffered should be less than the point we transition to lookahead");
        abr::checkIsGreater(config._selection._transitionPoints._fillToLookaheadMs, config._selection._underflow._minContentBufferedMs,
            "underflow's min content buffered should be less than the point we transition to lookahead");
        abr::checkIsGreater(config._selection._transitionPoints._fillToLookaheadMs, config._selection._seek._minContentBufferedMs,
            "seeks's min content buffered should be less than the point we transition to lookahead");
        abr::checkisGreaterOrEqual(config._selection._transitionPoints._maxBufferMs, config._selection._tune._minContentBufferedMs,
            "Tune's minContentBufferedMs Should not exceed the maxBufferMs value, This will cause poor bitrate choices!");
        abr::checkisGreaterOrEqual(config._selection._transitionPoints._maxBufferMs, config._selection._seek._minContentBufferedMs,
            "Seek's minContentBufferedMs Should not exceed the maxBufferMs value, This will cause poor bitrate choices!");
        abr::checkisGreaterOrEqual(config._selection._transitionPoints._maxBufferMs, config._selection._underflow._minContentBufferedMs,
            "Underflow's minContentBufferedMs Should not exceed the maxBufferMs value, This will cause poor bitrate choices!");

        /// ... more will also be done when we tune to a channel, as a value's quality can change depending on the segment duration.
    }

    applyDefault(config._decrypt._blockSizeStep, 1UL);
    applyDefault(config._maxConsecutiveRedirections, 10UL);
    applyDefault(config._defaultSegmentDurationMs, 10000UL);
    applyDefault(config._cappedIframeToDeliver, 2UL);
    applyDefault(config._maximumDownloadManifestSize, 50UL * 1024 * 1024);
    applyDefault(config._minimumGapBetweenRateUpdatesMs, 500);
    applyDefault(config._numConsecutiveLowBitratesToClearAvgBitrate, 1U);
    applyDefault(config._abrDashTrickModeType, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS);
    applyDefault(config._allowStartDownloadFromLatestSegmentInManifest, 0);
    applyDefault(config._maximumPresentationDelayInMs, 0);
    applyDefault(config._payloadThresholdPercentage, 0U);
    applyDefault(config._disableRetune, false);
    applyDefault(config._thumbnailPreferredIntervalMs, 0U);
    applyDefault(config._singleAudioFrameSegments, false);

#ifdef BROKEN_VHM_DYNAMIC_MANIFESTS
    applyDefault(config._manifestUpdateIntervalFallback, 0U);
#endif

    applyDefault(config._quirks._quirkDashInitialAudioSelectionSnapThresholdMs, 0UL);
    applyDefault(config._quirks._quirkDashInitialAudioSelectionSnapThresholdPct, 0UL);

    // Apply default values for ABR_DASH_MPD_OOT_RELOAD_PARAMS
    applyDefault(config._quirks._dashMpdOotReloadBufLowThresholdInMs, 0UL);
    applyDefault(config._quirks._dashMpdOotReloadBufLowThresholdInSegDurPercent, 0UL);

    // Log settings after defaults have been applied
    LOG_LIMITED_MESSAGE("Using settings: " + paramToStr(config));
    LOG_LIMITED_MESSAGE("Using settings(quirks): " + paramToStr(config._quirks));

    if (callbacks._handleUTCNotification) {
        LOG_WARNING("Callback ABR_UTC_NOTIFICATION is deprecated and will not be used.");
    }
    if (callbacks._network._preProcessChunk) {
        LOG_WARNING("Callback ABR_PREPROCESS_CHUNK is deprecated and will not be used.");
    }
    if(callbacks._network._preProcessAsync == NULL ) {
        config._didHostPassPreprocessAsyncCbfn = false;
    } else {
        config._didHostPassPreprocessAsyncCbfn = true;
    }

    // Create the bridge that becomes the session object
    session = static_cast<ABR_SESSION>(
                abr::AbrBridgeFactory::CreateAbrBridge(config._protocolType,
                                                       callbacks,
                                                       config,
                                                       logGuard));
    return logCall.returnValue(session);
}

void AbrSetUserData(ABR_SESSION session, ABR_USER_DATA data)
{
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrSetUserData", session, data);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->setUserData(data);
    }
}

ABR_USER_DATA AbrGetUserData(ABR_SESSION session)
{
    // We won't log this.  Too spammy!
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    ABR_USER_DATA retVal = NULL;
    if (session) {
        retVal = reinterpret_cast<abr::AbrBridgeBase*>(session)->getUserData();
    }
    return retVal;
}

void AbrDestroySession(ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallProdLogger logCall("AbrDestroySession", session);
    delete reinterpret_cast<abr::AbrBridgeBase*>(session);
    logGuard.setNewSession(abr::LoggerSessionDead);
}

int AbrSetSourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrSetSourceURI", session, uri, seekPosition, positionMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(positionMode != ABR_POSITION_INVALID, "positionMode cannot be INVALID.");
    if (session && positionMode != ABR_POSITION_INVALID) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->setSource(uri, seekPosition, positionMode);
        LOG_MILESTONE("setSource done");
    }
    return logCall.returnValue(0);
}

int AbrSetNextSourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrSetNextSourceURI", session, uri, seekPosition, positionMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(positionMode != ABR_POSITION_INVALID, "positionMode cannot be INVALID.");
    if (session && positionMode != ABR_POSITION_INVALID) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->setNextSource(uri,seekPosition, positionMode, false);
    }
    return logCall.returnValue(0);
}

void AbrStart(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrStart", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->start();
    }
}

void AbrStop(const ABR_SESSION session, const int stopMode) {
    abr::SessionLogGuard logGuard(session);
    const UserCallProdLogger logCall("AbrStop", session, stopMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->stop(stopMode);
    }
}

void AbrPause(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrPause", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->pause();
    }
}

void AbrResume(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrResume", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->resume();
    }
}

void AbrSeek(const ABR_SESSION session, const abr_int64_t seekPosition, const enum ABR_POSITION_TYPE positionMode) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrSeek", session, seekPosition, positionMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(positionMode != ABR_POSITION_INVALID, "positionMode cannot be INVALID.");
    if (session && positionMode != ABR_POSITION_INVALID) {
        if (positionMode == ABR_POSITION_EPOCH) {
            // Update before integrating with TARDIS.
            reinterpret_cast<abr::AbrBridgeBase*>(session)->seekToDate(static_cast<uint64_t>(seekPosition));
        } else {
            // As of writing this, the positionModes modes other than ABR_POSITION_EPOCH are unlikely to carry huge numbers.
            // So the down-cast to int.
            reinterpret_cast<abr::AbrBridgeBase*>(session)->seek(static_cast<int>(seekPosition), positionMode);
        }
    }
}

int AbrGetLastSeekPosition(const ABR_SESSION session, ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrGetLastSeekPosition", session, OutParam("boundaryClipping", boundaryClipping));

    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    int retVal = -1;
    if (session) {
        ABR_SEEK_BOUNDARY_CLIPPING discardedValue = ABR_SEEK_NOT_CLIPPED;
        retVal = static_cast<int>(reinterpret_cast<abr::AbrBridgeBase*>(session)->getAttainedSeekPosition(boundaryClipping ? *boundaryClipping : discardedValue, -1));
    }
    return logCall.returnValue(retVal);
}

int AbrGetLastSeekPositionWithTimeout(const ABR_SESSION session, ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping, const int timeLimit) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrGetLastSeekPositionWithTimeout", session, OutParam("boundaryClipping", boundaryClipping), timeLimit);

    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    int retVal = -1;
    if (session) {
        ABR_SEEK_BOUNDARY_CLIPPING discardedValue = ABR_SEEK_NOT_CLIPPED;
        retVal = static_cast<int>(reinterpret_cast<abr::AbrBridgeBase*>(session)->getAttainedSeekPosition(boundaryClipping ? *boundaryClipping : discardedValue, timeLimit));
    }
    return logCall.returnValue(retVal);
}

bool AbrGetIFrameDetails(const ABR_SESSION session, ABR_URI_REQUEST_INFO* uriRequestInfo) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrGetIFrameDetails", session, uriRequestInfo);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(uriRequestInfo != NULL, "API cannot be invoked without providing the request info.");
    bool ret = false;
    if (session && uriRequestInfo) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->getIFrameDetails(uriRequestInfo);
        ret = true;
    } else {
        ret = false;
        LOG_ERROR("No Input details or invalid session.");
    }
    return ret;
}

abr_int64_t AbrGetCurrentPosition(const ABR_SESSION session, const enum ABR_POSITION_TYPE positionMode) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrGetCurrentPosition", session, positionMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(positionMode != ABR_POSITION_INVALID, "positionMode cannot be INVALID.");
    abr_int64_t retVal = -1;
    if (session && positionMode != ABR_POSITION_INVALID) {
        retVal = static_cast<abr_int64_t>(reinterpret_cast<abr::AbrBridgeBase*>(session)->getCurrentPosition(positionMode));
    }
    return logCall.returnValue(retVal);
}

void AbrTriggerSubchannelRefresh(const ABR_SESSION session){
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrTriggerSubchannelRefresh", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->refreshSubchannels();
    }
}

void AbrTriggerStreamRefresh(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrTriggerStreamRefresh", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->refreshStreams();
    }
}

void AbrSetTuneTime(const ABR_SESSION session, const int newTuneTime) {
    abr::SessionLogGuard logGuard(session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    const UserCallLogger logCall("AbrSetTuneTime", session);
    LOG_ERROR("Call on deprecated API. No Action taken.")
}

void AbrHandleDecoderStart(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrHandleDecoderStart", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->handleDecoderStart();
    }
}

void AbrHandleDecoderUnderflow(const ABR_SESSION session) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrHandleDecoderUnderflow", session);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->handleDecoderUnderflow();
    }
}

void AbrNotifyPreProcessingComplete(const ABR_SESSION session,
                                    const ABR_PREPROCESS_RESULT result,
                                    const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                    const unsigned long resultantDataLength) {
    abr::SessionLogGuard logGuard(session);
    FrequentUserCallLogger logCall("AbrNotifyPreProcessingComplete", session, result, preProcessingResultInfo, resultantDataLength);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->notifyPreProcessingComplete(result,
                                                                                    preProcessingResultInfo,
                                                                                    resultantDataLength);
    }
}

ABR_SET_TRICK_SPEED_RESULT AbrSetTrickSpeed(const ABR_SESSION session, const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrSetTrickSpeed", session, trickModeType, trickModeSpeedDirection);

    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    ABR_SET_TRICK_SPEED_RESULT retVal = ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION;
    if (session) {
        retVal = reinterpret_cast<abr::AbrBridgeBase*>(session)->setTrickSpeed(trickModeType, trickModeSpeedDirection);
    }
    return logCall.returnValue(retVal);
}

ABR_SERIALISE_SESSION_RETURNS AbrSerialiseSession(const ABR_SESSION session, char * buffer, int * bufferLength) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrSerialiseSession", session, static_cast<const void*>(buffer), OutParam("bufferLength", bufferLength));

    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    ABR_SERIALISE_SESSION_RETURNS retVal = ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE;
    if (session) {
        retVal = reinterpret_cast<abr::AbrBridgeBase*>(session)->serialiseSession(buffer,bufferLength);
    }
    return logCall.returnValue(retVal);
}

ABR_SERIALISE_SESSION_RETURNS AbrRestoreSession(const ABR_SESSION session, const char * buffer, const int * bufferLength){
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrRestoreSession", session, static_cast<const void*>(buffer), bufferLength);

    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    ABR_SERIALISE_SESSION_RETURNS retVal = ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE;
    if (session) {
        retVal = reinterpret_cast<abr::AbrBridgeBase*>(session)->restoreSession(buffer,bufferLength);
    }
    return logCall.returnValue(retVal);
}

void AbrSetSeekBounds(ABR_SESSION session, const abr_uint64_t start, const abr_uint64_t end) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrSetSeekBounds", session, start, end);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->setSeekBounds(start,end);
    }
}

void AbrSeekToDate(ABR_SESSION session, const abr_uint64_t seekTime) {
    abr::SessionLogGuard logGuard(session);
    const UserCallProdLogger logCall("AbrSeekToDate", session, seekTime);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->seekToDate(seekTime);
    }
}

int AbrQuerySourceUri(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode) {
    abr::SessionLogGuard logGuard(session);
    UserCallLogger logCall("AbrQuerySourceUri", session, uri, seekPosition, positionMode);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    LOG_ASSERT(positionMode != ABR_POSITION_INVALID, "positionMode cannot be INVALID.");
    bool result = false;
    if (session && positionMode != ABR_POSITION_INVALID) {
        result = reinterpret_cast<abr::AbrBridgeBase*>(session)->querySourceUri(uri, seekPosition, positionMode);
    }
    return logCall.returnValue(result ? 0 : 1);
}

void AbrNotifyFlushChunkTokensExpired(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrNotifyFlushChunkTokensExpired", session, tokens, tokenCount);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->notifyFlushChunkTokensExpired(tokens, tokenCount);
    }
}

void AbrNotifyLicenseAcquisitionComplete(const ABR_SESSION session, const ABR_LICENSE_ACQUISITION_RESULT result) {
    abr::SessionLogGuard logGuard(session);
    const UserCallLogger logCall("AbrNotifyLicenseAcquisitionComplete", session, result);
    LOG_ASSERT(session != NULL, "Session cannot be NULL.");
    if (session) {
        reinterpret_cast<abr::AbrBridgeBase*>(session)->notifyLicenseAcquisitionComplete(result);
    }
}

/// Helper function for python bindings that can't handle macro logic
extern "C" ABR_SESSION AbrInternalCreateSessionNoAbiChecks(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config);

ABR_SESSION AbrInternalCreateSessionNoAbiChecks(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config) {
    LOG_WARNING("Bypassing ABI linker checks - ABI mismatches will trigger crashes at run-time!");
    return AbrCreateSession(callbacks, config);
} // LCOV_EXCL_LINE
