/*
 * Copyright (c) 2013: NDS Limited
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

#include "BufferReceiver.h"
#include "AbrCommon.h"
#include "AssetTimeline.h"
#include "BandwidthPolicy.h"
#include "ChunkFlushTrigger.h"
#include "ChunkSendInfo.h"
#include "AbandonChunk.h"
#include "DeliveryMode.h"
#include "DownloadableSegment.h"
#include "Endianness.h"
#include "IndexReadingManager.h"
#include "PointerFileAssetDetail.h"
#include "PositionResolutionData.h"
#include "SeekRequest.h"
#include "SegmentCount.h"
#include "FileParserBase.h"
#include "SegmentParserBase.h"
#include "Uri.h"
#include "FileParserVistor.h"
#include "UtcTimeInstant.h"
#include "StreamStatistics.h"
#include "LabelStreams.h"
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
#include "M3u8FileParser.h"
#endif
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include "DashFileParser.h"
#endif
#include "PointerFileParser.h"

#include <stdlib.h> // for abs()

/**
 * Dash InitSegment cache time, set to fixed 20 minutes for now, in ms.
 * Any InitSegments cached in here longer than this time period will be
 * deleted from Cache.
 *
 * will come back later to fix this after the "timeShiftedBufferDepth"
 * attribute is supported in the MPD file parser.
 */
#define DASH_INIT_SEGMENT_CACHE_TIME 1200000UL

namespace legacy_abr {
/**
 * When BufferReceiver is within certain waiting loops a stuck chunk
 * should be published periodically to allow Chunkpreprocessor to
 * take action if required.  Period for this is defined here.
 */
static const DurationMs STUCK_CHUNK_PERIOD = 500;

DEPRECATED_ABR_STATUS makeEnumFromHttpCode(const int httpCode) {
    DEPRECATED_ABR_STATUS sc = DEPRECATED_ABR_STATUS_NOT_A_PROBLEM;
    switch(httpCode) {
        case DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI:
            sc = DEPRECATED_ABR_STATUS_MALFORMED_URI;
            break;
        case DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED:
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
            break;
        case DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND:
            sc = DEPRECATED_ABR_STATUS_POINTER_NOT_FOUND;
            break;
        case DEPRECATED_ABR_DOWNLOAD_TIMEOUT:
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT;
            break;
        case DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE:
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
            break;
        case DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR:
            sc = DEPRECATED_ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED;
            break;
        case DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR:
            sc = DEPRECATED_ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED;
            break;
        case DEPRECATED_ABR_DOWNLOAD_REDIRECTED:
            sc = DEPRECATED_ABR_STATUS_MALFORMED_URI;
            break;
        case DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY: // No problem with download.  Already logged.
        case DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE: // Integration error.  Already logged.
        case DEPRECATED_ABR_DOWNLOAD_CANCELLED: // No problem with download.  We asked for it to be cancelled.
        default:
            //not a problem
            break;
    }

    return sc;
}

/**
 * Policy for backing off a quarter of a segment duration on download error.
 */
struct BackoffQuarterSegmentDuration {
    /**
     * Construct a new policy instance.
     * @param deliveryQueue The delivery queue that will be used for attaining the segment duration.
     * @param networkUnavailableBackoffMs Not used for this implementation.
     */
    BackoffQuarterSegmentDuration(const BaseDeliveryQueue &deliveryQueue, const DurationMs networkUnavailableBackoffMs) : m_deliveryQueue(deliveryQueue) {
    }

    /**
     * Return the time in milliseconds of the time to sleep between download errors.
     * @return Time in milliseconds.
     */
    operator DurationMs() const {
        return m_deliveryQueue.getEstimatedSegmentDuration() >> 2;
    }
private:
    /// The delivery queue that will be used for attaining the segment duration.
    const BaseDeliveryQueue &m_deliveryQueue;
};

/**
 * Policy for backing off a fixed duration on download error.
 */
template<DurationMs DefaultFixedDurationMs>
struct BackoffFixedDurationMs {
    /**
     * Construct a new policy instance.
     * @param deliveryQueue Not used for this policy.
     * @param networkUnavailableBackoffMs The number of milliseconds to backoff, or 0 if using default.
     */
    BackoffFixedDurationMs(const BaseDeliveryQueue &deliveryQueue, const DurationMs networkUnavailableBackoffMs) :
        m_networkUnavailableBackoffMs(networkUnavailableBackoffMs == 0 ? DefaultFixedDurationMs : m_networkUnavailableBackoffMs) {
    }

    /**
     * Return a fixed duration in milliseconds to sleep between download errors.
     * @return A fixed duration in milliseconds to sleep between download errors.
     */
    operator DurationMs() const {
        return m_networkUnavailableBackoffMs;
    }

private:
    /// The back off to apply during network unavailability before retry.
    const DurationMs m_networkUnavailableBackoffMs;
};

struct NoBackoff {
    /**
     * Construct a new policy instance.
     */
    NoBackoff(const BaseDeliveryQueue &, const DurationMs) {
    }

    /**
     * Return 0, don't sleep.
     * @return Always zero.
     */
    operator DurationMs() const {
        return 0;
    }
};

struct BufferReceiver::AfterRetryTryLowestBitrate {
    /// The status code to report to the application via callback.
    enum { STATUS_CODE = DEPRECATED_ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT };
    /// The backoff policy to use for this retry policy.
    typedef NoBackoff BackoffPolicy;

    /**
     * Constructor.
     */
    AfterRetryTryLowestBitrate(BufferReceiver &bufferReceiver) : m_bufferReceiver(bufferReceiver) {
    }

    /**
     * Decide whether to retry.
     * Retry again at the lowest bitrate if we aren't currently at that
     * bitrate.
     * @return True if we haven't tried the lowest bitrate yet.
     */
    operator bool() const {
        bool shouldRetryAgain = false;

        if (!m_bufferReceiver.m_bandwidthPolicy.isLowestBitrate()) {
            // this will make it retry on the lowest birate, and reenter this logic on the next loop if we still timeout so we can move to next segment.
            // people do not want to miss a segment in VOD unless completely unavoidable.
            LOG_LOW("Dropped to lowest bitrate due to timeouts.");
            m_bufferReceiver.m_bandwidthPolicy.dropToLowest();
            // Make a new bitrate choice (should result in at least one subchannel drop)
            // flagging no channel change
            m_bufferReceiver.makeBitrateDecision(false, false);

            shouldRetryAgain = true;
        }

        return shouldRetryAgain;
    }

private:
    /// Reference to the relevant buffer receiver.
    BufferReceiver &m_bufferReceiver;
};

struct BufferReceiver::AfterRetryFailImmediately {
  /// The status code to report to the client via callback.
  enum { STATUS_CODE = DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE };
  // The backoff policy to use for this retry policy.
  typedef BackoffFixedDurationMs<defaultBackoffFixedDurationMs> BackoffPolicy;
  /**
   * Constructor.
   */
  AfterRetryFailImmediately(const BufferReceiver &) {
  }

  /**
   * Don't retry, fail immediately.
   * @return Always false.
   */
  operator bool() const {
    return false;
  }
};

const char *const BufferReceiver::m_defaultPointerFilename = "latest.ptr";
const char *const BufferReceiver::m_restartPointerFilename = "current.ptr";
const int BufferReceiver::m_numGuardSegments = 2;
const int BufferReceiver::m_initialProximity = -1;

Static<porting::map<DEPRECATED_ABR_SESSION_TYPE, BufferReceiver::HandlerMapType>, ABR_STATIC_POLICY> BufferReceiver::m_actionHandlerMap(
    &BufferReceiver::actionHandlerMapInitializer);

porting::map<DEPRECATED_ABR_SESSION_TYPE, BufferReceiver::HandlerMapType> BufferReceiver::actionHandlerMapInitializer() {
    return
        porting::map_list_of<DEPRECATED_ABR_SESSION_TYPE, BufferReceiver::HandlerMapType>
        (
            DEPRECATED_ABR_SESSION_TYPE_PLAYBACK,
            porting::map_list_of<bool, porting::map<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler> >
            (
                true, // playing at live point
                porting::map_list_of<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler>
                    (DEPRECATED_ABR_DOWNLOAD_COMPLETE, &BufferReceiver::handleDownloadComplete)
                    (DEPRECATED_ABR_DOWNLOAD_TIMEOUT, &BufferReceiver::handleLiveDownloadTimeout)
                    (DEPRECATED_ABR_DOWNLOAD_CANCELLED, &BufferReceiver::handleDownloadCancelled)
                    (DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND, &BufferReceiver::handleLiveObjectNotFound)
                    (DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleMalformedURI))
                    (DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleInsufficientMemory))
                    (DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE, &BufferReceiver::handleLiveNetworkUnavailable)
                    (DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED>))
                    (DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED>))
            )
            (
                false, // non-live point
                porting::map_list_of<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler>
                    (DEPRECATED_ABR_DOWNLOAD_COMPLETE, &BufferReceiver::handleDownloadComplete)
                    (DEPRECATED_ABR_DOWNLOAD_TIMEOUT, &BufferReceiver::handleVodDownloadTimeout)
                    (DEPRECATED_ABR_DOWNLOAD_CANCELLED, &BufferReceiver::handleDownloadCancelled)
                    (DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED, &BufferReceiver::handleVodNetworkUnavailable)
                    (DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND, &BufferReceiver::handleVodDownloadObjectNotFound)
                    (DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleMalformedURI))
                    (DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY, &BufferReceiver::handleInsufficientMemory)
                    (DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<defaultBackoffFixedDurationMs>, DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE>))
                    (DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE, &BufferReceiver::handleVodNetworkUnavailable)
                    (DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED>))
                    (DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED>))
            )
        )
        (
            DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD,
            porting::map_list_of<bool, porting::map<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler> >
            (
                true, // playing at live point
                porting::map_list_of<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler>
                    (DEPRECATED_ABR_DOWNLOAD_COMPLETE, &BufferReceiver::handleDownloadComplete)
                    (DEPRECATED_ABR_DOWNLOAD_TIMEOUT, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_CANCELLED, &BufferReceiver::handleDownloadCancelled)
                    (DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleMalformedURI))
                    (DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY, &BufferReceiver::handleInsufficientMemory)
                    (DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleLiveDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration>))
                    (DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED>))
                    (DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED>))
            )
            (
                false, // non-live point
                porting::map_list_of<DEPRECATED_ABR_DOWNLOAD_STATUS, BufferReceiver::ActionHandler>
                    (DEPRECATED_ABR_DOWNLOAD_COMPLETE, &BufferReceiver::handleDownloadComplete)
                    (DEPRECATED_ABR_DOWNLOAD_TIMEOUT, &BufferReceiver::handleVodDownloadTimeout)
                    (DEPRECATED_ABR_DOWNLOAD_CANCELLED, &BufferReceiver::handleDownloadCancelled)
                    (DEPRECATED_ABR_DOWNLOAD_NOT_CONNECTED, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<defaultBackoffFixedDurationMs>, DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE>))
                    (DEPRECATED_ABR_DOWNLOAD_OBJECT_NOT_FOUND, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<defaultBackoffFixedDurationMs>, DEPRECATED_ABR_STATUS_OBJECT_NOT_AVAILABLE>))
                    (DEPRECATED_ABR_DOWNLOAD_MALFORMED_URI, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleMalformedURI))
                    (DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY, &BufferReceiver::handleInsufficientMemory)
                    (DEPRECATED_ABR_DOWNLOAD_BAD_HTTP_HANDLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration, DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE>))
                    (DEPRECATED_ABR_DOWNLOAD_NETWORK_UNAVAILABLE, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffQuarterSegmentDuration, DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE>))
                    (DEPRECATED_ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED>))
                    (DEPRECATED_ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR, static_cast<BufferReceiver::ActionHandler>(&BufferReceiver::handleVodDownloadDefaultErrorHandler<BackoffFixedDurationMs<0>, DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED>))
            )
        );
}

template<typename T>
porting::string toHexString(const T &x) {
    return formatSegmentNumber<legacy_abr::porting::string, T>(x);
}

BufferReceiver::BufferReceiver(
    DEPRECATED_ABR_SESSION session,
    BaseSystemCounter &systemCounter,
    ReceiverCallback &callback,
    BaseBandwidthPolicy& bandwidthPolicy,
    ContentDownloader& contentDownloader,
    BaseChunkPreprocessor &chunkPreprocessor,
    BaseDeliveryQueue &deliveryQueue,
    StreamStatistics &streamStatistics,
    deliverer::DeliveryClock &deliveryClock,
    const StreamReferencePoint &streamReferencePoint,
    DeliveryMode &deliveryMode,
    SyncContextFactory &flushContextFactory,
    SyncContextFactory &abandonContextFactory,
    const DEPRECATED_abr_session_config_t &sessionConfig,
    InterruptibleSleepBase &sleeper,
    bool supportMultipleStreamDownloads,
    ChunkSegmenterProvider &segmenterProvider) :
    ScopedEventListenerRegistration<PublicationInterface, ScopedEventInheritanceTarget<PublicationInterface> >(contentDownloader),
    m_session(session),
    m_receiverCallback(callback),
    m_streamStatistics(streamStatistics),
    m_chunkPreprocessor(chunkPreprocessor),
    m_deliveryQueue(deliveryQueue),
    m_contentDownloader(contentDownloader),
    m_bandwidthPolicy(bandwidthPolicy),
    m_channelPath(""),
    m_seekPosition(0),
    m_useLiveErrorHandling(false),
    m_moribund(false),
    m_channelWasChanged(false),
    m_flushMode(FlushNothing),
    m_lastBufferDuration(0),
    m_segmentCount(new SegmentCount(0, LIVE_MAX_CHUNK_USAGE, SegmentCount::LAST_SEGMENT_NOT_SET)),
    m_sleeper(sleeper),
    m_pointerFilename(m_defaultPointerFilename),
    m_systemCounter(systemCounter),
    m_reviewBufferExpirationNoticeMs(sessionConfig._reviewBufferExpirationNoticeMs),
    m_doRefreshSubchans(false),
    m_streamReferencePoint(streamReferencePoint),
    m_deliveryMode(deliveryMode),
    m_deliveryClock(deliveryClock),
    m_flushContextFactory(flushContextFactory),
    m_nextFlushContext(m_flushContextFactory.newContext()),
    m_abandonContextFactory(abandonContextFactory),
    m_maximumMemoryPoolSize(sessionConfig._maximumMemoryPoolSize),
    m_configuredMemoryPoolSize(sessionConfig._maximumMemoryPoolSize),
    m_enableVirtualLivePoint(sessionConfig._enableVirtualLivePoint > 0),
    m_livePointGuardMs(sessionConfig._livePointGuardMs),
    m_ptsBurstAdaptationMs(sessionConfig._ptsBurstAdaptationMs),
    m_networkUnavailableBackoffMs(sessionConfig._networkUnavailableBackoffMs),
    m_sessionType(sessionConfig._sessionType),
    m_lastProximity(m_initialProximity),
    m_currentSegment(new DownloadableSegment(m_session, m_segmentCount)),
    m_lastMissingChunk(SegmentCount::LAST_SEGMENT_NOT_SET),
    m_reloadLogTimer(systemCounter),
    m_pandaEnabled(sessionConfig._panda._flags == DEPRECATED_abr_session_config_t::PANDA::ENABLED),
    m_supportMultipleStreamDownloads(supportMultipleStreamDownloads),
    m_splitter(segmenterProvider),
    m_chunkDeliveryMode(Chunk::DELIVER),
    m_configAfterChangeTuneTimeMs(sessionConfig._afterChangeTuneTimeMs),
    m_ID3HeaderStripped((sessionConfig._metadataParsingControl & DEPRECATED_ABR_METADATA_PARSE_ID3_HEADER_STRIPPED) == DEPRECATED_ABR_METADATA_PARSE_ID3_HEADER_STRIPPED),
    m_querySourceUriDontParsePsi((sessionConfig._metadataParsingControl & DEPRECATED_ABR_METADATA_PARSE_PSI) == 0), // default value of 0 means don't download segments and parse before ArbRefreshStreams callback is made
    m_defaultSegmentDurationMs(sessionConfig._defaultSegmentDurationMs)
{
    // inheriting from the updaterFunctor to give the necessary scope
    // for doing the update of the information
    class StreamStatisticsUpdater: UpdaterFunctor{
    public:
        StreamStatisticsUpdater(BufferReceiver& bufferReceiver):
        m_bufferReceiver(bufferReceiver){
        }
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            // the updates happen here
            m_feedback._acquiredByteCount = m_bufferReceiver.m_acquiredByteCount;

            porting::shared_ptr<SegmentCount> segmentCount = m_bufferReceiver.getSegmentCount();
            if (m_bufferReceiver.getMaximumMemoryPoolSize() > 0) {
                m_feedback._bufferFullnessPercentage = (segmentCount->getAllocatedDataSize() * 100) / m_bufferReceiver.getMaximumMemoryPoolSize();
            }
        }

        BufferReceiver& m_bufferReceiver;
    };
    m_streamStatisticsUpdater.reset((UpdaterFunctor*)new StreamStatisticsUpdater(*this));
    // adding this updater to the list of updaters to be called by streamStatistics when exposing itself to the host app.
    streamStatistics.addUpdaterFunctor(m_streamStatisticsUpdater);

    //publish an interface to chunkPreprocessor so that it can inform us of any extra streams required.
    m_chunkPreprocessor.setSelectedStreamPublisher(this);
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    LOG_MILESTONE((m_supportMultipleStreamDownloads ? "Enabling" : "Disabling") + " support for separate audio and subtitles downloads");
#endif


    // this functor will be used by BandwidthPolicy to force the statistics publication
    // when the bandwidth is restored
    struct NotifyStatsNeeded : public BaseBandwidthPolicy::NotifyRestoreSession {
    public:
        NotifyStatsNeeded(BufferReceiver& bufferReceiver):m_bufferReceiver(bufferReceiver) {
        }
        void operator ()(const BitsPerSecond bitrate) {

            m_bufferReceiver.m_streamStatistics.setObservedBitrate(bitrate);
            legacy_abr::ChunkSendInfo* chunk = new ChunkSendInfo(m_bufferReceiver.m_currentSegment,
                                                          Chunk::SEND_INFO,
                                                          Chunk::NOTIFICATION_ONLY,
                                                          m_bufferReceiver.m_chunkDeliveryMode,false);
            chunk->setSendStatsType(true);
            m_bufferReceiver.m_chunkPreprocessor.acceptChunk(porting::shared_ptr<Chunk>(chunk));
        }
        BufferReceiver& m_bufferReceiver;
    };
    porting::shared_ptr<BaseBandwidthPolicy::NotifyRestoreSession> notifier(
        static_cast<BaseBandwidthPolicy::NotifyRestoreSession*>(new NotifyStatsNeeded(*this))
        );
    m_bandwidthPolicy.setNotificator(notifier);
}

BufferReceiver::~BufferReceiver() {
    shutdown();
}

ReceiverCallback &BufferReceiver::getReceiverCallback() const {
    return m_receiverCallback;
}

const BaseDeliveryQueue &BufferReceiver::getDeliveryQueue() const {
    return m_deliveryQueue;
}

int BufferReceiver::getSeekPosition() const {
    class SeekPositionVisitor: public SeekRequest::SeekPositionVisitor{
    public:
        SeekPositionVisitor():m_isOk(false){}
        void visit(SeekRequest::TimeLineMsSeekPosition& position) {
            m_isOk = true;
            m_seekPosition = position.m_seekPosition;
        }
        void visit( SeekRequest::UtcInstantSeekPosition& position) {
            m_isOk = false;
            m_seekPosition=0;
        }
        int m_seekPosition;
        bool m_isOk;
    };

    SeekPositionVisitor seekVisitor;
    m_seekPosition->accept(seekVisitor);
    if (!seekVisitor.m_isOk){
        LOG_WARNING("Last Seek was UTC based position but a TimeLine relative possition has been asked for.")
    }
    return seekVisitor.m_seekPosition;
}

void BufferReceiver::setSeekPosition(int seekPosition) {
    m_seekPosition.reset(new  SeekRequest::TimeLineMsSeekPosition(seekPosition));
}

const BufferReceiver::AssetDetailType &BufferReceiver::getAssetDetail() const {
    return m_assetDetail;
}

const porting::shared_ptr<FileParserBase> &BufferReceiver::getFileParser() const {
    return m_fileParser;
}

const porting::shared_ptr<SegmentCount> &BufferReceiver::getSegmentCount() const {
    return m_segmentCount;
}

BaseChunkPreprocessor &BufferReceiver::getChunkPreprocessor() const {
    return m_chunkPreprocessor;
}

BaseSystemCounter &BufferReceiver::getSystemCounter() const {
    return m_systemCounter;
}

unsigned long BufferReceiver::getMaximumMemoryPoolSize() const {
    return m_maximumMemoryPoolSize;
}

void BufferReceiver::start() {
    ThreadObject<BufferReceiver>::start(*this);
}

void BufferReceiver::shutdown() {
    if (!m_moribund) {
        prepareForShutDown();
        waitForShutDown();
    }
}

void BufferReceiver::prepareForShutDown() {
    m_moribund = true;
    m_contentDownloader.abort();
    m_sleeper.interrupt();
    m_segmentCount->interruptWait();
    porting::mutex::scoped_lock lock(m_channelChangeMutex);
    m_channelChangeCondition.notify_one();
}

void BufferReceiver::waitForShutDown() {
    join();
}

void  BufferReceiver::join() {
    ThreadObject<BufferReceiver>::join();
}

SyncContext BufferReceiver::stop(const int stopMode) {

    // claim the channel change mutex to ensure the receiver thread is ready to start the loop
    // when this function exits
    porting::mutex::scoped_lock lock(m_channelChangeMutex);

    // request the seek mutex to avoid interrupting seeks
    porting::mutex::scoped_lock seekLock(m_seekCompleteMutex);

    // Retrieve the stop options we are interested in
    const bool flushContent = ((stopMode & DEPRECATED_ABR_STOP_DISCARD_BUFFERED) != 0);
    const bool discardMetadata = ((stopMode & DEPRECATED_ABR_STOP_DISCARD_METADATA) != 0);
    const bool notifyFlushComplete = ((stopMode & DEPRECATED_ABR_STOP_ASYNCHRONOUS) != 0);

    // For now, assume that discarding metadata only happens alongside content flush to simplify
    // the implementation in this class. Consider changing it if someone doesn't like the log.
    if (flushContent) {
        m_flushMode = discardMetadata ? FlushAll : FlushContent;

        // flag that we should notify the host app once flush is complete
        if (notifyFlushComplete) {
            m_nextFlushContext.setNotifyHost();
        }

    } else {
        if (discardMetadata) {
            LOG_ERROR("You cannot discard metadata without discarding the content too");
        }
        m_flushMode = FlushNothing;
    }
    m_contentDownloader.abort();
    m_sleeper.interrupt();
    m_channelChangeCondition.notify_one();

    m_extMediaFirstSegmentCondition.notify_all();

    // If we're waiting for chunk availability, then interrupt it now.
    // Waiting for chunk availability will stop handling of flush chunk.
    m_segmentCount->interruptWait();
    m_isStopped = true;
    return m_flushMode == FlushNothing ? m_flushContextFactory.nullContext() : m_nextFlushContext;
}

