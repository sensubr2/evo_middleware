/*
 * Copyright (c) 2011: NDS Limited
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
#include "ABRBridgeBase.h"
#include "ABRBridgeNDS.h"

#include "IsoBmffFileDeliverer.h"
#include "AccessUnitDeliverer.h"
#include "SegmentDeliverer.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DownloadDeliverer.h"
#include "DownloadReceiver.h"

#endif

namespace legacy_abr {

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355)
#endif

/// Enable registration of supported formats.
Static<EnableSupportedFormats,ABR_STATIC_POLICY> AbrBridgeNDS::m_enableSupportedFormats;

AbrBridgeNDS::AbrBridgeNDS(const DEPRECATED_ABR_CALLBACKS &callbacks,
                           const DEPRECATED_ABR_SESSION_CONFIG &config) :
    AbrBridgeBase(callbacks, config),
    m_deliveryClock(m_systemCounter),
    m_bandwidthPolicy(m_systemCounter, m_deliveryClock, config, callbacks._demux._handleTick != 0),
    m_contentDownloader(this, *this, m_systemCounter, config._maximumMemoryPoolSize, config._decrypt._blockSizeMax, m_bandwidthPolicy, config._maxConsecutiveRedirections),
    m_chunkPreprocessor(m_sessionConfig,
                        m_deliveryQueue,
                        m_streamReferencePoint,
                        *this,
                        config._sessionType == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {

    // Initialise my receiver and deliverer
    initialiseReceiver(callbacks, config);
    initialiseDeliverer(callbacks, config);

#ifdef ABR_USE_DECODER_CLOCK
    if(!m_callbacks._getLastDisplayPts){
        LOG_ERROR("FATAL: no callback for getlastDisplayedPts.  Will crash soon!");
    }
#endif

    m_bufferReceiver->start();
    m_bufferDeliverer->start();
}

AbrBridgeNDS::~AbrBridgeNDS() {

    // Shutdown the 3 main threads in order, before we start destroying things
    m_bufferReceiver->shutdown();
    m_chunkPreprocessor.shutdown();
    m_bufferDeliverer->shutdown();
}

#ifdef ABR_USE_DECODER_CLOCK

struct DecoderClockController {
    void operator()(SystemCounter &systemCounter, bool enableCallbacks) {
        if (enableCallbacks) {
            systemCounter.enableCallbacks();
        } else {
            systemCounter.disableCallbacks();
        }
    }
};

#else

struct DecoderClockController {
    void operator()(SystemCounter &, bool) {}
};

#endif

struct ChangeDeliveryState {
    ChangeDeliveryState(AbrBridgeNDS &abrBridge, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode, bool enableDecoderClock, const bool synchronous) {
        switch (abrBridge.m_deliveryMode.setDeliveryMode(newDeliveryMode, synchronous)) {

        case DeliveryMode::SET_DELIVERY_MODE_CHANGE_ACCEPTED:
            // Enact decoder clock policy.
            DecoderClockController()(abrBridge.m_systemCounter, enableDecoderClock && (abrBridge.m_trickModeConfiguration.m_trickModeType != DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME));
            break;
        case DeliveryMode::SET_DELIVERY_MODE_UNMODIFIED:
            // Initiate callback locally when requesting state change to current state.
            abrBridge.handleDeliveryModeChangeCompleteNotification(newDeliveryMode, newDeliveryMode);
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

void AbrBridgeNDS::stop(const int stopMode) {

    // Test for a valid stopMode
    static const int stopModeMask = DEPRECATED_ABR_STOP_DELIVERY |
                                    DEPRECATED_ABR_STOP_DISCARD_BUFFERED |
                                    DEPRECATED_ABR_STOP_RECEIPT |
                                    DEPRECATED_ABR_STOP_DISCARD_METADATA |
                                    DEPRECATED_ABR_STOP_ASYNCHRONOUS;
    if(stopMode & ~stopModeMask) {
        LOG_ERROR("Unknown stop mode specified");
    }

    // Work out a synchronous flag
    bool synchronous = ((stopMode & DEPRECATED_ABR_STOP_ASYNCHRONOUS) == 0);

    if(stopMode & DEPRECATED_ABR_STOP_RECEIPT) {
        //the host app has requested that all network traffic stops
        LOG_MILESTONE(
            "Stopping reception, " +
            porting::string(stopMode & DEPRECATED_ABR_STOP_DISCARD_BUFFERED ? "discarding content, " : "keeping content, ") +
            porting::string(stopMode & DEPRECATED_ABR_STOP_DISCARD_METADATA ? "discarding metadata." : "keeping metadata.")
            );

        SyncContext flushContext = m_bufferReceiver->stop(stopMode);

        if ((stopMode & DEPRECATED_ABR_STOP_DISCARD_BUFFERED) && synchronous) {
            LOG_LOW("Synchronous Stop: Waiting for flush to complete");
            flushContext.waitForCompletion();
            LOG_LOW("Synchronous Stop: Flush is complete");
        }
    }
    LOG_MILESTONE("Stopping delivery");
    ChangeDeliveryState(*this, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING, false, synchronous);
}

void AbrBridgeNDS::start() {
    LOG_MILESTONE("Starting delivery");
    ChangeDeliveryState(*this, DEPRECATED_ABR_DELIVERY_MODE_DELIVERING, true, false);
}

void AbrBridgeNDS::pause() {
    LOG_MILESTONE("Pausing delivery");
    ChangeDeliveryState(*this, DEPRECATED_ABR_DELIVERY_MODE_PAUSED, false, false);
}

void AbrBridgeNDS::resume() {
    // IMPORTANT: STB is currently relying on resume having the same behaviour
    // as AbrStart.  We could change it now, but it's risky, so just note that
    // any changes to resume will require development and verification for STB
    // also once it has been delivered.
    LOG_MILESTONE("Resuming delivery");
    ChangeDeliveryState(*this, DEPRECATED_ABR_DELIVERY_MODE_DELIVERING, true, false);
}

void AbrBridgeNDS::setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer) {
    m_bufferReceiver->setChannel(uri,seekPosition, positionMode, flushBuffer);
}

bool AbrBridgeNDS::querySourceUri(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    LOG_MILESTONE("querySourceUri:" + uri);
    m_bufferReceiver->setChannel(uri,seekPosition, positionMode, true, Chunk::NOT_DELIVER);
    return true;
}

/**
 * Prepare ABR for trick mode playback.
 * @param trickModeType The type of trick mode.
 * @param trickModeSpeedDirection The speed and direction of trickmode in 1000x multiples.
 */
