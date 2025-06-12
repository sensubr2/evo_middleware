/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef SESSIONCREATOR_H
#define SESSIONCREATOR_H

// CryptoPP headers
#include <cryptopp/filters.h>
#include <cryptopp/modes.h>
#include <cryptopp/aes.h>

#include "SystemCounter.h"

#include "TesterUtils.h"

#include "TSPacketSC.h"
#include "AbrDeliverProxySingleton.h"
#include "AlignmentChecker.h"
#include "DecryptionKeyRetriever.h"
#include "DeliveryVerifier.h"
#include "udpsender.h"
#include "ABRBridgeBase.h"
#include "Base64String.h"
#include "InitializationVector.h"

#include "SystemClockDrivenPts.h"

#include "ID3TagParser.h"
#include "IsoBmffEncryptionDefs.h"
//#include "InitializationVector.h"
#include "M3u8Tag.h"

#include "MpegNumbers.h"
#include "CodecNumbers.h"

#include "PlayReadyCencBackwardsCompatibility.h"

#include "HttpTestControls.h"

#include "LogFilenames.h" // checks filenames against auto-generated lists

#ifdef TESTER_ENABLE_WEB_INTERFACE
#include "WebInterface.h"
#endif

#ifdef WIN32
#include "Windows.h"
#else
#include <sys/stat.h>
#include <strings.h>
#include <iostream> // For making pretty colours.
#include <cstdlib>

#define _strnicmp strncasecmp
#endif

#include <cerrno>
#include <memory>
#include <string>
#include <fstream>
#include <sstream>
#include <csignal>
#include <vector>
#include <map>
#include <time.h>

#include "WorkThread.h"

#include "TesterOptions.h"
#include "SSTSBuilder.h"

/// Next IV
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
/**
* A class for IV storage
* With no ABR_INTERNAL_DRM_HANDLING definition, IV is only provided for the first fragment of the segment.
* Therefore host needs to keep it.
*/
typedef std::vector<unsigned char> IVBytes;
class IVContainer {
public:
    IVContainer() {}
    ~IVContainer() {}

    IVBytes& getIV(int streamID) {
        IVMap::iterator itr = currentIVs.find(streamID);
        if (itr == currentIVs.end()) {
            itr = currentIVs.insert(std::make_pair(streamID, IVBytes(IV_LENGTH, 0x0))).first;
        }
        return itr->second;
    }
private:
    typedef std::map<int, IVBytes> IVMap;
    IVMap currentIVs;
    const Primitive<int, 16> IV_LENGTH;
};
#endif

class SessionCreator : private abr::ThreadObject<SessionCreator>
{
    SSTSBuilder m_sstsBuilder;
public:
    abr::porting::condition _condition;
    abr::porting::mutex _mutex;

    /// flag to stop this session
    Primitive<bool, false> _exitMainLoop;

    // Signal handler to shutdown processing
    Primitive<bool, false> _signalledToStop;

#ifdef ABR_INTERNAL_DRM_HANDLING
#else
    IVContainer ivContainer;
#endif

    ABR_SESSION_CONFIG m_cfg;
    ABR_CALLBACKS m_callbacks;
    ABR_SESSION m_session;
    // Unique ID to identify the session
    unsigned int m_sessionId;
    EventQueuer _eventQueuer;

    Primitive<int, 0> _chunkCount;
    /// flag to adjust retry behaviour while performing a tune-only query
    Primitive<bool, false> _queryUriActive;
    /// result of a tune-only query
    Primitive<bool, false> _queryUriSuccess;
    ///  flag to continue once tune-only query completes
    Primitive<bool, false> _queryUriFinished;
    /// Used with conditional waiting for seek complete
    Primitive<bool, false> _seekComplete;
    Primitive<bool, false> _assetTransferComplete;
    Primitive<bool, false> _stopCompleteNotification;
    std::vector<byte> decryptKey;
    std::string latestKeyUrl;
    Primitive<bool, false> _decoderHasStarted;
    Primitive<bool, false> m_streamingReady;

    const Options m_options;

    std::map<int, ABR_ENCRYPTION_FLAGS> lastDecryptFlags;

    // Simulated bulk localisation variables
    // by default common value is used to xor every chunk
    // if async preprocessing is used then a different value is used for every chunk
    // and these values will change after each start of chunk callback
    static unsigned char DefaultLocalisationByte;
    Primitive<unsigned char, 65> videoLocalisationByte;
    Primitive<unsigned char, 65> audioLocalisationByte;