bool BufferReceiver::waitForBufferSpace(ElapsedSystemTimer &timeSinceLastSegmentReceived, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const porting::string& channelPath, const porting::string& pointerPath, const unsigned long estimatedSegmentSize) {
    const DurationMs estimatedSegmentDurationMs = m_deliveryQueue.getEstimatedSegmentDuration();
    bool warningIssued = false;
    bool logIssued = false;

    if(m_firstSegment && m_supportMultipleStreamDownloads) {
        porting::mutex::scoped_lock lock(m_extMediaMutex);
        if(m_firstSegment) {
            LOG_MILESTONE("Waiting for first segment to be localised.");
            if(!m_extMediaFirstSegmentCondition.timed_wait(lock, porting::milliseconds(60000))) {
                LOG_ERROR("Didn't get woken while waiting for first segment to be localised.");
            }
            m_firstSegment = false;
        }
    }

    while (!m_moribund && m_flushMode == FlushNothing && m_seekRequestComplete 
        && !m_segmentCount->isNextSegmentAvailable(maxAllocatedDataSize - estimatedSegmentSize, m_fileParser->isAlgorithmicNaming()) 
        && !isReloadNeeded(m_systemCounter.get(), channelPath, m_subChannel.getLabelledBitrate(), false))
    {

        if (!logIssued) {
            LOG_LOW("Waiting for buffer space before reading next segment.");
            logIssued = true;
        }

        if(m_isExtMediaDownloadEnabled) {
            LOG_LOW("Attempting to get more alternative stream data to get preprocessing moving.");
            if (!handleExtMediaSegmentsDownload(channelPath, pointerPath)) {
                publishBufferReceiverStuckChunk();
            }
        }

        m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA);

        if (!waitUntilSegmentAvailable(estimatedSegmentDurationMs >> 2, minSegmentAvailability, maxAllocatedDataSize, estimatedSegmentSize, m_fileParser->isAlgorithmicNaming())) {
            if (!warningIssued &&
                    timeSinceLastSegmentReceived.elapsed() > estimatedSegmentDurationMs * static_cast<int>(m_fileParser->getMaximumClientUsage())) {
                LOG_MESSAGE("No data has been dispatched and the buffer is full.  Waiting until buffer space is available before receiving.");
                warningIssued = true;
            }
        }
        issueReviewBufferExpiryNotifications();
    }

    if (logIssued) {
        if (m_moribund) {
            LOG_LOW("Awaiting shutdown");
        } else if(m_flushMode != FlushNothing) {
            LOG_LOW("Awaiting flush");
        } else if (isReloadNeeded(m_systemCounter.get(), channelPath, m_subChannel.getLabelledBitrate(), false)) {
            LOG_LOW("Exiting from waitForBufferSpace because need to reload manifest");
        } else {  // only other reason to leave the while loop, is the next segment becoming available.
            LOG_LOW("Buffer space is now available, retrieving next segment. ");
        }
    }

    return !m_moribund &&                                                   // Still running
        m_flushMode == FlushNothing &&                                      // not flushing
        (m_segmentCount->isNextSegmentAvailable(maxAllocatedDataSize - estimatedSegmentSize, m_fileParser->isAlgorithmicNaming()) &&    // next segment is available
         m_seekRequestComplete);                                             // and not trying to seek
}

void BufferReceiver::waitOnChannelChange(const bool unblockOnSeek) {
    if (unblockOnSeek) {
        LOG_LOW("Waiting on channel change, will unblock on seek. ");
    } else {
        LOG_LOW("Waiting on channel change.");
    }
    
    porting::mutex::scoped_lock lock(m_channelChangeMutex);

    //If this function is going to wait on the condition that follows, ensure that the application thread is not blocked on a seek request.
    if(!m_channelWasChanged && m_flushMode == FlushNothing && (m_seekRequestComplete || !unblockOnSeek) && !m_moribund) {
        handleNonSatisfiedSeekRequest();
    } //else this thread won't wait so there's no reason to unblock

    // m_seekRequestComplete is set false when we start seeking, so if it is false and unblockOnSeek is true
    // then we have started a seek and should unblock.
    while (!m_channelWasChanged && m_flushMode == FlushNothing && (m_seekRequestComplete || !unblockOnSeek) && !m_moribund) {
        if(m_isExtMediaDownloadEnabled) {
            LOG_LOW("Attempting to get more alternative stream data to get preprocessing moving.");
            if (!handleExtMediaSegmentsDownload(m_channelPath, m_channelPath + m_pointerFilename)) {
                publishBufferReceiverStuckChunk();
            }
        }
        // Wait for channel change but continue to wake up to handle alternative streams
        // @todo: know when to stop checking.
        m_channelChangeCondition.timed_wait(lock, porting::milliseconds(STUCK_CHUNK_PERIOD));
    }
    if (unblockOnSeek) {
        m_forceIsFirst = true;
    }
    m_deliveryQueue.setDeliveryStatus(DEPRECATED_ABR_STATUS_NOT_A_PROBLEM);
    m_pointerFileReadStatusPublisher.reset();
}

void BufferReceiver::positionForSeekRequest() {


    bool done = false;
    {
        // Channel change lock must already be held by caller.
        // Seek complete lock is released in the handleSeekResponse method but must be locked
        // before performing the seek.
        porting::mutex::scoped_lock seekCompleteLock(m_seekCompleteMutex);
        unsigned long currentSegmentBeingDelivered = 0;
        legacy_iso13818_1::PCR firstPcrInSegment;
        m_streamStatistics.getCurrentPlaybackPosition(currentSegmentBeingDelivered, firstPcrInSegment);

        class SeekRequestSeekPositionLoggerVisitor: public SeekRequest::SeekPositionVisitor {
        public:
            SeekRequestSeekPositionLoggerVisitor(const BufferReceiver& bufferReceiver,const unsigned long currentSegment):
                self(bufferReceiver),m_currentSegment(currentSegment),m_valid(false) {}
            void visit(SeekRequest::TimeLineMsSeekPosition& position) {
                LOG_MESSAGE(
                        "Seek position=" + porting::lexical_cast<porting::string>(position.m_seekPosition) + ", "
                        "Seek mode=" + porting::lexical_cast<porting::string>(self.m_seekMode) + ", "
                        "Current segment number=" + toHexString(m_currentSegment));
                LOG_MILESTONE("SEEK REQUEST: " + porting::lexical_cast<porting::string>(position.m_seekPosition));
                m_valid = true;
            }
            void visit(SeekRequest::UtcInstantSeekPosition& position ) {
                if (position.m_seekPosition.isValid()){
                    LOG_MESSAGE(
                                "UTC Seek position = " + porting::lexical_cast<porting::string>(position.m_seekPosition()) + ", "
                            "Seek mode = " + porting::lexical_cast<porting::string>(self.m_seekMode) + ", "
                            "Current segment number = " + toHexString(m_currentSegment));
                    LOG_MILESTONE("SEEK REQUEST: " + porting::lexical_cast<porting::string>(position.m_seekPosition())+ "  " + UtcTimeInstant(position.m_seekPosition).toString());
                    m_valid = true;
                } else {
                    LOG_WARNING("Asked to seek in a indefinite UTC time. Not seeking");
                    m_valid = false;
                }

            }
            const BufferReceiver& self;
            const unsigned long m_currentSegment;
            bool m_valid;
        };
        SeekRequestSeekPositionLoggerVisitor seekVisitor(*this,currentSegmentBeingDelivered);
        m_seekPosition->accept(seekVisitor);

        if (seekVisitor.m_valid){
            SeekRequest seekRequest(
                    *(m_seekPosition.get()),
                    m_seekMode,
                    m_segmentRange,
                    m_firstTunedSegmentNumber,
                    m_streamReferencePoint,
                    m_deliveryClock,
                    currentSegmentBeingDelivered,
                    firstPcrInSegment,
                    m_systemCounter.get(),
                    m_sessionType
                    );

            // We need to store the seek response so we can provide attained seek position.
            m_seekResponse = static_cast<const AssetDetailType::ResourceType &>(AssetDetailType::ReadAccess(m_assetDetail))->getSeekPosition(seekRequest);

            handleSeekResponse();
            done = true;
        } else {
            done = false;
        }
    }
    if (!done){
        handleNonSatisfiedSeekRequest();
    }

}

void BufferReceiver::handleSeekResponse() {

    LOG_MILESTONE("SEEK RESPONSE: " + porting::lexical_cast<porting::string>(m_seekResponse.getAttainedSeekPosition())
            + "   " + (m_seekShouldFlush ? " " : "NOT ") + "publishing delivery queue flush");

    m_forceIsFirst = true;

    m_segmentCount->setPosition(m_seekResponse.getSegmentId());
    m_streamStatistics.setCurrentSegmentId(m_seekResponse.getSegmentId(), legacy_iso13818_1::PCR());
    
    extMediaSetSeekPosition();
    m_lastSegmentNumberWithAudio = SegmentCount::LAST_SEGMENT_NOT_SET;
    m_lastVideoPTS.invalidate();

    // If we have just tuned, then make a note of the segment number we tuned to.
    if (m_firstTunedSegmentNumber == SeekRequest::m_firstTunedSegmentNumberNotSet) {
        m_firstTunedSegmentNumber = m_seekResponse.getSegmentId();
    }
    m_reviewBufferStarvationNotificationState = NOT_NOTIFIED;
    m_seekRequestComplete = true;
    // The seek complete mutex needs to be locked before a call to this function for this
    // condition notify to work.
    m_seekCompleteCondition.notify_all();

    if (m_seekShouldFlush) {
        // Send flush to deliverer after seek.
        SyncContext flushContext = m_nextFlushContext;
        porting::shared_ptr<Chunk> flush = createFlushingChunk(Chunk::FLUSH, m_seekResponse.getSegmentId());
        m_chunkPreprocessor.acceptChunk(flush);
        flushContext.waitForCompletion();
        // Set the (usable) buffer duration to 0 ahead of the bandwidth selection.
        m_bandwidthPolicy.resetBufferDurationMs();
        // Flush any persistent data maintained by the segment parser
        m_segmentParserPersistData.reset();
    }

    m_segmentDownloadAlreadyTriedOnce = false;
    // Make a new bitrate choice, flagging channel change and abandoning any current segment data
    makeBitrateDecision(true, true);
}

bool BufferReceiver::getAssetTuneDetails(porting::string& channelPath, porting::string &pointerPath, porting::string &binaryPointerPath) {
    // we take the channel change mutex, this will
    // block any channel changes.  We store the values
    // protected by the mutex m_channelPath and
    // m_pointerFilename as we are now committed to trying this
    // channel change (so we set channelWasChanged to false).
    // If a channel change happens during this change we will
    // pick it on the next iteration by the m_channelWasChanged
    // flag before any chunks are downloaded.
    //
    // This is important to stop a race condition where in
    // response to a PTR file not found status callback, the
    // client library forces a channel change in an attempt to
    // resolve it.
    porting::mutex::scoped_lock lock(m_channelChangeMutex);
    porting::mutex::scoped_lock seekLock(m_seekCompleteMutex);
    bool channelWasChanged = m_channelWasChanged;
    m_channelWasChanged = false;
    channelPath = m_channelPath;
    //Append the pointer file name to this path.
    pointerPath = m_channelPath;
    pointerPath += m_pointerFilename;

    if (!m_binaryPointerFilename.empty()) {
        binaryPointerPath = m_channelPath;
        binaryPointerPath += m_binaryPointerFilename;
        // We must retrieve the binary pointer file since this could be a
        // a live or a vod asset.
        m_needRetune = true;
    }

    //Predicted channel change doesn't currently operate correctly so forcing
    //a retune will give the same behaviour as creating a new session each time.
    m_needRetune = true;
    porting::mutex::scoped_lock l(m_segmentCountMutex);
    if (channelWasChanged) {
        *m_segmentCount = SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET);
        // reset UrlBuilder after this channel change
        m_contentDownloader.setUrlBuilder(UrlBuilderFactory::CreateUrlBuilder((m_session != NULL) ? DEPRECATED_AbrGetUserData(m_session) : NULL));
        // reset memory size to configured value
        m_maximumMemoryPoolSize = m_configuredMemoryPoolSize;

        // Turn off external media streams if they were enabled on the previous channel
        porting::vector<ExtMediaStreamData> noExternalMedia;
        passSelectedStreams(noExternalMedia);
    }
    return channelWasChanged;
}

void BufferReceiver::operator()() {
    using porting::min;

    m_needRetune = true;

    enum { POINTER_FILE_ACQUISITION_RETRY_INTERVAL_MS = 250 };
    ElapsedSystemTimer timeSinceLastSegmentReceived(m_systemCounter);
    porting::string channelPath = m_channelPath;
    porting::string pointerPath =  m_channelPath + m_pointerFilename;

    LOG_MILESTONE("starting main loop, channelPath=" + channelPath);

    // Don't publish a missing chunk for index retrieval errors
    // until we have published some content.
    bool indexRetrievalCanPublishMissingSegment = false;
    // Flag that is set when we start changing channel and only cleared when we successfully download a new manifest
    bool channelChangeInProgress = false;

    while (!m_moribund) {

        //Determine if we need to reload the manifest file...
        if(!channelPath.empty() && (m_fileParser.get() != NULL)) {
            const porting::string& labelledBitrate = m_subChannel.getLabelledBitrate();
            // If this is a live asset then the file parser might tell us to reload
            if(isReloadNeeded(m_systemCounter.get(), channelPath, labelledBitrate, true)) {
                // Get The URL of the file we must reload
                // download the playlist
                reloadManifest(m_fileParser->getPlaylistUrl(labelledBitrate), channelPath, pointerPath,m_subChannel.getLabelledBitrate());
            }
            // Check if we are waiting for a change in the manifest file live point
            if (m_waitingForManifestChange) {
                if (lastReloadModifiedSegmentRange(labelledBitrate)) {
                    // Reset the flag
                    m_waitingForManifestChange = false;
                } else {
                    if(m_isExtMediaDownloadEnabled) {
                        // main video is blocked from progressing because it needs a manifest update
                        // check if there is any pending alternate stream to download
                        (void)handleExtMediaSegmentsDownload(channelPath, pointerPath);
                    }
                    LOG_MESSAGE("Waiting for a change of live point in the manifest");
                    m_sleeper.sleep(defaultBackoffFixedDurationMs);
                    makeBitrateDecision(false, false); // If the buffer level gets too low for the current bitrate, we might need to switch to a lower one.
                }
            }
        }

        if(isStuckChunkNeeded()) {
            publishBufferReceiverStuckChunk();
        }

        FlushMode flushMode = FlushNothing;
        bool channelWasChanged = false;
        {
            // take channel change mutex and update local state
            porting::mutex::scoped_lock lock(m_channelChangeMutex);
            
            // Flushing
            if (m_flushMode != FlushNothing) {
                LOG_MILESTONE("Waiting to flush now ready: flushing");
                porting::shared_ptr<Chunk> flushChunk = createFlushingChunk(Chunk::FLUSH, m_seekResponse.getSegmentId());
                m_chunkPreprocessor.acceptChunk(flushChunk);
                flushMode = m_flushMode;
                m_flushMode = FlushNothing;
                // Flush any persistent data maintained by the segment parser
                m_segmentParserPersistData.reset();
            }

            if (m_channelWasChanged) {
                // Tell the chunkPreprocessor that the delivery mode must change
                porting::shared_ptr<Chunk> sendInfoChunk = createSendInfoChunk(m_chunkDeliveryMode, false);
                m_chunkPreprocessor.acceptChunk(sendInfoChunk);
            }

            // Update local view of channelPath, while channel change mutex is held
            channelPath = m_channelPath;
            pointerPath =  m_channelPath + m_pointerFilename;
            if(m_channelPath.empty()) {
                m_channelWasChanged = false;
            }
            channelWasChanged = m_channelWasChanged;
        }
        const DEPRECATED_ABR_STATUS delivererStatus = m_deliveryQueue.getDelivererStatus();
        const bool haveValidPath = !channelPath.empty();
        if(delivererStatus != DEPRECATED_ABR_STATUS_NOT_A_PROBLEM || flushMode != FlushNothing || !haveValidPath) {
            if(delivererStatus != DEPRECATED_ABR_STATUS_NOT_A_PROBLEM){
                m_receiverCallback.handleStatusNotification(delivererStatus);
                flushMode = FlushAll;
            }
            // If we don't have a valid path, don't spin waiting for a channel change.
            //  When unblockOnSeek is false the wait on channel change will not return until a new URI has been set.
            //  Otherwise we unblock depending on the flush mode.
            bool unblockOnSeek = (flushMode != FlushAll);
            if (!haveValidPath) {
                unblockOnSeek = false;
            }
            LOG_MILESTONE("Waiting for channel change: _channelWasChanged=" + porting::lexical_cast<porting::string>(channelWasChanged));
            waitOnChannelChange(unblockOnSeek);
        } else {
            if(m_doRefreshSubchans) {
                refreshSubchannels();
                m_doRefreshSubchans = false;
            }
            if (m_channelWasChanged || m_needRetune || m_needRefreshUrlBuilder) {
                porting::string binaryPointerPath;
                bool tempNeedRefresh = m_needRefreshUrlBuilder;
                if(m_needRefreshUrlBuilder) {
                    LOG_MILESTONE("Reloading Pointer File due to UrlBuilder state change.");
                    m_needRefreshUrlBuilder = false;
                    // clear old redirection details
                    m_contentDownloader.resetUrlBuilder();
                }

                // Take a local copy of channel change status so that we can
                // examine it later but still handle any channel changes that
                // occur outside of the channel change lock.
                channelWasChanged = getAssetTuneDetails(channelPath, pointerPath, binaryPointerPath);
                // Record that the channel change has started
                if(channelWasChanged) {
                    channelChangeInProgress = true;
                } else {
                    // Check if we started changing channel but didn't complete on first attempt
                    if(channelChangeInProgress) {
                        channelWasChanged = true;
                    }
                }

                TuningResult tuningResult = TUNE_RETUNE;

                const long segmentAvailabilityBeforeDownload = m_segmentCount->getSegmentAvailability();

                const DEPRECATED_ABR_STATUS indexRetrievalStatus = readPointerFile(channelPath, pointerPath, binaryPointerPath, tuningResult);

                if (indexRetrievalStatus == DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
                    checkUtcNavigationBounds();

                    // If there has been a change of live point, we need to reflect where we are now in the stream statistics.
                    m_streamStatistics.setCurrentSegmentId(m_segmentCount->getNextSegmentNumber(), legacy_iso13818_1::PCR());

                    if (!m_bandwidthPolicy.onValidSubchannel()) {
                        // we have tried twice, so signal error.  And wait for new channel change
                        LOG_ERROR("No suitable bitrates available for playback.  Waiting for new channel.  " + pointerPath);
                        m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE);
                        waitOnChannelChange(false /* a seek request won't help here */);
                    } else {
                        if (tuningResult == TUNE_RETUNE) {
                            m_isTuning = true;
                        }

                        {
                            // reset audio/subtitles to new tune point
                            extMediaSetSeekPosition();
                            m_lastSegmentNumberWithAudio = SegmentCount::LAST_SEGMENT_NOT_SET;
                        }
                        m_needRetune = false;
                        
                        if (channelWasChanged || tempNeedRefresh) {
                            // check if we can stop now, AbrQuerySourceUri will stop here
                            if(m_chunkDeliveryMode == Chunk::NOT_DELIVER && m_querySourceUriDontParsePsi) {
                                LOG_MESSAGE("Channel changed, no chunk downloads needed.");
                                m_chunkPreprocessor.acceptChunk(createSendInfoChunk(m_chunkDeliveryMode, true));
                                // Since parsing is incomplete, reset parser to prevent use
                                m_fileParser.reset();
                                waitOnChannelChange(false /* a seek request won't help here */);
                            } else  {
                                m_receiverCallback.handleStartOfAssetDownload(m_fileParser->getAssetType(), 
                                    static_cast<const AssetDetailType::ResourceType &>(AssetDetailType::ReadAccess(m_assetDetail))->getAssetDurationMs(),
                                    static_cast<int>(isTrickModesAvailable()));
                            }
                        }
                    }
                    channelChangeInProgress = false;
                } else {
                    const bool seekPending = !m_seekRequestComplete;
                    handleNonSatisfiedSeekRequest();

                    if(m_needRefreshUrlBuilder) {
                        LOG_MESSAGE("Pointer file acquisition failed.  UrlBuilder signalled retry.  Will retry shortly.");
                        m_sleeper.sleep(static_cast<unsigned long>(POINTER_FILE_ACQUISITION_RETRY_INTERVAL_MS));
                        LOG_LOW("Retrying pointer file acquisition.");
                    } else {
                        switch (m_receiverCallback.handleIndexingRetrievalError(indexRetrievalStatus)) {
                        case DEPRECATED_ABR_RETRY:
                            using namespace legacy_abr::porting;
                            LOG_MESSAGE("Pointer file acquisition failed.  Application requested retry.  Will retry shortly.");
                            if (indexRetrievalCanPublishMissingSegment) {
                                LOG_MESSAGE("Publishing missing chunk for no signal OSD.");
                                publishMissingVideoSegment(SegmentCount::LAST_SEGMENT_NOT_SET);
                            }
                            m_sleeper.sleep(static_cast<unsigned long>(POINTER_FILE_ACQUISITION_RETRY_INTERVAL_MS));
                            // Wait for a chunk duration and retry.
                            waitUntilSegmentAvailable(max(FileParserBase::m_defaultSegmentLengthMs, m_segmentRange.getSegmentDurationMs()), segmentAvailabilityBeforeDownload + 1, porting::numeric_limits<unsigned int>::max(), 1, true);
                            LOG_LOW("Retrying pointer file acquisition.");
                            // retry seek after retrying pointer file
                            if(seekPending) {
                                // assuming handleNonSatisfiedSeekRequest() didn't clear the old seek parameters, this is enough to retry the seek after the pointer file is acquired
                                m_seekRequestComplete = false;
                            }
                            break;
                        case DEPRECATED_ABR_DONT_RETRY:
                            LOG_MESSAGE("Pointer file acquisition failed.  Application didn't request retry.");

                            // we have tried twice, so signal error.  And wait for new channel change
                            LOG_ERROR("Failed to read ptr file.  Waiting for new channel.  " + pointerPath);
                            waitOnChannelChange(true /* A seek can be used to attempt to restore playback. */);
                            break;
                        default:
                            // default case required for MISRA compliance - if this is an error it needs to be handled as such
                            break;
                        }
                    }
               }

               if (channelWasChanged) {
                    porting::mutex::scoped_lock l(m_channelChangeMutex);
                    porting::shared_ptr<Chunk> assetChange = createFlushingChunk(Chunk::ASSET_CHANGE, 0);
                    m_chunkPreprocessor.acceptChunk(assetChange);
                    m_firstTunedSegmentNumber = SeekRequest::m_firstTunedSegmentNumberNotSet;
                    // Flush any persistent data maintained by the segment parser
                    m_segmentParserPersistData.reset();
                }
            } else {

                // If we're waiting for a change in the manifest then we need to go round the loop again
                if (m_waitingForManifestChange) {
                    LOG_LOW("Waiting for manifest change. Looping again.");
                } else if (m_seekRequestComplete) {

                    // If we haven't been requested to seek, then download the next segment.
                    unsigned long maxBufferSpace = porting::numeric_limits<unsigned long>::max();
                    const unsigned long estimatedSegmentSize = static_cast<unsigned long>(m_bandwidthPolicy.getCurrentBitrateEstimatedSegmentSizeBytes());

                    if (m_maximumMemoryPoolSize) {
                        const long maxAvailable = m_segmentCount->getMaxAvailable();
                        const long currentAvailability = m_segmentCount->getSegmentAvailability();

                        // work out how may segment we will need
                        if (maxAvailable - currentAvailability > static_cast<long>(m_fileParser->getMaximumClientUsage())) {
                           
                           const long signedMaxBufferSpace = m_maximumMemoryPoolSize - estimatedSegmentSize - (estimatedSegmentSize >> 2);

                           // Ensure there's enough buffer space to download the
                           // segment at all, else expect insufficient memory!
                           if (signedMaxBufferSpace >= 0) {
                               maxBufferSpace = static_cast<unsigned long>(signedMaxBufferSpace);
                               LOG_LOW("Setting maximum buffer space utilisation to " + porting::lexical_cast<porting::string>(maxBufferSpace) + " bytes.");
                           } else {
                               LOG_WARNING("The buffer doesn't look big enough to hold a single segment this large! Trying anyway.");
                           }
                        } else {
                            maxBufferSpace = m_fileParser->getMaximumClientUsage() * m_largestSegmentInBytes;
                        }
                    }
                    // Issue buffer expiry notices if required.
                    issueReviewBufferExpiryNotifications();

                    // Is there enough space for the next segment?
                    if(waitForBufferSpace(timeSinceLastSegmentReceived, 1, maxBufferSpace, channelPath, pointerPath, estimatedSegmentSize)) {
                        // start the download clock
                        LOG_MESSAGE("Downloading next segment and restart download clock");
                        timeSinceLastSegmentReceived.restart();
                        indexRetrievalCanPublishMissingSegment |= downloadNextSegment(channelPath, pointerPath, timeSinceLastSegmentReceived);
                    } else {
                        LOG_LOW("Not downloading but looping again");
                    }
                } else {
                    // If the channel was changed then we must process the channel change
                    // before the seek request, since it doesn't belong to this asset.
                    porting::mutex::scoped_lock channelChangeLock(m_channelChangeMutex);
                    if (!m_channelWasChanged) {
                        // Do the seek now.  This will flush the delivery queue.
                        positionForSeekRequest();
                        m_acquiredByteCount = 0;
                        m_progressSinceStartMs = m_seekResponse.getAttainedSeekPosition();
                    }
                }
            }

        }
    }
    {
        porting::mutex::scoped_lock lock(m_seekCompleteMutex);
        m_seekCompleteCondition.notify_all();
    }

    LOG_MILESTONE("BufferReceiver thread exiting.");
}

