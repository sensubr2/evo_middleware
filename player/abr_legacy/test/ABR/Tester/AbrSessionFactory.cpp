#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "AbrSessionFactory.h"

#include "AbrLogOutputter.h"

#include "ZeroFill.h"

#include <boost/foreach.hpp>
#include <boost/make_shared.hpp>
#include <boost/ref.hpp>

AbrSessionFactory::AbrSessionFactory() {
    AbrLogOutputter::instance();
}

AbrSessionFactory &AbrSessionFactory::instance() {
    static AbrSessionFactory singleton;
    return singleton;
}

void AbrSessionFactory::attachSessionUpdateListener(SessionUpdateListenerPtr listener) {
    abr::AccessLockedResource<std::vector<SessionUpdateListenerPtr> >::WriteAccess sessionUpdateListenersLock(m_sessionUpdateListeners);
    std::vector<SessionUpdateListenerPtr> &sessionUpdateListeners = sessionUpdateListenersLock;

    if (listener->setMostRecentSerial(m_mostRecentSerial)) {
        sessionUpdateListeners.push_back(listener);
    }
}

bool AbrSessionFactory::createSession(const std::string &sessionName, const ABR_SESSION_CONFIG &sessionConfig, const DecryptionConfiguration decryptionConfiguration) {
    boost::mutex::scoped_lock lock(m_sessionMapMutex);

    const bool canCreateSession = m_sessionMap.find(sessionName) == m_sessionMap.end();

    ABR_CALLBACKS callbacks;
    zeroFill(callbacks);

    callbacks._startOfContent = &AbrSessionFactory::sessionStartOfContent;
    callbacks._endOfChunk = &AbrSessionFactory::sessionEndOfChunk;
    callbacks._statusCatcher = &AbrSessionFactory::sessionStatusCatcher;
    callbacks._handleStatistics = &AbrSessionFactory::sessionExposeStats;
    callbacks._network._startOfAssetDownload = &AbrSessionFactory::sessionStartOfAssetDownload;
    callbacks._network._endOfAssetDownload = &AbrSessionFactory::sessionEndOfAssetDownload;
    callbacks._endOfContent = &AbrSessionFactory::sessionEndOfContent;
    callbacks._handleStreamingReady = &AbrSessionFactory::sessionStreamingReady;
    callbacks._refreshSubchannels = &AbrSessionFactory::sessionRefreshSubchannels;
    callbacks._refreshStreams= &AbrSessionFactory::sessionRefreshStreams;
    callbacks._startOfChunk = &AbrSessionFactory::sessionStartOfChunk;
    callbacks._getLastDisplayPts = &AbrSessionFactory::sessionLastDisplayedVideoPts;
    callbacks._handleReviewBufferExpiring = &AbrSessionFactory::sessionReviewBufferExpiring;
    callbacks._handleIndexingRetrievalError = &AbrSessionFactory::sessionIndexRetrievalError;
    callbacks._handleContentRetrievalError = &AbrSessionFactory::sessionContentRetrievalError;
    callbacks._handleDeliveryModeChangeCompleteNotification = &AbrSessionFactory::sessionDeliveryModeChangeCompleteNotification;
    callbacks._handleFlushCompleteNotification = &AbrSessionFactory::sessionFlushCompleteNotification;
    callbacks._handleData = &AbrSessionFactory::sessionHandleData;
    // Select to use either the sync or async pre-process
    switch (decryptionConfiguration) {
        case DECRYPT_SYNCHRONOUS:
            callbacks._network._preProcessChunk = &AbrSessionFactory::sessionPreprocessChunk;
            break;
        case DECRYPT_ASYNCHRONOUS:
            callbacks._network._preProcessAsync = &AbrSessionFactory::sessionAsyncPreprocessChunk;
            break;
        case DECRYPT_DISABLE:
            // Do nothing.
            break;
    }
    callbacks._network._handleKeyUriChange = &AbrSessionFactory::sessionHandleKeyUriChange;

    if (canCreateSession) {
        ABR_SESSION session = AbrCreateSession(callbacks, sessionConfig);
        m_sessionMap[sessionName] = boost::make_shared<AbrSession>(session, boost::cref(sessionName), boost::ref(*this));
    }

    return canCreateSession;
}

