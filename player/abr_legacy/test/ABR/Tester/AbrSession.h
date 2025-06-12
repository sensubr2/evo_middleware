#ifndef ABRSESSION_H
#define ABRSESSION_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "ABR.h"
#include "AccessLockedResource.h"
#include "Primitive.h"
#include "SessionOutput.h"
#include "SessionUpdateListener.h"

#include <boost/cstdint.hpp>
#include <boost/noncopyable.hpp>
#include <boost/shared_ptr.hpp>

#include <string>
#include <vector>

/**
 * Output content via HTTP.
 */
struct HttpContentOutput {
    /**
     * Virtual destructor for interface.
     */
    virtual ~HttpContentOutput();
    /**
     * Publish some data via HTTP.
     * @param data The data to publish.
     * @param dataLength The number of bytes of data.
     */
    virtual void handleData(const char *const data, const unsigned long dataLength) = 0;
};

/// Typedef for HttpContentOutput shared pointer.
typedef boost::shared_ptr<HttpContentOutput> HttpContentOutputPtr;

/**
 * Represents a single ABR session.
 */
class AbrSession : private boost::noncopyable {
public:
    /**
     * State information associated with a session.
     */
    struct SessionState {
        /// Information about the current asset being played back in the session.
        ABR_ASSET_INFO m_assetInfo;
        /// The most recent status reported by the session.
        Primitive<ABR_STATUS> m_currentStatus;
        /// The feedback statistics provided from session stats.
        ABR_FEEDBACK_DETAIL m_statistics;
    };

    /**
     * Construct a new session object to represent an existing ABR_SESSION.
     * @param session The session being represented.
     * @param sessionName The name of the session.
     * @param sessionUpdateListener The listener for session updates for this session.
     */
    explicit AbrSession(ABR_SESSION session, const std::string &sessionName, SessionUpdateListener &sessionUpdateListener);

    /**
     * Destroy the session.
     */
    ~AbrSession();

    /**
     * Set flag to indicate if the session callbacks should be responded to automatically.
     * @param enableResponseAutomation Flag to indicate whether to respond automatically.
     */
    void setResponseAutomation(const bool enableResponseAutomation);
    /**
     * Set the output URI location.
     * @param output The output URI location.
     */
    void setOutput(const std::string &output);

    /**
     * Add a new HTTP output destination.
     * @param output The output destination.
     */
    void addHttpOutput(HttpContentOutputPtr output);

    /**
     * Return the configured session name.
     * @return The session name.
     */
    const std::string &getSessionName() const;

    /**
     * Return the details for this session.
     * @return the details of this sessions state.
     */
    SessionState getSessionDetails() const;

    /**
     * Play a new asset.
     * @param uri The uri to play.
     */
    void play(const std::string &uri);
 
    /**
     * Stop the playback of the current asset.
     */
    void stop();

    /**
     * Toggle pause/resume status of the asset.
     */
    void pauseResume();

    /**
     * Modify the trick speed.
     * Moves between -N and +N trick speed in x2, and when <= x4 forward, use 
     * smooth trick mode, else iframe trick mode.
     * @param increaseForward If true, moves forward faster, else backwards faster.
     */
    void modifyTrickSpeed(const bool increaseForward);

    /**
     * Synonymous with the session this instance represents.
     * @return The ABR_SESSION.
     */
    operator ABR_SESSION() const;

    /**
     * Handle start of download callback implementation.
     * @param assetInfo Information about this asset.
     */
    void handleStartOfAssetDownload(const ABR_ASSET_INFO *assetInfo);

    /**
     * Handle end of download callback implementation.
     */
    void handleEndOfAssetDownload();

    /**
     * Handle start of content delivery.
     */
    void handleStartOfContent();

    /**
     * Handle end of content delivery.
     */
    void handleEndOfContent();

    /**
     * Handle the start of a chunk.
     * @param chunkInfo Chunk metadata.
     */
    void handleStartOfChunk(const ABR_CHUNK_INFO *const chunkInfo);

    /**
     * Handle the end of a chunk.
     */
    void handleEndOfChunk();

    /**
     * Handle some data delivery.
     * @param data The data.
     * @param dataLength The data length.
     */
    void handleData(const char* const data, const unsigned long dataLength);

    /**
     * Handle a status update.
     * @param statusCode The new status.
     */
    void handleStatusCatcher(const enum ABR_STATUS statusCode);

    /**
     * Handle statistics for session.
     * @param feedback The statistics.
     */
    void handleExposeStats(const ABR_FEEDBACK_DETAIL  *const feedback);

    /**
     * Handle streaming ready notification.
     * @param chunkInfo Information about the first chunk.
     * @param followingFlush If the streaming ready follows a flush.
     * @param followingEcmPsiChange If the streaming ready follows an ECM/PSI change.
     */
    void handleStreamingReady(const ABR_CHUNK_INFO *const chunkInfo, const int followingFlush, const int followingEcmPsiChange);

