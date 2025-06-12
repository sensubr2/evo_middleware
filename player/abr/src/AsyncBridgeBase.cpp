/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "AsyncBridgeBase.h"
#include "ContentReceiver.h"
#include "DownloadableSegment.h"
#include "UnpacedDeliverer.h"
#include "ExecCallback.h"
#include "ChunkSendInfo.h"
#include "HttpAsyncContentDownload.h"

namespace abr {

    // Default value for ABR_SESSION_CONFIG::_maximumMemoryPoolSize if zero
    // Async code does not support 0 as an option
    // About 8.5 MB, divisible by 16 and 188
    static const unsigned long DefaultVideoPoolSize = 8999936ul;

    bool AsyncBridgeBase::ValidateParams(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config) {
        bool validationPassed = false;
        switch (config._sessionType)
        {
        case (ABR_SESSION_TYPE_PLAYBACK):
            if (callbacks._flushChunkTokens != NULL) {
                validationPassed = true;
                LOG_LOW("Async Playback session validation passed");
            }
            else {
                LOG_ERROR("Async Playback session validation failed, no session will be created");
            }
	    break;
        case (ABR_SESSION_TYPE_DOWNLOAD):
            LOG_ERROR("Async download sessions are not supported, no session will be created");
            break;
        case (ABR_SESSION_TYPE_NRTRECORDING):
            if (callbacks._flushChunkTokens != NULL &&
                    ( (callbacks._handleData != NULL) ||
                      (callbacks._demux._handleTick != NULL  && callbacks._demux._handleReady != NULL))) {
                validationPassed = true;
                if (callbacks._getLastDisplayPts != NULL) {
                    LOG_LOW("Resetting get last display PTS, as it should not be used for this session type");
                    const_cast<ABR_CALLBACKS*>(&callbacks)->_getLastDisplayPts = 0;
                }
                LOG_LOW("Async non realtime recording session validation passed");
            } else {
                LOG_ERROR("Async Non Realtime Recording session validation failed, no session will be created");
            }
            break;
        default:
            break;
        }

        // check that only one of the content retrieval error callbacks has been defined
        if (callbacks._handleContentRetrievalError != NULL && callbacks._handleContentRetrievalErrorEx != NULL) {
            LOG_ERROR("providing both _handleContentRetrievalError and _handleContentRetrievalErrorEx is not supported.");
            validationPassed = false;
        }

        // check that only one of the playlist retrieval error callbacks has been defined
        if (callbacks._handleIndexingRetrievalError != NULL && callbacks._handleIndexingRetrievalErrorEx != NULL) {
            LOG_ERROR("providing both _handleIndexingRetrievalError and _handleIndexingRetrievalErrorEx is not supported.");
            validationPassed = false;
        }

        return validationPassed;
    }

    AsyncBridgeBase::AsyncBridgeBase(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config, SessionLogGuard& logGuard)
        : AbrBridgeCommon(callbacks, config, logGuard)
        , m_contentReceiver(NULL)
        , m_deliveryClock(m_systemCounter)
        , m_bandwidthPolicy(m_systemCounter, m_deliveryClock, m_sessionConfig, *this)
        , m_afterChangeTuneTimeMs(static_cast<DurationMs>(config._afterChangeTuneTimeMs))
    {
        m_flushContextFactory.setName("FLUSH FACTORY");

        requestStatisticsPublication();

        initialiseReceiver(callbacks, config);
        initialiseDeliverer(callbacks, config);

        m_bufferDeliverer->setDeliveryPositionInterface(&m_deliveryPositionStorage);

        m_changeDeliveryState = getChangeDeliveryState();
        m_decoderClockController = getDecoderClockController();

        m_bufferDeliverer->start();
    }
    AsyncBridgeBase::~AsyncBridgeBase() {

        m_contentReceiver->shutdown(*this);

        m_bufferDeliverer->shutdown();
    }