    FILE* _dumpFile;
    std::ofstream _dumpFile_audio;
    std::ofstream _dumpFile_video;
    std::ofstream _dumpFile_subtitle;
    UDP_SENDER_INFO _udpSocket;
    unsigned long m_timeTesterStarted;

    Primitive<int, -1> audioStreamId;
    Primitive<int, -1> videoStreamId;
    Primitive<int, -1> f_subtitleStreamId;

    Primitive<unsigned char, iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC> videoCodecPmt;
    Primitive<unsigned char, iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC> audioCodecPmt;

    abr::porting::vector<ABR_IFRAME_SEGMENT_INFO> m_iframeSegmentList;
    
#ifdef ABR_USE_DECODER_CLOCK
    StreamPcrDrivenPts streamPcrDrivenPts;
#endif
    ClockProvider* clockProvider;

    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> ptsCounter;
    std::auto_ptr<unsigned long> lastTime;

    abr::porting::string m_currentPreferredLanguage;

    Primitive<int, 0> m_repetitionCount;

#ifndef ABR_INTERNAL_DRM_HANDLING
    // Marker used for passing license data via HTTP header and DRM Metadata entries
    static const char* VGDRM_LicenseStr;
#endif

    static unsigned long lastCount;
    static const char *captureDirectory;

    //audio types available for MP4
    static const char* mp4AudioObjectTypes[];

public:
    SessionCreator(unsigned int sessionId, ABR_SESSION_CONFIG& cfg, const unsigned long timeTesterStarted);

    ~SessionCreator();

    void start(ABR_CALLBACKS& callbacks);

    void operator()();

    void catchEndChunk(ABR_SESSION s);

    void handleReviewBufferExpiring(ABR_SESSION s, const unsigned long expiringInMs);

    void catchEndTransfer(ABR_SESSION s);

    void catchEndData(ABR_SESSION s);

    void catchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);

    RETRIEVAL_ERROR_ACTION handleIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus);

    RETRIEVAL_ERROR_ACTION handleContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus);

    void catchStatusNotification(ABR_SESSION s, ABR_STATUS status);

#ifdef ABR_USE_STREAM_FLAGS
    void dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags);
    void streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags);
    void dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags);
    void turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags);
    void handlePes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags);
    void handleAllPes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags);
    void handleAudio(ABR_SESSION s, const ABR_PES *const pes, const unsigned int streamFlags);
#else
    void dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength);
    void streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength);
    void dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength);
    void turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes);
    void handlePes(ABR_SESSION session, const ABR_PES* const pes);
    void handleAllPes(ABR_SESSION session, const ABR_PES* const pes);
    void handleAudio(ABR_SESSION s, const ABR_PES *const pes);
#endif

    void dataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange);

    int checkUrlProximity(ABR_SESSION session, const char *url, int *localThreshold);

    void AbrRefreshSubchannels(ABR_SESSION s, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);

    void AbrRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams);

    ABR_PTS_90_KHZ getLastDisplayedPts(ABR_SESSION s);

    void handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo);

    void handleStartOfChunkedCapture(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo);

    void handleDelayStart(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo);

    void renderData(ABR_SESSION s, const ABR_RENDER_TYPE renderType);

    void handleH264(ABR_SESSION s, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);

    void handleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);

    void populateKeyFromRetrievedKey(ABR_SESSION s);

    int preProcessAsync(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, const unsigned char *const sourceData, 
        unsigned char *const intermediateBuffer, unsigned char *const destinationBuffer, const unsigned long dataLength, ABR_PREPROCESS_RESULT *const result);

    void handleKeyUriChange(ABR_SESSION s, const char *const uri);

    ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreprocessInfo);

    void handleDeliveryModeChangeCompleteNotification(ABR_SESSION s, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode);

    void handleFlushCompleteNotification(ABR_SESSION s);

    ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(ABR_SESSION session, const int oldProximity, const int newProximity);

    void flushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, const int tokenCount);

    void seekComplete(ABR_SESSION s, const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const int lastSeekPosition);

    void handlePeriodTransition(ABR_SESSION session, ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo);

    void handleSegmentUriDetails(ABR_SESSION session, const ABR_URI_LIST* uriList);
};

#endif // SESSIONCREATOR_H