    /**
     * Handle delay start notification.
     * Delay start notification.
     */
    void handleDelayStart(const ABR_CHUNK_INFO * const chunkInfo);

    /**
     * Handle notification that the review buffer is expiring.
     * @param expiringInMs The expiry time left in milliseconds.
     */
    void handleReviewBufferExpiring(const unsigned long expiringInMs);

    /**
     * Handle notification that the initial content in the stream is unavailable.
     */
    void handleInitialContentUnavailable();

    /**
     * Handle notification that a delivery mode change request has completed.
     * @param oldDeliveryMode The previous mode.
     * @param newDeliveryMode The new mode.
     */
    void handleDeliveryModechangeCompletionNotification(const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode);
  
    /**
     * Handle notification that a flush has completed.
     */
    void handleFlushCompleteNotification();

    /**
     * Handle a request to filter subchannels.
     * @param subchannels The subchannels to filter.
     * @param noOfSubchans The number of subchannels.
     * @param chunkDurationMs The duration of a chunk in milliseconds.
     */
    void handleRefreshSubchannels(ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);

    /**
     * Handle request for the last displayed PTS by the decoder.
     * @return The last displayed video PTS.
     */
    ABR_PTS_90_KHZ handleLastDisplayedVideoPts();

    /**
     * Handle a key URI change.
     * @param uri The URI of the new key.
     */
    void handleKeyUriChange(const char *const uri);

    /**
     * Decrypt a chunk.
     * @param chunk The chunk to decrypt.
     * @param PreProcessInfo The decryption information to use.
     */
    int handlePreprocessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo);

    /**
     * Asynchronously decrypt a chunk.
     * @param PreProcessInfo The decryption information to use.
     * @param sourceData The data to decrypt.
     * @param intermediateBuffer See ABR.h
     * @param destinationBuffer See ABR.h
     * @param dataLength See ABR.h
     * @param result See ABR.h
     * @return See ABR.h
     */
    int handleAsyncPreprocessChunk(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                      const unsigned char *const sourceData,
                                      unsigned char *const intermediateBuffer,
                                      unsigned char *const destinationBuffer,
                                      const unsigned long dataLength,
                                      ABR_PREPROCESS_RESULT *const result);


    /**
     * Handle request to refresh streams.
     * @param streams See ABR.h
     * @param noOfStreams See ABR.h
     */
    void handleRefreshStreams(ABR_STREAM_DETAIL *streams, const int noOfStreams);

    /**
     * Handle retrieval errors for index files.
     * @param abrStatus The status during download.
     * @return The action to take.
     */
    enum RETRIEVAL_ERROR_ACTION handleIndexRetrievalError(const enum ABR_STATUS abrStatus);

    /**
     * Handle retrieval errors for content files.
     * @param abrStatus The status during download.
     * @return The action to take.
     */
    enum RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const enum ABR_STATUS abrStatus);

#ifndef ABR_DISABLE_DEMUX
    /**
     * Handle demux tick event.
     * @param tick The PTS tick time.
     */
    void handleDemuxTick(const ABR_PTS_90_KHZ tick);

    /**
     * Handle a pes.
     * @param pes The pes to handle.
     */
    void handlePes(const ABR_PES *const pes);

    /**
     * Handle H264 picture frame.
     * @param pes The pes to handle.
     * @param nals The nals in the pes.
     * @param nalCount The number of nals.
     */
    void handleH264Picture(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);

    /**
     * Handle notification that playback is ready to begin.
     * @param nals @see ABR.h
     * @param nalCount @see ABR.h
     * @param audioSpecificConfig @see ABR.h
     */
    void handleDemuxReady(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
#endif

private:
    /// The ABR session associated with this control object.
    ABR_SESSION m_session;
    /// The name of this session.
    std::string m_sessionName;
    /// The update listener for session updates.
    SessionUpdateListener &m_sessionUpdateListener;
    /// The status information for this session.
    SessionState m_sessionState;
    /// Whether to provide automated responses.
    Primitive<bool> m_enableResponseAutomation;
    /// A flag to indicate if we are paused.
    Primitive<bool> m_isPaused;
    /// The current trick mode speed.
    Primitive<int, 1000> m_currentTrickSpeed;
    /// The configured session type.
    Primitive<ABR_SESSION_TYPE, ABR_SESSION_TYPE_PLAYBACK> m_sessionType;
    /// The configured output.
    abr::AccessLockedResource<boost::shared_ptr<SessionOutput> > m_output;
    /// The listening http outputs.
    abr::AccessLockedResource<std::vector<HttpContentOutputPtr> > m_httpOutputs;
};

/// A typedef for the session pointer.
typedef boost::shared_ptr<AbrSession> AbrSessionPtr;

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif
