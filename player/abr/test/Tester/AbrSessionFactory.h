#ifndef ABRSESSIONFACTORY_H
#define ABRSESSIONFACTORY_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "ABR.h"
#include "AbrSession.h"
#include "AbrLogOutputter.h"
#include "AccessLockedResource.h"
#include "SessionUpdateListener.h"

#include <boost/noncopyable.hpp>
#include <boost/thread/mutex.hpp>

#include <map>
#include <vector>

/**
 * Store details about a session.
 */
struct SessionDetails {
    /// The name given to the session.
    std::string m_sessionName;
};

/**
 * Session factory singleton for creating the session.
 */
class AbrSessionFactory : private boost::noncopyable, public SessionUpdateListener {
public:
    /// Typedef for the session details.
    typedef std::vector<SessionDetails> AbrSessionDetailsCollection;
    /// Map between session name and state information.
    typedef std::map<std::string, AbrSession::SessionState> AbrSessionStateCollection;

    /**
     * Return the ABR session factory singleton.
     * @return Singleton instance.
     */
    static AbrSessionFactory &instance();

    /// Enumeration to select between different decryption callback models.
    enum DecryptionConfiguration {
        /// Disable decryption.
        DECRYPT_DISABLE,
        /// Use synchronous decryption.
        DECRYPT_SYNCHRONOUS,
        /// Use asynchronous decryption.
        DECRYPT_ASYNCHRONOUS
    };

    /**
     * Create a new session.
     * @param sessionName The name to associate with teh session.
     * @param sessionConfig The configuration of the session.
     * @param decryptionConfiguration The decryption configuration to provide during construction.
     */
    bool createSession(const std::string &sessionName, const ABR_SESSION_CONFIG &sessionConfig, const DecryptionConfiguration decryptionConfiguration);

    /**
     * Destroy an ABR session by name.
     */
    void destroySession(const std::string &sessionName);

    /**
     * Return details of all sessions.
     * @return A container with all session details.
     */
    AbrSessionDetailsCollection getSessionDetails() const;

    /**
     * Return the state of all session information and the serial number
     * associated with it. 
     * @param[out] serial The most recent serial number is set here.
     */
    AbrSessionStateCollection getSessionStates(int &serial) const;

    /**
     * Attach an update listener to the session factory.
     * @param listener The listener to notify of updates.
     */
    void attachSessionUpdateListener(SessionUpdateListenerPtr listener);
    
    /**
     * Apply an operation to a session by session name.
     * @param sessionName The name of the session to modify.
     * @param operation The operation to apply.
     */
    template<typename T>
    void apply(const std::string &sessionName, T &operation);

    /**
     * API call mapped to session instance.
     */
    static void sessionStartOfAssetDownload(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);