DEPRECATED_ABR_SET_TRICK_SPEED_RESULT AbrBridgeNDS::setTrickSpeed(const DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection) {

    DEPRECATED_ABR_SET_TRICK_SPEED_RESULT result = DEPRECATED_ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION;

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
    trick_mode::TrickModeConfiguration trickModeConfiguration(trickModeSpeedDirection, trickModeType);
    m_bufferReceiver->setTrickModeConfig(trickModeConfiguration);

    switch (trickModeType) {
        case DEPRECATED_ABR_TRICK_MODE_TYPE_SMOOTH:
            if (trickModeSpeedDirection > 0) {
                m_bufferReceiver->seek(0, DEPRECATED_ABR_POSITION_RELATIVE, true, trickModeConfiguration);
                result = DEPRECATED_ABR_SET_TRICK_SPEED_OK;
            } else {
                LOG_ERROR("Smooth trick mode speed unsupported.");
            }
            break;
        case DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME:
            m_bufferReceiver->seek(0, DEPRECATED_ABR_POSITION_RELATIVE, true, trickModeConfiguration);
            result = DEPRECATED_ABR_SET_TRICK_SPEED_OK;
            break;
        default:
            LOG_ERROR("Unknown trick mode type requested.");
            break;
    }
#endif
    return result;
}

void AbrBridgeNDS::seek(const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    trick_mode::TrickModeConfiguration defaultTrickModeConfiguration;
    m_bufferReceiver->seek(seekPosition, positionMode, true, defaultTrickModeConfiguration);
}