void AbrSessionFactory::destroySession(const std::string &sessionName) {
    AbrSessionPtr sessionToDestroy;

    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);

        SessionMapType::iterator i = m_sessionMap.find(sessionName);

        if (i != m_sessionMap.end()) {
            sessionToDestroy = i->second;
            m_sessionMap.erase(i);
        }
    }

    if (sessionToDestroy.get()) {
        AbrDestroySession(*sessionToDestroy);
    }
}

AbrSessionFactory::AbrSessionDetailsCollection AbrSessionFactory::getSessionDetails() const {
    std::vector<SessionDetails> sessionDetails;

    {
        boost::mutex::scoped_lock lock(m_sessionMapMutex);
        
        for (SessionMapType::const_iterator i = m_sessionMap.begin(); i != m_sessionMap.end(); ++i) {
            SessionDetails details;
            details.m_sessionName = i->first;
            sessionDetails.push_back(details);
        }
    }

    return sessionDetails;
}

AbrSessionFactory::AbrSessionStateCollection AbrSessionFactory::getSessionStates(int &serial) const {
    AbrSessionStateCollection sessionStates;
    boost::mutex::scoped_lock lock(m_sessionMapMutex);
    serial = m_mostRecentSerial;

    for (SessionMapType::const_iterator i = m_sessionMap.begin(); i != m_sessionMap.end(); ++i) {
        sessionStates[i->first] = i->second->getSessionDetails();
    }

    return sessionStates;
}

void AbrSessionFactory::sessionStartOfAssetDownload(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
    mapCallback(&AbrSession::handleStartOfAssetDownload, session, assetInfo);
}

void AbrSessionFactory::sessionEndOfAssetDownload(ABR_SESSION session) {
    mapCallback(&AbrSession::handleEndOfAssetDownload, session);
}

void AbrSessionFactory::sessionStartOfContent(ABR_SESSION session) {
    mapCallback(&AbrSession::handleStartOfContent, session);
}

void AbrSessionFactory::sessionEndOfContent(ABR_SESSION session) {
    mapCallback(&AbrSession::handleEndOfContent, session);
}

void AbrSessionFactory::sessionStartOfChunk(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo) {
    mapCallback(&AbrSession::handleStartOfChunk, session, chunkInfo);
}

void AbrSessionFactory::sessionEndOfChunk(ABR_SESSION session) {
    mapCallback(&AbrSession::handleEndOfChunk, session);
}

void AbrSessionFactory::sessionHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    mapCallback(&AbrSession::handleData, session, data, dataLength);
}

void AbrSessionFactory::sessionStatusCatcher(ABR_SESSION session, const enum ABR_STATUS statusCode) {
    mapCallback(&AbrSession::handleStatusCatcher, session, statusCode);
}

void AbrSessionFactory::sessionExposeStats(ABR_SESSION session, const ABR_FEEDBACK_DETAIL  *const feedback) {
    mapCallback(&AbrSession::handleExposeStats, session, feedback);
}

void AbrSessionFactory::sessionStreamingReady(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    mapCallback(&AbrSession::handleStreamingReady, session, chunkInfo, followingFlush, followingEcmPsiChange);
}

void AbrSessionFactory::sessionDelayStart(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo) {
    mapCallback(&AbrSession::handleDelayStart, session, chunkInfo);
}

void AbrSessionFactory::sessionReviewBufferExpiring(ABR_SESSION session, const unsigned long expiringInMs) {
    mapCallback(&AbrSession::handleReviewBufferExpiring, session, expiringInMs);
}

void AbrSessionFactory::sessionInitialContentUnavailable(ABR_SESSION session) {
    mapCallback(&AbrSession::handleInitialContentUnavailable, session);
}

void AbrSessionFactory::sessionDeliveryModeChangeCompleteNotification(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
    mapCallback(&AbrSession::handleDeliveryModechangeCompletionNotification, session, oldDeliveryMode, newDeliveryMode);
}