    void AsyncBridgeBase::requestStatisticsPublication() {
        // this functor will be used by BandwidthPolicy to send the statistics publication
        // when the bandwidth is restored or observed bitrate is changed.
        struct NotifyStatsNeeded : public BaseBandwidthPolicy::NotifyStatsReportNeeded {
        public:
            NotifyStatsNeeded(AsyncBridgeBase& bufferReceiver) : m_bridge(bufferReceiver) {
            }

            /**
             * @param[in] bitrate The observed bitrate
             * @param[in] force Will be true if we want to expose stats right now, i.e. in the case of sessionRestore.
             *                  Will be false if this is a report that we wish to send as a result of change of observed bitrate.
                                Rate of these reports is limited by the minimumStatsReportPeriod value set in the configs.
             */
            void operator ()(const BitsPerSecond bitrate, const bool force = true) {

                Chunk::ChunkDeliveryMode deliveryMode = force ? Chunk::DELIVER : Chunk::NOT_DELIVER;

                porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0,0,0));
                porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segCount));
                porting::shared_ptr<ChunkSendInfo> chunkInfo(new ChunkSendInfo(segment,
                    Chunk::SEND_INFO,
                    Chunk::NOTIFICATION_ONLY,
                    deliveryMode,
                    false));
                chunkInfo->setSendStatsType(true);
                chunkInfo->updateObservedBitrate(bitrate);
                porting::shared_ptr<Chunk> chunk(chunkInfo);
                m_bridge.m_deliveryQueue.publish(chunk);
            }
            AsyncBridgeBase& m_bridge;
        };
        porting::shared_ptr<BaseBandwidthPolicy::NotifyStatsReportNeeded> notifier(
            static_cast<BaseBandwidthPolicy::NotifyStatsReportNeeded*>(new NotifyStatsNeeded(*this))
            );
        m_bandwidthPolicy.setNotificator(notifier);
    }

    template<typename T, typename U>
    bool applyDefaultOrDisable(const U configValue, T &value, const T defaultValue) {
        bool disabled = false;
        if(configValue == 0) {
            value = 0; // disable
            disabled = true;
        } else if(configValue < 0) {
            value = defaultValue;
        } else {
            value = static_cast<T>(configValue);
        }
        return disabled;
    }

    void AsyncBridgeBase::initialiseReceiver(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config) {

        const bool ID3HeaderStripped((config._metadataParsingControl & ABR_METADATA_PARSE_ID3_HEADER_STRIPPED) == ABR_METADATA_PARSE_ID3_HEADER_STRIPPED);
        const bool querySourceUriDontParsePsi((config._metadataParsingControl & ABR_METADATA_PARSE_PSI) == 0); // default value of 0 means don't download segments and parse before ArbRefreshStreams callback is made
        if(ID3HeaderStripped) {
            LOG_WARNING("Requested to strip ID3 header but hard-coded to leave ID3 header");
        }
        if(!querySourceUriDontParsePsi) {
            LOG_WARNING("Requested parse PSI for AbrQuerySourceUri but hard-coded to skip parsing PSI");
        }

        unsigned long videoPoolSize = config._maximumMemoryPoolSize;
        unsigned long audioPoolSize = 0;
        unsigned long subtitlePoolSize = 0;
        applyDefault(videoPoolSize, DefaultVideoPoolSize);  // use default if not provided
        if(applyDefaultOrDisable(config._maximumAudioMemoryPoolSize, audioPoolSize, videoPoolSize)) {
            LOG_MESSAGE("Disabling support for separate Audio streams");
        }
        if(applyDefaultOrDisable(config._maximumSubtitleMemoryPoolSize, subtitlePoolSize, videoPoolSize)) {
            LOG_MESSAGE("Disabling support for separate Subtitle streams");
        }

        m_contentReceiver.reset(new ContentReceiver(
            *this,
            *this,
            ContentReceiver::HttpMemoryPoolSize(videoPoolSize, audioPoolSize, subtitlePoolSize, config._payloadThresholdPercentage),
            m_systemCounter,
            m_bandwidthPolicy,
            m_bandwidthPolicy,
            m_deliveryMode,
            m_deliveryQueue,
            *this,
            *this)
            );

        // inheriting from the updaterFunctor to give the necessary scope
        // for doing the update of the information
        class StreamStatisticsBufferFullnessUpdater: public UpdaterFunctor {
            const unsigned long m_maxPoolSize;
        public:
            StreamStatisticsBufferFullnessUpdater(unsigned long maxPoolSize)
                : m_maxPoolSize(maxPoolSize)
            {
            }

            void operator()(ABR_FEEDBACK_DETAIL& m_feedback){
                // the updates happen here

                if (m_maxPoolSize > 0) {
                    m_feedback._bufferFullnessPercentage = (m_feedback._bufferLevelBytes * 100) / m_maxPoolSize;
                }
            }
        };

        porting::shared_ptr<UpdaterFunctor> streamStatisticsUpdater(static_cast<UpdaterFunctor*>(new StreamStatisticsBufferFullnessUpdater(videoPoolSize)));
        // adding this updater to the list of updaters to be called by streamStatistics when exposing itself to the host app.
        m_streamStatistics.addUpdaterFunctor(streamStatisticsUpdater);
        // we never remove the updater functor, but m_streamStatistics is destroyed at the same time as this class and we only call initialiseReceiver once
        // if that changes, the functor will need to be removed
    }

    void AsyncBridgeBase::initialiseDeliverer(const ABR_CALLBACKS &callbacks, const ABR_SESSION_CONFIG &config) {
        // As Download sessions are not supported with the async API (see ABRBridge factory) only
        // the below scenarios will result in a session being created successfully

         m_bufferDeliverer.reset(static_cast<deliverer::BufferDeliverer*>(new deliverer::unpaced::UnpacedDeliverer(
             getSession(),
             callbacks,
             config,
             *this,
             m_systemCounter,
             m_deliveryMode,
             m_bandwidthPolicy,
             m_deliveryClock,
             m_deliveryQueue,
             m_streamStatistics,
             *this)));

    }

    void AsyncBridgeBase::handleDecoderStart() {
        if (m_bufferDeliverer.get()) {
            m_bufferDeliverer->handleDecoderStarted();
        }
    }

    void AsyncBridgeBase::handleDecoderUnderflow() {
        if(m_bufferDeliverer.get()) {
            m_bufferDeliverer->handleUnderflow();
        }
        m_bandwidthPolicy.notifyUnderflow();
    }

    void AsyncBridgeBase::notifyFlushChunkTokensExpired(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
        if(m_bufferDeliverer.get()) {
            m_bufferDeliverer->handleExpiredTokens(tokens, tokenCount);
        }
    }

    void AsyncBridgeBase::notifyLicenseAcquisitionComplete(const ABR_LICENSE_ACQUISITION_RESULT result) {
        if (m_contentReceiver.get()) {
            m_contentReceiver->notifyLicenseAcquisitionComplete(result);
        }
    }

    SyncContext AsyncBridgeBase::newContext() {
        return m_flushContextFactory.newContext();
    }

    SyncContext AsyncBridgeBase::nullContext() {
        return m_flushContextFactory.nullContext();
    }

    ChunkSegmenter& AsyncBridgeBase::getSplitter() {
        return m_bufferDeliverer->getChunkSegmenter();
    }

    DeliveryPositionStorageInterface* AsyncBridgeBase::getDeliveryPositionStorageInterface() {
        return &m_deliveryPositionStorage;
    }

    void AsyncBridgeBase::start() {
        LOG_MILESTONE("Starting delivery");
        (*m_changeDeliveryState)(ABR_DELIVERY_MODE_DELIVERING, true, false);

    }

    void AsyncBridgeBase::stop(const int stopMode) {
        // Test for a valid stopMode
        static const int stopModeMask = ABR_STOP_DELIVERY |
                                        ABR_STOP_DISCARD_BUFFERED |
                                        ABR_STOP_RECEIPT |
                                        ABR_STOP_DISCARD_METADATA |
                                        ABR_STOP_ASYNCHRONOUS |
                                        ABR_STOP_RESYNC;
        if(stopMode & ~stopModeMask) {
            LOG_ERROR("Unknown stop mode specified");
        }

        // Work out a synchronous flag
        const bool synchronous = ((stopMode & ABR_STOP_ASYNCHRONOUS) == 0);
        // Retrieve the stop options we are interested in
        const bool flushContent = ((stopMode & ABR_STOP_DISCARD_BUFFERED) != 0);
        const bool discardMetadataFlag = ((stopMode & ABR_STOP_DISCARD_METADATA) != 0);
        const bool discardMetadata = flushContent && discardMetadataFlag;
        const bool resync = ((stopMode & ABR_STOP_RESYNC) != 0);

        if(!flushContent && discardMetadataFlag) {
            LOG_ERROR("You cannot discard metadata without discarding the content too");
        }

        if(stopMode & ABR_STOP_RECEIPT) {
            //the host app has requested that all network traffic stops
            LOG_MILESTONE(
                "Stopping reception, " +
                porting::string(flushContent ? "discarding content, " : "keeping content, ") +
                porting::string(discardMetadata ? "discarding metadata." : "keeping metadata.")
                );

            SyncContext flushContext = m_flushContextFactory.newContext();
            if(!synchronous) {
                flushContext.setNotifyHost();
            }
            // does the stop, will return before the stop completes if not synchronous
            m_contentReceiver->stop(*this, flushContent, discardMetadata, !synchronous, flushContext, m_systemCounter.get(), true);

            if (flushContent && synchronous) {
                if(flushContext.getId() != 0) {
                    LOG_LOW("Synchronous Stop: Waiting for flush to complete");
                    flushContext.waitForCompletion();
                    LOG_LOW("Synchronous Stop: Flush is complete");
                }
            }
        }
        LOG_MILESTONE("Stopping delivery");
        ABR_DELIVERY_MODE newStopMode = (resync && !synchronous) ? ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC : ABR_DELIVERY_MODE_NOT_DELIVERING;
        (*m_changeDeliveryState)(newStopMode, false, synchronous);
    }

    void AsyncBridgeBase::goToIdleState(bool seekable, bool usePendingSeek) {
        SyncContext flushContext = m_flushContextFactory.newContext();
        // does the stop, will return before the stop completes if not synchronous
        m_contentReceiver->stop(*this, false, !seekable, true, flushContext, m_systemCounter.get(), usePendingSeek);
    }

    bool AsyncBridgeBase::delivererIsUnpaced() {
        return m_bufferDeliverer->isUnpaced();
    }

    void AsyncBridgeBase::pause() {
        // Clear any trick mode configuration when paused
        if (m_trickModeConfiguration.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME)
        {
            trick_mode::TrickModeConfiguration trickModeConfiguration;
            m_trickModeConfiguration = trickModeConfiguration;
            // The receiver will update it's copy of trick mode configuration
            // on the delivery mode change, so we just need to update the
            // copy held in the bridge so that we know whether to enable
            // callbacks or not.
        }

        LOG_MILESTONE("Pausing delivery");
        (*m_changeDeliveryState)(ABR_DELIVERY_MODE_PAUSED, false, false);
    }

    void AsyncBridgeBase::resume() {
        // IMPORTANT: STB is currently relying on resume having the same behaviour
        // as AbrStart.  We could change it now, but it's risky, so just note that
        // any changes to resume will require development and verification for STB
        // also once it has been delivered.
        LOG_MILESTONE("Resuming delivery");
        (*m_changeDeliveryState)(ABR_DELIVERY_MODE_DELIVERING, true, false);
    }

    void AsyncBridgeBase::setSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode) {
        setSourceUri(uri);
        seek(seekPosition, positionMode);
    }

    void AsyncBridgeBase::setNextSource(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode, bool flushBuffer) {
        LOG_WARNING("AbrSetNextSourceURI is deprecated, using AbrSetSourceURI");
        setSource(uri, seekPosition, positionMode);
    }

    bool AsyncBridgeBase::querySourceUri(const porting::string &uri, const int seekPosition, const ABR_POSITION_TYPE positionMode) {
        m_contentReceiver->querySourceUri(uri, m_systemCounter.get());
        return true;
    }

    void AsyncBridgeBase::seek(const int seekPosition, const ABR_POSITION_TYPE positionMode) {
        trick_mode::TrickModeConfiguration trickModeConfiguration;
        m_contentReceiver->seek(seekPosition, positionMode, trickModeConfiguration, m_systemCounter.get());
    }

    DurationMs AsyncBridgeBase::getAttainedSeekPosition(ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping, const int timeLimit) {
        return m_contentReceiver->getAttainedSeekPosition(boundaryClipping, m_systemCounter.get(), timeLimit);
    }

    void AsyncBridgeBase::getIFrameDetails(ABR_URI_REQUEST_INFO* uriRequestInfo) {
        m_contentReceiver->getIFrameDetails(uriRequestInfo);
    }

    DurationMs AsyncBridgeBase::getCurrentPosition(const ABR_POSITION_TYPE positionMode) {
        return m_contentReceiver->getCurrentPosition(positionMode, m_systemCounter.get());
    }

    void AsyncBridgeBase::refreshSubchannels() {
        m_contentReceiver->refreshSubchannels(m_systemCounter.get());
    }

    void AsyncBridgeBase::refreshStreams() {
        m_contentReceiver->refreshStreams(m_systemCounter.get());
    }

    void AsyncBridgeBase::notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result,
                                        const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                        const unsigned long resultantDataLength)
    {
        m_contentReceiver->notifyPreProcessingComplete(result, preProcessingResultInfo, resultantDataLength, m_systemCounter.get());
    }

    ABR_SERIALISE_SESSION_RETURNS AsyncBridgeBase::serialiseSession(char * buffer, int * bufferLength) {
        return m_bandwidthPolicy.serializeSessionStatus(buffer, bufferLength);
    }

    ABR_SERIALISE_SESSION_RETURNS AsyncBridgeBase::restoreSession(const char * buffer, const int * bufferLength) {
        return m_bandwidthPolicy.restoreSessionStatus(buffer, bufferLength);
    }

    void AsyncBridgeBase::setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end) {
        m_contentReceiver->setSeekBounds(begin, end);
    }

    void AsyncBridgeBase::seekToDate(const abr_uint64_t seekTime) {
        trick_mode::TrickModeConfiguration trickModeConfiguration;
        m_contentReceiver->seekToDate(seekTime, trickModeConfiguration, m_systemCounter.get());
    }

    ABR_SET_TRICK_SPEED_RESULT AsyncBridgeBase::setTrickSpeed(const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) {
        ABR_SET_TRICK_SPEED_RESULT result = ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION;

        if(trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
            trick_mode::TrickModeConfiguration trickModeConfiguration(trickModeSpeedDirection, trickModeType);
            m_trickModeConfiguration = trickModeConfiguration;
            m_contentReceiver->seek(0, ABR_POSITION_RELATIVE, trickModeConfiguration, m_systemCounter.get());
            result = ABR_SET_TRICK_SPEED_OK;
        } else {
            LOG_ERROR("Unsupported trick mode type (" + paramToStr(trickModeType) + ") requested.");
        }
        return result;
    }

    void AsyncBridgeBase::setSourceUri(const abr::porting::string& uri) {
        m_contentReceiver->setSourceUri(uri, m_systemCounter.get());
    }

    void AsyncBridgeBase::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
        const bool audioDisabled = (m_sessionConfig._maximumAudioMemoryPoolSize == 0);
        const bool subtitlesDisabled = (m_sessionConfig._maximumSubtitleMemoryPoolSize == 0);
        if(audioDisabled || subtitlesDisabled) {
            // filter out audio and subtitle streams if they are not enabled
            porting::vector<int> idMapping;
            porting::vector<ABR_STREAM_DETAIL> filteredStreams;

            for(int i = 0; i < noOfStreams; ++i) {
                if(audioDisabled && streams[i]._type == ABR_STREAM_AUDIO) {
                    streams[i]._isSelected = IGNORE_SUBCHANNEL;
                } else if(subtitlesDisabled && streams[i]._type == ABR_STREAM_SUBTITLE) {
                    streams[i]._isSelected = IGNORE_SUBCHANNEL;
                } else {
                    filteredStreams.push_back(streams[i]);
                    idMapping.push_back(i);
                }
            }
            if(!filteredStreams.empty()) {
                AbrBridgeCommon::refreshStreamsCallback(&filteredStreams[0], static_cast<int>(filteredStreams.size()));
                // map selection back to unfiltered version
                for(size_t i = 0; i < filteredStreams.size(); ++i) {
                    streams[idMapping[i]]._isSelected = filteredStreams[i]._isSelected;
                }
            } else {
                // filtered out everything!
                AbrBridgeCommon::refreshStreamsCallback(NULL, 0);
            }
        } else {
            AbrBridgeCommon::refreshStreamsCallback(streams, noOfStreams);
        }
    }

    void AsyncBridgeBase::asyncObjectDataFreed(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed) {
        m_contentReceiver->asyncObjectDataFreed(handle, type, sizeFreed, m_systemCounter.get());
    }

    size_t AsyncBridgeBase::asyncHttpResponseReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode) {
        ITransferHandler* handler = reinterpret_cast<ITransferHandler*>(context);
        if(handler != NULL) {
            return handler->responseReceived(handle, statusCode, m_systemCounter.get());
        } else {
            return 0;
        }
    }

    void AsyncBridgeBase::asyncHttpDataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
        ITransferHandler* handler = reinterpret_cast<ITransferHandler*>(context);
        if(handler != NULL) {
            handler->dataReceived(handle, objectData, status, m_systemCounter.get());
        }
    }

    void AsyncBridgeBase::asyncTransferComplete(ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason) {
        ITransferHandler* handler = reinterpret_cast<ITransferHandler*>(context);
        if(handler != NULL) {
            // check for double calls to TransferComplete
            handler->checkTransferComplete();
            // transferComplete is called on background thread to allow events to be created that trigger destruction of the transfer handler
            // Since we are on the event processing thread the destruction can not occur until after the function has completed
            m_contentReceiver->beginTransferComplete(handler, handle, reason, m_systemCounter.get()); // want system clock?
        }
    }

    ABR_HTTP_HANDLE AsyncBridgeBase::createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncCreateHttpContentDownload", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncCreateHttpContentDownload, reinterpret_cast<ABR_HTTP_HANDLE>(ABR_INVALID_HTTP_HANDLE), getSession(), maximumMemoryPoolSize, memoryPoolType, supportedUsage);
    }

    ABR_ASYNC_ACTION_RESULT AsyncBridgeBase::destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncDestroyHttpContentDownload", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncDestroyHttpContentDownload, ABR_ASYNC_ACTION_INVALID_HANDLE, downloadHandle);
    }

    ABR_ASYNC_ACTION_RESULT AsyncBridgeBase::issueAsyncHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails)  {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncIssueHttpRequest", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncIssueHttpRequest, ABR_ASYNC_ACTION_INVALID_HANDLE, handle, type, requestDetails);
    }

    ABR_HEADER_PARSE_STATUS AsyncBridgeBase::getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue) {
        return execNonVoidCallback<CallbackInstance>("AbrGetResponseHeader", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrGetResponseHeader, ABR_HEADER_PARSING_NOT_SUPPORTED, handle, LogCharPtrAsString(headerField), OutParamStr("responseValue", responseValue));
    }

    ABR_ASYNC_ACTION_RESULT AsyncBridgeBase::updateAsyncDataReceived(ABR_HTTP_HANDLE handle) {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncUpdateDataReceived", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncUpdateDataReceived, ABR_ASYNC_ACTION_INVALID_HANDLE, handle);
    }

    ABR_ASYNC_ACTION_RESULT AsyncBridgeBase::cancelAsyncHttpRequest(ABR_HTTP_HANDLE handle) {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncCancelHttpRequest", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncCancelHttpRequest, ABR_ASYNC_ACTION_INVALID_HANDLE, handle);
    }

    ABR_ASYNC_ACTION_RESULT AsyncBridgeBase::freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
        return execNonVoidCallback<CallbackInstance>("AbrAsyncFreeMultipleObjectData", m_systemCounter, m_defaultCallbackReturnTimeExpectation,
            ::AbrAsyncFreeMultipleObjectData, ABR_ASYNC_ACTION_INVALID_HANDLE, handle, type, objectData, objectCount);
    }

    void AsyncBridgeBase::changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode) {
        LOG_MILESTONE("Change delivery mode");
        (*m_changeDeliveryState)(newDeliveryMode, false, false);

    }

    porting::auto_ptr<DecoderClockController> AsyncBridgeBase::getDecoderClockController() {
#ifdef ABR_USE_DECODER_CLOCK

        struct Controller : public DecoderClockController, public Allocatable {
            void operator()(SystemCounter &systemCounter, bool enableCallbacks) {
                if (enableCallbacks) {
                    systemCounter.enableCallbacks();
                } else {
                    systemCounter.disableCallbacks();
                }
            }
        };

#else

        struct Controller : public DecoderClockController, public Allocatable {
            void operator()(SystemCounter &, bool) {

            }
        };

#endif
        return porting::auto_ptr<DecoderClockController>(new Controller());
    }

    porting::auto_ptr<ChangeDeliveryState> AsyncBridgeBase::getChangeDeliveryState() {

        struct Changer : public ChangeDeliveryState, public Allocatable {
            AsyncBridgeBase &self;
            Changer(AsyncBridgeBase &abrBridge):self(abrBridge) {

            }
            void operator()(const ABR_DELIVERY_MODE newDeliveryMode, bool enableDecoderClock, const bool synchronous) {
                switch (self.m_deliveryMode.setDeliveryMode(newDeliveryMode, synchronous)) {

                case DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED:
                    // Enact decoder clock policy.
                    (*self.m_decoderClockController)(self.m_systemCounter, enableDecoderClock && (self.m_trickModeConfiguration.m_trickModeType != ABR_TRICK_MODE_TYPE_IFRAME));
                    break;
                case DeliveryMode::SET_DELIVERY_MODE_UNMODIFIED:
                    // nothing to do, already in right mode, setDeliveryMode will have triggered callback on Deliverer thread
                    // MUST NOT trigger callback here, as potential for deadlock if caller is holding mutex also used in their callback function
                    break;
                case DeliveryMode::SET_DELIVERY_MODE_CHANGE_REJECTED:
                    // Do nothing.
                    break;
                default:
                    // default case required for MISRA compliance - if this is an error it needs to be handled as such
                    break;
                }
            }
        };

        return porting::auto_ptr<ChangeDeliveryState>(new Changer(*this));
    }
}