bool BufferReceiver::downloadNextSegment(const porting::string& channelPath, const porting::string &pointerPath, ElapsedSystemTimer& timeSinceLastSegmentReceived) {
    m_segmentCount->logSegmentDetails();
    m_segmentRange.logSegmentDetails(m_systemCounter.get());

    bool segmentDownloadedAndPublished = false;
    const porting::string& labelledBitrate = m_subChannel.getLabelledBitrate(); // valid until subchannel selection changes
    
    // Check if we need to reload the manifest
    // M3u8 Media Playlists are not loaded until required.
    // If the bitrate has changed the M3u8 Media Playlist for the required representation may not have been loaded yet.
    if(isReloadNeeded(m_systemCounter.get(), channelPath, labelledBitrate, true)) {
        // Get The URL of the file we must reload
        // download the playlist
        reloadManifest(m_fileParser->getPlaylistUrl(labelledBitrate), channelPath, pointerPath,m_subChannel.getLabelledBitrate());
        if(m_needRefreshUrlBuilder) {
            return false;
        }
    }

    // Get the next segment number for download and the corresponding segment url
    const unsigned long nextSegmentNumber = m_segmentCount->getNextSegmentNumber();
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::shared_ptr<porting::vector<char> > initSeg;

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    /**
     * For Dash manifest, we need to check if an Initialization Segment for this channel
     * need to be downloaded before any media segment.
     * (1) If there is no "Initialization URL" information in the MPD file, we assume that
     *     all the media segments in this channel are self-initialized, i.e no Initialization
     *     segment defined in the MPD.
     * (2) If the "Initialization URL" is present and the Init segment is not cached in this
     * 	   channel, download and cache the Initialization Segment before downloading the media
     * 	   segment.
     */
    if (m_fileParser->getManifestType() == MANIFEST_DASH) {
        const porting::string nextInitURL =
            m_fileParser->generateInitURI(channelPath,
                                          Label::getBitrateAsStr(m_subChannel.getLabelledBitrate()),
                                          nextSegmentNumber);

        /* Attempt to locate the initSegment associated with this (new?)
         * initSegURI.  method returns true if this succeeds else false
         */
        if (!returnDashInitSegment(nextInitURL, pointerPath, initSeg)) {
            /* failed to download the InitSegment return false.
             *
             * NOTE that this should/will result in an abort of the downloaded
             *      media as in IsoBmff this media is useless without the init
             *      segment boxes.
             */
            return false;
        }
    }
#endif

    porting::string manifestUri;
    ByteRangeUri nextSegmentUriDetails = m_fileParser->generateURI(channelPath,labelledBitrate, nextSegmentNumber, decryptionKey, manifestUri);
    UriPair nextSegmentUri = nextSegmentUriDetails.getUri();

    // Check for an invalid segment url - m_fileParser::generateURI will fail to return a url if the next segment number
    // falls outside of a dash segment list or m3u8 playlist. Ptr files and DASH manifests using a SegmentTemplate construct
    // should never return an empty url.
    if (nextSegmentUri.absoluteUri.empty()) {

        if(m_isExtMediaDownloadEnabled) {
            // check if there is any pending alternate stream to download
            (void)handleExtMediaSegmentsDownload(channelPath, pointerPath);
        }

        // If we failed to get a URL that can mean two things...

        // 1. For a VOD session - the manifest file is invalid or there has been an http error

        if(m_lastPlaylistDownloadFailed) {
            // Back off for a while
            LOG_ERROR("Unable to generate the next segment uri for download - http error while downloading Manifest ");
            m_sleeper.sleep(defaultBackoffFixedDurationMs);

        } else if(isPlayListDynamicallyUpdating()) {
            // 2. For a LIVE session - the manifest has not been updated recently and we have run out of segments to play.
            // In that case we want to keep reloading the manifest so that once it changes we can attempt to retune
            // to the new live point

            // If the buffer is getting low and thus we cannot afford to wait any longer, start waiting for the manifest to change
            // No need to send a missing chunk, we might get the chunk we are waiting for soon and the deliverer thread will handle underflow
            DurationMs estimatedDLTime = m_bandwidthPolicy.getLowestEstimatedDLTimeMs();
            if (!m_waitingForManifestChange && m_bandwidthPolicy.getBufferDuration() <= estimatedDLTime + defaultBackoffFixedDurationMs) {

                LOG_MESSAGE("Next segment not available, waiting for update");
                // Flush any persistent data maintained by the segment parser
                m_segmentParserPersistData.reset();

                // Get the url of the segment at the live point (according to the existing manifest)
                const unsigned int livePointSegmentIndex = getLivePointSegmentIndex();
                nextSegmentUriDetails = m_fileParser->generateURI(channelPath, labelledBitrate, livePointSegmentIndex, decryptionKey, manifestUri);
                nextSegmentUri = nextSegmentUriDetails.getUri();
                m_lastLivePointSegmentUrl = nextSegmentUri.absoluteUri;

                // And set the flag indicating that we are waiting for a manifest change
                m_waitingForManifestChange = true;

                // Force the manifest to be seen as changed, forces retune behaviour
                markManifestReloadAsModified(labelledBitrate);
            }
            // Back off for a while
            m_sleeper.sleep(defaultBackoffFixedDurationMs);
        } else {
            LOG_ERROR("Unable to generate the next segment uri for download - Manifest file is invalid");
            m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT);
            waitOnChannelChange(false /* a seek request won't help here */);
        }
    } else {
        bool isIFrame = currentMediaPlaylistIsIFrameOnly(labelledBitrate);
        DurationMs segmentDurationMs = DownloadableSegment::noAccurateSegmentDuration;
        DownloadableSegment::DurationAccuracy segmentDurationAccuracy = DownloadableSegment::UnknownDuration;
        {
            AssetDetailType::ReadAccess assetDetailReadAccess(m_assetDetail);
            if(isIFrame) {
                segmentDurationMs = m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate());
            } else {
                segmentDurationMs = static_cast<const AssetDetailType::ResourceType &>(assetDetailReadAccess)->getAccurateSegmentDurationMs(nextSegmentNumber);
                if (segmentDurationMs == DownloadableSegment::noAccurateSegmentDuration) {
                    // If no accurate duration, use estimated.
                    segmentDurationMs = m_segmentRange.getSegmentDurationMs();
                    segmentDurationAccuracy = DownloadableSegment::GuesstimatedDuration;
                } else {
                    segmentDurationAccuracy = DownloadableSegment::PrescribedDuration;
                }
            }
        }

        const porting::string& nextURL = nextSegmentUri.absoluteUri;
        // increment video position relative to subtitles, even in case of missing chunks this should keep track
        if(m_isExtMediaDownloadEnabled) {
            // Only count the first time we attempt a segment
            if(m_lastSegmentURL != nextURL && nextSegmentNumber != m_lastSegmentNumberWithAudio) {
                // what about missing segments, or timeouts?
                extMediaAddSegmentDurationToPosition(segmentDurationMs);
                m_lastSegmentNumberWithAudio = nextSegmentNumber;
            }
            (void)handleExtMediaSegmentsDownload(channelPath, pointerPath);
        }

        // Otherwise - record the last url and bitrate
        m_lastSegmentURL = nextSegmentUri.absoluteUri;

        porting::shared_ptr<SegmentParserBase> segmentParser =
            SegmentParserBase::factory(
                m_fileParser->getSegmentPayloadType(),
                initSeg, 
                m_segmentParserPersistData, 
                m_splitter.getSplitter(),
                m_ID3HeaderStripped);

        if(ensureUsableSubchannel(decryptionKey)) {

            // Test if it's ok to continue from this URL
            if (testUrlProximityChange(m_lastSegmentURL)) {

                // If the decryption key is not set, then associate a static unknown decryption key.
                if (!decryptionKey.get()) {
                    static crypt::InitializationVector emptyIv;
                    static porting::shared_ptr<crypt::DecryptionKey> unknownDecryptionKey(new crypt::DecryptionKey(crypt::ENCRYPTION_METHOD_UNKNOWN, Uri(""), emptyIv));
                    decryptionKey = unknownDecryptionKey;
                }

                // Initialise a new downloadable segment to download the actual content:
                //
                // This shared pointer is passed to the content downloader who then passes it to each chunk that is created.
                // Therefore the DownloadableSegment is only destroyed once every chunk that references it has been destroyed
                //
                m_currentSegment.reset(new DownloadableSegment(m_session,
                                                               m_segmentCount,
                                                               nextSegmentUriDetails,
                                                               manifestUri,
                                                               nextSegmentNumber,
                                                               m_subChannel.getLabelledBitrate(),
                                                               m_subChannel.getLabelledBitrateAsbps(),
                                                               segmentParser,
                                                               decryptionKey));
                
                m_currentSegment->setSegmentDurationMs(segmentDurationMs, segmentDurationAccuracy);

                // Do the download
                unsigned long initialSegmentSize = m_currentSegment->getSize();

                if(m_isTuning || m_forceIsFirst) {
                    if(m_firstTunedSegmentNumber == m_currentSegment->getSegmentId() || m_forceIsFirst) {
                        m_currentSegment->setIsFirst();
                        m_forceIsFirst = false;
                    }
                    m_isTuning = false;
                }

                m_currentSegment->setIsIFrame(isIFrame);
                DEPRECATED_ABR_DOWNLOAD_STATUS bdResult =
                    m_contentDownloader.downloadSegment(
                        m_currentSegment,
                        m_segmentCount,
                        m_bandwidthPolicy.getCurrentBitrateEstimatedSegmentSizeBytes(),
                        getSegmentDeliveryStatus(nextSegmentNumber),
                        m_subChannel
#ifdef ABR_BYTE_RANGE_SUPPORTED
                        , nextSegmentUriDetails.getByteRange()
#endif
                        );


                if(bdResult != DEPRECATED_ABR_DOWNLOAD_COMPLETE) {
                    if(m_currentSegment->isFirst()) {
                        LOG_MESSAGE("Download failed for first segment, so will mark the next one as the first");
                        m_forceIsFirst = true;
                    }
                }

                if (bdResult == DEPRECATED_ABR_DOWNLOAD_REDIRECTED) {
                    LOG_ERROR("BufferReceiver::downloadNextChunk - playback halted because of an infinite redirection loop");
                    waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
                } else if (bdResult == DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY) {
                    m_needRefreshUrlBuilder = true;
                    markManifestReloadAsModified(m_subChannel.getLabelledBitrate());
                } else {
                    DurationMs elapsedMsSinceLastSegmentReceived = timeSinceLastSegmentReceived.elapsed();

                    if(bdResult == DEPRECATED_ABR_DOWNLOAD_COMPLETE &&
                       m_pandaEnabled && m_targetInterRequestTime > 0 &&
                       elapsedMsSinceLastSegmentReceived < m_targetInterRequestTime) {

                        // PANDA told us to wait, go to sleep for a while
                        DurationMs waitTime = m_targetInterRequestTime - elapsedMsSinceLastSegmentReceived;

                        LOG_MESSAGE("Sleeping for " + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(waitTime) + "ms" +
                                    " (T[n-1]=" +  legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(elapsedMsSinceLastSegmentReceived) + " ms , " +
                                    " Tt=" + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(m_targetInterRequestTime) + " ms)");

                        m_sleeper.sleep(waitTime);
                    }

                    if (bdResult == DEPRECATED_ABR_DOWNLOAD_INSUFFICIENT_MEMORY && m_isExtMediaDownloadEnabled) {
                        // we know we need external media
                        // this download failed because there is not enough memory free
                        // likely cause of low memory is that processing is blocked in ChunkPreprocessor and 
                        // nothing is being delivered
                        // try downloading so external media so that delivery can start and free up some memory
                        LOG_LOW("Attempting to get more alternative stream data to get preprocessing moving.");
                        if (!handleExtMediaSegmentsDownload(channelPath, pointerPath)) {
                            publishBufferReceiverStuckChunk();
                        }
                    }

                    m_acquiredByteCount += (m_currentSegment->getSize() - initialSegmentSize);
                    segmentDownloadedAndPublished =
                        (this->*(
                            static_cast<porting::map<DEPRECATED_ABR_SESSION_TYPE, HandlerMapType> &>(m_actionHandlerMap)
                                [m_sessionType]
                                 [m_useLiveErrorHandling][bdResult]))();
                }

            } else {

                // Not ok to continue because of Url proximity change so log a message and shutdown the receiver
                LOG_WARNING("BufferReceiver::downloadNextSegment - playback halted because of url proximity change");
                waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
            }
        } else {

            // No useable subchannels so log a message and shutdown the receiver
            LOG_WARNING("BufferReceiver::downloadNextChunk - playback halted as there are no usable subchannels");
            waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
        }
    }

    return segmentDownloadedAndPublished;
}





bool BufferReceiver::handleDownloadComplete() {

    const bool isEOS = isLastSegment() && !isPlayListDynamicallyUpdating();
    m_bandwidthPolicy.beginNextSegment();

    // Check there that some segment data was handled.
    // IMPORTANT: the segment and associated chunks are already published so are either in the pre-processor or deliverer.
    // It is not safe to attempt to update those objects from this function as it is too late and race conditions will ensue.
    if (m_currentSegment->getSize() != 0) {
        // Update the segment range to give it some hints as to where the live point might be.
        m_segmentRange.handleSegmentArrived(m_systemCounter.get(), m_currentSegment->getSegmentId(), m_segmentDownloadAlreadyTriedOnce);

        //if this isn't live playback and we've just received the last segment, exit. Otherwise
        //move to the next (making the sub-channel change decision possibly).
        if(!isEOS) {
            makeBitrateDecision(false, false);
            m_segmentCount->incrementNext();
        } else {

            //asset has finished STOP!
            //notify listener
            //wait for channel change
            // Non-live content.  Wait for a channel change notification before continuing.
            m_receiverCallback.handleEndOfAssetDownload();
            LOG_MILESTONE("Non Live Asset has finished, waiting for next");
            waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
        }
    } else {
        // Zero byte segment on the server. Skip this segment and move on.
        if(m_currentSegment->isFirst()) {
            m_forceIsFirst = true;
        }
        publishMissingVideoSegment(m_currentSegment->getSegmentId());
        LOG_MILESTONE("A missing chunk has been published for segment " + m_currentSegment->getAbsolutePath() + " because it is malformed.  Moving on!");
        m_segmentCount->incrementNext();

        if (isEOS) {
            LOG_MILESTONE("End-of-stream, not-live");

            // Non-live content.  Wait for a channel change notification before continuing.
            waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
        }
    }

    m_segmentDownloadAlreadyTriedOnce = false;
    return true;
}

bool BufferReceiver::handleDownloadCancelled() {

    //We have aborted the download, which generally means we are
    //shutting down, so go around out loop to check
    LOG_MILESTONE("Download was cancelled.");

    // Reset the try flag ready for the next segment to be downloaded
    m_segmentDownloadAlreadyTriedOnce = false;

    // Publish an abandon current segment chunk
    publishAbandonSegmentChunk();
    return false;
}

bool BufferReceiver::handleMalformedURI() {
    LOG_WARNING("Malformed URI, progressing to next chunk");
    publishMissingVideoSegment(m_currentSegment->getSegmentId());
    m_segmentCount->incrementNext();
    m_bandwidthPolicy.beginNextSegment();
    return false;
}

bool BufferReceiver::handleLiveObjectNotFound() {
    LOG_WARNING("The requested segment could not be found on the server");
    const DurationMs bufferDurationMs = m_bandwidthPolicy.getBufferDuration();
    AssetDetailType::ReadAccess assetDetailReadAccess(m_assetDetail);

    // Conditional operator was just too horrible to cope with...
    // If we have an accurate duration for this segment, use it ,if not, use the estimated.
    DurationMs segmentDurationMs = static_cast<const AssetDetailType::ResourceType &>(assetDetailReadAccess)->getAccurateSegmentDurationMs(m_currentSegment->getSegmentId());
    if (segmentDurationMs == DownloadableSegment::noAccurateSegmentDuration) {
        // If no accurate duration, use estimated.
        segmentDurationMs = m_segmentRange.getSegmentDurationMs();
    }

/**
 *   We will give up IF:
 *      - we only have one segment left in memory, OR
 *      - we ARE NOT delivering and we have 404'd ten times (as this means the segment is significantly late), OR
 *      - we ARE delivering, and we have 404'd twenty times (as that means we have been trying for 10 seconds, and thats pretty long...)
 *   Otherwise, we can afford to try again. Back off for half a second, and try again.
 */

    enum { maxRetriesWhenNotDelivering = 10,
           maxRetriesWhenDelivering = 20
        };

    LOG_MESSAGE("Number of attempts made on this segment until now: " + porting::lexical_cast<porting::string>(m_noOfNotFoundRetries)); 

    DurationMs estimatedDLTime = m_bandwidthPolicy.getLowestEstimatedDLTimeMs();
    if ( (bufferDurationMs >= estimatedDLTime + defaultBackoffFixedDurationMs) &&
        ( (m_deliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING && m_noOfNotFoundRetries < maxRetriesWhenNotDelivering)
        || (m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING && m_noOfNotFoundRetries < maxRetriesWhenDelivering)) ) {
        // If we have enough content in our buffer to satisfy the backoff, and still expect to be able to complete a download successfully
        // then we should have another go (after re-evaluating our bitrate decision).
        LOG_LOW("We have sufficient buffer to wait and try again later (" + porting::lexical_cast<porting::string>(bufferDurationMs) + ").");
        m_sleeper.sleep(defaultBackoffFixedDurationMs);
        m_subChannel = m_bandwidthPolicy.getSubchannel(false, *m_segmentCount, m_targetInterRequestTime);
        m_targetInterRequestTime = 0; // ignore PANDA delays
        ++m_noOfNotFoundRetries;
    } else if (m_fileParser.get() && m_fileParser->isAlgorithmicNaming()) {
        LOG_LOW("Our buffer is relatively depleted (" + porting::lexical_cast<porting::string>(bufferDurationMs) + ") or we have tried for a while, so retuning.");
        m_needRetune = true;
        m_noOfNotFoundRetries = 0;
        // Only if the buffer is depleted, publish missing segment.
        if (bufferDurationMs < estimatedDLTime + defaultBackoffFixedDurationMs) {
            publishMissingVideoSegment(m_currentSegment->getSegmentId());
        }
    } else {
        LOG_LOW("Our buffer is relatively depleted (" + porting::lexical_cast<porting::string>(bufferDurationMs) + ") or we have tried for a while, so moving on to the next segment.");
        publishMissingVideoSegment(m_currentSegment->getSegmentId());
        m_segmentCount->incrementNext();
        m_bandwidthPolicy.beginNextSegment();
        markManifestReloadAsModified(m_subChannel.getLabelledBitrate());
        m_noOfNotFoundRetries = 0;
    }

    return false;
}

