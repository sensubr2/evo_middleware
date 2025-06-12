#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "AbrSession.h"

#include "FileSessionOutput.h"
#include "UdpSessionOutput.h"
#include "ZeroFill.h"

#include <boost/make_shared.hpp>

HttpContentOutput::~HttpContentOutput() {
}

SessionUpdateListener::~SessionUpdateListener() {
}

AbrSession::AbrSession(
    ABR_SESSION session,
    const std::string &sessionName,
    SessionUpdateListener &sessionUpdateListener) :
        m_session(session),
        m_sessionName(sessionName),
        m_sessionUpdateListener(sessionUpdateListener) {
    zeroFill(m_sessionState.m_assetInfo);
    zeroFill(m_sessionState.m_statistics);
}

AbrSession::~AbrSession() {
}

AbrSession::operator ABR_SESSION() const {
    return m_session;
}

const std::string &AbrSession::getSessionName() const {
    return m_sessionName;
}

void AbrSession::setResponseAutomation(const bool enableResponseAutomation) {
    m_enableResponseAutomation = enableResponseAutomation;
}

AbrSession::SessionState AbrSession::getSessionDetails() const {
    return m_sessionState;
}

void AbrSession::setOutput(const std::string &output) {
    abr::AccessLockedResource<boost::shared_ptr<SessionOutput> >::WriteAccess outputLock(m_output);
    boost::shared_ptr<SessionOutput> &outputPtr = outputLock;
    if (output.empty()) {
        outputPtr = boost::shared_ptr<SessionOutput>();
    } else if (output.substr(0, 6) == "udp://") {
        enum { DEFAULT_PORT = 5001 };
        std::string socket = output.substr(6);
        std::string port;
        size_t pos = socket.find(':');
        if (pos != std::string::npos) {
            port = socket.substr(pos + 1);
            socket = socket.substr(0, pos);
        }

        outputPtr = boost::make_shared<UdpSessionOutput>(socket.c_str(), port.empty() ? DEFAULT_PORT : ::atoi(port.c_str()));
#ifndef ABR_DISABLE_DEMUX
    } else if (output.substr(0, 6) == "ves://") {
        /*
        callbacks._demux._handleTick = &handleDemuxTick;
        callbacks._demux._handleH264Video = &handleH264;
        callbacks._demux._handleReady = &handleDemuxReady;
        */
    } else if (_strnicmp(output.c_str(), "aes://", 6) == 0) {
        /*
        callbacks._demux._handleTick = &handleDemuxTick;
        callbacks._demux._handleAudioPes = &handleAudio;
        callbacks._demux._handleReady = &handleDemuxReady;
        */
#endif //ABR_DISABLE_DEMUX
    } else {
        outputPtr = boost::make_shared<FileSessionOutput>(output);
    }

}

enum {
    TRICK_SPEED_NORMAL = 1000
};

void AbrSession::play(const std::string &uri) {
    m_currentTrickSpeed = TRICK_SPEED_NORMAL;
    AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, m_currentTrickSpeed);
    AbrSetSourceURI(m_session, uri.c_str(), 0, ABR_POSITION_START_POINT);
}

void AbrSession::modifyTrickSpeed(const bool increaseForward) {
    
    enum {
        TRICK_SPEED_STEP_MULTIPLIER = 2,
        SMOOTH_TRICK_SPEED_MIN = 0,
        SMOOTH_TRICK_SPEED_MAX = TRICK_SPEED_NORMAL * 4,
    };
    
    AbrStop(m_session, ABR_STOP_DELIVERY);

    if (increaseForward && m_currentTrickSpeed == -TRICK_SPEED_NORMAL) {
        m_currentTrickSpeed = TRICK_SPEED_NORMAL;
    } else if (!increaseForward && m_currentTrickSpeed == TRICK_SPEED_NORMAL) {
        m_currentTrickSpeed = -TRICK_SPEED_NORMAL;
    } else {
        m_currentTrickSpeed *= TRICK_SPEED_STEP_MULTIPLIER;
    }

    AbrSetTrickSpeed(m_session, m_currentTrickSpeed >= SMOOTH_TRICK_SPEED_MIN && m_currentTrickSpeed <= SMOOTH_TRICK_SPEED_MAX ? ABR_TRICK_MODE_TYPE_SMOOTH : ABR_TRICK_MODE_TYPE_IFRAME, m_currentTrickSpeed);
}

void AbrSession::stop() {
    AbrStop(m_session, ABR_STOP_FULLY);
}

void AbrSession::pauseResume() {
    if (!m_isPaused) {
        AbrPause(m_session);
    } else {
        AbrResume(m_session);
    }
    m_isPaused = !m_isPaused;
}

