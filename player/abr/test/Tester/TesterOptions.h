/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TESTEROPTIONS_H
#define TESTEROPTIONS_H

#include <string>
#include <vector>
#include <fstream>

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "PandaSettings.h"

/**
 * Options that can be parsed from Ini file
 */
struct Options
{
    abr::porting::map<unsigned int, std::string> mUri;
    abr::porting::map<unsigned int, std::string> mDump;

    Primitive<int, ABR_LOG_TRACE> lowestLogLevel;
    Primitive<int, 1> colorOption; // 0 = None, 1 = auto, 2 = force
    Primitive<int, -1> lowestLogLevel_Host;
    Primitive<int, -1> lowestLogLevel_Http;
    Primitive<int, ABR_SEEK_LIVE> seekPosition;
    Primitive<int, ABR_SEEK_LIVE> seekRelativePosition;
    Primitive<int, 0> stopChunkCount;
    Primitive<int, 0> firstChunkAfterChangeTime;
    Primitive<short, 0> ptsBurstAdaptationMs;
    std::string testAction;
    Primitive<ABR_SESSION_TYPE, ABR_SESSION_TYPE_PLAYBACK> sessionType;
    Primitive<RETRIEVAL_ERROR_ACTION, ABR_DONT_RETRY> retryDownload;
    Primitive<int, 0> decryptBufferLength;
    Primitive<unsigned int, 16777215> decryptBlockSizeMax;
    Primitive<unsigned int, 1> decryptBlockSizeMin;
    Primitive<unsigned int, 16> decryptBlockSizeStep;
    std::string contentDownloadLocation;
    Primitive<bool, false> handleProximityChange;
    Primitive<unsigned int, 0> preProcessType;
    std::string decryptKey;
    Primitive<unsigned int, 8999936> memoryPoolSize;  //divisible by 16 & 188
    Primitive<int, -1> audioMemoryPoolSize;  // use same as video
    Primitive<int, -1> subtitleMemoryPoolSize;  // use same as video
    Primitive<ABR_PROTOCOL_TYPE, ABR_PROTOCOL_TYPE_NDS> abrLibSelection;
    Primitive<int, 0> livePointGuard;
    Primitive<bool, false> virtualLivePoint;
    Primitive<ABR_STRATEGY_TYPE, ABR_STRATEGY_SELFISH> strategy;
    abr::PandaSettings pandaSettings;
    Primitive<unsigned int, 30000> panda_targetBufferLevel;
    Primitive<bool, false> simulateBulkLocalisation;
    Primitive<bool, true> decryptionCalculatesReferencePTS;
    Primitive<unsigned int, 0> decryptionMinimumDelay;
    Primitive<bool, false>  useAsyncInterface;
    Primitive<bool, false> useAsyncHttpFrees;
    Primitive<bool, true> useAsyncCircularBuffer;
    Primitive<unsigned int, 30000> useAsyncBufferLimitMs;
    Primitive<bool, false> clearLogFile;
    Primitive<bool, true> getLastDisplayPtsCallbackAvailable;
    Primitive<bool, false> useUnpacedDeliverer;
    Primitive<bool, false> setHandleStatistics;
    Primitive<int, -1> webPort;
    
    std::string preferredLanguage;
    std::string secondPreferredLanguage;
    std::string preferredAudioCodec;
    Primitive<bool, true> audioPreferInternalStreamAudio;

    Primitive<int, 400> delayStart;
    Primitive<int, 15000> reviewBufferExpirationNotice;
    Primitive<unsigned int, 0> waitMsBeforeStreamingReady;
    Primitive<bool, false> productionOnlyLogs;
    Primitive<unsigned int, 0> prefferedThumbnailInterval;

    typedef enum {
        normalPlayback,
        testRetryingSeekAttempts,   // enables automatic seek every 60 seconds
        testRetryingRelativeSeekAttempts,   // enables automatic seek every 60 seconds
        testPauseResume,            // enables automatic pause/resume every 60 seconds
        testFFwd,                   // enables automatic fast-forward every 60 seconds
        testRev,                    // enables automatic periodically, needs a seek position where the scenario is 'sane'.
        testFFwdRev,                // enables automatic fast-foreard and reverse every 60 seconds
        testResync,                 // enabled automatic re-synchronisation after 60 seconds
        testTriggeringRefreshStreams // enables automatic refreshing streams every 60 seconds
    } TestCase;

    // Set current test case
    Primitive<TestCase, normalPlayback> testScenario;

    // Frequency for repetitive scenarios
    Primitive<int, 60000> frequencyInMs;

    // Number of repetitions
    Primitive<int, 1> repetitions;

    // Disable subtitles after the repetitions of refresh streams finish
    Primitive<bool, false> disableSubtitlesAfterRetries;

    // Disable audio after the repetitions of refresh streams finish
    Primitive<bool, false> disableAudioAfterRetries;

    // Set the speed in case of trick mode test case, default 4x
    Primitive<int, 4000> trickModeSpeed;

    // How many iframe to be delivered per second. See config
    Primitive<long, 2UL> cappedIframeToDeliver;

    Primitive<BitsPerSecond, 0> previousSessionBandwidth;

    // Map of keyId to decryption keys in hex format
    std::map<std::string, std::string> staticKeyIdTable;
    // hostname and port for keystore
    std::string keystoreHost;

    // Support multiple sessions
    unsigned int numberOfSessions;

    Primitive<long, 0> maximumManifestDownloadSize;

    abr::porting::vector<abr::porting::string> privateHeaders;

    // List of DASH Period IDs to skip.
    abr::porting::vector<abr::porting::string> dashPeriodSkipList;

    Primitive<unsigned int, 0> payloadThresholdPercentage;

    Options()
        : contentDownloadLocation("c:\\temp")
    {}
};

/**
 * Configuration manager
 * Supports parsing options from Ini file and reporting configured options
 */
class Config
{
    Options m_options;

    /**
     * Internal validation function
     * @param[in] parsedOptions New options to replace m_options with
     * @returns true if m_options was updated
     */
    bool finalise(const Options& parsedOptions);
public:
    /// Singleton getter
    static Config& get();

    /**
     * Get some top level 'more' quickly changable options from command line
     * arguments and parse the provided ini file (or 'tester.ini' if not provided
     * on command line).
     * @param argc argument count
     * @param argv argument values
     * @return 0 if all went well otherwise the value use as exit code.
     */
    int munchCLOptions(int argc, char* argv[]);

    /**
     * @param[in] filename File to read options from
     * @param[in] initOptions Initial Option struct to startOff with - used to set configuration
     *                        available via command line arguments.
     * @returns true if options were read successfully, false if parsing failed
     */
    bool parseIniFile(const std::string& filename, Options& initOptions);
    
    /**
     * Converts configured options to ini file format and outputs to stream
     * @param[in] stream Output stream for report
     */
    void reportOptions(std::ostream& stream);

    /// @returns configured options
    const Options& option() const { return m_options; }

    /**
     * Initialises session config based on configured options
     * @param config Session configuration
     */
    void setupConfig(ABR_SESSION_CONFIG& config);


};
#endif // TESTEROPTIONS_H