bool BufferReceiver::handleInsufficientMemory() {
    LOG_MESSAGE("Insufficient memory!  Waiting for a segment to be freed.");
    porting::mutex::scoped_lock seekLock(m_seekCompleteMutex);
    if (m_seekRequestComplete) {
        m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY);
        waitUntilSegmentAvailable(1000, m_currentSegment->getSegmentAvailabilityBeforeDownload() + 1, porting::numeric_limits<unsigned long>::max(), m_bandwidthPolicy.getCurrentBitrateEstimatedSegmentSizeBytes(), m_fileParser->isAlgorithmicNaming(), &seekLock);
    }

    // Publish an abandon current segment chunk
    publishAbandonSegmentChunk();
    return false;
}

bool BufferReceiver::waitUntilSegmentAvailable(const DurationMs timeout, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const unsigned long estimatedSegmentSize, bool requiresAvailableSegment, porting::mutex::scoped_lock *const relayLock) const {
    return m_segmentCount->waitUntilSegmentAvailable(timeout, minSegmentAvailability, maxAllocatedDataSize, estimatedSegmentSize, requiresAvailableSegment, relayLock);
}

bool BufferReceiver::handleLiveDownloadTimeout() {
    // Abandon any segment data that is already downloaded.
    // This must be done before we publish any missing segments.
    publishAbandonSegmentChunk();

    if(m_bandwidthPolicy.wasEarlyTimeout()){
        LOG_MESSAGE("Timed out early to use a more suited subchannel");
    } else {
        // On timeout publish a missing segment and move to the next.
        publishMissingVideoSegment(m_currentSegment->getSegmentId());
        m_segmentCount->incrementNext();
        m_bandwidthPolicy.beginNextSegment();
        m_segmentDownloadAlreadyTriedOnce = false;
        LOG_WARNING("Timeout occurred whilst receiving data");
    }
    m_noOfNotFoundRetries = 0; 
    m_bandwidthPolicy.notifyTimeout();  // Must check if was an early timeout first, as this resets the bool for next time.
    // Make a new bitrate choice, flagging no channel change and not abandoning any current segment data 
    // (we have already abandoned segment data and do not need to do it again).
    makeBitrateDecision(false, false);
    return false;
}

bool BufferReceiver::handleLiveNetworkUnavailable() {

    LOG_WARNING("Download network not available");
    m_bandwidthPolicy.notifyTimeout();  // Must check if was an early timeout first, as this resets the bool for next time.

    // Make a new bitrate choice, flagging no channel change and abandoning any current segment data
    makeBitrateDecision(false, true);

    // Perform default action (back-off for short period and retry, then retry
    // pointer file acquisition on subsequent failure).
    handleLiveDownloadDefaultErrorHandler<BackoffFixedDurationMs<defaultBackoffFixedDurationMs> >();
    return false;
}

template<typename BackoffPolicy>
bool BufferReceiver::handleLiveDownloadDefaultErrorHandler() {
    if(!m_segmentDownloadAlreadyTriedOnce) {

        // Back off for first segment fail and retry.
        m_sleeper.sleep(BackoffPolicy(m_deliveryQueue, m_networkUnavailableBackoffMs));
    } else {
        porting::mutex::scoped_lock lock(m_channelChangeMutex);
        
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        if(m_fileParser.get() && m_fileParser->getManifestType() == MANIFEST_M3U8 && m_useLiveErrorHandling) {
            LOG_WARNING("Failed to receive segment twice. M3u8 will be reloaded.");
            // let manifest reloads take care of this
            markManifestReloadAsModified(m_subChannel.getLabelledBitrate());
        } else
#endif  // Cunning non-HLS only code-path, if HLS support compiled in this is an else, otherwise always used
        {
        LOG_WARNING("Failed to receive segment twice.  Rereading pointer file.");
        // force a retune to the existing channel next loop
        m_needRetune = true;
    }

    }
    // If this is the first download attempt for this segment then set this flag.
    // If this is the second download attempt then we have set the retune flag so unset this.
    m_segmentDownloadAlreadyTriedOnce = !m_segmentDownloadAlreadyTriedOnce;

    // Publish an abandon current segment chunk because
    // we will not be able to continue downloading the segment from where we left off
    publishAbandonSegmentChunk();
    return false;
}

bool BufferReceiver::handleVodDownloadObjectNotFound() {
    // The server says that the file doesn't exist and it never will so don't retry
    publishMissingVideoSegment(m_currentSegment->getSegmentId());
    m_bandwidthPolicy.beginNextSegment();

    if (isLastSegment()) {
        LOG_MILESTONE("End-of-stream, not-live");

        // Non-live content.  Wait for a channel change notification before continuing.
        waitOnChannelChange(true /* User may resume playback be seeking within the asset */);
    } else {
        // Non-live and missing segment.  Advance to next segment.
        m_segmentCount->incrementNext();
    }
    return false;
}

bool BufferReceiver::handleVodDownloadTimeout() {
    LOG_WARNING("Timeout occurred whilst receiving data.");
    return  handleVodDownloadTimeoutOrNetworkUnavailable<AfterRetryTryLowestBitrate>();
}

bool BufferReceiver::handleVodNetworkUnavailable() {
    LOG_WARNING("Network dropped whilst receiving data.");
    return handleVodDownloadTimeoutOrNetworkUnavailable<AfterRetryFailImmediately>();
}

template<typename AfterRetryPolicy>
bool BufferReceiver::handleVodDownloadTimeoutOrNetworkUnavailable() {

    // Publish an abandon current segment chunk because even if we re-try
    // we cannot make use of any part segment that has been downloaded
    publishAbandonSegmentChunk();

    // If this is a download session then back off for a while but keep trying
    if (m_sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        m_sleeper.sleep(defaultBackoffFixedDurationMs);

    } else if(!m_segmentDownloadAlreadyTriedOnce) {
        m_bandwidthPolicy.notifyTimeout();

        // Make a new bitrate choice which should result in a change of selected bitrate
        // flagging no channel change
        makeBitrateDecision(false, false);
        // If we're timing out because we need to drop a bitrate, set a flag so that a subsequent timeout will
        // cause an error to be flagged to the host application.
        if (m_bandwidthPolicy.getTimeoutReason() == BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW || m_lastPlaylistDownloadFailed) {
            m_segmentDownloadAlreadyTriedOnce = true;
        }
    } else {
        if(m_lastPlaylistDownloadFailed || !AfterRetryPolicy(*this)) {
            handleVodDownloadDefaultErrorHandler<typename AfterRetryPolicy::BackoffPolicy, AfterRetryPolicy::STATUS_CODE>();
            m_segmentDownloadAlreadyTriedOnce = false;
        }
    }
    return false;
}

template<typename BackoffPolicy, int status>
bool BufferReceiver::handleVodDownloadDefaultErrorHandler() {
    switch (m_receiverCallback.handleContentRetrievalError(static_cast<DEPRECATED_ABR_STATUS>(status))) {
        case DEPRECATED_ABR_RETRY:
            LOG_MILESTONE("Failed VOD download and application requested retry.  Retrying download next.");
            m_sleeper.sleep(BackoffPolicy(m_deliveryQueue, m_networkUnavailableBackoffMs));
            break;
        case DEPRECATED_ABR_DONT_RETRY:
            LOG_MILESTONE("Failed VOD download and application didn't request retry.  Waiting for channel change or seek.");
            // Non-live content.  Wait for a channel change notification before continuing.
            waitOnChannelChange(true /* User may resume playback be seeking within the asset */);
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
    return false;
}

void BufferReceiver::reloadAssetDetailFromFileParser(){

    AssetDetail::NonTransientData nonTransientData;
    AssetDetailType::WriteAccess assetDetail(m_assetDetail);
    AssetDetailType::ResourceType& writeAssetDetailAsResourceType= static_cast<AssetDetailType::ResourceType &>(assetDetail);

    // getting the previous assetDetail data
    if (writeAssetDetailAsResourceType.get()) {
        writeAssetDetailAsResourceType->getNonTransientData(nonTransientData);
    }

    // reload assetDetail from fileParser
    writeAssetDetailAsResourceType.reset();
    writeAssetDetailAsResourceType = m_fileParser->getAssetDetail(m_deliveryMode, m_enableVirtualLivePoint);
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> & subChanCollection = writeAssetDetailAsResourceType->getSubchannelDetails();
    if (!subChanCollection.empty()){
        m_bandwidthPolicy.setSubchannelBitrates(subChanCollection, m_fileParser->getBitrateMultiplier());
    }

    updateManifestReloadDetailsFromSubChannels(subChanCollection);
    // restoring the previous assetDetail data
    writeAssetDetailAsResourceType->restoreNonTransientData(nonTransientData);


}


DEPRECATED_ABR_STATUS BufferReceiver::readPointerFile(const porting::string &channelPath,
                                           const porting::string &ptrFile,
                                           const porting::string &binaryPtrFile,
                                           TuningResult &result) {
    using porting::min;
    using porting::max;

    porting::vector<char> document;
    porting::string filename = ptrFile.substr(channelPath.size());
    porting::string activeUri; // ignore the active uri for the stream statistics here, we're only interested in active sub channels for HLS right now
    const DEPRECATED_ABR_DOWNLOAD_STATUS downloadStatus = m_contentDownloader.readDocument(ptrFile, filename, "", document, activeUri);

    DEPRECATED_ABR_STATUS docReadStatus = makeEnumFromHttpCode(downloadStatus);
    if(downloadStatus == DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY) {
        m_needRefreshUrlBuilder = true;
        docReadStatus = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
    } else {
        if(docReadStatus == DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {

            // Ensure the document is null terminated.
            if (document.empty() || document.back() != 0) {
                document.push_back(0);
            }

            // Instantiate the correct type of file parser
            // The path and file name need to be passed in separately here as the different types of file parser use them in different ways

            m_fileParser = getFileParser(channelPath, filename,m_livePointGuardMs, m_ptsBurstAdaptationMs);
            {
                porting::mutex::scoped_lock l(m_trickSpeedMutex);
                setFileParserTrickModeConfig();
            }

            m_fileParser->parseDocument(document, ptrFile);

            // Update the BandwidthPolicy's tune time if it has been specifically set in EXT-X-START tag
            updateTargetTuningTime();

            // Check my bitrate multiplier
            m_bitrateMultiplier = m_fileParser->getBitrateMultiplier();

            // Test for file parser validity
            if (!m_fileParser->isValid()) {
                docReadStatus = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
            } else {

                reloadAssetDetailFromFileParser();
                refreshSubchannels();
                passAvailableStreams();

                if(m_chunkDeliveryMode == Chunk::NOT_DELIVER && m_querySourceUriDontParsePsi) {
                    // if this is just an AbrQuerySourceUri call we are finished and can skip the rest of processing
                    LOG_MESSAGE("Skipping subchannel parsing for QuerySourceUri");

                    AssetDetailType::WriteAccess assetDetail(m_assetDetail);
                    AssetDetailType::ResourceType& writeAssetDetailAsResourceType= static_cast<AssetDetailType::ResourceType &>(assetDetail);

                    // clear asset details now we have refreshed the subchannels
                    writeAssetDetailAsResourceType.reset();
                } else {
                    // need to update state from parser
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                    if(m_fileParser->getManifestType() == MANIFEST_M3U8) {
                        m_segmentCount->setMaxAvailable(m_fileParser->getMaximumClientUsage());
                        reloadManifest(m_fileParser->getPlaylistUrl(m_subChannel.getLabelledBitrate()), channelPath, ptrFile,m_subChannel.getLabelledBitrate());
                    }
#endif
                    AssetDetailType::WriteAccess assetDetail(m_assetDetail);
                    AssetDetailType::ResourceType& writeAssetDetailAsResourceType= static_cast<AssetDetailType::ResourceType &>(assetDetail);
                    unsigned long first = 0;
                    unsigned long last = 0;

                    // Get the segment range and test for validity
                    if (!m_fileParser->getSegmentRange(first, last, m_subChannel.getLabelledBitrate())) {
                        docReadStatus = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
                    } else {
                        const int segmentsOnServer = last - first + 1;

                        LOG_MESSAGE(
                            "segment range on server was " +
                            toHexString(first) +
                            "-" +
                            toHexString(last) +
                            " (" +
                            porting::lexical_cast<porting::string>(segmentsOnServer) +
                            " segments)");

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                        if(m_fileParser->getManifestType() == MANIFEST_M3U8) {
                            //already taken care of in reloadManifest() above
                        } else
#endif          // Cunning non-HLS only code-path, if HLS support compiled in this is an else, otherwise always used (pointer-file never reloads the manifest so this is only useful for DASH)
                        {
                            // Update the last manifest read time
                            AbsoluteTimeValue currentTime = m_systemCounter.get();
                            for(porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.begin(); manifest != m_manifestReloadDetails.end(); ++manifest) {
                                manifest->second.update(currentTime, SegmentRangePair(first, last),m_lastRange);
                            }
                        }

                        porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> & subChanCollection =writeAssetDetailAsResourceType->getSubchannelDetails();
                        if (subChanCollection.empty()){
                            docReadStatus = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
                        } else {
                            const int segmentLengthMs = m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate());
                            m_deliveryQueue.setEstimatedSegmentDuration(segmentLengthMs);
                            m_useLiveErrorHandling = m_fileParser->getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE;
                            m_deliveryQueue.setIsLive(m_useLiveErrorHandling);
                            m_bandwidthPolicy.setIsLive(m_useLiveErrorHandling);
                            m_segmentRange.setMaximumClientSegmentUsage(m_fileParser->getMaximumClientUsage());
                            unsigned long availableRange = 0;

                            int reviewBufferDepthInSegments = m_fileParser->getReviewBufferDepthInSegments(m_subChannel.getLabelledBitrate());

                            if (reviewBufferDepthInSegments == 0) {
                                LOG_MESSAGE(
                                    "Review buffer depth is invalid or unpublished for this asset.  "
                                    "Deriving review buffer depth of " +
                                    porting::lexical_cast<porting::string>(segmentsOnServer) +
                                    "*" +
                                    porting::lexical_cast<porting::string>(segmentLengthMs) +
                                    "ms segments for this asset (" +
                                    porting::lexical_cast<porting::string>(segmentsOnServer * segmentLengthMs) +
                                    "ms total).");
                                reviewBufferDepthInSegments = segmentsOnServer;
                            } else if (reviewBufferDepthInSegments != segmentsOnServer) {
                                LOG_MESSAGE(
                                    "Published review buffer depth of " +
                                    porting::lexical_cast<porting::string>(reviewBufferDepthInSegments) +
                                    "*" +
                                    porting::lexical_cast<porting::string>(segmentLengthMs) +
                                    "ms segments for this asset (" +
                                    porting::lexical_cast<porting::string>(reviewBufferDepthInSegments * segmentLengthMs) +
                                    "ms total) but currently only " +
                                    porting::lexical_cast<porting::string>(segmentsOnServer) +
                                    " segments are available.");
                            } else {
                                LOG_MESSAGE(
                                    "Published review buffer depth of " +
                                    porting::lexical_cast<porting::string>(reviewBufferDepthInSegments) +
                                    "*" +
                                    porting::lexical_cast<porting::string>(segmentLengthMs) +
                                    "ms segments for this asset (" +
                                    porting::lexical_cast<porting::string>(reviewBufferDepthInSegments * segmentLengthMs) +
                                    "ms total).");
                            }

                            setLargestSegmentSize(subChanCollection.back()._bitrate);
                            if (!m_useLiveErrorHandling) {
                                // For VOD content, it's almost certain that there will be more content available than can
                                // be held on the client device. The limit on segments is therefore imposed by the client.

                                if (m_maximumMemoryPoolSize / m_largestSegmentInBytes > m_fileParser->getMaximumClientUsage()) {

                                    availableRange = m_maximumMemoryPoolSize / m_largestSegmentInBytes;
                                    m_segmentRange.setMaximumClientSegmentUsage(availableRange);
                                    m_segmentCount->setMaxAvailable(availableRange);
                                } else {
                                    availableRange = m_segmentRange.getMaximumClientSegmentUsage();
                                    if(m_maximumMemoryPoolSize == 0 ) {
                                        m_maximumMemoryPoolSize = m_largestSegmentInBytes * availableRange;
                                        LOG_MESSAGE("Overriding the maximum memory pool size. Was 0, now " + porting::lexical_cast<porting::string>(m_maximumMemoryPoolSize));
                                    }
                                }

                                // Process any binary data associated with an NDS ptr file
                                if (m_fileParser->getManifestType() == MANIFEST_PTR) {

                                    // Process any binary data available
                                    bool binaryDownloadAttempted = false;
                                    DEPRECATED_ABR_DOWNLOAD_STATUS binaryDownloadStatus;
                                    PointerFileParser *const pPointerFileParser = static_cast<PointerFileParser*>(m_fileParser.get());
                                    porting::auto_ptr<AssetDetail> binaryAssetDetail = pPointerFileParser->processBinaryData(
                                        binaryPtrFile,
                                        m_contentDownloader,
                                        binaryDownloadAttempted,
                                        binaryDownloadStatus);

                                    // Swap the asset detail if we successfully parsed any data
                                    if (binaryAssetDetail.get()) {
                                        binaryAssetDetail->setSubchannelDetails(writeAssetDetailAsResourceType->getSubchannelDetails());
                                        writeAssetDetailAsResourceType = binaryAssetDetail;
                                    }

                                    // Notify the host app if any download attempt was made
                                    if (binaryDownloadAttempted) {
                                        m_pointerFileReadStatusPublisher.notifyStatus(makeEnumFromHttpCode(binaryDownloadStatus), m_receiverCallback);
                                    }
                                }

                                porting::mutex::scoped_lock l(m_segmentCountMutex);
                                *m_segmentCount = SegmentCount(first, availableRange, last);
                                result = TUNE_RETUNE;
                            } else {
                                //For live content, the limit is imposed by how much is available and what the client can hold.
                                availableRange = min(m_segmentRange.getMaximumClientSegmentUsage(), (last - first));
                                unsigned long nextSegmentNumber = m_segmentCount->getNextSegmentNumber();
                                porting::mutex::scoped_lock l(m_segmentCountMutex);

                                // Take account of wrap within the pointer file by casting segment numbers as signed values
                                if( !m_segmentCount->isInitialized() || 
                                    (static_cast<long>(nextSegmentNumber) - (static_cast<long>(last)) >  + 2) ||
                                    (writeAssetDetailAsResourceType->isAtVirtualLivePoint())) {
                                        //
                                        // Initial tune or retune where > live point + 1 segment.
                                        //
                                        result = TUNE_RETUNE;
                                        nextSegmentNumber = getLivePointSegmentIndex();
                                        *m_segmentCount = SegmentCount(nextSegmentNumber, availableRange, last);
                                        LOG_WARNING(
                                            "Selecting segment from near live point: " +
                                            toHexString(nextSegmentNumber));
                                } else if(static_cast<long>(nextSegmentNumber) - static_cast<long>(first) < 0) {
                                    //
                                    // We are behind the beginning of the review buffer.  Jump to within the review buffer.
                                    //
                                    result = TUNE_RETUNE;
                                    nextSegmentNumber = first;
                                    *m_segmentCount = SegmentCount(nextSegmentNumber, availableRange, last);
                                    LOG_WARNING(
                                        "Selecting first segment in review buffer: " +
                                        toHexString(nextSegmentNumber));
                                } else if(static_cast<long>(nextSegmentNumber) - static_cast<long>(last) < 0) {
                                    //
                                    // Missing segment and within review buffer.
                                    //
                                    publishMissingVideoSegment(nextSegmentNumber);

                                    ++nextSegmentNumber;
                                    m_segmentCount->incrementNext();
                                    m_bandwidthPolicy.beginNextSegment();

                                    LOG_WARNING(
                                        "Skipping to segment " +
                                        toHexString(nextSegmentNumber));
                                    result = TUNE_SKIPPED_SEGMENT;
                                } else {
                                    LOG_WARNING("Pointer file indicates we are requesting a segment ahead of live point.");

                                    // If the buffer is basically empty, and the segment we are requesting isnt in the manifest range,
                                    // then we have caught up with live point, publish a missing segment. If we
                                    // still have stuff in the buffer though, we still have time to wait, so no missing chunk.
                                    if(m_bandwidthPolicy.getBufferDuration() < m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate())) {
                                        publishMissingVideoSegment(SegmentCount::LAST_SEGMENT_NOT_SET);
                                    }
                                    result = TUNE_AHEAD_OF_LIVE;
                                }
                            }

                            // No matter what the reason for re-reading the pointer file we may as well update the segment
                            // range since have already made the effort to query the CDN.
                            m_segmentRange = SegmentRange(m_fileParser->getMaximumClientUsage(), m_systemCounter.get(), m_useLiveErrorHandling, m_isRestart, first, last, m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate()), reviewBufferDepthInSegments);

                            m_contentDownloader.setBlockDurationMs(m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate()));
                            m_bandwidthPolicy.setEstimatedSegmentDuration(m_fileParser->getSegmentLengthMs(m_subChannel.getLabelledBitrate()));

                            if (writeAssetDetailAsResourceType->getSubchannelDetails().empty()) {
                                docReadStatus = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
                            } else {
                                LOG_WARNING(
                                    "READ PTR isLive:" +
                                    porting::lexical_cast<porting::string>(m_useLiveErrorHandling) +
                                    " _segmentNumber:" +
                                    toHexString(m_segmentCount->getNextSegmentNumber()) +
                                    " _segmentsOnServer:" +
                                    porting::lexical_cast<porting::string>(availableRange));
                            }
                        }
                    }

                }
            }
        }
        m_pointerFileReadStatusPublisher.notifyStatus(docReadStatus, m_receiverCallback);
    }
    return docReadStatus;
}