void AbrSessionFactory::sessionFlushCompleteNotification(ABR_SESSION session) {
    mapCallback(&AbrSession::handleFlushCompleteNotification, session);
}

void AbrSessionFactory::sessionRefreshSubchannels(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
    mapCallback(&AbrSession::handleRefreshSubchannels, session, subchannels, noOfSubchans, chunkDurationMs);
}

ABR_PTS_90_KHZ AbrSessionFactory::sessionLastDisplayedVideoPts(ABR_SESSION session) {
    return mapCallbackR<ABR_PTS_90_KHZ>(&AbrSession::handleLastDisplayedVideoPts, session);
}

void AbrSessionFactory::sessionHandleKeyUriChange(ABR_SESSION session, const char *const uri) {
    mapCallback(&AbrSession::handleKeyUriChange, session, uri);
}

int AbrSessionFactory::sessionPreprocessChunk(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo) {
    return mapCallbackR<int>(&AbrSession::handlePreprocessChunk, session, chunk, preProcessInfo);
}

int AbrSessionFactory::sessionAsyncPreprocessChunk(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, const unsigned char *const sourceData, unsigned char *const intermediateBuffer, unsigned char *const destinationBuffer, const unsigned long dataLength, ABR_PREPROCESS_RESULT *const result) {
    return mapCallbackR<int>(&AbrSession::handleAsyncPreprocessChunk, session, preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result);
}

void AbrSessionFactory::sessionRefreshStreams(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    mapCallback(&AbrSession::handleRefreshStreams, session, streams, noOfStreams);
}

enum RETRIEVAL_ERROR_ACTION AbrSessionFactory::sessionIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    return mapCallbackR<enum RETRIEVAL_ERROR_ACTION>(&AbrSession::handleIndexRetrievalError, session, abrStatus);
}

enum RETRIEVAL_ERROR_ACTION AbrSessionFactory::sessionContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    return mapCallbackR<enum RETRIEVAL_ERROR_ACTION>(&AbrSession::handleContentRetrievalError, session, abrStatus);
}

void AbrSessionFactory::sessionHandleDemuxTick(ABR_SESSION session, const ABR_PTS_90_KHZ tick) {
    mapCallback(&AbrSession::handleDemuxTick, session, tick);
}

void AbrSessionFactory::sessionHandlePes(ABR_SESSION session, const ABR_PES *const pes) {
    mapCallback(&AbrSession::handlePes, session, pes);
}

void AbrSessionFactory::sessionHandleH264Picture(ABR_SESSION session, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    mapCallback(&AbrSession::handleH264Picture, session, pes, nals, nalCount);
}

void AbrSessionFactory::sessionHandleDemuxReady(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    mapCallback(&AbrSession::handleDemuxReady, session, nals, nalCount, audioSpecificConfig);
}

AbrSession *AbrSessionFactory::findSession(const boost::mutex::scoped_lock &, ABR_SESSION session) {
    SessionMapType::const_iterator i = m_sessionMap.begin();

    while (i != m_sessionMap.end() && !(*i->second == session)) {
        ++i;
    }

    return i == m_sessionMap.end() ? 0 : i->second.get();
}

void AbrSessionFactory::handleSessionUpdate() {

    std::vector<SessionUpdateListenerPtr> listeners;

    {
        abr::AccessLockedResource<std::vector<SessionUpdateListenerPtr> >::WriteAccess sessionUpdateListenerLock(m_sessionUpdateListeners);
        ++m_mostRecentSerial;
        std::vector<SessionUpdateListenerPtr> &sessionUpdateListeners = sessionUpdateListenerLock;
        listeners.swap(sessionUpdateListeners);
    }

    for (std::vector<SessionUpdateListenerPtr>::const_iterator i = listeners.begin(); i != listeners.end(); ++i) {
        (*i)->handleSessionUpdate();
    }
}

int AbrSessionFactory::getSerial() const {
    return m_mostRecentSerial;
}

bool AbrSessionFactory::setMostRecentSerial(const int mostRecentSerial) {
    // Do nothing.  Not allowed here.
    return false;
}

#endif // TESTER_ENABLE_WEB_INTERFACE