int AbrBridgeNDS::getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping) {
    return m_bufferReceiver->getAttainedSeekPosition(boundaryClipping);
}

int AbrBridgeNDS::getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    return m_bufferReceiver->getCurrentPosition(positionMode);
}

void AbrBridgeNDS::refreshSubchannels(){
    m_bufferReceiver->setDoRefreshSubchans(true);
}

void AbrBridgeNDS::refreshStreams() {
    // It is cleaner to do a seek to the current playback position
    // That would flush buffered data in any previous language and 
    // starts outputting the new language quicker than this function does.
    // If the Host needs a quicker change than this function provides 
    // then they should call seek(0, ABR_POSITION_RELATIVE) or do a 
    // full channel change
    m_chunkPreprocessor.setDoRefreshStreams(true);
}


void AbrBridgeNDS::setNewTuneTime(const unsigned long newTuneTime) {
    m_bandwidthPolicy.setNewTuneTime(static_cast<DurationMs>(newTuneTime));
}

void AbrBridgeNDS::notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                               const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                               const unsigned long resultantDataLength) {
    m_chunkPreprocessor.notifyPreProcessingComplete(result, preProcessingResultInfo, resultantDataLength);
}


void AbrBridgeNDS::initialiseReceiver(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config) {
    // if handleAllPes callback is supported but we are not doing simple demux then we support external audio and subtitle streams
    // Would work if we could enforce selecting audio from main stream and secondary source or if demux understood just getting the video
    const bool supportExternalStreams = callbacks._demux._handleAllPes != 0 && callbacks._demux._handleTick == 0;
    m_flushContextFactory.setName("FLUSH FACTORY");
    m_abandonContextFactory.setName("ABANDON FACTORY");
// If m3u8 support is enabled and the host application has requested a download session
// then create a download receiver and quit
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

    if (AbrSessionType(config._sessionType).isDownloadSession()) {
        m_bufferReceiver.reset(new DownloadReceiver(
                                        this,
                                        m_systemCounter,
                                        *this,
                                        m_bandwidthPolicy,
                                        m_contentDownloader,
                                        m_chunkPreprocessor,
                                        m_deliveryQueue,
                                        m_streamStatistics,
                                        m_deliveryClock,
                                        m_streamReferencePoint,
                                        m_deliveryMode,
                                        m_flushContextFactory,
                                        m_abandonContextFactory,
                                        config,
                                        m_sleeper,
                                        supportExternalStreams,
                                        *this));
    }

#endif  // ABR_ENABLE_HLS_M3U8_SUPPORT

    // Otherwise create the normal receiver
    if (!m_bufferReceiver.get()) {
        m_bufferReceiver.reset(new BufferReceiver(
            this,
            m_systemCounter,
            *this,
            m_bandwidthPolicy,
            m_contentDownloader,
            m_chunkPreprocessor,
            m_deliveryQueue,
            m_streamStatistics,
            m_deliveryClock,
            m_streamReferencePoint,
            m_deliveryMode,
            m_flushContextFactory,
            m_abandonContextFactory,
            config,
            m_sleeper,
            supportExternalStreams,
            *this));
    }
}

ChunkSegmenter &AbrBridgeNDS::getSplitter() {
    return m_bufferDeliverer->getChunkSegmenter();
}