void BufferReceiver::setChannel(const porting::string& path,const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, const bool sendFlush, const Chunk::ChunkDeliveryMode& chunkDeliveryMode) {
    LOG_MILESTONE("Setting channel to -> " + path);

    porting::mutex::scoped_lock lock(m_channelChangeMutex);
    m_channelWasChanged = true;
    {
        porting::mutex::scoped_lock seekCompleteLock(m_seekCompleteMutex);
        m_seekPosition.reset(new SeekRequest::TimeLineMsSeekPosition(seekPosition));
        m_seekMode = positionMode;
        m_seekRequestComplete = false;
        m_seekShouldFlush = sendFlush;
    }
    m_channelPath = path;
    m_binaryPointerFilename.clear();

    // Update the chunk delivery mode
    m_chunkDeliveryMode = chunkDeliveryMode;

    // Different setup required depending on manifest type
    const porting::string ext = porting::to_lower_copy(Uri(m_channelPath).getExtension());

    if (!ext.empty() && ext != "ptr") {
        // If we've been give a manifest type that we don't support, now is the ideal time to check it and say so...
#ifndef ABR_ENABLE_HLS_M3U8_SUPPORT
        if  (ext.find("m3u") != porting::string::npos) {
            m_channelPath.clear();
            m_pointerFileReadStatusPublisher.notifyStatus(DEPRECATED_ABR_STATUS_MALFORMED_URI, m_receiverCallback);
        } else
#endif
#ifndef ABR_ENABLE_DASH_MPD_SUPPORT
        if (ext.find("mpd") != porting::string::npos) {
            m_channelPath.clear();
            m_pointerFileReadStatusPublisher.notifyStatus(DEPRECATED_ABR_STATUS_MALFORMED_URI, m_receiverCallback);
        } else
#endif
        {
            // Dash, M3U, M3U8.
            // The dash manifest may be local, so we need to check for both types of path separators when extracting
            // the file location & file name from the full url. On a windows system the full URL will be a mix of the two:
            //
            // file://c:\blah\media\filename.mpd
            //
            // This matters because for a local manifest, the path to the manifest is the BaseURL from which all other
            // urls in the MPD are relative (unless fully specified) so if we don't get it right we wont be able to find
            // the segments.
            //
            size_t pos1 = path.rfind('/');
            if (pos1 == porting::string::npos) {
                pos1 = 0;
            }
            size_t pos2 = path.rfind('\\');
            if (pos2 == porting::string::npos) {
                pos2 = 0;
            }
            size_t pos = pos1 > pos2 ? pos1 : pos2;
            if (!pos) {
                // If there was no separator then the whole of path is the manifest filename
                m_pointerFilename = path;
                m_channelPath = "./";
            } else {
                // Otherwise we can split it
                m_channelPath = path.substr(0, pos + 1);
                m_pointerFilename = path.substr(pos + 1);
            }
        }
    } else {
        // if the position mode is RESTART then select the restart pointer. 
        // Otherwise select the default name.
        if(positionMode != DEPRECATED_ABR_POSITION_RESTART) {
            m_pointerFilename = m_defaultPointerFilename;
        } else {
            m_pointerFilename = m_restartPointerFilename;
        }
        const porting::string ptrExt = ".ptr";
        const porting::string binaryPtrExt = ".bpr";

        if (m_channelPath.length() >= ptrExt.length() && porting::equal(ptrExt.rbegin(), ptrExt.rend(), m_channelPath.rbegin())) {
            size_t pos = m_channelPath.rfind('/');
            if (pos != porting::string::npos) {
                m_pointerFilename = m_channelPath.substr(pos+1);
                // The bpf file name is the pointer file name with the extension replaced.
                m_binaryPointerFilename = m_pointerFilename.substr(0, m_pointerFilename.length() - ptrExt.length()) + binaryPtrExt;
                m_channelPath = m_channelPath.substr(0,pos+1);
            }
        }
    }
    class SetChannelSeekPositionLoggerVisitor: public SeekRequest::SeekPositionVisitor{
    public:
        SetChannelSeekPositionLoggerVisitor(const BufferReceiver& bufferReceiver):
            self(bufferReceiver){}
        void visit( SeekRequest::TimeLineMsSeekPosition& position) {
            LOG_LOW("Path: '" + self.m_channelPath + "' ptr: '" + self.m_pointerFilename + "' seek position " +
                    porting::lexical_cast<porting::string>(position.m_seekPosition) + " seek mode " + porting::lexical_cast<porting::string>(self.m_seekMode));
        }
        void visit( SeekRequest::UtcInstantSeekPosition& position ) {
            LOG_LOW("Path: '" + self.m_channelPath + "' ptr: '" + self.m_pointerFilename + "'UTC seek position " +
                    porting::lexical_cast<porting::string>(position.m_seekPosition()) + " seek mode " + porting::lexical_cast<porting::string>(self.m_seekMode));
        }
        const BufferReceiver& self;
    };
    SetChannelSeekPositionLoggerVisitor seekVisitor(*this);
    m_seekPosition->accept(seekVisitor);

    ensureTrailingSlash(m_channelPath);
    m_pointerFileReadStatusPublisher.reset();
    m_noOfNotFoundRetries = 0;
    m_channelChangeCondition.notify_one();
    m_segmentCount->interruptWait();
    m_contentDownloader.abortSegmentDownload();
    m_extMediaFirstSegmentCondition.notify_all();
    m_isStopped = false;
}

void BufferReceiver::seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, const bool sendFlush, const trick_mode::TrickModeConfiguration &trickModeConfiguration) {
    porting::mutex::scoped_lock channelChangeLock(m_channelChangeMutex);
    porting::mutex::scoped_lock seekCompleteLock(m_seekCompleteMutex);

    // If we don't have a valid channel path we should not start the seek, as it will not wake up the 
    // receiver thread. This could then lead to a caller being deadlocked waiting for an attained seek position.
    if (!m_channelPath.empty()) {
        m_seekPosition.reset(new SeekRequest::TimeLineMsSeekPosition(seekPosition));
        m_seekMode = positionMode;
        m_trickModeConfiguration = trickModeConfiguration;
        m_seekRequestComplete = false;
        m_seekShouldFlush = sendFlush;

        // If the receiver is blocked waiting for a channel change then, we must wake it
        // up incase it can be interrupted by a seek request.
        m_channelChangeCondition.notify_one();
        m_noOfNotFoundRetries = 0;
        m_segmentCount->interruptWait();
        m_contentDownloader.abortSegmentDownload();
        m_extMediaFirstSegmentCondition.notify_all();
    }
}

void BufferReceiver::ensureTrailingSlash(porting::string &path) {
    if(!path.empty()) {
        const char separator = Uri::getPathSeparator(path);
        if (*path.rbegin() != separator) {
            path += separator;
        }
    }
}

int BufferReceiver::getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping) const {
    porting::mutex::scoped_lock lock(m_seekCompleteMutex);
    if (!m_seekRequestComplete) {
        m_seekCompleteCondition.wait(lock);
    }
    boundaryClipping = m_seekResponse.getBoundaryClipping();
    return m_seekResponse.getAttainedSeekPosition();
}

int BufferReceiver::getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode, const getPositionBehaviour behaviour) const {
    int position = 0;
    // Wait for pending seek requests to complete before querying the current position.
    // If there is a pending seek request we can choose to either exit this function immediately (SKIP_IF_SEEKING),
    // wait for the seek to complete (WAIT_FOR_SEEK_COMPLETE), or get the position anyway (PROCESS_IF_SEEKING).
    // Getting the position anyway should only be done if you have lost HTTP connection, as you are going to get
    // an inconsistent result otherwise.
    porting::mutex::scoped_lock lock(m_seekCompleteMutex);
    if ((behaviour != SKIP_IF_SEEKING) || m_seekRequestComplete) {
        if (!m_seekRequestComplete && (behaviour != PROCESS_IF_SEEKING)) {
            LOG_MESSAGE("Waiting on seek completion");
            m_seekCompleteCondition.wait(lock);
        }

        unsigned long currentSegmentId = 0;
        legacy_iso13818_1::PCR firstPcrInSegment;
        m_streamStatistics.getCurrentPlaybackPosition(currentSegmentId, firstPcrInSegment);

        AssetDetailType::ReadAccess assetDetail(m_assetDetail);
        PositionResolutionData positionData(
            positionMode,
            m_segmentRange,
            m_firstTunedSegmentNumber,
            m_streamReferencePoint,
            m_deliveryClock,
            currentSegmentId,
            firstPcrInSegment,
            m_systemCounter.get()
            );

        // The asset detail can be null if we query before the set source uri
        // has completed or if the tune failed.  If this is the case, return 0.
        position =
            static_cast<const AssetDetailType::ResourceType &>(assetDetail).get() ?
            static_cast<const AssetDetailType::ResourceType &>(assetDetail)->getCurrentPosition(positionData) : 0;
    }

    return position;
}

void BufferReceiver::publishBufferReceiverStuckChunk() {
    LOG_MESSAGE("Publishing BufferReceiver stuck chunk");
    porting::shared_ptr<Chunk> abandonSegment(
        new ChunkFlushTrigger(
            m_currentSegment,
            Chunk::BUFFER_RECEIVER_IS_STUCK,
            m_abandonContextFactory.newContext(),
            Chunk::NOTIFICATION_ONLY, m_trickModeConfiguration));
    m_chunkPreprocessor.acceptChunk(abandonSegment);
    // Don't wait for completion, blocks new downloads while localisation is being performed
    // most likely case is no flush needed so this call does nothing
}

void BufferReceiver::publishMissingVideoSegment(const unsigned long currentSegmentNumber) {
    if(m_lastMissingChunk != m_currentSegment->getSegmentId()) { // check if we have already published this missing segment
        if (currentSegmentNumber == SegmentCount::LAST_SEGMENT_NOT_SET) {
            LOG_MESSAGE("Publishing missing video segment because we are ahead of live.  Expect temporary video freeze!");
        } else {
            LOG_MESSAGE("Publishing missing video segment for segment id " + formatSegmentNumber<porting::string>(currentSegmentNumber));
        }
        porting::shared_ptr<Chunk> missing(
            new Chunk(
            m_currentSegment,
            Chunk::MISSING_VIDEO,
            getSegmentDeliveryStatus(currentSegmentNumber)));

        if(m_firstTunedSegmentNumber == currentSegmentNumber) {
            m_currentSegment->setIsFirst();
        }

        if (isLastSegment() && !isPlayListDynamicallyUpdating()) {
            m_currentSegment->setIsLast();
            LOG_LOW("Video segment " + toHexString(m_currentSegment->getSegmentId()) + " is the last in the pointer file.");
        }

        m_chunkPreprocessor.acceptChunk(missing);
        m_lastMissingChunk = m_currentSegment->getSegmentId();
    } else {
        LOG_MESSAGE("Skipped publishing missing video segment, already published missing video segment for segment id " + formatSegmentNumber<porting::string>(m_lastMissingChunk));
    }
}

void BufferReceiver::publishAbandonSegmentChunk() {

    if(m_currentSegment->isFirst()) {
        LOG_MESSAGE("We are abandonning the 'first' video segment, so will mark the next one as the first");
        m_forceIsFirst = true;
    }

    SyncContext abandonContext = m_abandonContextFactory.newContext();



    m_chunkPreprocessor.acceptChunk(porting::shared_ptr<Chunk>(
                                        new AbandonChunk(
                                            porting::shared_ptr<DownloadableSegment>(),
                                            Chunk::ABANDON_CURRENT_SEGMENT,
                                            Chunk::NOTIFICATION_ONLY,
                                            abandonContext)
                                        ));

    abandonContext.waitForCompletion();
    // don't reset m_lastMissingChunk, might be abandonning a missing chunk

    // reset the current segment, so we can free the memory.
    m_currentSegment.reset(new DownloadableSegment(m_session, m_segmentCount));
}

/**
 * Alas, the porting version of bind won't tolerate BufferReceiver and I can't work out why in the time available.
 * It would be preferable to use bind ... the following does work with boost::bind:
 *
 * bind(&BufferReceiver::updateManifestReloadDetailsFromSubChannels, this, _1);
 */
class BrxFunctor {
public:
    BufferReceiver *m_brx;
    BrxFunctor(BufferReceiver *brx) : m_brx(brx) {
        }

    void operator()(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subs) {
        m_brx->updateManifestReloadDetailsFromSubChannels(subs);
    }
};

void BufferReceiver::refreshSubchannels(){
    const DurationMs estimatedDuration = m_deliveryQueue.getEstimatedSegmentDuration();
    //The estimatedDuration may be zero for HLS content as the media playlist cannot be acquired until the host has been asked to filter them but
    //the duration is only known once the media playlist has been acquired.
    DurationMs segmentDuration = (estimatedDuration == 0 ? m_defaultSegmentDurationMs : estimatedDuration);
    bool topRatesDisabled = false;
    AssetDetailType::ReadAccess assetDetail(m_assetDetail);
    if(static_cast<const AssetDetailType::ResourceType &>(assetDetail).get() != 0) {
        unsigned factor = 1;
        // if we are using the default duration and the host app has filtered
        // all subchannel we try to redo the filtersubchannel callback in a loop
        // reducing by a half the duration in succesive calls
        do{
            segmentDuration/=factor;
            topRatesDisabled = triggerSubchannelRefreshCallback(
                segmentDuration,
                static_cast<const AssetDetailType::ResourceType &>(assetDetail)->getSubchannelDetails(),
                BrxFunctor(this),
                m_receiverCallback,
                m_bandwidthPolicy,
                m_bitrateMultiplier);
            makeBitrateDecision(true, false);
            ++factor;
            //If a sensible default duration was used for filtering and the host only disabled the top rates, this may mean that the host has limited
            //the availability because of the duration specified. Trigger another refresh if only the top rates were disabled.
            m_doRefreshSubchans = (estimatedDuration == 0 && topRatesDisabled);
        }while(!m_bandwidthPolicy.onValidSubchannel() && m_doRefreshSubchans && segmentDuration > 2000);

        if(!static_cast<const AssetDetailType::ResourceType &>(assetDetail)->getSubchannelDetails().empty()) {
            setLargestSegmentSize(static_cast<const AssetDetailType::ResourceType &>(assetDetail)->getSubchannelDetails().back()._bitrate);
        }

    }
}

void BufferReceiver::setLargestSegmentSize(const unsigned long largestBitrate) {
    m_largestSegmentInBytes = (largestBitrate * m_deliveryQueue.getEstimatedSegmentDuration())/BITS_IN_BYTE;
}

void BufferReceiver::setDoRefreshSubchans(const bool refreshSubchans){
    m_doRefreshSubchans = refreshSubchans;
}

void BufferReceiver::issueReviewBufferExpiryNotifications() {

    if (isPlayListDynamicallyUpdating()  && m_deliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        const long reviewBufferDepthInMs = getCurrentPosition(DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START, SKIP_IF_SEEKING);
        if (m_seekRequestComplete) {
            if (reviewBufferDepthInMs <= 0) {
                // We are in review buffer starvation.
                if (m_reviewBufferStarvationNotificationState != EXPIRED_NOTIFIED) {
                    m_receiverCallback.handleReviewBufferExpiring(0);
                    m_reviewBufferStarvationNotificationState = EXPIRED_NOTIFIED;
                }
            } else if (reviewBufferDepthInMs <= static_cast<long>(m_reviewBufferExpirationNoticeMs)) {
                // We are within the advanced warning notification period.
                if (m_reviewBufferStarvationNotificationState == NOT_NOTIFIED) {
                    // Notify advanced warning of starvation.
                    m_receiverCallback.handleReviewBufferExpiring(reviewBufferDepthInMs);
                }
                m_reviewBufferStarvationNotificationState = EXPIRING_NOTIFIED;
            } else {
                // We are not in review buffer starvation and we are not within the review buffer advanced warning period.
                m_reviewBufferStarvationNotificationState = NOT_NOTIFIED;
            }
        }
    }
}

porting::shared_ptr<Chunk> BufferReceiver::createFlushingChunk(const Chunk::ChunkType chunkType, const unsigned long chunkId) {
    // Channel change lock must already be held by the caller.
    porting::shared_ptr<Chunk> thisChunk(
        new ChunkFlushTrigger(m_currentSegment,
                  chunkType,
                  m_nextFlushContext,
                  getSegmentDeliveryStatus(chunkId), m_trickModeConfiguration));
    m_nextFlushContext = m_flushContextFactory.newContext();
    // Invalidate so new MISSING chunk can be generated after the flush
    m_lastMissingChunk = SegmentCount::LAST_SEGMENT_NOT_SET;
    // Once we flush we can't need the current segment, reset so associated memory can be freed during the flush
    m_currentSegment.reset(new DownloadableSegment(m_session, m_segmentCount));
    return thisChunk;
}

porting::shared_ptr<Chunk> BufferReceiver::createSendInfoChunk(const Chunk::ChunkDeliveryMode chunkDeliveryMode, const bool triggerRefreshStreams) {

    // Channel change lock must already be held by the caller.
    porting::shared_ptr<Chunk> thisChunk(
        new ChunkSendInfo(m_currentSegment,
                          Chunk::SEND_INFO,
                          Chunk::NOTIFICATION_ONLY, 
                          chunkDeliveryMode,
                          triggerRefreshStreams));

    // Invalidate so new MISSING chunk can be generated after the sendInfo chunk
    m_lastMissingChunk = SegmentCount::LAST_SEGMENT_NOT_SET;  // do we need that?

    // Once we send this chunk we don't need the current segment, reset so associated memory can be freed
    m_currentSegment.reset(new DownloadableSegment(m_session, m_segmentCount));
    return thisChunk;
}

Chunk::DeliveryStatus BufferReceiver::getSegmentDeliveryStatus(const unsigned long segmentId) const {
  return
      // Always pace playback sessions
      (m_sessionType.isPlaybackSession() ||
      // For non-playback sessions, only pace live downloads that have reached the live point.
      (m_segmentRange.isInLivePointWindow(m_systemCounter.get(), segmentId)) ?
          Chunk::REQUIRES_PACING : Chunk::DOWNLOAD_ONLY);
}

bool BufferReceiver::testUrlProximityChange(const porting::string &segmentURL) {

    //Initialise the return flag
    bool okToContinue = true;

    // Get a proximity value for this url
    int localThreshold = 0;
    LOG_LOW("Checking proximity of " + segmentURL);
    int newProximity = m_receiverCallback.checkUrlProximity(segmentURL.c_str(), &localThreshold);

    // Do the proximityChanged callback if required
    if ((newProximity != m_lastProximity) && (m_lastProximity != m_initialProximity)) {
        if (m_receiverCallback.handleProximityChange(m_lastProximity, newProximity) == DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK) {
            okToContinue = false;
        }
    }

    // Update the last proximity value
    if (okToContinue) {
        m_lastProximity = newProximity;
    }

    return okToContinue;
}