    /**
     * API call mapped to session instance.
     */
    static void sessionEndOfAssetDownload(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionStartOfContent(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionEndOfContent(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionStartOfChunk(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo);

    /**
     * API call mapped to session instance.
     */
    static void sessionEndOfChunk(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);

    /**
     * API call mapped to session instance.
     */
    static void sessionStatusCatcher(ABR_SESSION session, const enum ABR_STATUS statusCode);

    /**
     * API call mapped to session instance.
     */
    static void sessionExposeStats(ABR_SESSION session, const ABR_FEEDBACK_DETAIL  *const feedback);

    /**
     * API call mapped to session instance.
     */
    static void sessionStreamingReady(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange);

    /**
     * API call mapped to session instance.
     */
    static void sessionDelayStart(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo);

    /**
     * API call mapped to session instance.
     */
    static void sessionReviewBufferExpiring(ABR_SESSION session, const unsigned long expiringInMs);

    /**
     * API call mapped to session instance.
     */
    static void sessionInitialContentUnavailable(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionDeliveryModeChangeCompleteNotification(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode);

    /**
     * API call mapped to session instance.
     */
    static void sessionFlushCompleteNotification(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionRefreshSubchannels(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);

    /**
     * API call mapped to session instance.
     */
    static ABR_PTS_90_KHZ sessionLastDisplayedVideoPts(ABR_SESSION session);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandleKeyUriChange(ABR_SESSION session, const char *const uri);

    /**
     * API call mapped to session instance.
     */
    static int sessionPreprocessChunk(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo);

    /**
     * API call mapped to session instance.
     */
    static int sessionAsyncPreprocessChunk(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, const unsigned char *const sourceData, unsigned char *const intermediateBuffer, unsigned char *const destinationBuffer, const unsigned long dataLength, ABR_PREPROCESS_RESULT *const result);

    /**
     * API call mapped to session instance.
     */
    static void sessionRefreshStreams(ABR_SESSION, ABR_STREAM_DETAIL *streams, const int noOfStreams);

    /**
     * API call mapped to session instance.
     */
    static enum RETRIEVAL_ERROR_ACTION sessionIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus);

    /**
     * API call mapped to session instance.
     */
    static enum RETRIEVAL_ERROR_ACTION sessionContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandleDemuxTick(ABR_SESSION, const ABR_PTS_90_KHZ tick);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandlePes(ABR_SESSION, const ABR_PES *const pes);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandleH264Picture(ABR_SESSION, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);

    /**
     * API call mapped to session instance.
     */
    static void sessionHandleDemuxReady(ABR_SESSION, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);

    /**
     * Map a callback with return value taking 0 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     */
    template<typename RT, typename F>
    static RT mapCallbackR(F f, ABR_SESSION session);

    /**
     * Map a callback with return value taking 1 parameter.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     */
    template<typename RT, typename F, typename P1>
    static RT mapCallbackR(F f, ABR_SESSION session, P1 p1);

    /**
     * Map a callback with return value taking 2 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     * @param p2 Parameter 2.
     */
    template<typename RT, typename F, typename P1, typename P2>
    static RT mapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2);

    /**
     * Map a callback with return value taking 6 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     * @param p2 Parameter 2.
     * @param p3 Parameter 3.
     * @param p4 Parameter 4.
     * @param p5 Parameter 5.
     * @param p6 Parameter 6.
     */
    template<typename RT, typename F, typename P1, typename P2, typename P3, typename P4, typename P5, typename P6>
    static RT mapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3, P4 p4, P5 p5, P6 p6);

    /**
     * Map a callback taking 0 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     */
    template<typename F>
    static void mapCallback(F f, ABR_SESSION session);

    /**
     * Map a callback taking 1 parameter.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     */
    template<typename F, typename P1>
    static void mapCallback(F f, ABR_SESSION session, P1 p1);

    /**
     * Map a callback taking 2 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     * @param p2 Parameter 2.
     */
    template<typename F, typename P1, typename P2>
    static void mapCallback(F f, ABR_SESSION session, P1 p1, P2 p2);

    /**
     * Map a callback taking 3 parameters.
     * @param f Callback mapping.
     * @param session Session handle.
     * @param p1 Parameter 1.
     * @param p2 Parameter 2.
     * @param p3 Parameter 3.
     */
    template<typename F, typename P1, typename P2, typename P3>
    static void mapCallback(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3);

    /**
     * Handle notification of a session update.
     * Notify registered session updates listeners and update serial number.
     */
    virtual void handleSessionUpdate();

    /**
     * Return the serial number.
     * @return The serial number.
     */
    virtual int getSerial() const;

    /**
     * Required by the interface, but not used for this instance.
     * @param mostRecentSerial Not used.
     * @return True if the serial number is the same as the current serial.
     */
    virtual bool setMostRecentSerial(const int mostRecentSerial);

private:
    /**
     * Private constructor for singleton.
     */
    AbrSessionFactory();

    /**
     * Return a session by name.
     * @param session The session handle.
     * @return The associated AbrSession object, or null if not found.
     */
    AbrSession *findSession(const boost::mutex::scoped_lock &, ABR_SESSION session);

    /**
     * Non-static callback mapper.
     */
    template<typename RT, typename F>
    RT doMapCallbackR(F f, ABR_SESSION session);

    /**
     * Non-static callback mapper.
     */
    template<typename RT, typename F, typename P1>
    RT doMapCallbackR(F f, ABR_SESSION session, P1 p1);

    /**
     * Non-static callback mapper.
     */
    template<typename RT, typename F, typename P1, typename P2>
    RT doMapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2);

    /**
     * Non-static callback mapper.
     */
    template<typename RT, typename F, typename P1, typename P2, typename P3, typename P4, typename P5, typename P6>
    RT doMapCallbackR(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3, P4 p4, P5 p5, P6 p6);

    /**
     * Non-static callback mapper.
     */
    template<typename F>
    void doMapCallback(F f, ABR_SESSION session);

    /**
     * Non-static callback mapper.
     */
    template<typename F, typename P1>
    void doMapCallback(F f, ABR_SESSION session, P1 p1);

    /**
     * Non-static callback mapper.
     */
    template<typename F, typename P1, typename P2>
    void doMapCallback(F f, ABR_SESSION session, P1 p1, P2 p2);

    /**
     * Non-static callback mapper.
     */
    template<typename F, typename P1, typename P2, typename P3>
    void doMapCallback(F f, ABR_SESSION session, P1 p1, P2 p2, P3 p3);

    /// Typedef for map of sessions, indexed by session name.
    typedef std::map<std::string, AbrSessionPtr> SessionMapType;

    /// Map of sessions indexed by session name.
    SessionMapType m_sessionMap;

    /// Mutex for session map access.
    mutable boost::mutex m_sessionMapMutex;

    /// Locked container for session update listeners.
    abr::AccessLockedResource<std::vector<SessionUpdateListenerPtr> > m_sessionUpdateListeners;

    /// The most recent serial number.
    Primitive<int> m_mostRecentSerial;
};

#include "AbrSessionFactoryInline.h"

#endif

#endif
