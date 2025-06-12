/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef SIMOPTIONS_H
#define SIMOPTIONS_H

#include <string>
#include <fstream>

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "PCR.h"
#include "AsyncNetworkFacingBase.h"
#include "HlsTestHelper.h"
#include "PandaSettings.h"

/**
 * Structure for managing changes to available network bandwidth
 */
struct RateChange
{
    Primitive<DurationMs> durationOfChange;
    Primitive<BitsPerSecond> targetBandwidth;
    Primitive<AbsoluteTimeValue> activationTime;

    bool isInstant() const { return durationOfChange == 0; }
};

struct LatencyChange
{
    Primitive<DurationMs> latency;
    Primitive<AbsoluteTimeValue> activationTime;
};

/**
 * Structure for seeking
 */
struct SeekCommand
{
    Primitive<DurationMs> position;
    Primitive<ABR_POSITION_TYPE, ABR_POSITION_START_POINT> mode;
    Primitive<AbsoluteTimeValue> triggerTime;
    // switching to or from trickmodes, position encodes trickmode rate
    Primitive<bool> trickmodeChange;
    // switching selected audio or subtitle stream - stream refresh with language selection
    Primitive<bool> streamChange;
    Primitive<bool> setAudioStream;
    std::string language;
    // switching delivery mode - PAUSE or RESUME
    Primitive<bool> deliveryChange;
    Primitive<bool> setDeliveryPaused;
};

/**
 * Structure for querying position
 */
struct QueryPositionCommand
{
    Primitive<ABR_POSITION_TYPE, ABR_POSITION_START_POINT> mode;
    Primitive<DurationMs> expectedPosition;
    Primitive<DurationMs> tolerance;
    Primitive<AbsoluteTimeValue> triggerTime;
};

struct WebServerOverride
{
    Primitive<int> statusCode;
    Primitive<AbsoluteTimeValue> activationTime;
};

/**
 * Options that can be parsed from Ini file
 */
struct Options
{
    Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_VOD> testType;
    Primitive<abr::test::AssetType, abr::test::HLS> contentType;
    Primitive<ABR_STRATEGY_TYPE, ABR_STRATEGY_DEFAULT_ADAPTIVE> bandwidthStrategy;
    Primitive<DurationMs> maxBufferLevel;
    Primitive<AbsoluteTimeValue, 120000> testTimeout;
    Primitive<DurationMs> networkLatency;
    Primitive<BitsPerSecond, 1500000> networkBandwidth;
    abr::porting::list<RateChange> networkBandwidthChanges;
    abr::porting::list<LatencyChange> networkLatencyChanges;
    abr::porting::vector<BitsPerSecond> bitrateProfile;
    abr::porting::vector<abr::porting::string> audioLanguages;
    Primitive<bool> firstAudioInVideoStream;
    abr::porting::vector<abr::porting::string> subtitleLanguages;
    Primitive<BitsPerSecond, 128000> audioStreamBitrate;

    Primitive<DurationMs, ABR_CONFIG_PARAMETER_NOT_SET> targetTuneTime;
    Primitive<short, ABR_DROP_TO_LOWEST_BITRATE> behaviourWithoutObservedThroughput;
    Primitive<DurationMs> reviewBufferExpirationNotice;
    Primitive<bool> enableVirtualLivePoint;
    Primitive<DurationMs> livePointGuard;
    Primitive<DurationMs> networkUnavailableBackoff;
    Primitive<DurationMs> defaultSegmentDuration;

    Primitive<BitsPerSecond, 0> previousSessionBandwidth;

    SeekCommand tuneCommand;

    abr::porting::list<SeekCommand> seekCommands;
    abr::porting::list<QueryPositionCommand> queryPositionCommands;

    iso13818_1::PCR firstVideoPts;
    iso13818_1::PCR firstAudioPts;
    iso13818_1::PCR firstSubtitlePts;
    Primitive<bool, false> useUnknownSegmentPTS;

    abr::porting::vector<DurationNanos> segmentDuration;
    abr::porting::vector<DurationNanos> audioSegmentDuration;
    abr::porting::vector<DurationNanos> subtitleSegmentDuration;
    Primitive<bool, false> useSameTargetDurationForAllStreams;
    Primitive<unsigned int, 0> numberOfSegments;
    Primitive<unsigned int, 0> reviewBufferNumberOfSegments;
    Primitive<DurationMs, 0> stopSimulationAfter;

    abr::ExtXStart extXStart;

    Primitive<bool> useRealLocalContent;
    abr::porting::string diskBaseDirectory;
    abr::porting::string diskManifestName;