void BufferReceiver::reloadManifest(const UriPair& playlistUrl, const porting::string& channelPath, const porting::string &parentPlaylist,const porting::string &label) {

    AbsoluteTimeValue currentTime = m_systemCounter.get();
    bool isSubchannel = Label::hasBitrate(label);
    
    // Find out where in the last video playlist the current chunk was from, so subtitle playlist can seek to the same spot
    unsigned long currentSegmentId = m_streamStatistics.getCurrentSegmentId();
    DurationMs timeFromStartOfPlaylistToCurrentSegment = 0;
    DurationMs timeToNextSegment = 0;
    if(!isSubchannel) {
        m_fileParser->getTimeUntilSegment(m_subChannel.getLabelledBitrate(), currentSegmentId, timeFromStartOfPlaylistToCurrentSegment);
        
        const unsigned long lastDownloadedSegmentId = (m_currentSegment.get() != NULL) ? m_currentSegment->getSegmentId() : SegmentCount::LAST_SEGMENT_NOT_SET;
        if(currentSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET && lastDownloadedSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET && lastDownloadedSegmentId > currentSegmentId) {

            unsigned long segId = currentSegmentId;
            AssetDetailType::ReadAccess assetDetailReadAccess(m_assetDetail);
            while(lastDownloadedSegmentId != segId) {

                // Conditional operator was just too horrible to cope with...
                // If we have an accurate duration for this segment, use it ,if not, use the estimated.
                DurationMs segmentDurationMs = static_cast<const AssetDetailType::ResourceType &>(assetDetailReadAccess)->getAccurateSegmentDurationMs(segId);
                if (segmentDurationMs == DownloadableSegment::noAccurateSegmentDuration) {
                    // If no accurate duration, use estimated.
                    segmentDurationMs = m_segmentRange.getSegmentDurationMs();
                }

                timeToNextSegment += segmentDurationMs;

                ++segId;
            }
        }
        porting::map<porting::string, ManifestReloadDetails>::const_iterator videoManifest = m_manifestReloadDetails.find(m_subChannel.getLabelledBitrate());
        if(videoManifest != m_manifestReloadDetails.end() && videoManifest->second.lastReloadTime != 0) {
            DurationMs timeSinceReload = currentTime - videoManifest->second.lastReloadTime;

            if(timeFromStartOfPlaylistToCurrentSegment > timeSinceReload) {
                timeFromStartOfPlaylistToCurrentSegment -= timeSinceReload;
            } else {
                timeFromStartOfPlaylistToCurrentSegment = 0;
            }
        }
    }

    // Read the updated manifest
    porting::vector<char> document;
    porting::string activeUri;
    const DEPRECATED_ABR_DOWNLOAD_STATUS downloadStatus = m_contentDownloader.readDocument(playlistUrl.absoluteUri, playlistUrl.relativeUri, parentPlaylist, document, activeUri);

    // update the active uri in the stream statistics here because we're only interested in active subChannels for HLS right now
    if (downloadStatus == DEPRECATED_ABR_DOWNLOAD_COMPLETE) {
        m_streamStatistics.setActiveUri(activeUri);
    }

    // If the reload failed log an error. We will attempt to continue with the existing manifest until the next reload
    if (downloadStatus == DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY) {
        LOG_ERROR("Could not load " + static_cast<porting::string>(playlistUrl.absoluteUri) + ". UrlBuilder needs update");
        m_needRefreshUrlBuilder = true;
        markManifestReloadAsModified(label);
    } else if (downloadStatus == DEPRECATED_ABR_DOWNLOAD_REDIRECTED) {
        LOG_ERROR("Could not load " + static_cast<porting::string>(playlistUrl.absoluteUri) + ". Redirection loop detected");
        m_needRetune = true;
        markManifestReloadAsModified(label);
    } else {
        const DEPRECATED_ABR_STATUS docReadStatus = makeEnumFromHttpCode(downloadStatus);
        if (docReadStatus != DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
            m_lastPlaylistDownloadFailed = true;
            LOG_ERROR("Could not load " + static_cast<porting::string>(playlistUrl.absoluteUri));
            markManifestReloadAsModified(label);
            (this->*(
                static_cast<porting::map<DEPRECATED_ABR_SESSION_TYPE, HandlerMapType> &>(m_actionHandlerMap)
                    [m_sessionType]
                     [m_useLiveErrorHandling][downloadStatus]))();
        } else {
            m_lastPlaylistDownloadFailed = false;

            // Ensure the document is null terminated.
            if (document.empty() || document.back() != 0) {
                document.push_back(0);
            }

            // Ensure that we have a file parser (we always should, but better to be safe than sorry...)
            if (!m_fileParser.get()) {
                const porting::string filename = parentPlaylist.substr(channelPath.size());
                getFileParser(channelPath, filename,m_livePointGuardMs, m_ptsBurstAdaptationMs);
                {
                    porting::mutex::scoped_lock l(m_trickSpeedMutex);
                    setFileParserTrickModeConfig();
                }
            }

            DEPRECATED_ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
            DurationMs currentAssetDuration = static_cast<const AssetDetailType::ResourceType &>(AssetDetailType::ReadAccess(m_assetDetail))->getAssetDurationMs();

            m_fileParser->parseDocument(document, playlistUrl.absoluteUri, label);

            // Update the BandwidthPolicy's tune time if it has been specifically set in EXT-X-START tag
            updateTargetTuningTime();

            // If the new manifest is invalid log an error and continue with the existing manifest until the next reload
            if (!m_fileParser->isValid()) {
                LOG_ERROR("Manifest reload failed because of an invalid file structure. Continuing with existing manifest");
                markManifestReloadAsModified(label);
            } else {
                unsigned long first = 0;
                unsigned long last = 0;

                // Get the segment range and compare to previous
                m_fileParser->getSegmentRange(first, last,label);
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                if(m_fileParser->getManifestType() == MANIFEST_M3U8) {
                    porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
                    if(manifest != m_manifestReloadDetails.end()) {
                        manifest->second.update(currentTime, SegmentRangePair(first, last),m_lastRange);
                        if(manifest->second.lastReloadModifiedSegmentRange) {
                            LOG_MILESTONE("Reloaded manifest: found new end " + porting::lexical_cast<porting::string>(last));
                        } else {
                            LOG_MILESTONE("Reloaded manifest: found same end " + porting::lexical_cast<porting::string>(last));
                        }
                        if ((last - first) + 1 < m_fileParser->getMaximumClientUsage()) {
                            LOG_MILESTONE("Reloaded manifest needed: not enough segments in server " + porting::lexical_cast<porting::string>(last-first));
                            if(isSubchannel) {
                                m_waitingForManifestChange = true;
                                m_chunkPreprocessor.setStreamSyncingRequired();
                            }
                        }
                    }

                } else
#endif      // Cunning non-HLS only code-path, if HLS support compiled in this is an else, otherwise always used but pointer file never calls reloadManifest so is for DASH only
                {
                    for(porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.begin(); manifest != m_manifestReloadDetails.end(); ++manifest) {
                        manifest->second.update(currentTime, SegmentRangePair(first, last),m_lastRange);
                        if(manifest->second.lastReloadModifiedSegmentRange) {
                            LOG_MILESTONE("Reloaded manifest: found new end " + porting::lexical_cast<porting::string>(last));
                        } else {
                            LOG_MILESTONE("Reloaded manifest: found same end " + porting::lexical_cast<porting::string>(last));
                        }
                    }

                }
                // Refresh my asset detail
                AssetDetailType::WriteAccess assetDetail(m_assetDetail);
                AssetDetailType::ResourceType & writeAssetDetailAsResourceType = static_cast<AssetDetailType::ResourceType &>(assetDetail);

                if (writeAssetDetailAsResourceType.get() != NULL){
                    porting::shared_ptr<SegmentCount> segmentCount;
                    porting::string *lastSegmentURL = NULL;

                    const porting::pair<MediaSequenceType, AssetTimeline::TimelinePositionMs> referencePoint =writeAssetDetailAsResourceType->getReferencePoint();
                    AssetDetail::NonTransientData nonTransientData;
                    writeAssetDetailAsResourceType->getNonTransientData(nonTransientData);
                    writeAssetDetailAsResourceType = m_fileParser->getAssetDetail(m_deliveryMode, m_enableVirtualLivePoint);
                    writeAssetDetailAsResourceType->restoreReferencePoint(referencePoint);
                    writeAssetDetailAsResourceType->restoreNonTransientData(nonTransientData);

                    if (isSubchannel){
                        segmentCount = m_segmentCount;
                        lastSegmentURL = &m_lastSegmentURL;
                    }
                    else { // this is ext media stream handing

                        // the the counter and last url from the manifest, if it is not a manifest
                        porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
                        if(manifest != m_manifestReloadDetails.end()) {
                            manifest->second.update(currentTime, SegmentRangePair(first, last),m_lastRange);

                            if(manifest->second.assetTimeline.get() == NULL) {
                                manifest->second.assetTimeline.reset(new AssetTimeline(m_fileParser->getSegmentLengthMs(label)));
                            }
                            m_fileParser->updateTimeline(label, *manifest->second.assetTimeline);

                            segmentCount = manifest->second.segmentCount;

                            lastSegmentURL = &manifest->second.lastSegmentUrl;
                            // if this is the first segment set the initial values for segment count
                            if (lastSegmentURL->empty()) {
                                (*segmentCount)= SegmentCount(first,last-first,last);
                                extMediaSetPosition(label, currentSegmentId, timeFromStartOfPlaylistToCurrentSegment, timeToNextSegment, *segmentCount);
                            }
                        } else {
                            LOG_ERROR("Could not find manifest for label " + label);
                        }
                    }
                    // Update our position within the new manifest
                    if ((segmentCount.get()) && (lastSegmentURL != NULL) && !(lastSegmentURL->empty())) {
                        unsigned long segmentBeforeReposition = segmentCount->getNextSegmentNumber();
                        if (m_fileParser->reposition(*lastSegmentURL, label, segmentCount)) {
                            if(segmentBeforeReposition < segmentCount->getNextSegmentNumber()) {
                                LOG_WARNING("Segment number skipped, enabling audio sync");
                                m_chunkPreprocessor.setStreamSyncingRequired();
                                // send a missing chunk to represent the lost segment(s)
                                if(isSubchannel) {
                                    // Initialise a new downloadable segment to associate with the missing segment
                                    porting::shared_ptr<SegmentParserBase> segmentParser(new TSSegmentParser(m_segmentParserPersistData, m_splitter.getSplitter()));
                                    m_currentSegment.reset(new DownloadableSegment(m_session,
                                        m_segmentCount,
                                        ByteRangeUri(make_pair(Uri("[Missing Segment]"),Uri("[Missing Segment]"))),
                                        "[Missing Segment]",
                                        segmentBeforeReposition,
                                        label,
                                        m_subChannel.getLabelledBitrateAsbps(),
                                        segmentParser,
                                        porting::shared_ptr<crypt::DecryptionKey>()));

                                    publishMissingVideoSegment(segmentBeforeReposition);
                                    // Flush any persistent data maintained by the segment parser
                                    m_segmentParserPersistData.reset();
                                }
                            }
                            LOG_MILESTONE("Reloaded manifest file and repositioned to segment number " + porting::lexical_cast<porting::string>(segmentCount->getNextSegmentNumber() - 1));
                        } else {
                            
                            // The reposition will fail if the last segment url is no longer present in the manifest.
                            // The most likely cause would be a user pausing for a long time and the host app not
                            // acting on the ReviewBufferExpiry callback. In that case our best course of action is to
                            // seek to the beginning of the asset.

                            if (!isPlayListDynamicallyUpdating()) {
                                LOG_ERROR("Manifest reload succeeded but we could not relocate segment URL " +
                                          *lastSegmentURL +
                                          " Seeking to beginning of asset.");
                                segmentCount->setPosition(0);
                                m_chunkPreprocessor.setStreamSyncingRequired();
                            } else {
                                if (isSubchannel) {
                                    porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
                                    if(manifest != m_manifestReloadDetails.end()) {
                                        if(m_lastManifestLoaded == static_cast<porting::string>(playlistUrl.absoluteUri) ) {
                                            if (manifest->second.lastReloadModifiedSegmentRange) {
                                                LOG_ERROR("Manifest reload succeeded but we could not locate segment number " +
                                                          porting::lexical_cast<porting::string>(segmentCount->getNextSegmentNumber()) +
                                                          " last segment URL " +
                                                          m_lastSegmentURL +
                                                          " Seeking to live point.");
                                                m_chunkPreprocessor.setStreamSyncingRequired();
                                            } else {
                                                LOG_MILESTONE("Manifest reload succeeded but contents have not changed, will retry");
                                            }
                                        } else {
                                            LOG_MILESTONE("Manifest reload succeeded but contents have not changed, will retry");
                                            m_chunkPreprocessor.setStreamSyncingRequired();
                                        }
                                        m_waitingForManifestChange = true;
                                    }
                                }
                            }
                        }
                    }
                }

            }
            // record url of manifest, so we can tell when we load it again
            if (isSubchannel) {
                m_lastManifestLoaded = playlistUrl.absoluteUri;

                DEPRECATED_ABR_ASSET_TYPE newAssetType = m_fileParser->getAssetType();
                DurationMs newAssetDuration = static_cast<const AssetDetailType::ResourceType &>(AssetDetailType::ReadAccess(m_assetDetail))->getAssetDurationMs();

                if (currentAssetType != newAssetType || currentAssetDuration != newAssetDuration) {
                    m_receiverCallback.handleAssetDetailChange(newAssetType, newAssetDuration, isTrickModesAvailable());
                }
            }
        }

    }
}

void BufferReceiver::checkUtcNavigationBounds() {

    porting::mutex::scoped_lock lock(m_utcNavigationEventBoundsMutex);
    // check the bounds of the UtcNavigationEvent with the ones
    // just read in the file.
    struct CheckBoundVisitor:IFileParserVisitor{
        CheckBoundVisitor(BufferReceiver& brx):self(brx){}
        virtual void visit(PointerFileParser& fileParser){
            // Not valid for PointerFile.
            self.m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }

    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser){
            //Not valid for Dash.
            self.m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
        }

    #endif
    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser){
            if (!(!self.m_utcNavigationEventBounds.m_start.isValid() &&
                  !self.m_utcNavigationEventBounds.m_end.isValid())){
                fileParser.getUtcSegmentRange(self.m_fileBounds.m_start,self.m_fileBounds.m_end);
                if ( !self.m_fileBounds.m_start.isValid()) {
                    self.m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
                    //
                    // clean all linked info??
                    //
                    self.m_utcNavigationEventBounds.m_end = UtcTimeInstant();
                    self.m_utcNavigationEventBounds.m_start = UtcTimeInstant();
                }else if (self.m_utcNavigationEventBounds.m_start < self.m_fileBounds.m_start){
                    self.m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_EVENT_EXPIRED);
                    //
                    // clean all linked info?? or is enough just clipping the seek ?..
                    //
                }else if (self.m_utcNavigationEventBounds.m_start > self.m_fileBounds.m_end){
                    self.m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
                    //
                    // clean all linked info??
                    //
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }
            }
        }
    #endif
       BufferReceiver& self;
    };
    CheckBoundVisitor v(*this);
    m_fileParser->accept(v);


}


const SubChannel& BufferReceiver::getSubChannel() {
    return m_subChannel;
}

porting::shared_ptr<FileParserBase> BufferReceiver::getFileParser(const porting::string &fileLocation, const porting::string &fileName,
                                                                unsigned long livePointGuardMs, const short ptsBurstAdaptationMs) {                                         
    
    return porting::shared_ptr<FileParserBase>(FileParserBase::factory(fileLocation, fileName, livePointGuardMs, ptsBurstAdaptationMs).release());

}

void BufferReceiver::makeBitrateDecision(const bool channelChanged, const bool abandonCurrentSegment) {

    // Send an abandon-current-segment chunk if required
    if (abandonCurrentSegment) {
        publishAbandonSegmentChunk();
    }

    // Make the bitrate decision
    porting::string previousSubchannel = m_subChannel.getLabelledBitrate();
    LOG_LOW("bufferLevel at decision time: " + porting::lexical_cast<porting::string>(m_bandwidthPolicy.getBufferDuration()));
    m_subChannel = m_bandwidthPolicy.getSubchannel(channelChanged, *m_segmentCount, m_targetInterRequestTime);

    // If the bitrate has changed, remove the old media playlist url from the m_contentDownloader::m_urlBuilder map.
    if (previousSubchannel != "" && previousSubchannel != m_subChannel.getLabelledBitrate()) {
        UriPair playlist = m_fileParser->getPlaylistUrl(previousSubchannel);
        // check this isn't the main pointer file url, only clear second-level redirections
        // Ptr and Dash MPD parsers return a pair with an empty relative Uri because they use the same Url for main and subchannel information
        // Clearing the main url should only occur on channel change
        if (!playlist.relativeUri.empty() && m_useLiveErrorHandling) {
            m_contentDownloader.clearRedirectionDetails(playlist.absoluteUri);
        }
        porting::map<porting::string, ManifestReloadDetails>::iterator prev_playlist = m_manifestReloadDetails.find(previousSubchannel);
        if(prev_playlist != m_manifestReloadDetails.end()) {
            m_lastRange = prev_playlist->second.lastRange;
        }
    }
}

void BufferReceiver::handleFinalPieceOfSegment(const DurationMs segmentDuration) {
    DurationMs chosenDuration = segmentDuration;
    DownloadableSegment::DurationAccuracy chosenAccuracy = DownloadableSegment::PrescribedDuration;
    //If the caller specified a duration then it will be accurate and should be used.
    //If not, estimate the duration.
    if (segmentDuration == DownloadableSegment::noAccurateSegmentDuration) {
        const BitsPerSecond actualBitrate = m_bandwidthPolicy.getContentBitrate(m_currentSegment->getLabelledBitrate());
        // If we dont have an accurate duration, then work out a good estimate, and use that.
        chosenDuration = m_bandwidthPolicy.calculateDurationMs(actualBitrate, m_currentSegment->getSize());
        chosenAccuracy = DownloadableSegment::EstimatedDuration;
    }
    m_currentSegment->setSegmentDurationMs(chosenDuration, chosenAccuracy);
    m_currentSegment->setIsAlreadyInBuffer(chosenDuration);
    m_bandwidthPolicy.addPendingBufferContent(chosenDuration);
    m_progressSinceStartMs += chosenDuration;

    if(m_currentSegment->isFirst()) {
        m_progressSinceStartMs = m_seekResponse.getAttainedSeekPosition();
    }
    m_currentSegment->setProgressSinceStartMs(m_progressSinceStartMs);
    
    if(m_currentSegment->isFirst()) {
        porting::mutex::scoped_lock lock(m_extMediaMutex);
        m_firstSegment = true;
    }

    if (isLastSegment() && !isPlayListDynamicallyUpdating()) {
        m_currentSegment->setIsLast();
        LOG_LOW("Segment " + toHexString(m_currentSegment->getSegmentId()) + " is the last in the pointer file.");
    }

    unsigned long observedBitrate = 0;

    if(m_currentSegment->getDownloadTime() > 0) {
        observedBitrate = (static_cast<legacy_iso13818_1::PCR::PCR_BASE_TYPE>(8000) * m_currentSegment->getSize() / m_currentSegment->getDownloadTime());
        m_bandwidthPolicy.setObservedTransferRate(observedBitrate, m_currentSegment->getDownloadTime(), &m_receiverCallback);
    }

    LOG_MILESTONE(
        m_lastSegmentURL + " " +
        porting::lexical_cast<porting::string>(m_currentSegment->getSize()) +
        " byte segment arrived in " +
        porting::lexical_cast<porting::string>(m_currentSegment->getDownloadTime()) +
        "ms, transfer bitrate is " + porting::lexical_cast<porting::string>(observedBitrate));

    m_noOfNotFoundRetries = 0;
    m_streamStatistics.setObservedBitrate(observedBitrate);
    m_streamStatistics.setLastSegmentBitrate(m_currentSegment->getLabelledBitrateAsBitsPerSecond());
    m_streamStatistics.adjustBufferLevel(static_cast<long>(m_currentSegment->getSize()));
}

void BufferReceiver::handlePublicationOfChunk(porting::shared_ptr<Chunk> chunk){

    // Now that we have some more data in the current segment we need to keep the index information up-to-date
    if (chunk->getChunkType() != Chunk::MISSING_VIDEO) {
        AssetDetailType::ReadAccess assetDetailReadAccess(m_assetDetail);
        m_currentSegment->readIndexes(true, 
            m_sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD);

        //For the final piece of the segment, update all the necessary info in the segment / chunk objects
        //ready for passing to the deliverer.
        if(chunk->getChunkType() == Chunk::SEGMENT_VIDEO_END) {
            handleFinalPieceOfSegment(
                static_cast<const AssetDetailType::ResourceType &>(assetDetailReadAccess).get()->getAccurateSegmentDurationMs(m_currentSegment->getSegmentId())
                );
        }
    }

    // Publish the chunk
    m_chunkPreprocessor.acceptChunk(chunk);
    // Invalidate MISSING chunk blocker since we have moved on to a new chunk
    m_lastMissingChunk = SegmentCount::LAST_SEGMENT_NOT_SET;
}

porting::shared_ptr<DownloadableSegment> BufferReceiver::getCurrentSegment() {
    return m_currentSegment;
}

unsigned int BufferReceiver::getBitrateMultiplier() {
    return m_bitrateMultiplier;
}

bool BufferReceiver::ensureUsableSubchannel(porting::shared_ptr<crypt::DecryptionKey> &decryptionKey) {
    bool ok = false;
    while (!ok && m_bandwidthPolicy.onValidSubchannel()){
        //check subchannel use condition matches uri
        if (m_subChannel.shouldOnlyUseIfLocal()){
            int localThreshold = 0;
            const int contentProximity = m_receiverCallback.checkUrlProximity(m_lastSegmentURL.c_str(), &localThreshold);
            if(contentProximity > localThreshold) {
                //remove subchannel from list,
                //call getSubchannel again,
                //call generateUri again
                m_bandwidthPolicy.removeSubchannel(m_subChannel.getLabelledBitrate());
                m_subChannel = m_bandwidthPolicy.getSubchannel(false, *m_segmentCount, m_targetInterRequestTime);
                const unsigned long nextSegmentNumber = m_segmentCount->getNextSegmentNumber();
                porting::string manifestUri;
                ByteRangeUri nextSegmentUriDetails = m_fileParser->generateURI(m_channelPath, m_subChannel.getLabelledBitrate(), nextSegmentNumber, decryptionKey, manifestUri);
                UriPair segmentUri = nextSegmentUriDetails.getUri();
                m_lastSegmentURL = segmentUri.absoluteUri;

            } else {
                ok = true;
            }
        }else {
            ok = true;
        }

    }
    return ok && m_bandwidthPolicy.onValidSubchannel();
}

unsigned int BufferReceiver::getLivePointSegmentIndex() {

    unsigned long first = 0;
    unsigned long last = 0;
    m_fileParser->getSegmentRange(first, last,m_subChannel.getLabelledBitrate());

    unsigned int livePointSegmentIndex = last - m_fileParser->getTuneDistanceFromLive() + 1;

    if ((static_cast<long>(livePointSegmentIndex) - static_cast<long>(first)) < 0) {
        livePointSegmentIndex = first;
    }

    return livePointSegmentIndex;
}

void BufferReceiver::handleNonSatisfiedSeekRequest() {
    // Consider any pending seek requests complete, since we can't tune to the given URI.
    if (!m_seekRequestComplete) {
        // Build up a seek response to indicate that we are at exactly the same position we
        // were at before the seek was called - we can't go anywhere else as we don't have a pointer
        // file to read...
        unsigned long currentSegmentId = 0;
        legacy_iso13818_1::PCR firstPcrInSegment;
        m_streamStatistics.getCurrentPlaybackPosition(currentSegmentId, firstPcrInSegment);

        bool atVirtualLivePoint = false;
        {
            AssetDetailType::WriteAccess assetDetail(m_assetDetail);
            AssetDetail::NonTransientData nonTransientData;
            if (static_cast<AssetDetailType::ResourceType &>(assetDetail).get()) {
                static_cast<AssetDetailType::ResourceType &>(assetDetail)->getNonTransientData(nonTransientData);
                atVirtualLivePoint = nonTransientData.m_isAtVirtualLivePoint;
            }
        }

        long requestPosition = getCurrentPosition(DEPRECATED_ABR_POSITION_START_POINT, PROCESS_IF_SEEKING);

        LOG_MILESTONE("SEEK REQUEST: " + porting::lexical_cast<porting::string>(requestPosition));

        m_seekResponse = SeekResponse(requestPosition,
                                        DEPRECATED_ABR_SEEK_NOT_CLIPPED,
                                        currentSegmentId,
                                        atVirtualLivePoint);

        // Need to lock the seek complete mutex before callling handleSeekResponse()
        // as the seek conditional will be notified in that method.
        porting::mutex::scoped_lock seekLock(m_seekCompleteMutex);
        handleSeekResponse();
    }
}

BufferReceiver::ManifestReloadDetails::ManifestReloadDetails() : 
    segmentCount(new SegmentCount(0, LIVE_MAX_CHUNK_USAGE, SegmentCount::LAST_SEGMENT_NOT_SET)) {
// default values for primitive type members is already given

}

void BufferReceiver::ManifestReloadDetails::update(AbsoluteTimeValue reloadTime, SegmentRangePair currentRange, SegmentRangePair prevRange) {
    lastReloadTime = reloadTime;
    if(lastRange != currentRange) {
        lastRange = currentRange;
        lastModifiedReloadTime = reloadTime;
        // only mark as modified if the segment range has change not in the previous read for this subchannel but just the previous segment range.
        lastReloadModifiedSegmentRange = (lastRange != prevRange);
    } else {
        lastReloadModifiedSegmentRange = false;
    }
}