// Since these functions are only used in the HttpClient they would normally be discarded before it can be linked in
// take address of HTTP functions to prevent linker discarding them
size_t (*fp_AbrAsyncHttpResponseReceived)(ABR_SESSION, ABR_HTTP_HANDLE, ABR_HTTP_REQUEST_CONTEXT, const int) = &AbrAsyncHttpResponseReceived;
void (*fp_AbrAsyncHttpDataReceived)(ABR_SESSION, ABR_HTTP_HANDLE, ABR_HTTP_REQUEST_CONTEXT, ABR_HTTP_TRANSFER_PIECE *, ABR_ASYNC_TRANSFER_PROGRESS) = &AbrAsyncHttpDataReceived;
void (*fp_AbrAsyncTransferComplete)(ABR_SESSION, ABR_HTTP_HANDLE, ABR_HTTP_REQUEST_CONTEXT, const ABR_ASYNC_RESULT) = &AbrAsyncTransferComplete;
void (*fp_AbrAsyncObjectDataFreed)(ABR_SESSION, ABR_HTTP_HANDLE, const OBJECT_TYPE, const size_t) = &AbrAsyncObjectDataFreed;
// Since ParallelTransferManager uses getMillisecondCounter, force it to be present
unsigned long (*fp_getMillisecondCounter)() = &abr::porting::getMillisecondCounter;
// do not remove or linker errors will occur