    Primitive<bool> webServerUsesChunkedTransfer;
    Primitive<DurationMs> updatePlaylistDuration;

    abr::porting::list<unsigned long> missingSegments;
    abr::porting::list<unsigned long> missingSegmentsVideoOnly;
    abr::porting::list<unsigned long> missingSegmentsAudioOnly;
    abr::porting::list<unsigned long> missingSegmentsSubtitlesOnly;

    abr::porting::string baseUri;
    Primitive<DurationMs> timeOffset;
    Primitive<DurationMs, 200> nextClientTimeOffset;

    abr::porting::list<WebServerOverride> webServerOverrideChanges;

    abr::PandaSettings pandaSettingsLive;
    abr::PandaSettings pandaSettingsVod;

    Primitive<bool> retryIndexDownloads;
    Primitive<bool> retryContentDownloads;

    ABR_SESSION_CONFIG::Selection selection;

    Options()
        : pandaSettingsLive(abr::PandaSettings::getDefaultLive())
        , pandaSettingsVod(abr::PandaSettings::getDefaultVod())
    {
        memset(&selection, 0, sizeof(ABR_SESSION_CONFIG::Selection));
    }
};

/**
 * Configuration manager
 * Supports parsing options from Ini file and reporting configured options
 */
class ConfigOptions : private abr::porting::noncopyable
{
    Primitive<bool> m_logToFile;
    std::string m_logFilename;

    Primitive<int> m_numClients;

    std::ofstream m_logFile;

    Options m_options;

    ConfigOptions();

    /**
     * Internal validation function
     * @param[in] parsedOptions New options to replace m_options with
     * @returns true if m_options was updated
     */
    bool finalise(const Options& parsedOptions);


    /**
     * Initialises test expectations and server config based on configured options
     * @param WebServer Test webserver
     * @param Expectation Event execution object
     * @param MockTest Test callback object
     * @param MockCallback Test ABR callback object
     */
    void setupHlsTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback);

    /**
     * Initialises test expectations and server config based on configured options
     * @param WebServer Test webserver
     * @param Expectation Event execution object
     * @param MockTest Test callback object
     * @param MockCallback Test ABR callback object
     */
    void setupDashTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback);

public:
    /// Singleton getter
    static ConfigOptions& get();

    /**
     * @param[in] filename File to read options from
     * @returns true if options were read successfully, false if parsing failed
     */
    bool parseIniFile(const std::string& filename);

    /**
     * Converts configured options to ini file format and outputs to stream
     * @param[in] stream Output stream for report
     */
    void reportOptions(std::ostream& stream);

    /// @returns configured options
    const Options& option() const { return m_options; }

    void setBaseUri(const std::string& baseUri);
    void setTimeOffset(DurationMs offset);
    void setNumberOfClients(int numberOfClients) { m_numClients = numberOfClients; }
    int getNumberOfClients() const { return m_numClients; }

    /**
     * Initialises session config based on configured options
     * @param config Session configuration
     */
    void setupConfig(ABR_SESSION_CONFIG& config);

    /**
     * Initialises test expectations and server config based on configured options
     * @param WebServer Test webserver
     * @param Expectation Event execution object
     * @param MockTest Test callback object
     * @param MockCallback Test ABR callback object
     */
    void setupTest(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback);

    /**
     * Initialises web server network conditions based on configured options
     * Call before setupTestNetwork
     * @param WebServer Test webserver
     * @param Expectation Event execution object
     */
    void setupTestNetwork(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation);

    /**
     * Initialises test expectations and server config based on configured options
     * Call after setupTestNetwork
     * @param WebServer Test webserver
     * @param Expectation Event execution object
     * @param MockTest Test callback object
     * @param MockCallback Test ABR callback object
     */
    void setupTestAfterNetwork(abr::test::WebServerBase& WebServer, abr::test::EventExecutor& Expectation, abr::test::MockTestCallbacks& MockTest, abr::MockAbrCallbacks& MockCallback);

    /**
     * @param[in] filename File to log output to, empty string to log to console
     */
    void setLogFilename(const std::string& filename) {
        if(filename.empty()) {
            m_logFilename.clear();
            m_logToFile = false;
        } else {
            m_logFilename = filename;
            m_logToFile = true;
        }
    }

    /// @returns true if we are logging to a file
    bool logToFile() const { return m_logToFile; }
    /// @returns log filename
    const std::string& logFile() const  { return m_logFilename; }
    /// @returns log stream object for logging to, log file is kept open to make use of buffering
    std::ostream& getLogger();
};

#endif // SIMOPTIONS_H