bool BufferReceiver::isReloadNeeded(AbsoluteTimeValue currentTime, const porting::string& channelPath, const porting::string& labelledBitrate, bool allowUpdateNextReloadFactor) {

    // default, no file parser, reload unavailable
    bool reload = false;

    if(m_fileParser.get() && m_fileParser->getManifestType() != MANIFEST_PTR) {
        unsigned long first = 0;
        unsigned long last = 0;
        // Get the segment range and compare to previous
        m_fileParser->getSegmentRange(first, last, m_subChannel.getLabelledBitrate());

        if ((last - first) + 1 < m_fileParser->getMaximumClientUsage()) {
            reload = true;
        } else {
            porting::map<porting::string, ManifestReloadDetails>::const_iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
            if(manifest != m_manifestReloadDetails.end()) {
                porting::shared_ptr<SegmentCount> segmentCount = m_segmentCount;
                if (!manifest->second.isSubChannel)
                {
                    segmentCount = manifest->second.segmentCount;
                }
                porting::shared_ptr<crypt::DecryptionKey> dk;
                porting::string manifestUri;

                ByteRangeUri nextSegmentUriDetails = m_fileParser->generateURI(channelPath, labelledBitrate, segmentCount->getNextSegmentNumber(), dk, manifestUri);
                UriPair nextUri = nextSegmentUriDetails.getUri();
                // Dont bother reloading if we already have everything required for the next Url, unless we
                // are in pause... then we should reload so we know when the review buffer is expiring.
                if (nextUri.absoluteUri.empty() || m_deliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {

                    const ManifestReloadDetails& reloadDetails = manifest->second;
                    //
                    // This visitor is used to control the reload behavior on a per ABR protocol basis.
                    // each protocol (file type) has its own isReloadRequired, this visitor is used for
                    // calling  isReloadRequired in the current file with the proper args
                    //
                    struct IsReloadRequired: IFileParserVisitor {
                        IsReloadRequired(BufferReceiver& brx,
                                         AbsoluteTimeValue& _currentTime,
                                         const porting::string& _labelledBitrate,
                                         const ManifestReloadDetails& _reloadDetails,
                                         const bool& _allowUpdateNextReloadFactor,
                                         const bool& _sameLastManifestLoaded):
                            self(brx),m_currentTime(_currentTime),m_labelledBitrate(_labelledBitrate),
                            m_reloadDetails(_reloadDetails),m_allowUpdateNextReloadFactor(_allowUpdateNextReloadFactor),
                            m_sameLastManifestLoaded(_sameLastManifestLoaded){}
                        virtual void visit(PointerFileParser& fileParser){
                            // call PointerFileParser, no context needed
                            // Reload is NOT required for PointerFile
                            m_reload = fileParser.isReloadRequired();
                        }
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
                        virtual void visit(dash::DashFileParser& fileParser){
                            // call  DashFileParser,
                            // context needed, current time and las time that the files has been reloaded
                            dash::DashFileParser::ReloadContext context = {
                                m_currentTime,
                                m_reloadDetails.lastReloadTime,
                            };
                            m_reload = fileParser.isReloadRequired(context);
                        }
#endif
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
                        virtual void visit(m3u8::M3u8FileParser& fileParser){
                            // call for m3u8 behaviour
                            // Context: curent time
                            //          last time the manifest was reloaded
                            //          if the manifest has changed in the last reload
                            //          the bitrate we are using
                            //          the last segmetId that has been downloaded
                            //          if this call will has permision to change UpdateNextReloadFactor
                            m3u8::M3u8FileParser::ReloadContext context = {
                                m_currentTime,
                                m_reloadDetails.lastReloadTime,
                                m_reloadDetails.lastReloadModifiedSegmentRange,
                                m_labelledBitrate,
                                self.m_currentSegment->getSegmentId(),
                                m_allowUpdateNextReloadFactor,
                                (Label::hasBitrate(m_labelledBitrate)?self.m_bandwidthPolicy.getBufferDuration():porting::numeric_limits<int>::max())
                            };
                            // if we have change the subchannel, and we cannot find the segment, then reload the playlist.
                            if(Label::hasBitrate(m_labelledBitrate) && !m_sameLastManifestLoaded) {
                                m_reload = true;
                            } else {
                                m_reload = fileParser.isReloadRequired(context);
                            }
                        }
#endif
                        BufferReceiver& self;
                        const AbsoluteTimeValue& m_currentTime;
                        const porting::string& m_labelledBitrate;
                        const ManifestReloadDetails& m_reloadDetails;
                        const bool& m_allowUpdateNextReloadFactor;
                        Primitive<bool,false> m_reload;
                        bool m_sameLastManifestLoaded;
                    };

                    // figure out if it is time for reloading.
                    IsReloadRequired reloadRequired(*this,currentTime,labelledBitrate,reloadDetails,allowUpdateNextReloadFactor,
                                                    (m_lastManifestLoaded == manifestUri));
                    m_fileParser->accept(reloadRequired);
                    reload = reloadRequired.m_reload;
                    if (!reload) {
                        //
                        //if we decide not reload, then make a bitrate decision to know if the subchannel is still valid.
                        //
                        makeBitrateDecision(false,false);
                    }
                }
            }
        }
    }
    return reload;
}

bool BufferReceiver::lastReloadModifiedSegmentRange(const porting::string& labelledBitrate) const {
    porting::map<porting::string, ManifestReloadDetails>::const_iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
    if(manifest != m_manifestReloadDetails.end()) {
        return manifest->second.lastReloadModifiedSegmentRange;
    } else {
        return false;
    }
}

void BufferReceiver::markManifestReloadAsModified(const porting::string& labelledBitrate) {
    porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
    if(manifest != m_manifestReloadDetails.end()) {
        LOG_MILESTONE("Reseting manifest segment reload: " + labelledBitrate);
        manifest->second.lastModifiedReloadTime = 0;
        manifest->second.lastReloadModifiedSegmentRange = false;
    }
}

void BufferReceiver::updateManifestReloadDetailsFromSubChannels(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& details) {

    invalidateManifestReloadDetailsMap(true);

    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::const_iterator iter = details.begin();
    for( ; iter != details.end(); ++iter){
        porting::string labeledBitrate = Label::fromBitrate(iter->_bitrate);
        ManifestReloadDetails &manifest = addNewManifestReloadDetails(labeledBitrate);
        manifest.isSubChannel = true;
    }

    cleanupManifestReloadDetailsMap();
}

void BufferReceiver::invalidateManifestReloadDetailsMap(bool subChannel) {
    porting::map<porting::string, ManifestReloadDetails>::iterator manifestIter = m_manifestReloadDetails.begin();
    for(; manifestIter != m_manifestReloadDetails.end(); ++manifestIter) {
        if (manifestIter->second.isSubChannel == subChannel)
        {
            manifestIter->second.valid = false;
        }
    }
}

void BufferReceiver::cleanupManifestReloadDetailsMap() {
    porting::map<porting::string, ManifestReloadDetails>::iterator manifestIter = m_manifestReloadDetails.begin();

    while (manifestIter != m_manifestReloadDetails.end()) {
        if (!manifestIter->second.valid)  {
            m_manifestReloadDetails.eraseBadly(manifestIter);
            manifestIter = m_manifestReloadDetails.begin();
        } else {
            ++manifestIter;
        }
    }

}

void BufferReceiver::updateManifestReloadDetailsFromExtMedia(const porting::vector<ExtMediaStreamData>& details) {
    invalidateManifestReloadDetailsMap(false);

    porting::vector<ExtMediaStreamData>::const_iterator extMediaIter = details.begin();
    for( ; extMediaIter != details.end(); ++extMediaIter){
        porting::string label = extMediaIter->getLabel();
        ManifestReloadDetails &manifest = addNewManifestReloadDetails(label);
        manifest.isSubChannel = false;
    }

    cleanupManifestReloadDetailsMap();
}

BufferReceiver::ManifestReloadDetails & BufferReceiver::addNewManifestReloadDetails(const porting::string & label) {
    porting::map<porting::string, ManifestReloadDetails>::iterator manifestIter;

    manifestIter = m_manifestReloadDetails.find(label);
   if(manifestIter == m_manifestReloadDetails.end()) {
        m_manifestReloadDetails.insert(porting::make_pair(label, ManifestReloadDetails()));
        manifestIter = m_manifestReloadDetails.find(label);   
   }
   manifestIter->second.valid = true;
   return manifestIter->second;
}


bool BufferReceiver::returnDashInitSegment(
             const porting::string &initSegmentURI,
             const porting::string &manifestURI,
             porting::shared_ptr<porting::vector<char> > &initSegment)
{
    bool retVal = true;

    if (initSegmentURI.empty()) {
        LOG_MESSAGE("[Init Segment] initSegmentURL empty ");
        /**
         * This initSegmentURI is empty.  This isn't necessarily a problem as
         *  this session may not *need* initialization segments.  We can't tell
         *  if this is a real issue from this level, so we'll LOG a message just
         *  to note the event and move on.
         */
    } else {
        //update initsegment cache, remove expired ones
        unsigned long cutofftime = static_cast<unsigned long>(m_systemCounter.get(true));
        m_dashInitSegment.update(cutofftime);
        if (!m_dashInitSegment.retrieve(initSegmentURI, initSegment)) {
            LOG_MESSAGE("[Init Segment] initSegmentURL: " + initSegmentURI.c_str());

            /* Set the shared_ptr to this initSegment vector to an empty state.
             *
             * NOTE that this relies on a side effect of retrieve which is to
             * guarentee that initSegment is basically NULL/empty
             */
            porting::string activeUri; // ignore this result: we're only interested in active sub channels for stream statistics

            initSegment.reset(new (porting::vector<char>));
            DEPRECATED_ABR_DOWNLOAD_STATUS bdResult = m_contentDownloader.readDocument(initSegmentURI, "", manifestURI, *initSegment, activeUri);
            if (bdResult == DEPRECATED_ABR_DOWNLOAD_REDIRECTED) {
                LOG_ERROR("BufferReceiver::returnDashInitSegment - playback halted because of an infinite redirection loop");
                waitOnChannelChange(true /* User may resume playback by seeking somewhere within the asset */);
                retVal = false;
                initSegment.reset();
            } else if (bdResult == DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY) {
                m_needRefreshUrlBuilder = true;
                retVal = false;
                initSegment.reset();
            } else {
                const DEPRECATED_ABR_STATUS docReadStatus = makeEnumFromHttpCode(bdResult);
                if (docReadStatus != DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
                    LOG_MESSAGE("[Init Segment] download Init file failed.");
                    /* If downloading failed here, we should not go ahead and
                    * download the segment, since the segment is useless without
                    * the Initsegment. Return error and let other code handle this
                    *
                    * We may need to mark the channel invalid?
                    */

                    /* Make sure we obliterate the empty/broken shared vector */
                    initSegment.reset();
                    retVal = false;

                } else {
                    DashInitSegment::DashInitSegmentEntry initSegmentEntry;
                    initSegmentEntry.labelledBitrate = m_subChannel.getLabelledBitrate();
                    initSegmentEntry.expireTime = (m_systemCounter.get(true) +
                        DASH_INIT_SEGMENT_CACHE_TIME);
                    initSegmentEntry.initSegment = initSegment;
                    LOG_MESSAGE("[Init Segment] download init file success, cache it, bytes " +
                        porting::lexical_cast<porting::string>(
                        (initSegmentEntry.initSegment)->size()));
                    m_dashInitSegment.cache(initSegmentURI,initSegmentEntry);
                    LOG_MESSAGE("[Init Segment] number entries " +
                        porting::lexical_cast<porting::string>(m_dashInitSegment.count()));
                }
            }
        }
    }

    return retVal;
}


void BufferReceiver::setSeekBounds(const UtcTimeInstant begin, const UtcTimeInstant end){

    porting::mutex::scoped_lock lock(m_utcNavigationEventBoundsMutex);
    if  (!m_isStopped){
        LOG_ERROR("SeekBounds can not be set if the receiver is not stoped.")
        m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
    }else{
        UtcTimeInstant b = begin;
        UtcTimeInstant e = end;
        if (b> e){
            m_receiverCallback.handleStatusNotification(DEPRECATED_ABR_STATUS_EVENT_EXPIRED);
            b = UtcTimeInstant();
            e = b;
        }
        m_utcNavigationEventBounds.m_start = b;
        m_utcNavigationEventBounds.m_end = e;
        if (!b.isValid() && !e.isValid()){
            // clean any information linked to the previous event
            ;
            LOG_MILESTONE("Invalidating Event Navigation Bounds. No bounds are set.")
        } else {
            LOG_MILESTONE("Setting Event Navigation Bounds start: " + b.toString() + "   end : " + e.toString())
        }
    }
}


void BufferReceiver::seekToDate(const UtcTimeInstant seekTime){
    porting::mutex::scoped_lock channelChangeLock(m_channelChangeMutex);
    porting::mutex::scoped_lock seekCompleteLock(m_seekCompleteMutex);
    m_seekPosition.reset(new SeekRequest::UtcInstantSeekPosition(seekTime,m_utcNavigationEventBounds.m_start,m_utcNavigationEventBounds.m_end));
    m_seekMode = DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START;
    m_seekRequestComplete = false;
    //m_seekShouldFlush = sendFlush;

    // If the receiver is blocked waiting for a channel change then, we must wake it
    // up incase it can be interrupted by a seek request.
    m_channelChangeCondition.notify_one();

    m_segmentCount->interruptWait();
    m_contentDownloader.abortSegmentDownload();
    m_extMediaFirstSegmentCondition.notify_all();
}

int BufferReceiver::registerUtcNotification(const UtcTimeInstant notificationTime, DEPRECATED_ABR_USER_DATA opaqueData ) {
    return 0;
}

void BufferReceiver::unregisterUtcNotification(const int notificationHandle) {

}

bool BufferReceiver::isPlayListDynamicallyUpdating() {
    //
    // this visitor is used to know if we need to reload the manifest or not
    // is done per ABR protocol basis.
    // for DashFileParser or PointerFileParser is enough that the asset is marked as live
    // for m3u8 we need to know if it is marked as isDynamicallyUpdating
    //
    struct IsDynamicallyUpdating: IFileParserVisitor {
        IsDynamicallyUpdating(BufferReceiver& brx):
            self(brx){}
        virtual void visit(PointerFileParser& fileParser){
            m_isDynamicallyUpdating = self.m_useLiveErrorHandling;
        }
    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser){
            m_isDynamicallyUpdating = self.m_useLiveErrorHandling;
        }
    #endif
    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser){
            m_isDynamicallyUpdating = fileParser.isDynamicallyUpdating();
        }
    #endif
       BufferReceiver& self;
       Primitive<bool,false> m_isDynamicallyUpdating;
    };
    IsDynamicallyUpdating op(*this);
    m_fileParser->accept(op);
    return op.m_isDynamicallyUpdating;
}

bool BufferReceiver::isLastSegment() {

    //
    // it will be last segment if type is not HLS and segmentCount says that it is last segment
    // or if it is HLS, then the current segment is >= than the last in the loaded manifest
    //
    struct IsLastSegment: IFileParserVisitor {
        IsLastSegment(BufferReceiver& brx):
            self(brx),m_isLastSegment(brx.m_segmentCount->isLastSegment()){}
        virtual void visit(PointerFileParser& fileParser){
        }

    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser){
        }

    #endif
    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser){
            if (fileParser.getAssetType() == DEPRECATED_ABR_ASSET_TYPE_VOD) {
                porting::map<porting::string, ManifestReloadDetails>::iterator manifest = self.m_manifestReloadDetails.find(self.m_subChannel.getLabelledBitrate());
                if(manifest != self.m_manifestReloadDetails.end()) {
                    m_isLastSegment = self.m_currentSegment->getSegmentId() >= manifest->second.lastRange.second;
                }
            }
        }
    #endif
       BufferReceiver& self;
       Primitive<bool,false> m_isLastSegment;
    };
    IsLastSegment op(*this);
    m_fileParser->accept(op);
    return op.m_isLastSegment;

}

void BufferReceiver::passAvailableStreams() {
    // Check if we have the correct callback to support this feature
    if(m_supportMultipleStreamDownloads) {
        porting::vector<ExtMediaStreamData> streamInfo;
        m_fileParser->populateStreamDetails(streamInfo);
        m_chunkPreprocessor.acceptStreamDetails(streamInfo);
    }
}

bool BufferReceiver::downloadExtMediaSegment(const uint16_t streamId,
                                             const DEPRECATED_ABR_STREAM_TYPE streamType,
                                             const porting::string& typeStr,
                                             const porting::string& channelPath,
                                             const porting::string& label,
                                             ManifestReloadDetails& manifestDetails,
                                             porting::shared_ptr<Chunk>& chunk,
                                             unsigned long& segmentNumber) {
    bool stopDownload = false;
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    porting::string manifestUri;
    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
    porting::shared_ptr<porting::vector<char> > initSeg;
    SegmentParserPersistContainer segmentParserPersistData;

    /// download an external media segment
    segmentNumber = manifestDetails.segmentCount->getNextSegmentNumber();
    ByteRangeUri nextSegmentUriDetails = m_fileParser->generateURI(channelPath, label, segmentNumber, decryptionKey, manifestUri);
    UriPair nextSegmentUri = nextSegmentUriDetails.getUri();
    const porting::string& absoluteUri = nextSegmentUri.absoluteUri;
    if (!absoluteUri.empty()) {
        if(absoluteUri == manifestDetails.lastSegmentUrl) {
            LOG_MESSAGE("Already downloaded " + absoluteUri + " skipping");
            manifestDetails.segmentCount->incrementNext();
            // only count this download as half a segment since we didn't really downlaod anything
            manifestDetails.playbackPosition -= manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber)/2;
        } else {
            LOG_MESSAGE("Attempting to download " + absoluteUri +
                " segment " + porting::lexical_cast<porting::string>(segmentNumber) );

            Chunk::ChunkType type;
            SEGMENT_PAYLOAD_TYPE segmentType;
            if (streamType == DEPRECATED_ABR_STREAM_AUDIO) {
                type = Chunk::SEGMENT_AUDIO;
                segmentType = AUDIO_PAYLOAD;
            } else {
                type = Chunk::SEGMENT_SUBTITLE;
                segmentType = SUBTITLE_TEXT;
            }

            // Get a subtitle segment parser
            // todo the parser should support also audio and e have to check the type here.
            porting::shared_ptr<SegmentParserBase> segmentParser = 
                SegmentParserBase::factory(
                    segmentType, 
                    initSeg, 
                    segmentParserPersistData, 
                    m_splitter.getSplitter(),
                    m_ID3HeaderStripped);

            // Initialise a new downloadable segment to download the actual content:
            porting::shared_ptr<DownloadableSegment> segment;
            segment.reset(new DownloadableSegment(m_session,
                manifestDetails.segmentCount,
                nextSegmentUriDetails,
                manifestUri,
                segmentNumber,
                label,
                0,
                segmentParser,
                decryptionKey,
                streamId
                ));

            const DurationMs segmentDuration = manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber);
            segment->setSegmentDurationMs(
                segmentDuration, 
                DownloadableSegment::PrescribedDuration);

            // Do the download
            porting::vector<char> document;
            const int timeout = getDownloadTimeout(segmentDuration, streamType);
            porting::string activeUri; // ignore the active uri for the stream statistics here, we're only interested in active sub channels for HLS right now
            ElapsedSystemTimer timer(m_systemCounter);

            const DEPRECATED_ABR_DOWNLOAD_STATUS downloadStatus = m_contentDownloader.readDocument(nextSegmentUri.absoluteUri, nextSegmentUri.relativeUri, manifestUri, document, activeUri, timeout);
#ifdef ABR_ENABLE_LOGGING
            const DurationMs downloadTime = timer.elapsed();
#endif
            switch(downloadStatus)
            {
            case DEPRECATED_ABR_DOWNLOAD_URL_NOT_READY:
                { 
                    LOG_ERROR("Could not load " + absoluteUri + " read Document returned ABR_DOWNLOAD_URL_NOT_READY"  );
                    m_needRefreshUrlBuilder = true;
                    stopDownload = true;
                }
                break;
            case DEPRECATED_ABR_DOWNLOAD_REDIRECTED:
            case DEPRECATED_ABR_DOWNLOAD_CANCELLED:
                {
                    LOG_ERROR("Could not load " + absoluteUri + " read Document returned " + porting::lexical_cast<porting::string>(downloadStatus));
                    // skip over this failure, pretend it worked
                    m_chunkPreprocessor.saveNotDownloadedChunk(label, segmentNumber);
                    manifestDetails.segmentCount->incrementNext();
                    manifestDetails.playbackPosition -= manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber);
                }
                break;
            default:
                {
                    if (segmentType == AUDIO_PAYLOAD) {
                        // create a missing audio chunk as the default outcome from attemting to download audio
                        chunk.reset(new Chunk(segment,
                            Chunk::MISSING_AUDIO, 
                            (m_sessionType.isPlaybackSession() ? Chunk::REQUIRES_PACING : Chunk::DOWNLOAD_ONLY)
                            ));
                    }

                    const DEPRECATED_ABR_STATUS docReadStatus = makeEnumFromHttpCode(downloadStatus);
                    if (docReadStatus != DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
                        LOG_ERROR("Could not load " + absoluteUri + 
                            " ABR_STATUS = " + porting::lexical_cast<porting::string>(docReadStatus));
                        // skip over this failure, pretend it worked
                        m_chunkPreprocessor.saveNotDownloadedChunk(label, segmentNumber);
                        manifestDetails.segmentCount->incrementNext();
                        manifestDetails.playbackPosition -= manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber);
                    } else if(document.empty()) { // empty file?
                        LOG_ERROR("Could not load " + absoluteUri + " - no content downloaded");
                        // skip over this failure, pretend it worked
                        m_chunkPreprocessor.saveNotDownloadedChunk(label, segmentNumber);
                        manifestDetails.segmentCount->incrementNext();
                        manifestDetails.playbackPosition -= manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber);
                    } else { // download is Ok
                        if(segmentType == SUBTITLE_TEXT) {
                            // Ensure the document is null terminated.
                            if (document.back() != 0) {
                                document.push_back(0);
                            }
                        }
                        segment->setSubtitleBuffer(document);

                        LOG_MESSAGE("Downloaded" + typeStr + absoluteUri +
                            " size " + porting::lexical_cast<porting::string>(document.size()) +
                            " took " + porting::lexical_cast<porting::string>(downloadTime) + "ms");

                        bool isEOF = (manifestDetails.segmentCount->isLastSegment() && !m_useLiveErrorHandling);

                        // calculate position since start of playlist, correct for VOD, but not for live (track in manifest object?)
                        DurationMs timeUntilStartOfSegment = 0;
                        m_fileParser->getTimeUntilSegment(label, segmentNumber, timeUntilStartOfSegment);
                        segment->setProgressSinceStartMs(timeUntilStartOfSegment);

                        // generate a Chunk for this external media data to pass to chunk preprocessor
                        chunk.reset(new Chunk(segment,
                            type, 
                            (m_sessionType.isPlaybackSession() ? Chunk::REQUIRES_PACING : Chunk::DOWNLOAD_ONLY)
                            ));

                        manifestDetails.playbackPosition -= manifestDetails.assetTimeline->getMediaSequenceDurationMs(segmentNumber);
                        manifestDetails.lastSegmentUrl = nextSegmentUri.absoluteUri;
                        manifestDetails.segmentCount->incrementNext();

                        if (isEOF) {
                            stopDownload = true;
                        }
                    }
                }
                break;
            }
        }
    } else {
        if (m_fileParser->getAssetType() == DEPRECATED_ABR_ASSET_TYPE_VOD && segmentNumber >= manifestDetails.lastRange.second) {
            manifestDetails.reachedEnd = true;
            LOG_MESSAGE("Reached end of " + label + " segment " + porting::lexical_cast<porting::string>(segmentNumber) + " does not exist" );
        } else {
            LOG_MESSAGE("Skipping next download from " + label + " segment " + porting::lexical_cast<porting::string>(segmentNumber) + " is not available" );
        }
        stopDownload = true;
    }