void AbrBridgeNDS::initialiseDeliverer(const DEPRECATED_ABR_CALLBACKS &callbacks, const DEPRECATED_ABR_SESSION_CONFIG &config) {

    /* This is a special mode - most likely just an intermediate stage in
     *  support for the DASH IsoBmff format.  When enabled, this hijacks the
     *  normal capabilities of the ABR client, setting things up so that we'll
     *  be able to field downloaded IsoBmff content and output fully formed
     *  IsoBmff files to the host filesystem.
     *
     */
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    if (config._protocolType == DEPRECATED_ABR_PROTOCOL_TYPE_ISOBMFF_FILE) { 
        m_bufferDeliverer.reset(static_cast<deliverer::BufferDeliverer *>(
                                    new deliverer::paced::IsoBmffFileDeliverer(
                                        m_systemCounter,
                                        m_bandwidthPolicy,
                                        m_deliveryClock,
                                        m_deliveryQueue,
                                        m_streamStatistics,
                                        m_deliveryMode,
                                        *this)));
    }
#endif

    if (!m_bufferDeliverer.get() && 
        (AbrSessionType(config._sessionType).isPlaybackSession() && callbacks._demux._handleTick != 0)) {

        m_bufferDeliverer.reset(static_cast<deliverer::BufferDeliverer*>(
            new deliverer::demux::AccessUnitDeliverer(
                    m_systemCounter,
                    m_bandwidthPolicy,
                    m_deliveryClock,
                    m_deliveryQueue,
                    m_streamStatistics,
                    m_deliveryMode,
                    callbacks._demux._handleAllPes != 0,
                    *this)));
    }

    if (!m_bufferDeliverer.get()) {

// If m3u8 support is enabled then the application may have requested a download session
// If this is the case then create a download deliverer and quit
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

        // dash support is enabled so create a download deliverer if required
        if (AbrSessionType(config._sessionType).isDownloadSession()) {
            m_bufferDeliverer.reset(static_cast<deliverer::BufferDeliverer*>(
                new deliverer::paced::DownloadDeliverer(
                        m_systemCounter,
                        m_bandwidthPolicy,
                        m_deliveryClock,
                        m_deliveryQueue,
                        m_streamStatistics,
                        m_deliveryMode,
                        *this)));
        }

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

        if (!m_bufferDeliverer.get()) {

            // In all other cases create the normal deliverer
            m_bufferDeliverer.reset(static_cast<deliverer::BufferDeliverer*>(
                new deliverer::paced::SegmentDeliverer(
                        m_systemCounter,
                        m_bandwidthPolicy,
                        m_deliveryClock,
                        m_deliveryQueue,
                        m_streamStatistics,
                        m_deliveryMode,
                        *this,
                        config._ptsBurstAdaptationMs,
                        legacy_iso13818_1::PCR().fromMilliseconds(config._delayStartMs),
                        config._maxDeliveryPerHandleData - config._maxDeliveryPerHandleData % legacy_iso13818_1::TS_PACKET_SIZE)));
        }
    }
}

void AbrBridgeNDS::refreshStreamsCallback(DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams){
    execCallback<CallbackInstance>("refreshStreamsCallback", m_defaultCallbackReturnTimeExpectation, m_callbacks._refreshStreams, this, streams, noOfStreams);
}

void AbrBridgeNDS::renderData(const DEPRECATED_ABR_RENDER_TYPE renderType) {
    // not used in this session type.
}

void AbrBridgeNDS::handleDecoderUnderflow() {
    LOG_MILESTONE("Decoder has underflowed.");
#ifdef ABR_USE_DECODER_CLOCK
    m_systemCounter.resetCallback();
#endif
}



DEPRECATED_ABR_SERIALISE_SESSION_RETURNS AbrBridgeNDS::serialiseSession(char * buffer, int * bufferLength){
    return m_bandwidthPolicy.serializeSessionStatus(buffer,bufferLength);
}

DEPRECATED_ABR_SERIALISE_SESSION_RETURNS AbrBridgeNDS::restoreSession(char * buffer, int * bufferLength){

    return m_bandwidthPolicy.restoreSessionStatus(buffer,bufferLength);
}

void AbrBridgeNDS::setSeekBounds(const abr_uint64_t begin, const abr_uint64_t end){
    m_bufferReceiver->setSeekBounds(static_cast<UtcTimeInstant>(begin),static_cast<UtcTimeInstant>(end));
}


void AbrBridgeNDS::seekToDate(const abr_uint64_t seekTime){
    m_bufferReceiver->seekToDate(static_cast<UtcTimeInstant>(seekTime));
}


int AbrBridgeNDS::registerUtcNotification(const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData ){
    return 0;

}


void AbrBridgeNDS::unregisterUtcNotification(const int notificationHandle){

}




} // namespace legacy_abr