void AbrSession::handleStartOfAssetDownload(const ABR_ASSET_INFO *assetInfo) {
    if (assetInfo) {
         m_sessionState.m_assetInfo = *assetInfo;
         m_sessionUpdateListener.handleSessionUpdate();
    }
}

void AbrSession::handleEndOfAssetDownload() {
}

void AbrSession::handleStartOfContent() {
}

void AbrSession::handleEndOfContent() {
}

void AbrSession::handleStartOfChunk(const ABR_CHUNK_INFO *const chunkInfo) {
}

void AbrSession::handleEndOfChunk() {
}

void AbrSession::handleData(const char* const data, const unsigned long dataLength) {
    boost::shared_ptr<SessionOutput> output;

    {
        abr::AccessLockedResource<boost::shared_ptr<SessionOutput> >::ReadAccess outputLocked(m_output);
        output = outputLocked;
    }

    if (output.get()) {
        output->handleData(data, dataLength);
    }

    {
        abr::AccessLockedResource<std::vector<HttpContentOutputPtr> >::ReadAccess httpOutputs(m_httpOutputs);
        const std::vector<HttpContentOutputPtr> &outputs = httpOutputs;
        for (std::vector<HttpContentOutputPtr>::const_iterator i = outputs.begin(); i != outputs.end(); ++i) {
            (*i)->handleData(data, dataLength);
        }
    }
}

void AbrSession::handleStatusCatcher(const enum ABR_STATUS statusCode) {
    m_sessionState.m_currentStatus = statusCode;
    m_sessionUpdateListener.handleSessionUpdate();
}

void AbrSession::handleExposeStats(const ABR_FEEDBACK_DETAIL  *const feedback) {
    if (feedback) {
        m_sessionState.m_statistics = *feedback;
        m_sessionUpdateListener.handleSessionUpdate();
    }
}

void AbrSession::handleStreamingReady(const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    if (m_enableResponseAutomation) {
        ::AbrStart(m_session);
    }
}

void AbrSession::handleDelayStart(const ABR_CHUNK_INFO * const chunkInfo) {
}

void AbrSession::handleReviewBufferExpiring(const unsigned long expiringInMs) {
}

void AbrSession::handleInitialContentUnavailable() {
}

void AbrSession::handleDeliveryModechangeCompletionNotification(const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
}

void AbrSession::handleFlushCompleteNotification() {
}

void AbrSession::handleRefreshSubchannels(ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
}

ABR_PTS_90_KHZ AbrSession::handleLastDisplayedVideoPts() {
    return ABR_PTS_90_KHZ_UNDEFINED;
}

void AbrSession::handleKeyUriChange(const char *const uri) {
}

int AbrSession::handlePreprocessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo) {
    return ABR_PREPROCESS_RESULT_SUCCESS;
}

int AbrSession::handleAsyncPreprocessChunk(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                  const unsigned char *const sourceData,
                                  unsigned char *const intermediateBuffer,
                                  unsigned char *const destinationBuffer,
                                  const unsigned long dataLength,
                                  ABR_PREPROCESS_RESULT *const result) {
    return ABR_PREPROCESS_RESULT_SUCCESS;
}

void AbrSession::handleRefreshStreams(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
}

enum RETRIEVAL_ERROR_ACTION AbrSession::handleIndexRetrievalError(const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action;

    switch (abrStatus) {
        case ABR_STATUS_DOWNLOAD_COMPLETE :
            action = ABR_DONT_RETRY;
            break;
        case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
            action = ABR_DONT_RETRY;
            break;
        default :
            action = ABR_RETRY;
            break;
    }

    return action;
}

enum RETRIEVAL_ERROR_ACTION AbrSession::handleContentRetrievalError(const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;
    
    // If its a download session keep retrying
    if (m_sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
        action = ABR_RETRY;
    }
    
    return action;
}

#ifndef ABR_DISABLE_DEMUX

void AbrSession::handleDemuxTick(const ABR_PTS_90_KHZ tick) {
}

void AbrSession::handlePes(const ABR_PES *const pes) {
}

void AbrSession::handleH264Picture(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
}

void AbrSession::handleDemuxReady(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
}

void AbrSession::addHttpOutput(HttpContentOutputPtr output) {
    abr::AccessLockedResource<std::vector<HttpContentOutputPtr> >::WriteAccess httpOutputs(m_httpOutputs);
    std::vector<HttpContentOutputPtr> &outputs = httpOutputs;
    outputs.push_back(output);
}

#endif

#endif