#endif
    return stopDownload;
}

bool BufferReceiver::handleExtMediaSegmentsDownload(const porting::string& channelPath, const porting::string &parentPlaylist)
{
    bool extMediaDownloaded = false; // flag to indicate an external media download occurred

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    porting::list<porting::shared_ptr<Chunk> > availableChunks;
    // if we are in the middle of a seek request, do not download the external media.
    if (m_seekRequestComplete) {
        porting::mutex::scoped_lock lock(m_extMediaMutex);

        // reload playlists
        porting::vector<ExtMediaStreamData>::iterator iter = m_extMediaStreams.begin();
        for (;iter != m_extMediaStreams.end(); iter++) {
            if (iter->isSelected()) {
                const porting::string &label = iter->getLabel();
                bool needsReload = isReloadNeeded(m_systemCounter.get(), channelPath, label, false);
                
                if(!needsReload) {
                    // check if we have an asset timeline, if not then we need to reload
                    porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
                    if(manifest != m_manifestReloadDetails.end()) {
                        if(manifest->second.assetTimeline.get() == NULL) {
                            needsReload = true;
                        }
                    }
                }

                if (needsReload) {
                    reloadManifest(iter->getUri(), channelPath, parentPlaylist, label);
                }
            }
        }

        bool reachedEnd = true;
        // check if any selected external media is behind the video and download segments until it catches up
        iter = m_extMediaStreams.begin();
        for (;iter != m_extMediaStreams.end(); iter++) {
            if (iter->isSelected()) {
                const porting::string &label = iter->getLabel();
                // Get the next segment number for download and the corresponding segment url
                porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
                if(manifest != m_manifestReloadDetails.end() && (manifest->second.assetTimeline.get() != NULL) && !manifest->second.reachedEnd) {
                    const porting::string AudioTypeLog = " audio ";
                    const porting::string SubtitleTypeLog = " subtitle ";
                    const porting::string& typeStr = (iter->getStreamType() == DEPRECATED_ABR_STREAM_AUDIO) ? AudioTypeLog : SubtitleTypeLog;
                    ManifestReloadDetails& manifestDetails = manifest->second;
                    
                    reachedEnd = false;

                    if(m_lastVideoPTS.isValid() && manifestDetails.lastPTS.isValid()) {
                        const legacy_iso13818_1::PCR deltaPTS = (m_lastVideoPTS - manifestDetails.lastPTS);
                        LOG_MESSAGE("PTS position: " + porting::lexical_cast<porting::string>(deltaPTS.toMilliseconds()) + "ms, playlist position: " + porting::lexical_cast<porting::string>(manifestDetails.playbackPosition) + "ms");
                        if(deltaPTS.toMilliseconds() >= 0 && manifestDetails.playbackPosition < 0) {
                            // delivered PTS values indicate we are not keeping up with the video
                            // playback position must be wrong
                            manifestDetails.playbackPosition = 0;
                            manifestDetails.lastPTS.invalidate();
                        }
                    }

                    // check if delivery queue is getting low and try to catch up, if we are not already too far ahead of the video
                    const bool bufferLow = m_deliveryQueue.getAudioBufferLow();
                    if(manifestDetails.playbackPosition >= 0) {
                        LOG_MESSAGE("Video ahead of" + typeStr + label + " by " + porting::lexical_cast<porting::string>(manifestDetails.playbackPosition) + "ms, acquiring more" + typeStr);
                    } else if(bufferLow) {
                        LOG_WARNING("Video behind" + typeStr + label + " by " + porting::lexical_cast<porting::string>(-manifestDetails.playbackPosition) + "ms, but audio buffer low, likely to lose audio");
                    } else {
                        LOG_MESSAGE("Video behind" + typeStr + label + " by " + porting::lexical_cast<porting::string>(-manifestDetails.playbackPosition) + "ms");
                    }

                    bool stopDownload = false;
                    while ((manifest->second.playbackPosition >= 0) && !stopDownload) {
                        porting::shared_ptr<Chunk> downloadedChunk;
                        unsigned long segmentNumber;

                        stopDownload = downloadExtMediaSegment(iter->getId(), iter->getStreamType(), typeStr, channelPath, label, manifestDetails, downloadedChunk, segmentNumber);
                        extMediaDownloaded = true;

                        if(downloadedChunk.get() != NULL) {
                            availableChunks.push_back(downloadedChunk);
                            manifestDetails.lastPTS.invalidate();
                        }
                    }
                }
            } 
        }
        if(reachedEnd) {
            LOG_MESSAGE("No more ext media downloads needed");
            m_isExtMediaDownloadEnabled = false;
        }
    }
    // call acceptChunk outside of lock
    while(!availableChunks.empty()) {
        m_chunkPreprocessor.acceptChunk(availableChunks.front());
        availableChunks.pop_front();
    }
#endif

    return extMediaDownloaded;
}

void BufferReceiver::passSelectedStreams(porting::vector<ExtMediaStreamData>& extMediaData) {
    // Do something with the streams returned from the preprocessor thread.
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    bool wasSubtitleEnabled = m_isExtMediaDownloadEnabled;
    m_isExtMediaDownloadEnabled = false;
    //m_extMediaStreams.clear();
    porting::vector<ExtMediaStreamData> oldStreams;
    oldStreams.swap(m_extMediaStreams);

    if (!extMediaData.empty())
    {
        porting::vector<ExtMediaStreamData>::const_iterator iter  = extMediaData.begin();
        for (; iter != extMediaData.end() ; iter++)
        { 
            // put the ext media data in the list for download. If there is no uri we do not need to download anything.
            if (iter->isSelected() && !(iter->getUri().relativeUri.empty()))
            {
                m_extMediaStreams.push_back((*iter));
            }
            const porting::string label = iter->getLabel();
            markManifestReloadAsModified(label);
        }
    }

    // create manifest reload details for the new ext media streams
    updateManifestReloadDetailsFromExtMedia(m_extMediaStreams);

    if(!m_extMediaStreams.empty()) {
        if(!wasSubtitleEnabled) {
            LOG_MESSAGE("Enabling subtitle download" );
        }

        m_isExtMediaDownloadEnabled = true;
        m_segmentCount->interruptWait(); // wake up blocked thread to start downloading streams
        m_sleeper.interrupt();
    } else {
        if(wasSubtitleEnabled) {
            LOG_MESSAGE("Disabling subtitle download" );
        }
    }
    m_extMediaFirstSegmentCondition.notify_all();
    m_firstSegment = false;
}

void BufferReceiver::extMediaSetPosition(const porting::string& label, unsigned long currentVideoSegmentId, DurationMs videoPositionFromStartOfPlaylist, DurationMs alreadyDownloadedVideoDuration, SegmentCount& segmentCount) {
    LOG_MILESTONE("Starting " + (Label::hasSubtitles(label) ? "subtitles" : "audio") + " from video position " + porting::lexical_cast<porting::string>(currentVideoSegmentId) + " offset " +
        porting::lexical_cast<porting::string>(videoPositionFromStartOfPlaylist) + "ms from start");
    // find subtitle chunk for current video chunk
    unsigned long targetSegment = 0;
    if(m_fileParser->getSegmentByTime(label, videoPositionFromStartOfPlaylist, targetSegment)) {
        LOG_MILESTONE("Loaded manifest " + label + " and positioned at segment number " + porting::lexical_cast<porting::string>(targetSegment));
        segmentCount.setPosition(targetSegment);
#ifdef ABR_ENABLE_LOGGING
        DurationMs timeUntilStartOfSubtitle = 0;
        if(m_fileParser->getTimeUntilSegment(label, targetSegment, timeUntilStartOfSubtitle)) {
            if(timeUntilStartOfSubtitle < videoPositionFromStartOfPlaylist) {
                DurationMs subtitleDifference = videoPositionFromStartOfPlaylist - timeUntilStartOfSubtitle;
                LOG_MILESTONE((Label::hasSubtitles(label) ? "Subtitles" : "Audio") + " start " + porting::lexical_cast<porting::string>(subtitleDifference) + "ms before video");
            }
        }
#endif
    
        porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
        if(manifest != m_manifestReloadDetails.end()) {
            manifest->second.playbackPosition += alreadyDownloadedVideoDuration;
            LOG_MESSAGE("Adjusted playback position for " + label + " to " + porting::lexical_cast<porting::string>(manifest->second.playbackPosition));
        }
    }
}

void BufferReceiver::extMediaSetSeekPosition()
{
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    if (m_isExtMediaDownloadEnabled)
    {
        DurationMs timeFromStartOfPlaylistToCurrentSegment = 0;
        unsigned long currentSegmentId = 0;
        DurationMs segmentDurationMs = 0;
        if(!m_useLiveErrorHandling) {
            currentSegmentId = m_streamStatistics.getCurrentSegmentId();
            m_fileParser->getTimeUntilSegment(m_subChannel.getLabelledBitrate(), currentSegmentId, timeFromStartOfPlaylistToCurrentSegment);

            AssetDetailType::ReadAccess assetDetailReadAccess(m_assetDetail);
            segmentDurationMs = static_cast<const AssetDetailType::ResourceType &>(assetDetailReadAccess)->getAccurateSegmentDurationMs(currentSegmentId);
            if (segmentDurationMs == DownloadableSegment::noAccurateSegmentDuration) {
                // If no accurate duration, use estimated.
                segmentDurationMs = m_segmentRange.getSegmentDurationMs();
            }
        }


        porting::vector<ExtMediaStreamData>::iterator iter = m_extMediaStreams.begin();

        for (;iter != m_extMediaStreams.end(); iter++)
        {
            const porting::string label = iter->getLabel();
            porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
            if(manifest != m_manifestReloadDetails.end()) {
                manifest->second.lastSegmentUrl.clear();
                if(m_useLiveErrorHandling) {
                    manifest->second.playbackPosition = 0;
                    // reposition when we reload the manifest
                    manifest->second.assetTimeline.reset();
                    markManifestReloadAsModified(label);
                } else {
                    // adjust playback position so next segment download sets it to 0
                    manifest->second.playbackPosition = -segmentDurationMs;
                    // no manifest reload, so position now
                    extMediaSetPosition(label, currentSegmentId, timeFromStartOfPlaylistToCurrentSegment, 0, *manifest->second.segmentCount);
                }
                LOG_MESSAGE("Adjusted playback position for " + label + " to " + porting::lexical_cast<porting::string>(manifest->second.playbackPosition));
            }
        }
    }
}

void BufferReceiver::extMediaAddSegmentDurationToPosition(DurationMs segmentDuration)
{
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    porting::vector<ExtMediaStreamData>::iterator iter = m_extMediaStreams.begin(); 
    for (;iter != m_extMediaStreams.end(); iter++)
    {
        if (iter->isSelected())
        {
            const porting::string &label = iter->getLabel();            
            // update all subtitle playback positions with this video segment duration
            porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(label);
            if(manifest != m_manifestReloadDetails.end()) {
                manifest->second.playbackPosition += segmentDuration;
            }
        }
    }
}

bool BufferReceiver::ptsOutOfSync(const porting::string& labelledBitrate, const unsigned long segmentId, const DurationMs offByMs) {
    bool foundCorrectSegment = false;

    porting::mutex::scoped_lock lock(m_extMediaMutex);
    LOG_MESSAGE("Detected offset of " + porting::lexical_cast<porting::string>(offByMs) + "ms for " + labelledBitrate);
    //Try and get the segment that is 'offByMs' ahead/behind from the segment 'url
    // determine the stream that this out of sync pts is from and
    // use the parser (or something similar) to determine how many segments the correct segment is (and in what direction) and its URL
    DurationMs timePositionOfCurrentSegment = 0;
    if(m_fileParser->getTimeUntilSegment(labelledBitrate, segmentId, timePositionOfCurrentSegment)) {
        unsigned long targetedNextSegmentNumber = 0;
        foundCorrectSegment = m_fileParser->getSegmentByTime(labelledBitrate, timePositionOfCurrentSegment + offByMs, targetedNextSegmentNumber);

        // Schedule that segment as the next subtitle segment required, and adjust structures so the receiver continues from that point as normal
        if (foundCorrectSegment) {
            porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
            if(manifest != m_manifestReloadDetails.end()) {

                if (m_chunkPreprocessor.chunkFailedToDownload(labelledBitrate, targetedNextSegmentNumber)) { // there was a download failure for this segment number
                    foundCorrectSegment = false; // we should not try to download this segment again
                } else {
                    if(targetedNextSegmentNumber != segmentId) {
#ifdef ABR_ENABLE_LOGGING
                        // record position before we modify it so we can log it
                        DurationMs position = manifest->second.playbackPosition;
#endif
                        // adjust position to account for video downloaded since start?
                        manifest->second.playbackPosition = -manifest->second.playbackPosition - offByMs;
                        if(manifest->second.playbackPosition < 0) {
                            // we want to download another audio segment right away
                            manifest->second.playbackPosition = 0;
                        }
                        LOG_MESSAGE("Setting subtitle position to " + porting::lexical_cast<porting::string>(targetedNextSegmentNumber) 
                            + " playback pos was " + porting::lexical_cast<porting::string>(position) + " now " 
                            + porting::lexical_cast<porting::string>(manifest->second.playbackPosition));
                        manifest->second.segmentCount->setPosition(targetedNextSegmentNumber);
                    } else {
                        manifest->second.playbackPosition += offByMs;
                    }
                    LOG_MESSAGE("Adjusted playback position for " + labelledBitrate + " to " + porting::lexical_cast<porting::string>(manifest->second.playbackPosition));
                }
            }
        }

        if(targetedNextSegmentNumber == segmentId) {
            // no change in segment, tell caller to stop waiting for sync, we can't do any better
            foundCorrectSegment = false;
        }
    }


    if(!foundCorrectSegment) {
        LOG_LOW("No better segment for sync than current segment");
    }

    return foundCorrectSegment;
}

int BufferReceiver::getDownloadTimeout(DurationMs segmentLengthMs, DEPRECATED_ABR_STREAM_TYPE segmentType)
{
    return static_cast<int>(segmentLengthMs);
}

void BufferReceiver::triggerStuckNotification() {
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    LOG_LOW("Syncing is broken, trying to flush");
    if(!m_doStuckChunk) {
        m_contentDownloader.abortSegmentDownload();
        m_extMediaFirstSegmentCondition.notify_all();
    }
    m_doStuckChunk = true;
}

bool BufferReceiver::isStuckChunkNeeded() {
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    bool chunkNeeded = m_doStuckChunk;
    m_doStuckChunk = false;
    return chunkNeeded;
}

void BufferReceiver::syncedStreamPts(const porting::string& labelledBitrate, const DurationMs offByMs, const DurationMs droppedDuration) {
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
    if(manifest != m_manifestReloadDetails.end()) {
#ifdef ABR_ENABLE_LOGGING
        const int originalPosition = manifest->second.playbackPosition;
#endif
        manifest->second.playbackPosition += offByMs - droppedDuration;
        LOG_MESSAGE("Adjusted playback position for " + labelledBitrate + " from " + porting::lexical_cast<porting::string>(originalPosition) + " to " + porting::lexical_cast<porting::string>(manifest->second.playbackPosition));
        if(manifest->second.playbackPosition >= 0) {
            LOG_MESSAGE("Video ahead of " + labelledBitrate + " by " + porting::lexical_cast<porting::string>(manifest->second.playbackPosition) + "ms");
        } else {
            LOG_MESSAGE("Video behind " + labelledBitrate + " by " + porting::lexical_cast<porting::string>(-manifest->second.playbackPosition) + "ms");
        }
    }
}

void BufferReceiver::deliveredPTS(const porting::string& labelledBitrate, const legacy_iso13818_1::PCR& pts) {
    porting::mutex::scoped_lock lock(m_extMediaMutex);
    if(Label::hasBitrate(labelledBitrate)) {
        m_lastVideoPTS = pts;
        m_firstSegment = false;
        m_extMediaFirstSegmentCondition.notify_all();
    } else {
        porting::map<porting::string, ManifestReloadDetails>::iterator manifest = m_manifestReloadDetails.find(labelledBitrate);
        if(manifest != m_manifestReloadDetails.end()) {
            manifest->second.lastPTS = pts;
        }
    }
}

void BufferReceiver::updateTargetTuningTime() {

    // Let's use a visitor pattern
    struct TargetTuningTimeMsVisitor:IFileParserVisitor{
        TargetTuningTimeMsVisitor(DurationMs configAfterChangeTuneTimeMs):
            targetTuningTimeMs(configAfterChangeTuneTimeMs){}

        // For PointeFileParser do nothing
        virtual void visit(PointerFileParser& fileParser) {}

        // For DashFileParser do nothing
        #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
            virtual void visit(dash::DashFileParser& fileParser) {}
        #endif

        #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
            virtual void visit(m3u8::M3u8FileParser& fileParser) {
                DurationMs tempTuneTime = 0;
                if (fileParser.getTargetTuningTimeMs(tempTuneTime) != m3u8::M3u8FileParser::NOT_SET) {
                    targetTuningTimeMs = tempTuneTime;
                }
            }
        #endif

        DurationMs targetTuningTimeMs;
    };
    TargetTuningTimeMsVisitor v(m_configAfterChangeTuneTimeMs);
    m_fileParser->accept(v);
    m_bandwidthPolicy.setNewTuneTime(v.targetTuningTimeMs);
}

void BufferReceiver::setTrickModeConfig(const trick_mode::TrickModeConfiguration& trickModeConfiguration) {
    porting::mutex::scoped_lock l(m_trickSpeedMutex);
    m_trickSpeedEnabled = true;
    m_trickModeConfiguration = trickModeConfiguration;
    // It only sets the trick mode config if the file parser is created. 
    // Otherwise it will be set after its creation.
    setFileParserTrickModeConfig();
}

bool BufferReceiver::getTrickModeConfig(trick_mode::TrickModeConfiguration& trickModeConfiguration) {
    porting::mutex::scoped_lock l(m_trickSpeedMutex);
    trickModeConfiguration = m_trickModeConfiguration;
    return m_trickSpeedEnabled;
}

void BufferReceiver::setFileParserTrickModeConfig() {

    struct setTrickSpeedOption: IFileParserVisitor {
        setTrickSpeedOption(BufferReceiver& brx, bool trickSpeedEnabled):
            self(brx),
            m_isTrickSpeedEnabled(trickSpeedEnabled) {}

        virtual void visit(PointerFileParser& fileParser) {}

    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser) {}
    #endif

    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser){
            fileParser.setTrickSpeedOption(m_isTrickSpeedEnabled);
        }
    #endif
       BufferReceiver& self;
       bool m_isTrickSpeedEnabled;
    };
    setTrickSpeedOption op(*this, m_trickSpeedEnabled);
    if(m_fileParser.get() != NULL) {
        m_fileParser->accept(op);
    } else {
        LOG_ERROR("Trying to enable trick modes but file parser has not been created yet");
    }
}

bool BufferReceiver::currentMediaPlaylistIsIFrameOnly(const porting::string& labelledBitrate) {

    struct IsIFrameOnly: IFileParserVisitor {
        IsIFrameOnly(BufferReceiver& brx, const porting::string& bitrate):
            self(brx),
            m_labelledBitrate(bitrate),
            m_currentMediaPlaylistIsIFrameOnly(false) {}

        virtual void visit(PointerFileParser& fileParser) {}

    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser) {}
    #endif

    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser){
            m_currentMediaPlaylistIsIFrameOnly = fileParser.mediaPlaylistIsIFrameOnly(m_labelledBitrate);
        }
    #endif
       BufferReceiver& self;
       porting::string m_labelledBitrate;
       bool m_currentMediaPlaylistIsIFrameOnly;
    };
    IsIFrameOnly op(*this, labelledBitrate);
    if(m_fileParser.get() != NULL) {
        m_fileParser->accept(op);
    } else {
        LOG_ERROR("Trying to check if the media playlist is I-FRAME only but file parser has not been created yet");
    }
    return op.m_currentMediaPlaylistIsIFrameOnly;
}

bool BufferReceiver::isTrickModesAvailable() {

    struct IsTrickModesAvailable: IFileParserVisitor {
        IsTrickModesAvailable(BufferReceiver& brx):
            self(brx),
            m_isTrickModesAvailable(false) {}

        virtual void visit(PointerFileParser& fileParser) {}

    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        virtual void visit(dash::DashFileParser& fileParser) {}
    #endif

    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        virtual void visit(m3u8::M3u8FileParser& fileParser) {
            // Trick modes are available if there is at least one I-Frame media playlist
            m_isTrickModesAvailable = (fileParser.getRepresentationsSize(true) != 0);
        }
    #endif
       BufferReceiver& self;
       bool m_isTrickModesAvailable;
    };
    IsTrickModesAvailable op(*this);
    if(m_fileParser.get() != NULL) {
        m_fileParser->accept(op);
    } else {
        LOG_ERROR("Trying to check if trick modes option is available but file parser has not been created yet");
    }
    return op.m_isTrickModesAvailable;
}

} // namespace legacy_abr

